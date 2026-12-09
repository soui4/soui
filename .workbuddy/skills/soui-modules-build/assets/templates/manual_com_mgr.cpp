#include <commask.h>
// 手动装配同样受 SCOM_MASK 影响（静态组件时）。放在 commgr2.h 之前。
#define SCOM_MASK (scom_mask_render_gdi | scom_mask_imgdecoder_stb)
#include "stdafx.h"
#include <SApp.h>
#include <commgr2.h>
#include <SouiFactory.h>

// SoTool 风格：不用 SAppCfg，自己控制每一步。
// 代价：日志、翻译、脚本、多资源后端都要自己装配。
int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE, LPTSTR, int)
{
    OleInitialize(NULL);
    int nRet = 0;
    {
        SComMgr2 comMgr;                       // 静态：直链 SCreateInstance；DLL：按名加载
        SAutoRefPtr<IRenderFactory> render;
        SAutoRefPtr<IImgDecoderFactory> imgDec;

        if (!comMgr.CreateRender_GDI((IObjRef**)&render) ||
            !comMgr.CreateImgDecoder((IObjRef**)&imgDec))
            return -1;
        render->SetImgDecoderFactory(imgDec);  // 别漏：渲染器要靠它解码图片皮肤

        SApplication app(render, hInstance);   // 注意与 SAppCfg 路径的构造方式不同
        // app.RegisterWindowClass<CMyWindow>();

        SouiFactory fac;
        SAutoRefPtr<IResProvider> provider;
        provider.Attach(fac.CreateResProvider(RES_FILE));
        SStringT resDir = GetAppDir() + _T("/uires");
        if (!provider || !provider->Init((LPARAM)resDir.c_str(), 0))
            return -1;
        app.AddResProvider(provider);

        CMyMainDlg dlg;
        dlg.Create(GetActiveWindow());
        dlg.SendMessage(WM_INITDIALOG);
        dlg.CenterWindow(dlg.m_hWnd);
        dlg.ShowWindow(SW_SHOWNORMAL);
        nRet = app.Run(dlg.m_hWnd);
    }
    OleUninitialize();
    return nRet;
}

#if !defined(_WIN32) || defined(__MINGW32__)
int main(int argc, char **argv)
{
    return _tWinMain(GetModuleHandle(NULL), 0, NULL, SW_SHOWNORMAL);
}
#endif
