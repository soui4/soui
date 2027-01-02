# SScintillaView 性能对比：基准 master（70d95a53）HDC 路径 vs 当前 IRenderTarget 原生路径

> **基准口径**：此前版本已通过 `e491269f`（合并 sci2）同步到 master，随后又合入了 `eccb41a9`（`MeasureTextEx` 增加 `pCharCount`）、`fff13d80`（多字节编译修复）与 `734f511e`（文字 API 增加 A/W 版本）等渲染接口适配。为避免"自己和自己比"，本报告的基准**仍固定为上一次修改前的 master 提交 `70d95a53`（ver:5.3.2.9）**：基准程序 `PaintMaster` 逐行复刻该提交的 `SScintillaView::OnPaint`（`GetDC` + `AlphaBackup` + `SetViewportOrgEx` + `Scintilla_PaintHeadless` + `AlphaRestore`），`PaintNew` 复刻当前 `SScintillaView::OnPaint` 宿主路径。当前代码对应 `2ae82a58`。

## 1. 结论摘要

最终策略（见 `controls.extend/SScintillaView.cpp` 与 `third-part/Scintilla/doc/surface_factory_design.md` §6.3）：

- **Windows 原生 GDI 渲染工厂**（`Name() == "gdi"`）：`SScintillaView::Init()` 回退到 Scintilla 内置 GDI Surface，`OnPaint` 恢复基准 master 的 `GetDC` + `AlphaBackup` / `AlphaRestore` 路径；因此在该后端下与基准 master **等价，不退化**。
- **Skia 及 swinx 实现的 GDI（含 wasm 等非 Windows 平台）**：保持 `SurfaceFactorySOUI` 走 `IRenderTarget` 原生路径。`MeasureWidths` 通过 `IRenderTarget::MeasureTextExW` 一次拿到每个 Unicode 字符的累计宽度，不额外维护字符宽度缓存。
- **D2D 渲染工厂**（`Name() == "d2d"`）：同样走 `SurfaceFactorySOUI` 宿主路径；结果与基准 master **互有胜负**（见下）。

Release / MinGW x64 / -O2 实测（中位数，同一轮次连续采集，基准 `70d95a53` HDC+AlphaBackup 路径 vs 当前 `SurfaceSOUI` 路径，`build-bench-rel/bench_*_aw.txt`）：

| 场景（脏矩形） | 基准 master（HDC + AlphaBackup） | 新路径（Skia） | Skia 加速比 | 新路径（D2D） | D2D 加速比 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 全屏 800×600，不透明底 | 2.491 ms | 0.593 ms | **4.20x** | 2.880 ms | **1.16x** |
| 全屏 800×600，半透明底 0x40 | 3.044 ms | 0.589 ms | **5.17x** | 2.790 ms | **1.20x** |
| 单行 800×18，不透明底 | 0.147 ms | 0.028 ms | **5.34x** | 0.251 ms | **3.05x** |
| 单行 800×18，半透明底 0x40 | 0.177 ms | 0.028 ms | **6.31x** | 0.255 ms | **3.03x** |
| 光标 16×18，不透明底 | 0.103 ms | 0.015 ms | **6.91x** | 0.214 ms | **3.23x** |
| 光标 16×18，半透明底 0x40 | 0.102 ms | 0.015 ms | **7.01x** | 0.213 ms | **3.30x** |

注：基准 master 列数值随后端变化，因为该路径需在所选 `IRenderTarget` 上做 `GetDC` / `ReleaseDC`；Skia 与 D2D 列为各自后端下测得的主路径值。早前一轮机器负载较高时 Skia 的绝对耗时更高（全屏 master 5.438 ms、新路径 1.097 ms，加速比 4.96x～8.65x，见 `bench_skia_ex.txt`），加速比趋势一致。

