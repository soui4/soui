---
name: soui-dpi-platform
description: 为 SOUI 4 应用实现高分屏（DPI 缩放）适配与跨平台支持时使用。包括 dp/sp/px 单位、SLayoutSize::defUnit、SDpiHandler 与 WM_DPICHANGED、缩放档位归一化、多倍图皮肤、字体缩放、OnScaleChanged、Windows DPI 感知 manifest、macOS/iOS bundle、Linux/wasm/Android/OHOS 资源路径与入口 main、平台条件编译。当用户提到高分屏、高 DPI、Retina、缩放、dp、dip、SDpiHandler、多倍图、跨平台、移植到 Linux/macOS/iOS/Android/OHOS/wasm、GetAppleBundlePath、平台条件编译时使用。
agent_created: true
---

# SOUI 应用高分屏与跨平台适配

为 SOUI 4 应用生成准确的高分屏缩放与跨平台代码。范式来自仓库 `demos/dpidemo`、`demos/demo`、`demos/WidgetsGallery`、`demos/fundholdings`、`demos/wxDemo`、`demos/wallpaper`、`demos/wasm-demo`、`demos/android-demo` 的实证，并与 `SOUI/include/helper/SDpiHelper.hpp`、`SOUI/src/helper/SDpiScale.cpp`、`SOUI/src/res.mgr/SSkinPool.cpp`、`__cmake/global.cmake` 核对。

## 与相邻 Skill 的边界

- 本 Skill 只管**高分屏适配**与**跨平台工程配置/入口/资源路径**。
- 控件、事件、布局、XML、资源、异步、多语言分别用 `soui-app-dev`、`soui-i18n`；框架本身/ swinx 内部/构建门禁用 `soui-dev`。
- 涉及 swinx 内部（新增 Win32 兼容 API、平台目录、GDI 后端对称、API 面门禁）时本 Skill 只做指引，具体以 `swinx/AGENTS.md` 为准——那是维护者规则，不是应用开发规则。

## 生成/修改前必须确认的五件事

1. **C++ 标准跟随用户项目**。不强制 C++03（那是框架维护期要求）。SOUI 自身的 API 形态（`STDMETHOD_`、`BOOL`、`SAutoRefPtr`）保持原样。
2. **高分屏是"两层缩放"**：先把窗口整体 scale 设对（`SDpiHandler` → `SetScale`），再让 XML 尺寸用 `dp` 随 scale 换算。只做其中一层都会出错——设了 scale 但 XML 写死 `px`，界面不会放大；XML 用 dp 但没设 scale，dp 按 100% 解析等于没缩放。
3. **缩放档位是离散的**：`SDpiScale::NormalizeScale` 向下取 `{100,125,150,200,250,300}` 中不超过输入的最大档。175% 会落到 150%，110% 落到 100%。不要用连续浮点缩放。
4. **跨平台不只是加 `#ifdef`**：入口 `main`、资源根路径、渲染后端、系统资源、字体、DPI 感知机制、图标/bundle 配置都要按平台分别处理。Windows 用系统 Win32；其他平台由 swinx 兼容层提供 Win32 符号。
5. **swinx 的 `wchar_t` 宽度不是固定的**：构建注入 `-DWCHAR_SIZE`，POSIX 是 4 字节、Windows 是 2 字节。代码里不要假设 `sizeof(wchar_t)`，不要把 `WCHAR` 当 `uint16_t`。A 版字符串按 UTF-8。

## 场景路由

| 任务 | 先读 | 可复用模板 |
|---|---|---|
| XML 尺寸用 dp/sp、设默认单位、理解 -1/-2 与单位换算 | `references/dpi-units.md` | `assets/templates/dpi_window.xml` |
| 窗口跟随系统 DPI、响应 WM_DPICHANGED、重算窗口矩形 | `references/dpi-handler.md` | `assets/templates/dpi_host.h` / `.cpp` |
| 多倍图皮肤、字体缩放、代码里取缩放后的 skin/font | `references/dpi-resources.md` | `assets/templates/skin_scales.xml` |
| Windows DPI 感知 manifest、macOS NSHighResolutionCapable、各平台图标 | `references/dpi-platform-config.md` | `assets/templates/dpi_aware.manifest` |
| 入口 main、资源路径、渲染后端、系统资源按平台分支 | `references/cross-platform-entry.md` | `assets/templates/main_cross_platform.cpp` |
| 平台条件编译写法、swinx 边界、平台专属能力差异 | `references/platform-notes.md` | — |
| 完整检查清单与踩坑排查 | `references/checklist.md` | — |

