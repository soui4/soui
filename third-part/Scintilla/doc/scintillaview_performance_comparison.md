# SScintillaView 性能对比：master HDC 路径 vs 当前 IRenderTarget 原生路径

## 1. 结论摘要

最终策略（见 `controls.extend/SScintillaView.cpp` 与 `third-part/Scintilla/doc/surface_factory_design.md` §6.3）：

- **Windows 原生 GDI 渲染工厂**（`Name() == "gdi"`）：`SScintillaView::Init()` 回退到 Scintilla 内置 GDI Surface，`OnPaint` 恢复 master 的 `GetDC` + `AlphaBackup` / `AlphaRestore` 路径；因此在该后端下与 master **等价，不退化**。
- **Skia 及 swinx 实现的 GDI（含 wasm 等非 Windows 平台）**：保持 `SurfaceFactorySOUI` 走 `IRenderTarget` 原生路径。`MeasureWidths` 通过新增的 `IRenderTarget::MeasureTextEx` 一次拿到每个字符的累计宽度，不额外维护字符宽度缓存。
- **D2D 渲染工厂**（`Name() == "d2d"`）：同样走 `SurfaceFactorySOUI` 宿主路径；本次已纳入绘制帧耗时测量，结果与 master **互有胜负**（见下）。

Release / MinGW x64 / -O2 实测（中位数，同一轮次连续采集，master HDC+AlphaBackup 路径 vs `SurfaceSOUI` 路径）：

| 场景（脏矩形） | master（HDC + AlphaBackup） | 新路径（Skia） | Skia 加速比 | 新路径（D2D） | D2D 加速比 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 全屏 800×600，不透明底 | 2.615 ms | 0.663 ms | **3.94x** | 3.261 ms | **1.09x** |
| 全屏 800×600，半透明底 0x40 | 3.261 ms | 0.652 ms | **5.00x** | 3.241 ms | **1.10x** |
| 单行 800×18，不透明底 | 0.160 ms | 0.029 ms | **5.49x** | 0.278 ms | **2.78x** |
| 单行 800×18，半透明底 0x40 | 0.173 ms | 0.029 ms | **5.93x** | 0.261 ms | **3.04x** |
| 光标 16×18，不透明底 | 0.107 ms | 0.016 ms | **6.83x** | 0.223 ms | **3.12x** |
| 光标 16×18，半透明底 0x40 | 0.104 ms | 0.015 ms | **6.72x** | 0.221 ms | **3.15x** |

注：master 列数值随后端变化，因为 master 路径需在所选 `IRenderTarget` 上做 `GetDC` / `ReleaseDC`；Skia 与 D2D 列为各自后端下测得的主路径值。早前一轮机器负载较高时 Skia 的绝对耗时更高（全屏 master 5.438 ms、新路径 1.097 ms，加速比 4.96x～8.65x，见 `bench_skia_ex.txt`），加速比趋势一致。

若强行在 Windows `render-gdi` 上使用 `SurfaceSOUI`（不作为默认策略，仅用于归因）：全屏 22.520 ms vs master 2.516 ms，单行 1.797 ms vs 0.147 ms，光标 1.593 ms vs 0.099 ms，即慢 9～16 倍。根因是 `SRenderTarget_GDI::TextOut` / `FillSolidRect` 每次绘制都构造一次 `DCBuffer`（临时 32bpp DIB + `CreateCompatibleDC` + 逐像素 alpha 遍历 + `AlphaBlend`）来保持 alpha，且 `PopClip` 触发 `RestoreDC` 使画笔/字体缓存失效；把原来一次 `ExtTextOut` 拆成多次 `IRenderTarget` 调用后被线性放大。这正是 Windows 原生 GDI 需要回退到内置 GDI Surface 的原因。

## 2. `MeasureTextEx` 与 `MeasureWidths`

`IRenderTarget` 在 vtable 末尾追加：

```cpp
STDMETHOD_(HRESULT, MeasureTextEx)(THIS_ LPCTSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount = NULL) PURE;
```