**本轮 A/W 渲染接口适配对性能的影响**：对比上一轮 `MeasureText` 修复后的同环境数据（`bench_*_measure_fix.txt`），Skia 新路径全屏不透明由 0.637 ms 降至 0.593 ms（3.98x → 4.20x）、单行 0.029 → 0.028 ms、光标 0.016 → 0.015 ms；D2D 全屏 2.908 → 2.880 ms、单行 0.253 → 0.251 ms、`TextOut` 微基准 0.031 → 0.029 ms；GDI 强制宿主路径 `TextOut` 0.122 → 0.118 ms。整体无退化，Skia 因 `TextOutW` / `MeasureTextExW` 直接喂 `WCHAR` 省去一次 `S_CT2W` 转换而略有提升。本轮适配的主要收益在正确性与跨编码一致性（详见 §2）。

若强行在 Windows `render-gdi` 上使用 `SurfaceSOUI`（不作为默认策略，仅用于归因）：全屏 21.340 ms vs 基准 master 2.698 ms，单行 1.770 ms vs 0.147 ms，光标 1.468 ms vs 0.099 ms，即慢 8～15 倍。根因是 `SRenderTarget_GDI::TextOut` / `FillSolidRect` 每次绘制都构造一次 `DCBuffer`（临时 32bpp DIB + `CreateCompatibleDC` + 逐像素 alpha 遍历 + `AlphaBlend`）来保持 alpha，且 `PopClip` 触发 `RestoreDC` 使画笔/字体缓存失效；把原来一次 `ExtTextOut` 拆成多次 `IRenderTarget` 调用后被线性放大。这正是 Windows 原生 GDI 需要回退到内置 GDI Surface 的原因。

## 2. A/W 文字接口适配、`MeasureTextEx` 与 `MeasureWidths`

### 2.1 本轮渲染接口适配

`SOUI/include/interface/SRender-i.h` 把 `IRenderTarget` 的文字 API 拆成显式 A/W 两版，在 vtable 末尾追加新槽位，旧调用点通过 `UNICODE` 宏映射保持源码兼容：

```cpp
STDMETHOD_(HRESULT, DrawTextA)(THIS_ LPCSTR pszText, int cchLen, LPRECT pRc, UINT uFormat) PURE;
STDMETHOD_(HRESULT, DrawTextW)(THIS_ LPCWSTR pszText, int cchLen, LPRECT pRc, UINT uFormat) PURE;
STDMETHOD_(HRESULT, TextOutA)(THIS_ int x, int y, LPCSTR lpszString, int nCount) PURE;
STDMETHOD_(HRESULT, TextOutW)(THIS_ int x, int y, LPCWSTR lpszString, int nCount) PURE;
STDMETHOD_(HRESULT, MeasureTextA)(THIS_ LPCSTR pszText, int cchLen, SIZE *psz) PURE;
STDMETHOD_(HRESULT, MeasureTextW)(THIS_ LPCWSTR pszText, int cchLen, SIZE *psz) PURE;
STDMETHOD_(HRESULT, MeasureTextExA)(THIS_ LPCSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount DEF_VAL(NULL)) PURE;
STDMETHOD_(HRESULT, MeasureTextExW)(THIS_ LPCWSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount DEF_VAL(NULL)) PURE;
#ifdef UNICODE
#define MeasureText MeasureTextW
#define MeasureTextEx MeasureTextExW
#else
#define MeasureText MeasureTextA
#define MeasureTextEx MeasureTextExA
#endif
```

- `A` 版输入按本机 ANSI 代码页（CP_ACP；POSIX/wasm 为 UTF-8）解释，三个后端均转成宽串后复用 `W` 版；`pDx` / `pCharCount` 仍按 **Unicode 码点**输出（UTF-16 代理对算一个字符），因此 `pDx` 缓冲区按 `cchLen` 项分配，实际只写前 `*pCharCount` 项。
- `W` 版在 Windows 为 UTF-16、POSIX/wasm 为 UTF-32，直接喂给 Skia / DirectWrite / GDI，消除了 MBCS 构建下 `S_CT2W` 中转与 `TCHAR` 跨度映射。
- `SurfaceSOUI` 统一为 `ConvertTextW()`：Scintilla 的 UTF-8 或 `m_codePage` 字节整段一次转成 `SStringW`，绘制走 `TextOutW`，测量走 `MeasureTextExW` / `MeasureTextW`；删去了旧 MBCS 分支的 `ConvertUtf8ToAnsi` 逐字符代理对替换逻辑，非 BMP 字符宽度与光标定位不再因代理对拆成两个 `TCHAR` 而错位（`fff13d80`、`734f511e`）。