一次任务常跨多个场景（"让新窗口在高分屏和 macOS 上正常显示"要读 dpi-units + dpi-handler + dpi-resources + cross-platform-entry）。按依赖顺序读。

## 高分屏链路（整体认识）

```
进程启动前: Windows PE manifest 声明 PerMonitorV2 / macOS Info.plist NSHighResolutionCapable
                            ↓
WM_INITDIALOG: SDpiHandler::ScaleHost → GetWindowScale(hWnd) = dpi*100/96
                            ↓  归一化到 {100,125,150,200,250,300}
host.SetScale(nScale, &bounds) → 窗口矩形按 scale 放大，控件树收到 UM_SETSCALE
                            ↓
XML 尺寸: SLayoutSize::defUnit = dp → dp 值 × scale/100 转像素
皮肤图片: GETSKIN(name, scale) → 精确档 <skin scale="N">，否则 NormalizeScale 后找
字体:     GETUIDEF->GetFont(desc, scale) → SDpiAwareFont 按档取字号
                            ↓
WM_DPICHANGED: SDpiHandler::OnDpiChanged → 重新 SetScale → OnScaleChanged(nScale)
```

## 高频硬规则

### 单位与缩放

- XML 尺寸默认单位是 `px`（`SLayoutSize::defUnit = px`）。要高分屏自适应，在入口设 `SLayoutSize::defUnit = SOUI::dp`，或在 `uidef/init.xml` 里配 `<defUnit defUnit="dp"/>`（全局域时生效）。
- `size="100"` 的含义随 `defUnit` 变；写 `size="100dp"` / `size="100px"` 则不受全局设置影响，更明确。需要严格像素的场合显式写 `px`。
- 动画的位移/尺寸若 `defUnit` 可变，显式指定 `dp`（WidgetsGallery 的 `FluentPopup.h` 专门注释了这点），否则 px-authored 的 demo 会只动 4 像素。
- `SLayoutSize` 的 `-1/-2` 语义（wrap_content/match_parent）与单位无关，排列轴用 `0`+`weight` 的规则见 `soui-app-dev/references/layout-rules.md`。

### DPI 处理

- 宿主窗口继承 `SDpiHandler<T>`，并在 `BEGIN_MSG_MAP_EX` 里 **`CHAIN_MSG_MAP(SDpiHandler<T>)` 放在 `MSG_WM_INITDIALOG` 之前**。fundholdings 的注释写清了原因：`MSG_WM_INITDIALOG` 一旦置 `bHandled` 会短路后续 `CHAIN_MSG_MAP`，SDpiHandler 就拿不到 `WM_INITDIALOG` 做首屏缩放。
- `IsDpiAware()` 默认返回 `true`；不需要 DPI 自适应的窗口可重写返回 `false`，此时 `ScaleHost` 强制 scale=100。
- 自定义控件/适配器若自己按像素计算尺寸（比如手动测量行高），重写 `OnScaleChanged(int nScale)` 重算并让列表重建。wxDemo 的 `MainWindow::OnScaleChanged` 是范例。
- 不要直接处理 `WM_DPICHANGED` 去做缩放，交给 `SDpiHandler`；需要额外逻辑时重写 `HandleScaleChange(WORD nScale, const RECT *desRect)`。

### 多倍图与字体

