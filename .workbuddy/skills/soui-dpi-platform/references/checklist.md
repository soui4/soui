# 高分屏与跨平台交付检查清单

## 高分屏

### 单位与布局

- [ ] `SLayoutSize::defUnit = SOUI::dp`（入口）或 init.xml `<defUnit defUnit="dp"/>`；需要精确像素的地方显式写 `px`
- [ ] XML 尺寸混用 dp / px 时有明确意图；动画位移显式指定单位（不依赖可变的 defUnit）
- [ ] `-1/-2` 符号值用法符合 `soui-app-dev/references/layout-rules.md`；排列轴没有误用 `-2`

### 窗口缩放

- [ ] 宿主窗口继承 `SDpiHandler<T>`
- [ ] `CHAIN_MSG_MAP(SDpiHandler<T>)` 在 `BEGIN_MSG_MAP_EX` 里位于 `MSG_WM_INITDIALOG` 之前
- [ ] 自定义控件/适配器若手动按像素计算尺寸，重写了 `OnScaleChanged(int nScale)` 并重算/重建
- [ ] 没有重复处理 WM_DPICHANGED；没有用连续浮点缩放
- [ ] 特殊宿主（wasm 帧缓冲）重写 `HandleScaleChange` 时用正确的 desRect

### 资源

- [ ] 位图按 `{100,125,150,200,250,300}` 中使用的档准备
- [ ] 多倍 skin 同名 + `scale="N"`，默认档无 scale 属性
- [ ] 代码用 `GETSKIN(name, scale)` / `GETUIDEF->GetFont(desc, scale)` 取缩放资源
- [ ] 原生 GDI 绘制尺寸用 `MulDiv(base, scale, 100)`；`SRealWnd` 传入并使用了 scale

### 平台声明

- [ ] Windows 目标嵌入 PerMonitorV2 manifest（`soui_embed_dpi_manifest`）
- [ ] MinGW `.rc` 用 `SOUI_EMBED_MANIFEST` 且只嵌一份；VS2008 没有重复 RT_MANIFEST
- [ ] macOS/iOS Info.plist 有 `NSHighResolutionCapable`

## 跨平台

### 入口

- [ ] `WINAPI _tWinMain` 统一入口；按平台提供 `main`（iOS 用 `swinx_ios_entry`，其他非 Windows 用 `GetModuleHandle` 转调）
- [ ] `OleInitialize` / `OleUninitialize` 成对
- [ ] `SLayoutSize::defUnit` 在创建窗口前设置
- [ ] `SAppCfg` 配置顺序正确，`DoConfig` 成功后才 `InitXmlNamedID`

### 资源与路径

- [ ] `getSourceDir` 按平台分支：Apple `GetAppleBundlePath`，其他 `GetModuleFileName`
- [ ] 系统资源路径差异处理（Apple `/soui-sys-resource`，其他 `/../../soui-sys-resource`）
- [ ] 资源 provider 按平台选择（PE/FILE/ZIP）
- [ ] Apple 资源用 `add_macos_res_folder` 拷进 bundle
- [ ] Windows 主图标（.ico）与标题栏图标（uires.idx）都配置；macOS 用 icns + `CFBundleIconFile`

### 渲染与字体

- [ ] 渲染后端按平台配置（Windows GDI/Skia，非 Windows 通常 Skia）
- [ ] 字体按平台路径加载（Linux simsun.ttc，Apple bundle 内 fonts/）
- [ ] 字符串用 `S_CW2T` / `S_CT2W` 等宏转换，不假设 TCHAR/wchar_t 宽度

### 平台条件编译

- [ ] Windows 专属能力用 `#if defined(_WIN32) && !defined(__MINGW32__)`
- [ ] Apple 差异用 `#ifdef __APPLE__`，iOS 入口用 `__IOS__`
- [ ] 非 Windows 能力用 `#if !defined(_WIN32)`
- [ ] 没有直接调用目标平台不存在的 Win32 API（查 `swinx/doc/swinx-API实现清单.md`）

## 验证

### 静态可核对

- 代码分支、资源文件、CMake 配置、manifest/plist 内容
- 每个目标平台单独构建通过

### 必须实机验证

- 100% / 125% / 150% / 200% 缩放下的界面截图，控件不重叠不截断
- 跨屏拖动触发 DPI 变化后，窗口尺寸、控件布局、图片清晰度、字体大小都随之更新
- 各目标平台启动后资源路径解析成功（无"资源加载失败"）
- macOS/iOS bundle 内资源可读；Windows 单文件（PE 内嵌）可运行
- 目标平台上的字体显示正确（无方块/乱码）

### 不能声称覆盖的

- 无头测试不覆盖屏幕像素、真实输入、窗口事件派发
- 平台专属用例在非目标平台上 CTest 可能"假绿"（gtest filter 匹配 0 条返回 0）
- 没有在有目标 SDK 的主机上构建过的平台，不声称已验证
