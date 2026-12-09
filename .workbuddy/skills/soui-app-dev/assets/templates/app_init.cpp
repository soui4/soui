#include "stdafx.h"
#define INIT_R_DATA        // 仅入口这一个编译单元定义；当前版本不再用 ROBJ_IN_CPP
#include "resource.h"
#include "MyDialog.h"
#include "SMyCtrl.h"

// 应用入口骨架。顺序不能调换：
// SApplication -> SAppCfg -> 系统/应用资源 -> 注册类 -> DoConfig -> InitXmlNamedID -> 窗口
int APIENTRY _tWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow)
{
#ifdef _WIN32
    OleInitialize(NULL);   // 用到 OLE/富文本/拖放时必须
#endif

    SStringT appDir = SAppDir::GetAppDir();

    SApplication app(hInstance);
    SAppCfg cfg;
    cfg.SetRender(Render_Skia)
       .SetImgDecoder(ImgDecoder_Stb)
       .SetAppDir(appDir)
       .SetLog(TRUE, 2, "myapp")
       .EnableMultiLang(_T("translator:lang_cn"), TRUE);  // 资源 ID 按项目 uires.idx 改

    // 系统资源（框架内置 skin/string/xml）
    cfg.SetSysResFile(appDir + kPath_SysRes);

    // 应用资源：按打包方式四选一（当前头文件方法名，不要照抄 demo 里的旧名）
    cfg.SetAppResZip(appDir + _T("/uires.zip"), "souizip");
    // cfg.SetAppResFile(appDir + _T("/uires"));
    // cfg.SetAppRes7z(appDir + _T("/uires.7z"), "souizip");
    // cfg.SetAppResPeHandle(hInstance);

    // 注册自定义类：必须在 DoConfig 之前
    SCtrlsRegister::RegisterCtrls(&app);
    app.RegisterWindowClass<SMyCtrl>();
    app.RegisterWindowClass<CMyDialog>();

    if (!cfg.DoConfig(&app))
        return -1;

    // 命名 ID 表：必须在 DoConfig 之后，代码里才能用 R.id.xxx / R.name.xxx
    app.InitXmlNamedID((const LPCWSTR*)&R.name, (const int*)&R.id,
                       sizeof(R.id) / sizeof(int));

    CMyDialog dlg;
    dlg.DoModal();

#ifdef _WIN32
    OleUninitialize();
#endif
    return 0;
}
