// 跨平台入口模板，范式来自 demos/demo/demo.cpp 与 demos/WidgetsGallery/main.cpp。
// 需按项目实际情况替换资源路径、渲染后端、自定义控件注册。
#include <souistd.h>
#include <SAppCfg.h>
#include <SouiFactory.h>

#define INIT_R_DATA
#include "res/resource.h"

static SStringT GetResourceRoot()
{
#ifdef __APPLE__
    // macOS/iOS：资源由 CMake add_macos_res_folder 拷进 .app/<name>/
    char szBundlePath[1024] = {0};
    GetAppleBundlePath(szBundlePath, sizeof(szBundlePath));
    return S_CA2T(szBundlePath);
#else
    TCHAR szModule[MAX_PATH] = {0};
    GetModuleFileName(NULL, szModule, MAX_PATH);
    SStringT str = szModule;
    int slash = str.ReverseFind(PATH_SLASH);
    if (slash >= 0) str = str.Left(slash + 1);
    return str;
#endif
}

int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE, LPTSTR, int)
{
    // XML 尺寸按 dp 解析，配合 SDpiHandler 在高分屏上整体缩放。
    SLayoutSize::defUnit = SOUI::dp;

    HRESULT hRes = OleInitialize(NULL);
    SASSERT(SUCCEEDED(hRes));

    SStringT resRoot = GetResourceRoot();
    SetCurrentDirectory(resRoot);

#ifdef __linux__
    AddFontResource((resRoot + _T("/../../simsun.ttc")).c_str());
#elif defined(__APPLE__)
    AddFontResource((resRoot + _T("/fonts/simsun.ttc")).c_str());
#endif

#ifndef _WIN32
    // 可选：把 swinx 日志接进 SOUI 日志系统
    // SetSwinxLogCallback(my_swinx_log_callback, 0);
#endif

    int nRet = 0;
    {
        SApplication app(hInstance);
        SAppCfg cfg;
#ifdef _WIN32
        cfg.SetRender(Render_Gdi);
#else
        cfg.SetRender(Render_Skia);
#endif
        cfg.SetImgDecoder(ImgDecoder_Stb).SetAppDir(resRoot).SetLog(TRUE);

#ifdef ENABLE_BUILD_RESOURCE
        cfg.SetAppResPeHandle(hInstance);
        cfg.SetSysResPeHandle(hInstance);
#else
#ifdef _WIN32
        cfg.SetSysResPeFile(_T("soui-sys-resource.dll"));
        cfg.SetAppResFile(resRoot + _T("/uires"));
#else
        cfg.SetSysResZip(resRoot + _T("/soui-sys-resource.zip"));
        cfg.SetAppResFile(resRoot + _T("/uires"));
#endif
#endif

        if (!cfg.DoConfig(&app))
            return -1;

        // 必须在 DoConfig 之后注册命名 ID。
        app.InitXmlNamedID((const LPCWSTR *)&R.name, (const int *)&R.id,
                           sizeof(R.id) / sizeof(int));

        // 注册自定义控件 / skin 类 ...

        // CMyHostDlg 需继承 SHostWnd 与 SDpiHandler<CMyHostDlg>。
        // 参见 assets/templates/dpi_host.h/.cpp。
        // CMyHostDlg dlg;
        // dlg.Create(GetActiveWindow(), 0, 0, 800, 600);
        // dlg.SendMessage(WM_INITDIALOG);
        // dlg.ShowWindow(SW_SHOWNORMAL);
        // nRet = app.Run(dlg.m_hWnd);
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
    HINSTANCE hInst = GetModuleHandle(NULL);
    return _tWinMain(hInst, 0, NULL, SW_SHOWNORMAL);
}
#endif
