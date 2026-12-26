#include <interface/capi/soui-capi.h>

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifndef EVT_CMD
#define EVT_CMD 10000u
#endif

typedef struct DemoCtx
{
    soui_IWindow *txtStatus;
    int clicks;
} DemoCtx;

static soui_bool SOUI_CAPI_CALL OnButtonClick(soui_IEvtArgs *pEvt, void *ctxPtr)
{
    DemoCtx *ctx = (DemoCtx *)ctxPtr;
    char buf[128];
    (void)pEvt;
    if (!ctx)
        return 0;
    ctx->clicks++;
    _snprintf(buf, sizeof(buf), "C callback fired %d time(s).", ctx->clicks);
    if (ctx->txtStatus)
        soui_IWindow_SetWindowText(ctx->txtStatus, buf);
    return 0;
}

static void SetWorkDirToExe(void)
{
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, path, (DWORD)sizeof(path));
    char *slash;
    if (n == 0 || n >= sizeof(path))
        return;
    slash = strrchr(path, '\\');
    if (slash)
        *slash = 0;
    SetCurrentDirectoryA(path);
}

static DWORD WINAPI SmokeCloseProc(LPVOID param)
{
    Sleep(1500);
    PostMessageA((HWND)param, WM_CLOSE, 0, 0);
    return 0;
}

int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPTSTR lpCmdLine, int nCmdShow)
{
    soui_ISouiFactory *factory = NULL;
    soui_IObjRef *renderObj = NULL;
    soui_IObjRef *decObj = NULL;
    soui_IRenderFactory *render = NULL;
    soui_IImgDecoderFactory *dec = NULL;
    soui_IApplication *app = NULL;
    soui_IHostWnd *host = NULL;
    soui_IResProvider *prov = NULL;
    soui_IResProviderMgr *mgr = NULL;
    soui_IWindow *root = NULL;
    soui_IWindow *btn = NULL;
    HMODULE hSysRes = NULL;
    DemoCtx ctx;
    int rc = 1;
    int smoke = (lpCmdLine && strstr(lpCmdLine, "--smoke") != NULL);

    (void)hPrevInstance;
    (void)nCmdShow;
    memset(&ctx, 0, sizeof(ctx));

    if (lpCmdLine && strstr(lpCmdLine, "--self-test"))
    {
        soui_ISouiFactory *probe;
        if (soui_capi_version() != 1)
            return 2;
        probe = soui_CreateSouiFactory();
        if (!probe)
            return 1;
        soui_ISouiFactory_Release(probe);
        return 0;
    }

    SetWorkDirToExe();

    factory = soui_CreateSouiFactory();
    if (!factory)
        goto done;

    if (soui_component_load(SOUI_COMPONENT_RENDER_GDI, &renderObj) != SOUI_OK)
        goto done;
    if (soui_component_load(SOUI_COMPONENT_DECODER_STB, &decObj) != SOUI_OK)
        goto done;
    render = (soui_IRenderFactory *)renderObj;
    dec = (soui_IImgDecoderFactory *)decObj;
    soui_IRenderFactory_SetImgDecoderFactory(render, dec);
    soui_IImgDecoderFactory_Release(dec);
    decObj = NULL;
    dec = NULL;

    app = soui_ISouiFactory_CreateApp(factory, render,
        (soui_hmodule)(uintptr_t)hInstance, "capiDemo", 0);
    if (!app)
        goto done;

    /* System named resource (default skins/styles). */
    hSysRes = LoadLibraryA("soui-sys-resource.dll");
    if (hSysRes)
    {
        soui_IResProvider *sysProv =
            soui_ISouiFactory_CreateResProvider(factory, SOUI_BUILTIN_RESTYPE_RES_PE);
        if (sysProv)
        {
            soui_IResProvider_Init(sysProv, (soui_uintptr)(uintptr_t)hSysRes, 0);
            soui_IApplication_LoadSystemNamedResource(app, sysProv);
            soui_IResProvider_Release(sysProv);
        }
    }

    /* User resource from the uires/ directory next to the executable.
       SResProviderFiles expects a native (wide) path in WPARAM. */
    prov = soui_ISouiFactory_CreateResProvider(factory, SOUI_BUILTIN_RESTYPE_RES_FILE);
    if (!prov)
        goto done;
    if (!soui_IResProvider_Init(prov, (soui_uintptr)(uintptr_t)L"uires", 0))
    {
        soui_IResProvider_Release(prov);
        prov = NULL;
        goto done;
    }
    mgr = soui_IApplication_GetResProviderMgr(app);
    if (mgr)
        soui_IResProviderMgr_AddResProvider(mgr, prov, "uidef:xml_init");
    soui_IResProvider_Release(prov);
    prov = NULL;

    host = soui_ISouiFactory_CreateHostWnd(factory, "LAYOUT:XML_MAINWND");
    if (!host)
        goto done;
    if (!soui_IHostWnd_CreateEx(host, (soui_hwnd)NULL, WS_OVERLAPPEDWINDOW, 0,
                                0, 0, 0, 0, NULL))
        goto done;

    root = soui_IHostWnd_GetIRoot(host);
    if (root)
    {
        ctx.txtStatus = soui_IWindow_FindIChildByName(root, "txt_status");
        btn = soui_IWindow_FindIChildByName(root, "btn_hello");
        if (btn)
        {
            soui_IEvtSlot *slot =
                soui_ISouiFactory_CreateFuncSlot(factory, OnButtonClick, &ctx);
            if (slot)
            {
                soui_IWindow_SubscribeEvent(btn, EVT_CMD, slot);
                soui_IEvtSlot_Release(slot);
            }
        }
    }

    soui_IHostWnd_CenterWindow(host, (soui_hwnd)NULL);
    soui_IHostWnd_ShowWindow(host, SW_SHOWNORMAL);

    if (smoke)
    {
        HANDLE th = CreateThread(NULL, 0, SmokeCloseProc,
                                 (LPVOID)soui_IHostWnd_GetHwnd(host), 0, NULL);
        if (th)
            CloseHandle(th);
    }

    soui_IApplication_Run(app, soui_IHostWnd_GetHwnd(host));
    rc = 0;

done:
    if (prov)
        soui_IResProvider_Release(prov);
    if (host)
        soui_IHostWnd_Release(host);
    if (app)
        soui_IApplication_Release(app);
    if (decObj)
        soui_IObjRef_Release(decObj);
    if (renderObj)
        soui_IRenderFactory_Release((soui_IRenderFactory *)renderObj);
    if (factory)
        soui_ISouiFactory_Release(factory);
    if (hSysRes)
        FreeLibrary(hSysRes);
    return rc;
}


#ifndef _WIN32
int main(int argc, char **argv)
{
    HINSTANCE hInst = GetModuleHandle(NULL);
    (void)argc;
    (void)argv;
    return _tWinMain(hInst, 0, NULL, SW_SHOWNORMAL);
}
#endif