`pDx[i]` 输出第 `i` 个 Unicode 字符的累计结束宽度，`pCharCount` 返回实际字符数（≤ `cchLen`）；`pDx` 缓冲区容量按 `cchLen` 项要求，`pDx`、`psz`、`pCharCount` 均可为 `NULL`。C API 同步生成 `soui_IRenderTarget_MeasureTextEx`。

三个渲染后端实现：

| 后端 | 文件 | 逐字符宽度来源 |
| --- | --- | --- |
| GDI（Windows 原生 / swinx） | `components/render-gdi/{win,linux}/render-gdi.cpp` | `::GetTextExtentExPoint`，`nMaxExtent=0x7FFFFFFF`，再按字符压缩 `lpDx` |
| Skia | `components/render-skia/render-skia.cpp` | 直接对 TCHAR 文本按对应编码调用 `SkPaint::getTextWidths`，逐字符 advance 累加即总宽（与 `measureText` 同源，无需二次测量，也无需转成宽串） |
| D2D | `components/render-d2d/render-d2d.cpp` | 同一个 `IDWriteTextLayout` 上 `GetMetrics` 取总宽/行高、`GetClusterMetrics` 按 cluster 内字符数分摊（无需再建 layout 调 `MeasureText`） |

`controls.extend/SScintillaSurfaceSOUI.cpp` 的 `MeasureWidths`：整段 UTF-8/DBCS 一次转成 `TCHAR`，**一次** `MeasureTextEx` 取回逐字符累计位置，再按源字节字符边界回填 `positions`；不再维护 TCHAR 跨度映射。既避免了逐字符前缀 `MeasureText`，也不在 `SurfaceSOUI` 侧维护任何字符宽度缓存（字形缓存由 `IRenderTarget` 后端内部负责）。

80 字符行微基准（Release median，同轮次）：

| 操作 | Skia | GDI | D2D |
| --- | ---: | ---: | ---: |
| 逐字符前缀 `MeasureText`（旧实现） | 0.036 ms | 0.339 ms | 1.232 ms |
| 单次 `MeasureText`（修复前，D2D 走 `DrawText`） | < 0.001 ms | 0.005 ms | 0.026 ms |
| 单次 `MeasureText`（当前，委托 `MeasureTextEx`） | **< 0.001 ms** | **0.005 ms** | **0.017 ms** |
| `IRenderTarget::MeasureTextEx`（二次测量版） | 0.001 ms | 0.004 ms | 0.045 ms |
| `IRenderTarget::MeasureTextEx`（单次测量版，当前） | **< 0.001 ms** | **0.004 ms** | **0.019 ms** |
| 相对旧实现的加速比 | **≥ 36x** | **84.8x** | **64.8x** |
| 原生 `GetTextExtentExPoint` 对照 | — | 0.005 ms | — |

Skia 的 `getTextWidths` 与 `measureText` 共用同一套 `glyphCacheProc` / `advance` / `SkAutoKern` 调整，逐字符 advance 累加即整串总宽，去掉 `measureText` 后进入计时分辨率下限（< 0.001 ms）。D2D 复用同一个 `IDWriteTextLayout` 的 `GetMetrics` 取总宽/行高、`GetClusterMetrics` 分摊字符位置，免掉第二次 layout 创建与 shaping，`MeasureTextEx` 从 0.045 ms 降至 0.019 ms（2.4x），甚至低于修复前经 `DrawText(DT_CALCRECT)` 的单次 `MeasureText`（0.026 ms，后者还会剥离 `&` 助记符）。GDI 下 `MeasureTextEx` 原本就是单次 `GetTextExtentExPoint`，同时输出 `pDx` 与 `SIZE`，无需重复测量，与原生 `GetTextExtentExPoint` 等价（0.004 vs 0.005 ms）。

随后三个后端已把 `MeasureText` 统一委托给 `MeasureTextEx(pszText, cchLen, NULL, psz)`，两者共用同一条原始文本测量路径：`MeasureText` 不再经过 D2D `DrawText`，不会把 `&` 当助记符剥离，且 `cchLen < 0`、空串与 `psz == NULL` 的处理口径一致（`SOUI/include/interface/SRender-i.h` 的契约注释与回归用例 `measure_text_ex_matches_measure_text_on_gdi_skia_d2d` 已同步）。修复后 D2D 单次 `MeasureText` 由 0.026 ms 降至 0.017 ms，与 `MeasureTextEx` 的 0.019 ms 同源同口径；Skia / GDI 帧耗时无显著变化。

