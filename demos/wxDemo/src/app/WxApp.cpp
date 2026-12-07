#include "stdafx.h"
#include "WxApp.h"
#ifdef __APPLE__
#include <sysapi.h>
#endif

#define SYS_NAMED_RESOURCE _T("soui-sys-resource.dll")

static const TCHAR *kSysResRelPath = _T("/../../../../soui-sys-resource");
static const TCHAR *kAppResRelPath = _T("/../../uires");

static SStringT GetSourceDir()
{
    SStringA file(__FILE__);
    file = file.Left(file.ReverseFind(PATH_SLASH));
    return S_CA2T(file);
}

#ifdef __APPLE__
// .app bundle 内可执行文件在 Contents/MacOS，uires 与 soui-sys-resource
// 由 CMake 拷到 bundle 根目录；失败时回退到源码目录，保持原地运行可用。
static SStringT GetBundleDir()
{
    char path[1024] = {0};
    if (GetAppleBundlePath(path, sizeof(path)))
        return S_CA2T(path);
    return SStringT();
}
#endif

WxApp::WxApp() : m_pApp(NULL)
{
}

WxApp::~WxApp()
{
    if (m_pApp)
    {
        delete m_pApp;
        m_pApp = NULL;
    }
}

BOOL WxApp::Init(HINSTANCE hInstance)
{
    SAutoRefPtr<IRenderFactory> pRenderFactory;
    if (!m_comMgr.CreateRender_Skia((IObjRef **)&pRenderFactory))
        return FALSE;

    SAutoRefPtr<IImgDecoderFactory> pImgDecoderFactory;
    if (!m_comMgr.CreateImgDecoder((IObjRef **)&pImgDecoderFactory))
        return FALSE;

    pRenderFactory->SetImgDecoderFactory(pImgDecoderFactory);
    m_pApp = new SApplication(pRenderFactory, hInstance);
    return TRUE;
}

BOOL WxApp::LoadResources()
{
    SASSERT(m_pApp);
    if (!m_pApp)
        return FALSE;

    BOOL bLoaded = FALSE;
    do
    {
        SAutoRefPtr<IResProvider> sysResProvider;
#ifdef _WIN32
        HMODULE hMod = LoadLibrary(SYS_NAMED_RESOURCE);
        if (!hMod)
            break;
        sysResProvider.Attach(m_factory.CreateResProvider(RES_PE));
        sysResProvider->Init((WPARAM)hMod, 0);
        m_pApp->LoadSystemNamedResource(sysResProvider);
        FreeLibrary(hMod);
#else
        sysResProvider.Attach(m_factory.CreateResProvider(RES_FILE));
#ifdef __APPLE__
        SStringT bundleDir = GetBundleDir();
        SStringT sysRes = bundleDir.IsEmpty()
            ? GetSourceDir() + kSysResRelPath
            : bundleDir + _T("/soui-sys-resource");
#else
        SStringT sysRes = GetSourceDir() + kSysResRelPath;
#endif
        if (!sysResProvider->Init((LPARAM)sysRes.c_str(), 0))
            break;
        m_pApp->LoadSystemNamedResource(sysResProvider);
#endif

        SAutoRefPtr<IResProvider> appResProvider(m_factory.CreateResProvider(RES_FILE), FALSE);
#ifdef _WIN32
        // Prefer CWD, then the source tree (WxApp.cpp sits in src/app), then PE.
        bLoaded = appResProvider->Init((LPARAM)_T("uires"), 0);
        if (!bLoaded)
        {
            SStringT appRes = GetSourceDir() + kAppResRelPath;
            bLoaded = appResProvider->Init((LPARAM)appRes.c_str(), 0);
        }
        if (bLoaded)
        {
            m_pApp->AddResProvider(appResProvider);
            break;
        }
        appResProvider.Attach(m_factory.CreateResProvider(RES_PE));
        bLoaded = appResProvider->Init((WPARAM)m_pApp->GetModule(), 0);
#else
#ifdef __APPLE__
        if (!bundleDir.IsEmpty())
        {
            SStringT bundleRes = bundleDir + _T("/uires");
            bLoaded = appResProvider->Init((LPARAM)bundleRes.c_str(), 0);
        }
        if (!bLoaded)
        {
            SStringT appRes = GetSourceDir() + kAppResRelPath;
            bLoaded = appResProvider->Init((LPARAM)appRes.c_str(), 0);
        }
#else
        SStringT appRes = GetSourceDir() + kAppResRelPath;
        bLoaded = appResProvider->Init((LPARAM)appRes.c_str(), 0);
#endif
#endif
        if (!bLoaded)
            break;
        m_pApp->AddResProvider(appResProvider);
    } while (false);

    SASSERT_FMT(bLoaded, _T("load wxdemo resource failed"));
    if (bLoaded)
    {
        // 换成自己的消息框模板（uires/xml/msgbox.xml，皮肤全部来自本工程 svg），
        // 否则 SMessageBox 会用 soui-sys-resource 里的 sys_xml_msgbox，
        // 圆角/字体/主色都和主界面不搭。
        // 必须在 AddResProvider 之后调用，否则 "XML:MSGBOX" 查不到资源。
        // 返回 FALSE 表示模板非法（缺 <soui minSize>）或资源缺失，
        // 此时框架回退到系统模板，主界面仍可用。
        if (!m_pApp->SetMessageBoxTemplateResId(_T("XML:MSGBOX")))
            printf("wxDemo: custom msgbox template (XML:MSGBOX) rejected, falling back to system template\n");
    }
    return bLoaded;
}
