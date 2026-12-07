/**
* @file       soui_window.c
* @brief      demo2 教学模块二实现：窗口创建、控件查找、事件订阅
*/
#include <tchar.h>
#include <stdio.h>
#include "soui_window.h"
/* R/UIRES 实例在 demo2.c 中定义，这里 extern 引用 */
#include "res/resource.h"

BOOL DemoWindow_Create(DemoWindow *pWnd, DemoApp *pApp)
{
    memset(pWnd, 0, sizeof(DemoWindow));
    pWnd->app = pApp;

    /* 用 capi 宏创建宿主窗口，布局来自 uires.idx 的 XML_MAINWND。*/
    pWnd->host = ISouiFactory_CreateHostWnd(pApp->factory,
        UIRES.LAYOUT.XML_MAINWND);
    if (!pWnd->host)
        return FALSE;
    IHostWnd_CreateEx_Default(pWnd->host, NULL,
        WS_OVERLAPPEDWINDOW, 0, 0, 0, 0, 0);
    pWnd->root = IHostWnd_GetIRoot(pWnd->host);
    IHostWnd_ShowWindow(pWnd->host, SW_SHOWNORMAL);
    return TRUE;
}

int DemoWindow_Run(DemoWindow *pWnd)
{
    /* 把主窗口句柄交给消息循环，窗口关闭时 Run 返回。*/
    return IApplication_Run(pWnd->app->app, IHostWnd_GetHwnd(pWnd->host));
}

void DemoWindow_Destroy(DemoWindow *pWnd)
{
    if (pWnd->host)
    {
        IHostWnd_Release(pWnd->host);   /* 列表随宿主窗口销毁 */
        pWnd->host = NULL;
    }
    pWnd->root = NULL;
    if (pWnd->adapter)
    {
        IObjRef_Release((IObjRef *)pWnd->adapter);
        pWnd->adapter = NULL;
    }
}

IWindow * DemoWindow_FindByName(DemoWindow *pWnd, LPCWSTR name)
{
    if (!pWnd->root)
        return NULL;
    return IWindow_FindIChildByName(pWnd->root, name);
}

IWindow * DemoWindow_FindById(DemoWindow *pWnd, int ctrlId)
{
    if (!pWnd->host)
        return NULL;
    return IHostWnd_FindIChildByID(pWnd->host, ctrlId);
}

void DemoWindow_SetText(IWindow *pCtrl, LPCTSTR text)
{
    if (pCtrl)
        IWindow_SetWindowText(pCtrl, text);
}

void DemoWindow_Subscribe(DemoWindow *pWnd, int ctrlId, int eventId,
                          FunCallback fun, void *ctx)
{
    IEvtSlot *pSlot = NULL;
    IWindow *pCtrl = DemoWindow_FindById(pWnd, ctrlId);
    if (!pCtrl)
        return;

    /* CreateFuncSlot 把 C 函数 + 上下文包装成 SOUI 事件槽。*/
    pSlot = ISouiFactory_CreateFuncSlot(pWnd->app->factory, fun, ctx);
    IWindow_SubscribeEvent(pCtrl, eventId, pSlot);
    IEvtSlot_Release(pSlot);  /* 控件已 AddRef，这里释放创建引用 */
}

void DemoWindow_SubscribeByName(DemoWindow *pWnd, LPCWSTR name, int eventId,
                                FunCallback fun, void *ctx)
{
    IEvtSlot *pSlot = NULL;
    IWindow *pCtrl = DemoWindow_FindByName(pWnd, name);
    if (!pCtrl)
        return;

    pSlot = ISouiFactory_CreateFuncSlot(pWnd->app->factory, fun, ctx);
    IWindow_SubscribeEvent(pCtrl, eventId, pSlot);
    IEvtSlot_Release(pSlot);
}