## 3. 对比方法与公平性

两分支的 `SScintillaView` 差异仅限于 `Init()` / `Finalise()`、`OnCreate` 的引擎创建调用，以及 `OnPaint` 绘制路径。Scintilla 引擎核心排版/词法分析未变；内置 GDI `SurfaceFactory` 是从 master `PlatWin.cxx` 抽出的等价 GDI Surface 实现。

基准在同一进程、同一 `IRenderTarget`（`render-gdi` / `render-skia` / `render-d2d`）、同一份约 360 行 C++ 语法高亮文档、同一组脏矩形上逐帧复刻两条 `OnPaint`：

- **master 路径 / Windows GDI 回退路径**：`pRT->GetDC(0)` → `CGdiAlpha::AlphaBackup` → `SetViewportOrgEx/SetGraphicsMode` → `Scintilla_PaintHeadless`（内置 GDI SurfaceFactory）→ `AlphaRestore` → `pRT->ReleaseDC` → 恢复字体/文本色。
- **宿主路径（Skia / D2D / swinx GDI）**：`pRT->OffsetViewportOrg` → `Scintilla_PaintHeadlessSurface`（SurfaceSOUI → IRenderTarget）→ `pRT->SetViewportOrg`，外层含与 master 相同的 `PushClipRect` / `GetClipBox` 脏矩形求交。

计时使用 `QueryPerformanceCounter`，每次预热 5 次后采样 40 / 150 / 300 次，主表取 median；master 路径分段统计 `AlphaBackup`、`Scintilla_PaintHeadless`、`AlphaRestore`。

样本文档：约 360 行 C++ 代码，含中文 UTF-8 注释、预处理、关键字、字符串、数字、多行注释，`SCLEX_CPP` + 行号边距，Arial 12pt，UTF-8 codepage，`SCI_SETBUFFEREDDRAW(0)`、隐藏引擎光标，与 `SScintillaView::OnCreate` 一致。半透明底通过 `pRT->ClearRect` 准备。

## 4. master 路径耗时拆解与 D2D 固定开销

### 4.1 Skia 后端（median）

| 场景 | AlphaBackup | Scintilla GDI 绘制 | AlphaRestore | 合计 | alpha 开销占比 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 全屏 800×600 不透明 | 0.111 ms | 2.286 ms | 0.136 ms | 2.615 ms | 9.4% |
| 全屏 800×600 半透明 | 0.108 ms | 2.289 ms | 0.765 ms | 3.261 ms | 26.8% |
| 单行 800×18 不透明 | 0.004 ms | 0.136 ms | 0.004 ms | 0.160 ms | 5.1% |
| 单行 800×18 半透明 | 0.004 ms | 0.130 ms | 0.024 ms | 0.173 ms | 15.9% |
| 光标 16×18 不透明 | 0.001 ms | 0.091 ms | 0.000 ms | 0.107 ms | 1.1% |
| 光标 16×18 半透明 | 0.001 ms | 0.089 ms | 0.001 ms | 0.104 ms | 1.6% |

`AlphaRestore` 在半透明底上需按恢复的 alpha 逐像素重新预乘 RGB，全屏达 0.765 ms；`AlphaBackup` 在 800×600 时超过 `MAX_ALPHABUF`（64 KiB），会堆分配约 480 KiB 缓冲。Windows GDI 回退路径保留了这份开销，换取与内置 GDI Surface 相同的绘制性能。

### 4.2 D2D 后端（median）与 `GetDC` 互操作代价