### 2.2 三后端实现与微基准

| 后端 | 文件 | W 版逐字符宽度来源 |
| --- | --- | --- |
| GDI（Windows 原生 / swinx） | `components/render-gdi/{win,linux}/render-gdi.cpp` | `::GetTextExtentExPointW`，`nMaxExtent=0x7FFFFFFF`，再按 Unicode 字符压缩 `lpDx` |
| Skia | `components/render-skia/render-skia.cpp` | `MeasureText_Skia` 直接用 `WCHAR` 流调用 `SkPaint::getTextWidths`，逐字符 advance 累加即总宽（与 `measureText` 同源，无需二次测量，也无需中间转换） |
| D2D | `components/render-d2d/render-d2d.cpp` | 同一个 `IDWriteTextLayout` 上 `GetMetrics` 取总宽/行高、`GetClusterMetrics` 按 cluster 内字符数分摊；累计宽度保留浮点后统一按 `ceil` 取整，与 GDI/Skia 首字符光标口径一致 |

`controls.extend/SScintillaSurfaceSOUI.cpp` 的 `MeasureWidths`：整段 UTF-8/DBCS 一次转成 `SStringW`，**一次** `MeasureTextExW` 取回逐字符累计位置与 `nChars`，再按源字节字符边界回填 `positions`；既避免了逐字符前缀 `MeasureText`，也不在 `SurfaceSOUI` 侧维护任何字符宽度缓存（字形缓存由 `IRenderTarget` 后端内部负责）。

80 字符行微基准（Release median，同轮次，`build-bench-rel/bench_*_aw.txt`）：

| 操作 | Skia | GDI | D2D |
| --- | ---: | ---: | ---: |
| 逐字符前缀 `MeasureText`（旧实现） | 0.034 ms | 0.333 ms | 0.879 ms |
| 单次 `MeasureText`（整行，当前 W 版） | **0.001 ms** | **0.006 ms** | **0.017 ms** |
| `IRenderTarget::MeasureTextExW`（整行） | **0.001 ms** | **0.005 ms** | **0.019 ms** |
| 相对旧实现的加速比 | **≥ 34x** | **66.6x** | **46.3x** |
| 原生 `GetTextExtentExPoint` 对照 | — | 0.005 ms | — |

Skia 的 `getTextWidths` 与 `measureText` 共用同一套 `glyphCacheProc` / `advance` / `SkAutoKern` 调整，逐字符 advance 累加即整串总宽，去掉 `measureText` 并直入 `WCHAR` 后进入计时分辨率下限（0.001 ms）。D2D 复用同一个 `IDWriteTextLayout` 的 `GetMetrics` 取总宽/行高、`GetClusterMetrics` 分摊字符位置，免掉第二次 layout 创建与 shaping；浮点累计 + `ceil` 使首字符累计位置与单独测量同口径，耗时仍为 0.019 ms。GDI 下 `MeasureTextExW` 原本就是单次 `GetTextExtentExPointW`，同时输出 `pDx` 与 `SIZE`，与原生 `GetTextExtentExPoint` 等价（0.005 vs 0.005 ms）。

三个后端的 `MeasureTextW` 与 `MeasureTextExW` 共用同一条原始文本测量路径：`MeasureText` 不再经过 D2D `DrawText`，不会把 `&` 当助记符剥离，且 `cchLen < 0`、空串与 `psz == NULL` 的处理口径一致（`SOUI/include/interface/SRender-i.h` 契约注释与 `demos/fun_test/test_scintilla_surface_unit.cpp` 中 `measure_text_ex_aw_versions`、`draw_text_aw_versions` 等回归用例已同步）。A 版则通过 `S_CA2W(..., CP_ACP)` 复用 W 版，保证 A/W 结果一致。

