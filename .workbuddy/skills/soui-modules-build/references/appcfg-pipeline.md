# SAppCfg 入口装配链路

## 事实来源

- `SOUI/include/SAppCfg.h`（头文件内实现：`SAppCfg::DoConfig`、`SResLoader`）
- `demos/demo/demo.cpp:105-249`（`_tWinMain` 完整范例）
- `demos/WidgetsGallery/main.cpp:52-86`（资源后端按平台切换）
- `demos/SoTool/SoTool.cpp:82-126`（不用 `SAppCfg`，手动 `SComMgr2` 装配）

## SAppCfg 是什么

`SAppCfg` 是 header-only 的入口配置器：链式 setter 只记录意图，真正干活的是 `DoConfig(SApplication*)`。它把"渲染器 + 图片解码器 + 系统资源 + 应用资源 + 日志 + 翻译 + 脚本"一次性装进 `SApplication`，失败返回 `FALSE`。

链式 API（`SAppCfg.h:69-96`）：

| 类别 | 方法 | 说明 |
| --- | --- | --- |
| 渲染 | `SetRender(Render_Gdi/Skia/D2d)` | 默认 `Render_Skia`；`D2d` 仅 MSVC Windows |
| 解码 | `SetImgDecoder(ImgDecoder_Stb/Gdip/WIC)` | 默认 Stb；Gdip/WIC 仅 Windows |
| 目录 | `SetAppDir(path)` | `DoConfig` 里仅在目录存在时才 `pApp->SetAppDir()` |
| 日志 | `SetLog(TRUE, level, tag)` | `CreateLog4z` → `setLoggerName` / `setLoggerLevel` / `start` → `SetLogManager` |
| 多语言 | `EnableMultiLang(resId, TRUE)` | `CreateTranslator` → `LoadXmlDocment(resId)` → `CreateTranslator` → `Load` → `InstallTranslator` |
| 脚本 | `EnableScript(TRUE)` | `CreateScrpit_Lua`（API 原名就是 `Scrpit`）→ `SetScriptFactory` |
| 系统资源 | `SetSysResPeHandle / PeFile / File / Zip / 7z / Mem / AndroidAsset / OhosRawFile` | 选一个，走 `LoadSystemNamedResource` |
| 应用资源 | `SetAppResPeHandle / PeFile / File / Zip / 7z / Mem / AndroidAsset / OhosRawFile` | 选一个，走 `AddResProvider(provider, uidefId)` |
| 资源定义 | `SetUidefId(id)` | 默认 `uidef:xml_init` |

## DoConfig 内部顺序（`SAppCfg.h:452-654`）

1. `SetAppDir`（目录存在时）。
2. 按 `m_render` 调 `SComMgr2::CreateRender_*` 创建 `IRenderFactory`；创建失败写日志并返回 `FALSE`。
3. 按 `m_imgDecoder` 选模块名并 `CreateImgDecoder`。模块名在 Windows 是 `imgdecoder-stb`，非 Windows / MinGW 是 `libimgdecoder-stb`（`SAppCfg.h:478-490`）。失败同样返回 `FALSE`。
4. `pRendFac->SetImgDecoderFactory(pImgDecoderFac)` → `pApp->SetRenderFactory(pRendFac)`。
5. 若配置了系统资源：按 `ResType` 分派到 `SResLoader::LoadResFrom*`，成功则 `pApp->LoadSystemNamedResource(provider)`；`ResType_PeFile` 会临时 `LoadLibrary` 并在加载后 `FreeLibrary`。
6. 若配置了应用资源：同样分派后 `pApp->AddResProvider(provider, m_uidefId)`。
7. 若开了日志：创建 log4z 管理器并设置到 app。
8. 若开了多语言：创建 translator、加载语言 XML、安装 translator（**这里不做 `SetLanguage` 切换**；完整切换时序见 `soui-i18n` Skill）。
9. 若开了脚本：创建 Lua 工厂并设置到 app。
10. 返回 `TRUE`。

`SResLoader` 自己也是组件使用者：PE/文件资源由 `SouiFactory::CreateResProvider(RES_PE/RES_FILE)` 创建（内核能力），zip/7z 资源由 `SComMgr2::CreateResProvider_ZIP / 7ZIP` 创建（组件能力）。因此用 zip/7z 后端时，`SCOM_MASK` 与构建图里必须包含对应组件。