| 场景 | AlphaBackup | Scintilla GDI 绘制 | AlphaRestore | 其余固定开销 | 合计 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 全屏 800×600 不透明 | 0.224 ms | 2.403 ms | 0.243 ms | 0.690 ms | 3.560 ms |
| 全屏 800×600 半透明 | 0.218 ms | 2.387 ms | 0.244 ms | 0.725 ms | 3.574 ms |
| 单行 800×18 不透明 | 0.007 ms | 0.163 ms | 0.008 ms | 0.596 ms | 0.774 ms |
| 单行 800×18 半透明 | 0.008 ms | 0.163 ms | 0.008 ms | 0.615 ms | 0.794 ms |
| 光标 16×18 不透明 | 0.002 ms | 0.107 ms | 0.000 ms | 0.588 ms | 0.697 ms |
| 光标 16×18 半透明 | 0.002 ms | 0.107 ms | 0.000 ms | 0.589 ms | 0.698 ms |

"其余固定开销"约 **0.59～0.72 ms/帧，与脏矩形面积无关**。根因是 D2D 离屏 `SRenderTarget_D2D::GetDC` / `ReleaseDC` 的 GDI 位图互操作：`SBitmap_D2D::ToHBITMAP()` 每次分配临时 32bpp DIB 并 `memcpy` 整张 800×600 位图（1.92 MB），`ReleaseDC` 再把整张位图拷贝回 `LockPixelBits()`（`components/render-d2d/render-d2d.cpp:955`、`:2286`、`:2319`）。宿主路径全程留在 D2D/DirectWrite，完全不做这次整图往返，因此单行/光标场景能稳定快 2.8～3.2 倍。

全屏场景是例外：D2D 离屏目标为 `CreateWicBitmapRenderTarget` + `D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE`（软件光栅化，`components/render-d2d/render-d2d.cpp:1227`），Scintilla 逐语法分段输出的数百次 `ID2D1RenderTarget::DrawTextLayout` 累计约 3.26 ms，与 master 的原生 GDI 引擎 2.40 ms + 0.47 ms alpha + 0.69 ms 互操作 ≈ 3.56 ms 基本持平（1.09x～1.10x）。去掉 `MeasureTextEx` 的重复 layout/shaping 并修复 `MeasureText` 后同环境复测，全屏加速比 1.17x～1.19x、单行与光标 2.94x～3.28x（`bench_d2d_measure_fix.txt`；早前轮次见 `bench_d2d_ex_opt.txt`）。

## 5. 其余微基准（80 字符行，Release median）

| 操作 | Skia | GDI | D2D |
| --- | ---: | ---: | ---: |
| `PushClipRect` + `PopClip` | < 0.001 ms | 0.009 ms | 0.009 ms |
| 重建 pen/brush/font | < 0.001 ms | 0.003 ms | 0.001 ms |
| `IRenderTarget::TextOut` 整行一次 | 0.010 ms | 0.120 ms | 0.030 ms |
| 原生 `GetTextExtentExPoint` / `::TextOutA` | — | 0.005 / 0.046 ms | — |

Skia 后端直接用 `SkCanvas` 维护 alpha，没有 `DCBuffer` 或 GDI 位图互操作开销，因此宿主路径的优势最明显；D2D 后端无 `DCBuffer`，但仍需在 `TextOut` 中构造 DirectWrite 文本布局。

## 6. 半透明 alpha 语义差异

像素校验（脏矩形内 `(left+2, top+2)`，半透明底绘制前 `0x40`）：master 与 Windows GDI 回退路径经 `AlphaRestore` 恢复为 `0x40`；Skia 宿主路径变为 `0xFF`。

- Skia 后端默认 `kSrcOver_Mode` 合成不透明文字时，结果 alpha 按 `1-(1-0xFF)(1-0x40) = 0xFF` 抬升。这是标准 Porter-Duff 合成语义，不是 GDI 清零。
- master 的 `AlphaRestore` 强行写回原 alpha，等于"只在 RGB 上叠加文字、保持容器整体透明度不变"；Skia 路径则把绘制区域 alpha 抬到不透明。若 SOUI 分层窗口的离屏缓存以 `0xFF` 为主（仅窗口级 constant alpha 控制整体透明度），该差异不可见；若缓存自身带半透明区域（如半透明卡片），需要按产品语义决定是否要在宿主层约束 alpha 写回。
- D2D 离屏测试中 `GetPixel` 经 GDI interop 读取，半透明底在绘制前即显示 `0xFF`，因此 `alpha@(2,2)` 仅作计时参考，不能用来判定 D2D 的 alpha 保持语义（需直接读 `SBitmap_D2D::LockPixelBits` 才能校验）。
- `test_scintilla_soui_surface.cpp` 断言 `nZeroAlpha == 0` 与绘制矩形外 alpha 不变，未把绘制区 alpha 必须等于 `0x40` 作为宿主路径的硬约束。