## 3. 对比方法与公平性

基准固定为 `70d95a53`（`e491269f` 合并 sci2 之前的 master，即上一轮性能对比时所用的 master）与当前工作树（`2ae82a58`）：两者 `SScintillaView` 的差异仅限于 `Init()` / `Finalise()`、`OnCreate` 的引擎创建调用，以及 `OnPaint` 绘制路径。Scintilla 引擎核心排版/词法分析未变；内置 GDI `SurfaceFactory` 是从基准 master `PlatWin.cxx` 抽出的等价 GDI Surface 实现。

基准在同一进程、同一 `IRenderTarget`（`render-gdi` / `render-skia` / `render-d2d`）、同一份约 360 行 C++ 语法高亮文档、同一组脏矩形上逐帧复刻两条 `OnPaint`（`PaintMaster` 与 `PaintNew`）：

- **基准 master 路径 / Windows GDI 回退路径**：`pRT->GetDC(0)` → `CGdiAlpha::AlphaBackup` → `SetViewportOrgEx/SetGraphicsMode` → `Scintilla_PaintHeadless`（内置 GDI SurfaceFactory）→ `AlphaRestore` → `pRT->ReleaseDC` → 恢复字体/文本色。
- **宿主路径（Skia / D2D / swinx GDI）**：`pRT->OffsetViewportOrg` → `Scintilla_PaintHeadlessSurface`（SurfaceSOUI → IRenderTarget）→ `pRT->SetViewportOrg`，外层含与基准 master 相同的 `PushClipRect` / `GetClipBox` 脏矩形求交（已同步移除旧的错误 `OffsetRect(-ptOrg)` 换算）。

计时使用 `QueryPerformanceCounter`，每次预热 5 次后采样 40 / 150 / 300 次，主表取 median；master 路径分段统计 `AlphaBackup`、`Scintilla_PaintHeadless`、`AlphaRestore`。

样本文档：约 360 行 C++ 代码，含中文 UTF-8 注释、预处理、关键字、字符串、数字、多行注释，`SCLEX_CPP` + 行号边距，Arial 12pt，UTF-8 codepage，`SCI_SETBUFFEREDDRAW(0)`、隐藏引擎光标，与 `SScintillaView::OnCreate` 一致。半透明底通过 `pRT->ClearRect` 准备。

## 4. 基准 master 路径耗时拆解与 D2D 固定开销

### 4.1 Skia 后端（median）

| 场景 | AlphaBackup | Scintilla GDI 绘制 | AlphaRestore | 合计 | alpha 开销占比 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 全屏 800×600 不透明 | 0.106 ms | 2.197 ms | 0.133 ms | 2.491 ms | 9.6% |
| 全屏 800×600 半透明 | 0.105 ms | 2.142 ms | 0.757 ms | 3.044 ms | 28.3% |
| 单行 800×18 不透明 | 0.004 ms | 0.125 ms | 0.004 ms | 0.147 ms | 5.4% |
| 单行 800×18 半透明 | 0.004 ms | 0.134 ms | 0.024 ms | 0.177 ms | 15.9% |
| 光标 16×18 不透明 | 0.001 ms | 0.088 ms | 0.000 ms | 0.103 ms | 1.2% |
| 光标 16×18 半透明 | 0.001 ms | 0.087 ms | 0.001 ms | 0.102 ms | 1.7% |

`AlphaRestore` 在半透明底上需按恢复的 alpha 逐像素重新预乘 RGB，全屏达 0.757 ms；`AlphaBackup` 在 800×600 时超过 `MAX_ALPHABUF`（64 KiB），会堆分配约 480 KiB 缓冲。Windows GDI 回退路径保留了这份开销，换取与内置 GDI Surface 相同的绘制性能。

### 4.2 D2D 后端（median）与 `GetDC` 互操作代价

