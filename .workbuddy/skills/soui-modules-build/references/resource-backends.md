# 系统资源与应用资源的后端选择

## 事实来源

- `SAppCfg.h:33-44`（`ResType` 枚举）、`:100-124`（`SResDesc`）、`:148-250`（`SResLoader`）、`:506-612`（`DoConfig` 中加载）
- `demos/demo/demo.cpp:28-44, 141-160`（`RES_TYPE` 与 `ENABLE_BUILD_RESOURCE` 组合）
- `demos/WidgetsGallery/main.cpp:60-79`（按平台/是否内嵌资源切换）
- `tools/src/uiresbuilder/README.md`（`.rc2` / `resource.h` 由谁生成）

## 两套资源，各自选一个后端

SOUI 区分：

- **系统资源**：sys skin、默认字体、系统消息框模板等，由 `SApplication::LoadSystemNamedResource(provider)` 加载。
- **应用资源**：应用的 layout / skin / values / lang 等，由 `SApplication::AddResProvider(provider, uidefId)` 加载；`uidefId` 默认 `uidef:xml_init`。

`SAppCfg` 用 `SetSysResXxx()` 与 `SetAppResXxx()` 分别配置。**同一套里多次调用 setter 是覆盖关系，不是叠加**。

| `ResType` | setter 后缀 | 创建方式 | 适用场景 |
| --- | --- | --- | --- |
| `ResFile` | `File` | `SouiFactory::CreateResProvider(RES_FILE)` | 开发期目录，改 XML 不用重编；demo Debug 用 |
| `PeHandle` | `PeHandle` | `CreateResProvider(RES_PE)` + `HMODULE` | 资源编进当前 exe/dll，单文件发布 |
| `PeFile` | `PeFile` | 临时 `LoadLibrary(路径)` → `RES_PE`，加载后 `FreeLibrary` | 资源在独立 DLL 里（如 `soui-sys-resource.dll`） |
| `ZipFile` | `Zip` | `SComMgr2::CreateResProvider_ZIP` | 单包发布、需要密码；需要 `RES_ZIP` 组件 |
| `7zFile` | `7z` | `SComMgr2::CreateResProvider_7ZIP` | 压缩率更高；需要 `RES_7ZIP` 组件 + `7z` 目标 |
| `Mem` | `Mem` | 调用方传入 `IResProvider*` | 自定义来源 / 内存资源 |
| `AndroidAsset` | `AndroidAsset` | `CreateResProvider(RES_ANDROID_ASSET)` | Android，需 `AAssetManager*` |
| `OhosRawFile` | `OhosRawFile` | `CreateResProvider(RES_OHOS_RAWFILE)` | HarmonyOS，需 `NativeResourceManager*` |

注意 `SAppCfg.h` 里公开方法名是 `SetAppResPeHandle / SetAppResPeFile / SetAppResZip / SetAppRes7z` 等；demo 里的 `cfg.SetAppResZipFile(...)` 是旧名/笔误风格的注释性写法，**按当前头文件的方法名生成代码**：

```cpp
cfg.SetAppResZip(appDir + _T("/uires.zip"), "souizip");
cfg.SetAppRes7z(appDir + _T("/uires.7z"), "souizip");
```

## demo 的选择逻辑

`demos/demo/demo.cpp`：

```cpp
#define RESTYPE_FILE 0   // 从目录加载，失败回退到 PE
#define RESTYPE_PE   1   // 从 PE 资源加载
#define RESTYPE_ZIP  2
#define RESTYPE_7Z   3
#ifdef _DEBUG
#define RES_TYPE RESTYPE_FILE
#else
#define RES_TYPE RESTYPE_PE
#endif

#define SYS_NAMED_RESOURCE _T("soui-sys-resource")   // 命名资源，不是磁盘路径
#ifdef __APPLE__
static const TCHAR *kPath_SysRes = _T("/soui-sys-resource");
#else
static const TCHAR *kPath_SysRes = _T("/../../soui-sys-resource");
#endif
```

系统资源：

```cpp
#ifdef ENABLE_BUILD_RESOURCE
#if (defined(LIB_CORE) && defined(LIB_SOUI_COM))
    cfg.SetSysResPeHandle(hInstance);       // 静态内核+静态组件：用当前模块句柄
#else
    cfg.SetSysResPeFile(SYS_NAMED_RESOURCE); // 否则按命名资源加载独立 PE
#endif
#else
    cfg.SetSysResFile(appDir + kPath_SysRes);
#endif
```

应用资源按 `RES_TYPE` 四选一。注意 `ENABLE_BUILD_RESOURCE` 是 CMake 的 `target_compile_resources()` 通过 `target_compile_definitions(... PRIVATE ENABLE_BUILD_RESOURCE)` 加上去的（`__cmake/windres.cmake:282`），**不是应用自己 define 的**；如果构建脚本没有调用它，`cfg.SetAppResPeHandle(hInstance)` 会读不到资源。

`WidgetsGallery` 展示了更简单的三分支：资源编进 exe 时 `SetAppResPeHandle(instance)` + `SetSysResPeHandle(instance)`；Windows 非内嵌时 sys 用 `soui-sys-resource.dll`、app 用目录；其他平台用 zip + 目录。

## 资源目录与工作目录

- `SAppCfg::SetAppDir(dir)` 只在目录存在时设置到 `SApplication`；`demo` 用 `GetModuleFileName(NULL, ...)` 取 exe 所在目录，再 `SetCurrentDirectory(appDir)`。
- Apple 平台用 `GetAppleBundlePath()` 拿 `.app` 路径；`add_macos_res_folder()` 把 `uires` / `soui-sys-resource` / 字体复制进 bundle。
- Linux 需要 `AddFontResource(appDir + "/../../simsun.ttc")`，macOS 用 bundle 内 `fonts/simsun.ttc`。
- `uires.idx` / `.rc2` / `resource.h` 的关系按 `soui-layout-ids` Skill：桌面三端构建前用 `uiresbuilder` 生成并编译进 PE；Android / OHOS / iOS 侧直接解析 assets/rawfile 中的 `uires.idx`，不消费这些产物。

## 排查顺序

1. `DoConfig` 返回 `FALSE` 且日志是 "Load application resource failed"：后端路径不对，或 zip/7z 组件没编进来。
2. 资源加载成功但 `R.name` / `R.id` 找不到：查 `InitXmlNamedID` 是否在 `DoConfig` 之后、`resource.h` 是否重新生成。
3. `SetMessageBoxTemplateResId` 找不到布局：必须在 `DoConfig` 之后调用；模板 ID 写成 `LAYOUT:XML_MSGBOX` 这种逻辑名。
4. 发布版能跑、Debug 版找不到资源：检查 `RES_TYPE` 的条件编译与 `ENABLE_BUILD_RESOURCE` 是否按预期定义。