- 多倍图皮肤用同名 skin + 不同 scale 属性：`skin.xml` 的 `<imglist name="scale_pic" src="img:pic_100"/>`、`skin_125.xml` 的 `<skin scale="125"><imglist name="scale_pic" src="img:pic_125"/></skin>`。
- `SSkinPool::GetSkin(name, scale)` 先精确匹配，未命中则 `NormalizeScale` 后找，仍没有就找已有档位再 `Scale()` 生成。`m_bAutoScale`（构造参数）为 FALSE 时只精确匹配。
- 代码里按缩放取资源用 `GETSKIN(L"name", scale)`、原生图标按 scale 生成尺寸（WidgetsGallery 的 `CreateVectorIcon(int scale)`），字体用 `GETUIDEF->GetFont(desc, scale)`。
- 原生子窗口（SRealWnd）要自己拿 scale：`GalleryNative.h` 把 scale 存进 `GWLP_USERDATA`，创建原生控件时用它算尺寸和字体。

### 跨平台

- Windows 上直接用系统 Win32 API；其他平台由 swinx 提供 Win32 兼容面。**应用代码照常写 Win32 风格 API**，平台差异收敛在入口与配置里。
- 入口统一 `WINAPI _tWinMain(HINSTANCE, HINSTANCE, LPTSTR, int)`，再按平台提供 `main`：
  - iOS：`int main(int, char**)` 调 `swinx_ios_entry(argc, argv, _tWinMain)`。
  - Linux/macOS/wasm/MinGW：`main` 里 `GetModuleHandle(NULL)` 后转调 `_tWinMain`。
  - 纯 Windows MSVC 不需要额外 `main`。
- 资源根路径按平台取：Apple 用 `GetAppleBundlePath()` 拿 .app bundle 路径（可执行文件在 Contents/MacOS，资源由 CMake 拷到 bundle 根）；其他平台用 `GetModuleFileName` 或应用目录。
- 渲染后端：Windows 可选 Skia/GDI，非 Windows 常用 Skia（WidgetsGallery 用 `#ifdef _WIN32 → Render_Gdi` 否则 `Render_Skia`）。资源形式：Windows 可 PE 内嵌/文件，非 Windows 常用 zip/文件。
- 字体：Linux 用 `AddFontResource(appDir + "/../../simsun.ttc")`，macOS/iOS 用 bundle 内的 `fonts/simsun.ttc`（demo.cpp 实证）。
- 平台专属能力在源码里用 `#ifdef _WIN32` / `#ifdef __APPLE__` / `#if defined(_WIN32) && !defined(__MINGW32__)` 隔离，并在 CMake 里用 `CMAKE_SYSTEM_NAME` 分支配置资源、manifest、bundle。
- 新增源文件若放在 swinx 平台目录，必须落在某个 `.cmake` 的 GLOB 覆盖范围内，否则不会被编译（这是 swinx 维护规则，应用项目通常不涉及）。

### 交付自检

- [ ] `defUnit` 明确设为 dp（或在 XML 里显式写 `dp`），且需要像素的地方显式写 `px`
- [ ] 宿主窗口继承 `SDpiHandler<T>`，`CHAIN_MSG_MAP` 在 `MSG_WM_INITDIALOG` 之前
- [ ] 自定义像素计算处重写了 `OnScaleChanged`
- [ ] 多倍图按 `{100,125,150,200,250,300}` 档位准备，同名 skin 用 scale 区分
- [ ] Windows 可执行文件嵌入了 PerMonitorV2 manifest；macOS Info.plist 有 `NSHighResolutionCapable`
- [ ] 入口 `main`/`_tWinMain`、资源根、渲染后端、系统资源、字体按平台分支齐全
- [ ] 平台专属 API 用条件编译隔离，没有在非 Windows 平台调用 Win32 专属函数
- [ ] 不改 swinx 子模块内部（除非明确是框架维护任务并按 `swinx/AGENTS.md` 走门禁）

## 验证边界

高分屏效果（窗口是否清晰、图片是否按档加载、切换 DPI 是否重排）与跨平台运行（bundle 路径、字体、渲染后端）**必须在目标平台实机验证**。静态可核对的是代码分支、资源文件、CMake 配置、manifest/plist 内容。生成后按 `soui-dev` 的流程构建，并在每个目标平台上实测：100% 与 150%/200% 缩放下的界面截图、跨屏拖动 DPI 变化、目标平台资源路径解析成功。