| 场景 | AlphaBackup | Scintilla GDI 绘制 | AlphaRestore | 其余固定开销 | 合计 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 全屏 800×600 不透明 | 0.202 ms | 2.253 ms | 0.237 ms | 0.654 ms | 3.346 ms |
| 全屏 800×600 半透明 | 0.223 ms | 2.233 ms | 0.247 ms | 0.651 ms | 3.354 ms |
| 单行 800×18 不透明 | 0.008 ms | 0.156 ms | 0.008 ms | 0.591 ms | 0.763 ms |
| 单行 800×18 半透明 | 0.008 ms | 0.158 ms | 0.008 ms | 0.598 ms | 0.772 ms |
| 光标 16×18 不透明 | 0.002 ms | 0.105 ms | 0.000 ms | 0.585 ms | 0.692 ms |
| 光标 16×18 半透明 | 0.002 ms | 0.105 ms | 0.000 ms | 0.595 ms | 0.702 ms |

"其余固定开销"约 **0.59～0.65 ms/帧，与脏矩形面积无关**。根因是 D2D 离屏 `SRenderTarget_D2D::GetDC` / `ReleaseDC` 的 GDI 位图互操作：`SBitmap_D2D::ToHBITMAP()` 每次分配临时 32bpp DIB 并 `memcpy` 整张 800×600 位图（1.92 MB），`ReleaseDC` 再把整张位图拷贝回 `LockPixelBits()`（`components/render-d2d/render-d2d.cpp:955`、`:2286`、`:2319`）。宿主路径全程留在 D2D/DirectWrite，完全不做这次整图往返，因此单行/光标场景能稳定快 3.0～3.3 倍。

全屏场景是例外：D2D 离屏目标为 `CreateWicBitmapRenderTarget` + `D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE`（软件光栅化，`components/render-d2d/render-d2d.cpp:1227`），Scintilla 逐语法分段输出的数百次 `ID2D1RenderTarget::DrawTextLayout` 累计约 2.79～2.88 ms，与基准 master 的原生 GDI 引擎 2.23～2.25 ms + 0.44～0.47 ms alpha + 0.65 ms 互操作 ≈ 3.35 ms 基本持平（1.16x～1.20x）。A/W 适配前后该结论保持稳定（上轮 `bench_d2d_measure_fix.txt` 为 1.17x～1.19x、单行与光标 2.94x～3.28x；早前轮次见 `bench_d2d_ex_opt.txt`）。

## 5. 其余微基准（80 字符行，Release median）

| 操作 | Skia | GDI | D2D |
| --- | ---: | ---: | ---: |
| `PushClipRect` + `PopClip` | < 0.001 ms | 0.009 ms | 0.008 ms |
| 重建 pen/brush/font | < 0.001 ms | 0.002 ms | < 0.001 ms |
| `IRenderTarget::TextOutW` 整行一次 | 0.010 ms | 0.118 ms | 0.029 ms |
| 原生 `GetTextExtentExPoint` / `::TextOutA` | — | 0.005 / 0.046 ms | — |

Skia 后端直接用 `SkCanvas` 维护 alpha，没有 `DCBuffer` 或 GDI 位图互操作开销，因此宿主路径的优势最明显；D2D 后端无 `DCBuffer`，但仍需在 `TextOutW` 中构造 DirectWrite 文本布局。

## 6. 半透明 alpha 语义差异

像素校验（脏矩形内 `(left+2, top+2)`，半透明底绘制前 `0x40`）：master 与 Windows GDI 回退路径经 `AlphaRestore` 恢复为 `0x40`；Skia 宿主路径变为 `0xFF`。

- Skia 后端默认 `kSrcOver_Mode` 合成不透明文字时，结果 alpha 按 `1-(1-0xFF)(1-0x40) = 0xFF` 抬升。这是标准 Porter-Duff 合成语义，不是 GDI 清零。
- master 的 `AlphaRestore` 强行写回原 alpha，等于"只在 RGB 上叠加文字、保持容器整体透明度不变"；Skia 路径则把绘制区域 alpha 抬到不透明。若 SOUI 分层窗口的离屏缓存以 `0xFF` 为主（仅窗口级 constant alpha 控制整体透明度），该差异不可见；若缓存自身带半透明区域（如半透明卡片），需要按产品语义决定是否要在宿主层约束 alpha 写回。
- D2D 离屏测试中 `GetPixel` 经 GDI interop 读取，半透明底在绘制前即显示 `0xFF`，因此 `alpha@(2,2)` 仅作计时参考，不能用来判定 D2D 的 alpha 保持语义（需直接读 `SBitmap_D2D::LockPixelBits` 才能校验）。
- `test_scintilla_soui_surface.cpp` 断言 `nZeroAlpha == 0` 与绘制矩形外 alpha 不变，未把绘制区 alpha 必须等于 `0x40` 作为宿主路径的硬约束。