## 7. 环境与复现

- 系统：Windows x64，MinGW-w64 GCC 15.2.0
- 构建：`-DCMAKE_BUILD_TYPE=Release`，CMake 选项 `-DSCINTILLA_SURFACE_FACTORY_D2D=ON`（定义同名宏），测试 `render-skia.dll`、`render-d2d.dll` 与 `render-gdi.dll`
- 基准：`third-part/Scintilla/test/bench_scintillaview.cpp`，支持 `--render=skia`（默认）、`--render=d2d`、`--render=gdi`
- 原始输出：`build-bench-rel/bench_skia_final.txt`、`build-bench-rel/bench_d2d.txt`、`build-bench-rel/bench_gdi_final.txt`（同轮次）；`build-bench-rel/bench_skia_ex.txt`（早前高负载轮次）；`build-bench-rel/bench_skia_ex_opt.txt`、`build-bench-rel/bench_d2d_ex_opt.txt`（单次测量版复测）；`build-bench-rel/bench_skia_measure_fix.txt`、`build-bench-rel/bench_d2d_measure_fix.txt`、`build-bench-rel/bench_gdi_measure_fix.txt`（`MeasureText` 修复后三后端复测）

```bash
cmake -S . -B build-bench-rel -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DSOUI_BUILD_DEMOS=OFF -DSOUI_BUILD_GAMES=OFF -DSOUI_BUILD_TOOLS=OFF
cmake --build build-bench-rel --target ExtendCtrls Scintilla soui4 utilities4 \
  render-gdi render-skia render-d2d --parallel 8

g++ -O2 -DNDEBUG -DENABLE_BUILD_RESOURCE \
  -DUNICODE -DWCHAR_SIZE=2 -D_CRT_SECURE_NO_WARNINGS -D_UNICODE \
  -Ibuild-bench-rel/config -Iutilities/include -Ithird-part/Scintilla/include \
  -Icontrols.extend -Icomponents -ISOUI/include -Ithird-part/Scintilla/src \
  -Ithird-part/Scintilla/lexlib -Ithird-part/Scintilla/win32 \
  third-part/Scintilla/test/bench_scintillaview.cpp \
  -Lbuild-bench-rel/bin -lExtendCtrls -lScintilla -lsoui4 -lutilities4 \
  -lGdi32 -lshlwapi -lversion -lwinmm -lkernel32 -luser32 -lwinspool \
  -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 -limm32 -lmsimg32 \
  -o build-bench-rel/bin/bench_scintillaview.exe

PATH="/d/work/soui4/build-bench-rel/bin:$PATH" ./build-bench-rel/bin/bench_scintillaview.exe --render=skia
PATH="/d/work/soui4/build-bench-rel/bin:$PATH" ./build-bench-rel/bin/bench_scintillaview.exe --render=d2d
PATH="/d/work/soui4/build-bench-rel/bin:$PATH" ./build-bench-rel/bin/bench_scintillaview.exe --render=gdi
```

## 8. 已知边界

- 帧耗时已覆盖 Skia、D2D、GDI 三个后端（均为 Release / MinGW x64）；D2D 数据来自 WIC 离屏渲染目标（`CreateWicBitmapRenderTarget` + GDI 兼容），与窗口 HWND 目标的硬件加速路径不同；MSVC 编译的真实 GUI 交互未纳入本次测量。
- `test_scintilla_soui_surface.cpp` 8/8 通过（覆盖 GDI/Skia/D2D 三个后端的 `MeasureText` / `MeasureTextEx` 一致性、原始 `&` 文本测量、空串与 `psz == NULL` 边界、`MeasureWidths` 累计位置、两条 `SScintillaView::Init()` 路径与工厂 IUnknown 生命周期）。
