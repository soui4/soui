#include <commask.h>

// 静态组件（LIB_SOUI_COM）下，掩码必须在任何包含 commgr2.h 的头之前定义：
// commgr2.h 的 #ifndef SCOM_MASK 会把它锁成 scom_mask_scom_all，从而把构建图里
// 不存在的组件变成真实链接依赖。掩码位必须与 CMake 的 SOUI_BUILD_* 保持一致。
#if defined(LIB_SOUI_COM)
#define SCOM_MASK (scom_mask_render_gdi | scom_mask_imgdecoder_stb | \
                   scom_mask_taskloop | scom_mask_log4z | scom_mask_translator)
#endif

#include "stdafx.h"
#include <SAppCfg.h>
#include <SCtrlsRegister.h>

// R 的实例只在本 TU 定义一次；其他 TU 只 include 生成的 resource.h。
#define INIT_R_DATA
#include "res/resource.h"

#ifndef APP_RES_BACKEND
#define APP_RES_BACKEND 0   // 0=目录 1=PE 2=ZIP 3=7Z
#endif

static const TCHAR *kSysResRel = _T("/../../soui-sys-resource");

static SStringT GetAppDir()
{
#ifdef __APPLE__
    char szPath[1024] = {0};
    GetAppleBundlePath(szPath, sizeof(szPath));
    return S_CA2T(szPath);
#else
    TCHAR szModule[MAX_PATH] = {0};
    GetModuleFileName(NULL, szModule, MAX_PATH);
    SStringT dir = szModule;
    int pos = dir.ReverseFind(PATH_SLASH);
    if (pos >= 0) dir = dir.Left(pos + 1);
    return dir;
#endif
}

int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE, LPTSTR, int)
{
    OleInitialize(NULL);
    SStringT appDir = GetAppDir();
    SetCurrentDirectory(appDir);
#ifdef __linux__
    AddFontResource((appDir + _T("/../../simsun.ttc")).c_str());
#elif defined(__APPLE__)
    AddFontResource((appDir + _T("/fonts/simsun.ttc")).c_str());
#endif

    int nRet = 0;
    {
        SApplication app(hInstance);
        SAppCfg cfg;
        cfg.SetRender(Render_Skia)
           .SetImgDecoder(ImgDecoder_Stb)
           .SetAppDir(appDir)
           .SetLog(TRUE, 2, "myapp")
           .EnableMultiLang(_T("translator:lang_cn"), TRUE);

        // 脚本能力有形态门控：静态内核 + DLL 组件这个组合不会启用。
#if defined(DLL_CORE) || (defined(LIB_CORE) && defined(LIB_SOUI_COM))
        cfg.EnableScript(TRUE);
#endif

#ifdef ENABLE_BUILD_RESOURCE
#if defined(LIB_CORE) && defined(LIB_SOUI_COM)
        cfg.SetSysResPeHandle(hInstance);
#else
        cfg.SetSysResPeFile(_T("soui-sys-resource")); // 命名资源，不是磁盘路径
#endif
#else
        cfg.SetSysResFile(appDir + kSysResRel);
#endif

#if (APP_RES_BACKEND == 1) && defined(ENABLE_BUILD_RESOURCE)
        cfg.SetAppResPeHandle(hInstance);
#elif (APP_RES_BACKEND == 2)
        cfg.SetAppResZip(appDir + _T("/uires.zip"), "souizip");
#elif (APP_RES_BACKEND == 3)
        cfg.SetAppRes7z(appDir + _T("/uires.7z"), "souizip");
#else
        cfg.SetAppResFile(appDir + _T("/uires"));
#endif

        // 扩展控件与皮肤注册（按需替换成自己的类）。
        SCtrlsRegister::RegisterCtrls(&app);
        // app.RegisterWindowClass<CMyWindow>();
        // app.RegisterSkinClass<CMySkin>();

        if (!cfg.DoConfig(&app))   // 失败即返回，不要继续建窗口
            return -1;

        app.InitXmlNamedID((const LPCWSTR*)&R.name,
                           (const int*)&R.id,
                           sizeof(R.id) / sizeof(int));
        // 必须在 DoConfig 之后调用，此时 LAYOUT: 资源已可解析。
        // app.SetMessageBoxTemplateResId(_T("LAYOUT:XML_MSGBOX"));

        CMyMainDlg dlg;
        dlg.Create(GetActiveWindow(), 0, 0, 900, 650);
        dlg.SendMessage(WM_INITDIALOG);
        dlg.CenterWindow();
        dlg.ShowWindow(SW_SHOWNORMAL);
        nRet = app.Run(dlg.m_hWnd);
    }
    OleUninitialize();
    return nRet;
}

#if defined(__IOS__)
int main(int argc, char **argv)
{
    return swinx_ios_entry(argc, argv, _tWinMain);
}
#elif !defined(_WIN32) || defined(__MINGW32__)
int main(int argc, char **argv)
{
    return _tWinMain(GetModuleHandle(NULL), 0, NULL, SW_SHOWNORMAL);
}
#endif