## 7. 环境与复现

- 系统：Windows x64，MinGW-w64 GCC 15.2.0
- 对比双方：基准 master `70d95a53`（`PaintMaster`）vs 当前工作树 `2ae82a58`（`PaintNew`）
- 构建：`-DCMAKE_BUILD_TYPE=Release`，CMake 选项 `-DSCINTILLA_SURFACE_FACTORY_D2D=ON`（定义同名宏 → 内置 D2D）、`OFF`（不定义 → 内置 GDI），测试 `render-skia.dll`、`render-d2d.dll` 与 `render-gdi.dll`
- 基准：`third-part/Scintilla/test/bench_scintillaview.cpp`，支持 `--render=skia`（默认）、`--render=d2d`、`--render=gdi`
- 原始输出（本轮 A/W 适配后）：`build-bench-rel/bench_skia_aw.txt`、`build-bench-rel/bench_d2d_aw.txt`、`build-bench-rel/bench_gdi_aw.txt`；对照轮次：`bench_skia_measure_fix.txt`、`bench_d2d_measure_fix.txt`、`bench_gdi_measure_fix.txt`（`MeasureText` 修复后）；更早轮次：`bench_skia_final.txt`、`bench_d2d.txt`、`bench_gdi_final.txt`、`bench_skia_ex.txt`（高负载）、`bench_skia_ex_opt.txt`、`bench_d2d_ex_opt.txt`（单次测量版）、`bench_gdi_ex.txt`、`bench_gdi_optimized.txt`、`bench_release.txt`

```bash
cmake -S . -B build-bench-rel -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DSOUI_BUILD_DEMOS=OFF -DSOUI_BUILD_GAMES=OFF -DSOUI_BUILD_TOOLS=OFF \
  -DSCINTILLA_SURFACE_FACTORY_D2D=ON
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

注：`2ae82a58` 的 `components/render-gdi/win/render-gdi.cpp:2562` 在 MinGW 下存在 GDI+ `DrawEllipse` 重载歧义（与本次文字接口适配无关）；采集本轮数据时曾临时强转以完成 Release 构建，该问题现已通过显式 `(INT)` 强转在源码中正式修复，MinGW 与 MSVC 均编译通过。

## 8. 已知边界

- 帧耗时已覆盖 Skia、D2D、GDI 三个后端（均为 Release / MinGW x64）；D2D 数据来自 WIC 离屏渲染目标（`CreateWicBitmapRenderTarget` + GDI 兼容），与窗口 HWND 目标的硬件加速路径不同；MSVC 编译的真实 GUI 交互未纳入本次测量。
- 回归验证：`third-part/Scintilla/test/test_scintilla_soui_surface.cpp` 9/9 通过（覆盖 GDI/Skia/D2D 的 `MeasureText` / `MeasureTextEx` 一致性、原始 `&` 文本测量、空串与 `psz == NULL` 边界、`MeasureWidths` 累计位置、三后端 `GetClipBox` 逻辑坐标契约、两条 `SScintillaView::Init()` 路径与工厂 IUnknown 生命周期）；`demos/fun_test/test_scintilla_surface_unit.cpp` 新增 A/W 专项用例（`measure_text_ex_returns_dx_for_every_character`、`measure_text_ex_aw_versions`、`multibyte_line_end_caret_matches_text_width`、`draw_text_aw_versions`）；基础 CTest `soui-headless` 713 注册 / 712 实跑全过（1 条原有 `DISABLED_`）。
