/**
* @file       soui_app.c
* @brief      demo2 教学模块一实现：应用环境与资源加载
*
* Describe   C 语言调用 SOUI 的第一步。这里全部使用 capi 宏，例如：
*               ISouiFactory_CreateApp(factory, ...)
*               IApplication_LoadSystemNamedResource(app, provider)
*               IResProvider_Release(provider)
*             对象用完后必须显式 Release()，这是 C 接口与 C++ 智能指针
*             最大的区别，也是本示例重点演示的内存管理约定。
*/
#include <tchar.h>
#include <stdio.h>
#include <string.h>
#include <helper/SAssertFmt.h>
#include <utilities.h>

#include "soui_app.h"
#include "ComLoader.h"

/* R.name / R.id 由 uiresbuilder 从 uires.idx 生成，供 InitXmlNamedID 使用。*/
/* R/UIRES 实例在 demo2.c 中定义，这里 extern 引用 */
#include "res/resource.h"

/* 资源路径：系统命名资源与用户 uires。
   非 Windows 平台从文件加载；Windows 从 PE 资源加载（见 DemoApp_LoadUserRes）。*/
#ifndef _WIN32
static const TCHAR *kPath_SysRes = _T("../../soui-sys-resource");
static const TCHAR *kPath_AppRes = _T("uires");
#endif

#define SYS_NAMED_RESOURCE _T("soui-sys-resource.dll")

/**
* @brief   加载渲染工厂 + 图片解码器 COM 组件
*
* Describe 这里演示 SOUI COM 模块的按需加载：LoadComObj 通过动态库导出
*           SCreateInstance 拿到接口指针。渲染工厂需要注入一个图片解码器，
*           这里用 STB 解码器（跨平台、无系统依赖）。
*/
static BOOL DemoApp_LoadRender(DemoApp *pApp)
{
    IImgDecoderFactory *pDecoder = NULL;
    BOOL bOk = LoadComObj(Render_GDI, (IObjRef **)&pApp->render);
    if (!bOk)
        return FALSE;

    bOk = LoadComObj(Decoder_Stb, (IObjRef **)&pDecoder);
    if (!bOk)
    {
        IRenderFactory_Release(pApp->render);
        pApp->render = NULL;
        return FALSE;
    }

    IRenderFactory_SetImgDecoderFactory(pApp->render, pDecoder);
    IImgDecoderFactory_Release(pDecoder);
    return TRUE;
}

/** 加载系统命名资源：控件皮肤、系统图标等界面基础资源。*/
static BOOL DemoApp_LoadSystemRes(DemoApp *pApp, HINSTANCE hInstance)
{
#ifdef _WIN32
    HMODULE hModSysRes = LoadLibrary(SYS_NAMED_RESOURCE);
    if (!hModSysRes)
        return FALSE;
    {
        IResProvider *pProvider = ISouiFactory_CreateResProvider(pApp->factory, RES_PE);
        IResProvider_Init(pProvider, (WPARAM)hModSysRes, 0);
        IApplication_LoadSystemNamedResource(pApp->app, pProvider);
        IResProvider_Release(pProvider);
    }
    FreeLibrary(hModSysRes);
    return TRUE;
#else
    IResProvider *pProvider = ISouiFactory_CreateResProvider(pApp->factory, RES_FILE);
    BOOL bLoaded = IResProvider_Init(pProvider, (WPARAM)kPath_SysRes, 0);
    IApplication_LoadSystemNamedResource(pApp->app, pProvider);
    IResProvider_Release(pProvider);
    return bLoaded;
#endif
}

/**
* @brief 加载用户资源并把 XML 里的 name/id 注册给应用
*
* Describe InitXmlNamedID 让代码可以用 R.id.xxx 查找控件（名字由 uiresbuilder
*          从 uires.idx 生成到 res/resource.h）。跳过这步就只能按字符串名查找。
*/
static BOOL DemoApp_LoadUserRes(DemoApp *pApp)
{
    IResProvider *pProvider = NULL;
    BOOL bLoaded = FALSE;
    do
    {
#ifndef _WIN32
        pProvider = ISouiFactory_CreateResProvider(pApp->factory, RES_FILE);
        bLoaded = IResProvider_Init(pProvider, (LPARAM)kPath_AppRes, 0);
#else
        pProvider = ISouiFactory_CreateResProvider(pApp->factory, RES_PE);
        bLoaded = IResProvider_Init(pProvider,
            (WPARAM)IApplication_GetModule(pApp->app), 0);
#endif
        if (!bLoaded)
            break;

        IApplication_InitXmlNamedID(pApp->app,
            (const LPCWSTR *)&R.name, (const int *)&R.id,
            sizeof(R.id) / sizeof(int));
        {
            IResProviderMgr *pMgr = IApplication_GetResProviderMgr(pApp->app);
            IResProviderMgr_AddResProvider(pMgr, pProvider, _T("uidef:xml_init"));
            IResProvider_Release(pProvider);
            pProvider = NULL;
        }
    } while (FALSE);

    if (pProvider)
        IResProvider_Release(pProvider);
    return bLoaded;
}

BOOL DemoApp_Init(DemoApp *pApp, HINSTANCE hInstance)
{
    memset(pApp, 0, sizeof(DemoApp));

    pApp->factory = CreateSouiFactory();
    if (!pApp->factory)
        return FALSE;

    if (!DemoApp_LoadRender(pApp))
        return FALSE;

    /* 第四个参数 FALSE：非插件模式，窗口类由应用自身注册。*/
    pApp->app = ISouiFactory_CreateApp(pApp->factory, pApp->render,
        hInstance, _T("demo2"), FALSE);
    if (!pApp->app)
        return FALSE;

    if (!DemoApp_LoadSystemRes(pApp, hInstance))
        return FALSE;
    if (!DemoApp_LoadUserRes(pApp))
        return FALSE;
    return TRUE;
}

void DemoApp_Uninit(DemoApp *pApp)
{
    /* 释放顺序：应用 -> 渲染工厂 -> 工厂，与创建顺序相反。*/
    if (pApp->app)
    {
        IApplication_Release(pApp->app);
        pApp->app = NULL;
    }
    if (pApp->render)
    {
        IRenderFactory_Release(pApp->render);
        pApp->render = NULL;
    }
    if (pApp->factory)
    {
        ISouiFactory_Release(pApp->factory);
        pApp->factory = NULL;
    }
}