## demo 入口的模板化骨架

`demos/demo/demo.cpp` 的关键片段与理由：

```cpp
#define INIT_R_DATA
#include "res/resource.h"

int WINAPI _tWinMain(HINSTANCE hInstance, ...)
{
    OleInitialize(NULL);                       // 用到 OLE/富文本/拖放时必须
    SStringT appDir = getSourceDir();
    SetCurrentDirectory(appDir);

    SApplication app(hInstance);
    SAppCfg cfg;
    cfg.SetRender(nType == IDYES ? Render_Skia : Render_Gdi)
       .SetImgDecoder(ImgDecoder_Stb)
       .SetAppDir(appDir)
       .SetLog(TRUE, 2, "demo")
       .EnableMultiLang(_T("translator:lang_cn"), TRUE); // 资源 ID 按项目 uires.idx 改
#if (defined(DLL_CORE) || (defined(LIB_CORE) && defined(LIB_SOUI_COM)))
    cfg.EnableScript(TRUE);
#endif
    // 系统/应用资源后端按构建形态选一个；分支矩阵见 resource-backends.md
    // cfg.SetSysResPeHandle(hInstance);
    // cfg.SetAppResZip(appDir + _T("/uires.zip"), "souizip");   // 当前 API 名
    // cfg.SetAppResFile(appDir + _T("/uires"));

    SCtrlsRegister::RegisterCtrls(&app);
    app.RegisterSkinClass<SDemoSkin>();
    app.RegisterWindowClass<SMatrixWindow>();
    // ... 其他扩展控件

    if (!cfg.DoConfig(&app)) return -1;
    app.InitXmlNamedID((const LPCWSTR*)&R.name,
                       (const int*)&R.id,
                       sizeof(R.id) / sizeof(int));
    app.SetMessageBoxTemplateResId(_T("LAYOUT:XML_MSGBOX")); // 必须在 DoConfig 之后
    // ... 建窗口、app.Run(hWnd)
    OleUninitialize();
}
```

平台专属的字体、`main` 入口、bundle 资源路径不在这里展开，见 `soui-dpi-platform/references/cross-platform-entry.md` 与 `dpi-platform-config.md`。`SYS_NAMED_RESOURCE` 是 `soui-sys-resource` 这个**命名资源**，不是磁盘路径；`SetSysResPeFile()` 会把它当 PE 模块名 `LoadLibrary`。注意当前头文件是 `SetAppResZip` / `SetAppRes7z`，demo 里 zip/7z 分支的旧名 `SetAppResZipFile` / `SetAppRes7ZipFile` 不要照抄。

## 手动装配（SoTool 风格）

不用 `SAppCfg` 时，顺序是：

```cpp
SComMgr2 comMgr;
SAutoRefPtr<IImgDecoderFactory> imgDec;
SAutoRefPtr<IRenderFactory> render;
comMgr.CreateRender_GDI((IObjRef**)&render);
comMgr.CreateImgDecoder((IObjRef**)&imgDec);
render->SetImgDecoderFactory(imgDec);
SApplication theApp(render, hInstance);
// 注册控件 → 用 SouiFactory 创建 provider 并 AddResProvider → 建窗口 → Run
```

代价是日志、翻译、脚本、多后端选择都要自己写；新应用优先 `SAppCfg`，只有需要完全自定义装配顺序时才走手动路径。

## 常见误用

- `cfg.SetAppResFile(...)` 后又调用 `cfg.SetAppResZip(...)`：后者覆盖前者，最终只加载 zip。
- 在 `DoConfig` 之前调用 `SetMessageBoxTemplateResId` 或 `InitXmlNamedID`：资源提供器尚未就绪。
- 把 `EnableMultiLang` 当成完整语言切换：它只安装默认语言包；运行时切换按 `soui-i18n` 的 `SetLanguage` → `InstallTranslator` → `DispatchMessage(UM_SETLANGUAGE)` 流程。
- 忘记 `OleInitialize` / `OleUninitialize`（RichEdit、剪贴板等依赖 COM 运行时）。
