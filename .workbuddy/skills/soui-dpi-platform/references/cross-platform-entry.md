# 跨平台入口、资源路径与渲染后端

## 平台分层

- **Windows**：直接用系统 Win32 API，不编译 swinx。
- **其他平台**（Linux / macOS / iOS / Android / OHOS / wasm / FreeRTOS）：swinx 提供 Win32 兼容层（USER32/GDI32/KERNEL32 等符号）。应用代码继续写 Win32 风格 API；平台差异由 swinx 内部消化。
- 移动端（Android/OHOS）还有 `g_platformAPI` 宿主桥（`swinx/include/platform_api.h`，v4）：原生窗口、定时器、音频等转发给宿主实现。

## 入口函数结构（demos/demo/demo.cpp 实证）

统一用 `_tWinMain`，再按平台补 `main`：

```cpp
int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE, LPTSTR, int)
{
    HRESULT hRes = OleInitialize(NULL);
    SASSERT(SUCCEEDED(hRes));

    SStringT appDir = getSourceDir();
    SetCurrentDirectory(appDir);
    // 字体按平台加载
#ifdef __linux__
    AddFontResource((appDir + _T("/../../simsun.ttc")).c_str());
#elif defined(__APPLE__)
    AddFontResource((appDir + _T("/fonts/simsun.ttc")).c_str());
#endif

#ifndef _WIN32
    SetSwinxLogCallback(demo_SWinxLogCallback, 0);
#endif

    SLayoutSize::defUnit = SOUI::dp;   // 创建窗口之前
    // SApplication / SAppCfg / DoConfig / InitXmlNamedID 的装配顺序
    // 见 soui-modules-build/references/appcfg-pipeline.md
    ...
    nRet = app.Run(dlgMain.m_hWnd);
    OleUninitialize();
    return nRet;
}

#if defined(__IOS__)
int main(int argc, char **argv) { return swinx_ios_entry(argc, argv, _tWinMain); }
#elif !defined(_WIN32) || defined(__MINGW32__)
int main(int argc, char **argv) {
    HINSTANCE hInst = GetModuleHandle(NULL);
    return _tWinMain(hInst, 0, NULL, SW_SHOWNORMAL);
}
#endif
```

要点：
- `OleInitialize` / `OleUninitialize` 成对。
- `SLayoutSize::defUnit = SOUI::dp` 要放在创建窗口之前（wallpaper 源码注释）。
- `SAppCfg` 的链式配置、`DoConfig` → `InitXmlNamedID` → `SetMessageBoxTemplateResId` 顺序属于模块装配，不在本页重复；见 `soui-modules-build/references/appcfg-pipeline.md`。

## 资源根路径（demos/demo/demo.cpp）

```cpp
static SStringT getSourceDir()
{
#ifdef __APPLE__
    // macOS/iOS 统一：资源在 .app/<res_name>/，由 CMake add_macos_res_folder 拷贝
    char szBundlePath[1024] = {0};
    GetAppleBundlePath(szBundlePath, sizeof(szBundlePath));
    return S_CA2T(szBundlePath);
#else
    TCHAR szModule[MAX_PATH] = {0};
    GetModuleFileName(NULL, szModule, MAX_PATH);
    SStringT str = szModule;
    int slash = str.ReverseFind(PATH_SLASH);
    if (slash >= 0) str = str.Left(slash + 1);
    return str + _T("demo_res");
#endif
}
```

WidgetsGallery 的变体 `GalleryResourceRoot(app.GetAppDir())`：Apple 返回 bundle 路径，其他平台返回 `GetAppDir()`。

**系统资源路径差异**：

```cpp
#ifdef __APPLE__
static const TCHAR *kPath_SysRes = _T("/soui-sys-resource");
#else
static const TCHAR *kPath_SysRes = _T("/../../soui-sys-resource");
#endif
```

## 系统资源与应用资源加载（wallpaper / dpidemo）

Windows 分支：系统资源从 `soui-sys-resource.dll` 以 `RES_PE` 加载；应用资源优先 `RES_FILE`，失败回退 `RES_PE`。

非 Windows 分支：系统资源用 `RES_FILE` 从路径加载；应用资源用 `RES_FILE`。

`SAppCfg` 的等价写法（WidgetsGallery）：

```cpp
#ifdef ENABLE_BUILD_RESOURCE
    config.SetAppResPeHandle(instance);
    config.SetSysResPeHandle(instance);
#else
#ifdef _WIN32
    config.SetSysResPeFile(_T("soui-sys-resource.dll"));
    config.SetAppResFile(S_CA2T(SOUI_GALLERY_RESOURCE_DIR, CP_UTF8));
#else
    config.SetSysResZip(resRoot + _T("/soui-sys-resource.zip"));
    config.SetAppResFile(resRoot + _T("/WidgetsGallery-res"));
#endif
#endif
```

## 渲染后端

```cpp
#ifdef _WIN32
    config.SetRender(Render_Gdi);
#else
    config.SetRender(Render_Skia);
#endif
```

demo 甚至在运行期让用户选 Skia/GDI（MessageBox yes/no）。两种后端都可用，但非 Windows 平台通常选 Skia。

## 平台条件编译的常见形态

| 形态 | 例子 |
|---|---|
| Windows 专属 | `#if defined(_WIN32) && !defined(__MINGW32__)` — UI 动画、Smiley hook、Scintilla |
| Apple | `#ifdef __APPLE__` — bundle 路径、字体路径 |
| iOS | `#elif defined(__IOS__)` + `swinx_ios_entry` |
| Linux | `#ifdef __linux__` — 字体路径 |
| 非 Windows | `#if !defined(_WIN32)` — swinx 日志回调 |
| MinGW | `defined(__MINGW32__)` — 与 MSVC 不同的资源/manifest 处理 |

`SOUI_USE_UNICODE` 在 Windows 默认 ON、非 Windows 默认 OFF（`CMakeLists.txt`），所以 `SStringT` 的底层类型会变，字符串转换要用 `S_CW2T` / `S_CT2W` 宏，不要假设。

## wasm / 移动端注意事项

- **wasm**：`GetMessage` 在 wasm 上不能阻塞（会停掉 `requestAnimationFrame` 冻住页面）。应用不要写自己的阻塞等待循环。`SDpiHandler::HandleScaleChange` 在 wasm 上要用帧缓冲档位替代 desRect（见 `dpi-handler.md`）。
- **Android/OHOS**：原生能力通过 `g_platformAPI` 转发；`SRealWnd` 由宿主的 `SouiRealWndHandler` 创建（`demos/android-demo/app/src/main/cpp/SouiRealWndHandler.cpp`）。应用代码不直接调用 JNI/Napi。
- **FreeRTOS**：栈小、部分 Win32 能力是显式拒绝的桩；模态对话框在当前端口有已知缺口（见 `swinx/AGENTS.md`）。不要假设桌面端流程原样可用。

## 检查清单

- [ ] `_tWinMain` + 各平台 `main` 入口齐全
- [ ] `GetAppleBundlePath` / `GetModuleFileName` 分支正确
- [ ] 系统与应用资源 provider 按平台选择（PE / FILE / ZIP）
- [ ] 渲染后端按平台配置
- [ ] 字体按平台路径加载
- [ ] `S_CW2T` / `S_CT2W` 做字符串转换，不假设 TCHAR 宽度
- [ ] 平台专属 API 用条件编译隔离
- [ ] wasm/移动端的特殊生命周期约束已考虑
