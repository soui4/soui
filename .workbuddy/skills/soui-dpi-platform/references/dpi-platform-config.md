# 各平台的高分屏声明与图标配置

高分屏不只是代码缩放——**进程/应用的 DPI 感知声明必须在 UI 创建之前生效**，否则系统会先把窗口当 96DPI 位图拉伸，界面发虚，`SDpiHandler` 拿到的是已经被放大的尺寸。

## Windows：PerMonitorV2 manifest

仓库提供 `__cmake/dpi_aware.manifest`：

```xml
<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
    <application xmlns="urn:schemas-microsoft-com:asm.v3">
        <windowsSettings>
            <dpiAwareness xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">PerMonitorV2</dpiAwareness>
            <dpiAware xmlns="http://schemas.microsoft.com/SMI/2005/WindowsSettings">True</dpiAware>
        </windowsSettings>
    </application>
</assembly>
```

两个字段分别对应 Win10 1607+ 的 PerMonitorV2 和老版本的 DPI 感知声明。

### CMake 嵌入

`__cmake/global.cmake` 提供 `soui_embed_dpi_manifest(target)`：

```cmake
if (CMAKE_SYSTEM_NAME MATCHES Windows)
    add_dependencies(${current_project} soui-sys-resource)
    soui_embed_dpi_manifest(${current_project})
    if (NOT MSVC)
        # MinGW/windres 没有 /MANIFESTINPUT，改由 .rc 以 RT_MANIFEST 嵌入
        set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/${current_project}.rc"
            PROPERTIES COMPILE_DEFINITIONS "SOUI_EMBED_MANIFEST")
    endif ()
endif()
```

函数内部按编译器分支：
- MSVC ≥ 1900：`LINK_FLAGS "/MANIFEST:EMBED /MANIFESTINPUT:${manifest}"`
- VS2008（MSVC 1500）：把 manifest 作为源文件交给 VCManifestTool（mt.exe）合并
- 非 MSVC（MinGW/windres）：链接器没有等价开关，由 `.rc` 用 `#ifdef SOUI_EMBED_MANIFEST` 以 `RT_MANIFEST` 嵌入同一份清单

**不要两边都嵌**：VS2008 走 mt.exe 合并后，`.rc` 里不能再嵌一份 RT_MANIFEST，否则链接期 `CVT1100 duplicate resource type:MANIFEST name:1`。

`SOUI` 不会在运行期调 `SetProcessDpiAwareness`——必须由 PE manifest 在进程启动前声明。这是硬约束。

## macOS / iOS：Info.plist

高分屏支持由 `NSHighResolutionCapable` 决定：

```xml
<key>NSHighResolutionCapable</key>
<true/>
```

`demos/fundholdings/CMakeLists.txt` 通过 `plist.in` 模板填变量生成 Info.plist。bundle 图标用 `logo.icns` + `CFBundleIconFile`。

窗口内容由 `SDpiHandler` 按 `GetWindowScale` 缩放；macOS 的 `swinx_system_metric_scale` 对光标尺寸有特殊处理（返回 100，见 `swinx/AGENTS.md`——那是维护者规则，应用侧知道即可）。

## 图标按平台配置（fundholdings CMake 注释）

- Windows：`.rc` 里 `IDI_ICON1` 指向 `uires/image/logo.ico`（exe 主图标）；`uires.idx` 的 `ICON_LOGO` 供窗口标题栏使用。
- macOS：`logo.icns` + Info.plist 的 `CFBundleIconFile`。

## 资源目录按平台配置

### Apple bundle

`__cmake/global.cmake` 的 `add_macos_res_folder(app, res_path, res_name)` 把资源统一安装到 `.app/<res_name>/`，macOS 和 iOS 用相同相对路径。

`demos/demo/CMakeLists.txt`：

```cmake
if(APPLE)
    add_macos_res_folder(demo ${PROJECT_SOURCE_DIR}/soui-sys-resource soui-sys-resource)
    add_macos_res_folder(demo ${CMAKE_CURRENT_SOURCE_DIR}/uires uires)
    add_macos_res_folder(demo ${CMAKE_CURRENT_SOURCE_DIR}/snd snd)
    ...
endif(APPLE)
```

入口代码用 `GetAppleBundlePath()` 定位 bundle 根（见 `cross-platform-entry.md`）。

### Windows PE 内嵌

Release 常用 PE 内嵌资源（单文件可运行）：

```cmake
if (ENABLE_BUILD_RESOURCE)
    config.SetAppResPeHandle(instance);
    config.SetSysResPeHandle(instance);
endif()
```

`uires.idx` + `res/soui_res.rc2` 把 uires 编进 exe，`build_rc2.bat` 生成。

### Linux / wasm

常用文件系统/zip：

```cpp
config.SetSysResZip(resRoot + _T("/soui-sys-resource.zip"));
config.SetAppResFile(resRoot + _T("/WidgetsGallery-res"));
```

## 检查清单

- [ ] Windows 目标调用了 `soui_embed_dpi_manifest`（或等效的 manifest 嵌入）
- [ ] MinGW 目标 `.rc` 里有 `SOUI_EMBED_MANIFEST` 分支且只嵌一份
- [ ] macOS/iOS Info.plist 有 `NSHighResolutionCapable`，图标是 icns
- [ ] Apple 平台资源用 `add_macos_res_folder` 拷进 bundle，入口用 `GetAppleBundlePath` 定位
- [ ] Windows 主图标（.ico）与窗口标题栏图标（uires.idx）都配置了
- [ ] 没有在运行期调 `SetProcessDpiAwareness` 试图替代 manifest
