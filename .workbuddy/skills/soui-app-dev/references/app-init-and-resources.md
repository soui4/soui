# 应用入口与资源参考（界面代码视角）

本页只保留"生成控件/窗口/布局代码时必须知道的入口约束"。完整入口骨架、模块装配与 DLL/LIB 选型见 `soui-modules-build/references/appcfg-pipeline.md`；平台分支见 `soui-dpi-platform/references/cross-platform-entry.md`；`R.name/R.id` 细节见 `soui-layout-ids`；多语言文本见 `soui-i18n`。

## 入口顺序（与界面代码相关的部分）

```cpp
SApplication app(hInstance);
SAppCfg cfg;
cfg.SetRender(Render_Skia)              // 后端选择见 soui-modules-build
   .SetImgDecoder(ImgDecoder_Stb)
   .SetAppDir(appDir);
// 系统资源、应用资源各选一个后端（见下一节）

// 注册必须早于 DoConfig，否则 XML 里的自定义标签创建失败
SCtrlsRegister::RegisterCtrls(&app);
app.RegisterSkinClass<SDemoSkin>();
app.RegisterWindowClass<SMyCtrl>();
app.RegisterWindowClass<CMyDialog>();

if (!cfg.DoConfig(&app)) return -1;     // 失败就不要建窗口
app.InitXmlNamedID((const LPCWSTR*)&R.name, (const int*)&R.id,
                   sizeof(R.id) / sizeof(int));
app.SetMessageBoxTemplateResId(_T("LAYOUT:XML_MSGBOX"));
// 此后才能创建窗口、GETSTRING、GETSKIN
```

时序要点：

- `Set*Res*` / `Register*` → `DoConfig` → `InitXmlNamedID` → `SetMessageBoxTemplateResId` → 创建窗口。
- `InitXmlNamedID` 必须在 `DoConfig` 之后、任何窗口创建之前，否则 `R.id.*` 全是 0；细节见 `soui-layout-ids/references/named-id-init.md`。
- `DEF_SOBJECT` 只声明标签名，不等于注册；两者都要有。

## 资源后端速查（用当前 API 名）

`SAppCfg` 暴露的是 `Set*ResFile / Zip / 7z / PeHandle / PeFile / Mem / AndroidAsset / OhosRawFile`。**`demos/demo/demo.cpp` 里 zip/7z 分支写的 `SetAppResZipFile` / `SetAppRes7ZipFile` 是未进入默认编译的旧名，不要照抄**；当前头文件是 `SetAppResZip(file, pwd)` / `SetAppRes7z(file, pwd)`。

| 用途 | 当前方法 | 场景 |
|---|---|---|
| 应用资源：目录 | `SetAppResFile(dir)` | 开发期 |
| 应用资源：ZIP | `SetAppResZip(zip, pwd)` | 发布期 |
| 应用资源：7z | `SetAppRes7z(archive, pwd)` | 更高压缩率 |
| 应用资源：PE | `SetAppResPeHandle(hInstance)` / `SetAppResPeFile(module)` | 资源编进可执行文件 |
| 系统资源 | `SetSysResFile` / `SetSysResZip` / `SetSysRes7z` / `SetSysResPeHandle` / `SetSysResPeFile` | 与上面同理，选一个 |

`EnableMultiLang(_T("..."), TRUE)` 的参数是**项目资源索引里的语言包 ID**，`demo` 用 `translator:lang_cn`、xmusic 用 `lang:lang_cn`，两者都对；不要跨项目硬编码。完整后端选择矩阵与构建期开关见 `soui-modules-build/references/resource-backends.md`。

## 注册机制

- `RegisterWindowClass<T>()` — 注册自定义窗口/控件类，让 XML 标签能创建它。凡是 `SWindow` 派生且要在 XML 里用的类都要注册（框架内置控件除外）。
- `RegisterSkinClass<T>()` — 注册自定义皮肤类。
- `SCtrlsRegister::RegisterCtrls(&app)` — controls.extend 的扩展控件工厂批量注册。
- `DEF_SOBJECT` 只是声明标签名与类的映射，不等于注册。两者都要有。

## 宏访问资源

- `GETSTRING(R.string.title)` — 取源串，返回 `SStringW`；多语言翻译还要 `TR()`，见 `soui-i18n`。
- `GETCOLOR(R.color.red)` — 取颜色，返回 `COLORREF`。
- `UIRES.LAYOUT.maindlg` — 取布局资源名，传给 `SHostWnd` 构造函数。
- `GETSKIN(L"skinname", scale)` — 取皮肤对象，高分屏档位见 `soui-dpi-platform`。
- `SMessageBox` 的模板资源由 `SetMessageBoxTemplateResId` 指定，必须在 `DoConfig` 之后设置。

这些宏都依赖 `DoConfig` 已完成。

## 常见错误

- `DoConfig` 前就 `GETSTRING` / 创建窗口 — 资源提供器还没就绪，取到空值。
- 注册类写在 `DoConfig` 之后 — XML 创建自定义控件失败。
- 自定义控件类没有 `DEF_SOBJECT` 或没注册 — XML 标签无法解析。
- 资源路径或资源 ID 拼写错误 — 加载失败但不一定报错，界面显示默认样式。
- 照抄 demo 的 `SetAppResZipFile` / `SetAppRes7ZipFile` — 当前版本编译不过，改用 `SetAppResZip` / `SetAppRes7z`。
- 用了 `R.id.xxx` 却没调 `InitXmlNamedID` — 编译能过，运行找不到控件。
