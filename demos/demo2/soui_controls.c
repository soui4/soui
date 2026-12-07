/**
* @file       soui_controls.c
* @brief      demo2 教学模块三实现：菜单、对话框、列表、滑块
*
* Describe   所有事件回调签名均为 BOOL(IEvtArgs*, void*)，Ctx 由订阅时传入，
*             这是 C 接口替代 C++ 成员函数/lambda 的标准做法。
*             新版去掉了模块级全局工厂：对话框上下文直接携带主窗口指针。
*/
#include <tchar.h>
#include <stdio.h>
#include "soui_controls.h"
#include "TestLvAdapter.h"
/* R/UIRES 实例在 demo2.c 中定义，这里 extern 引用 */
#include "res/resource.h"

/** 更新底部状态条，让每个交互都有可见反馈。*/
static void SetStatus(DemoWindow *pWnd, LPCTSTR text)
{
    DemoWindow_SetText(DemoWindow_FindByName(pWnd, L"txt_status"), text);
}

/** 取 lv_test 的适配器。
*   SListView::GetAdapter 返回的是借用指针（不 AddRef），因此调用方不 Release。*/
static ILvAdapter *GetListAdapter(DemoWindow *pWnd)
{
    IWindow *pLvWnd = DemoWindow_FindById(pWnd, R.id.lv_test);
    IListView *pLv = NULL;
    ILvAdapter *pAdapter = NULL;
    if (!pLvWnd)
        return NULL;
    if (S_OK != IWindow_QueryInterface(pLvWnd, &IID_IListView, (IObjRef **)&pLv))
        return NULL;
    /* capi 尚未提供 IListView_GetAdapter，此处保留直接虚表调用。*/
    pAdapter = pLv->lpVtbl->GetAdapter(pLv);
    IObjRef_Release((IObjRef *)pLv);
    return pAdapter;
}

/**
* @brief 创建纯 C 适配器并挂到 lv_test。
*
* Describe SListView::SetAdapter 只保存借用指针，适配器由 DemoWindow 持有并在
*           窗口销毁时 Release。capi 尚未提供 IListView_SetAdapter 宏，
*           因此这里保留一处直接虚表调用。
*/
static void AttachListAdapter(DemoWindow *pWnd)
{
    IWindow *pLvWnd = DemoWindow_FindById(pWnd, R.id.lv_test);
    IListView *pLv = NULL;
    if (!pLvWnd)
        return;
    if (S_OK != IWindow_QueryInterface(pLvWnd, &IID_IListView, (IObjRef **)&pLv))
        return;

    if (TestLvAdapter_Init(&pWnd->adapter))
        pLv->lpVtbl->SetAdapter(pLv, pWnd->adapter);

    IObjRef_Release((IObjRef *)pLv);
}

/** 刷新列表右上角的数量标签。*/
static void UpdateCount(DemoWindow *pWnd)
{
    ILvAdapter *pAdapter = GetListAdapter(pWnd);
    TCHAR szCount[32];
    _stprintf(szCount, _T("%d items"), pAdapter ? ILvAdapter_getCount(pAdapter) : 0);
    DemoWindow_SetText(DemoWindow_FindByName(pWnd, L"txt_count"), szCount);
}

/** 弹普通菜单（IMenu），并把选中的菜单项 ID 显示到状态条。*/
BOOL DemoControls_OnMenu(IEvtArgs *evt, void *ctx)
{
    IWindow *pSender = (IWindow *)IEvtArgs_Sender(evt);
    DemoWindow *pWnd = (DemoWindow *)ctx;
    IMenu *pMenu = NULL;
    RECT rcBtn;
    int nCmd = 0;
    TCHAR szStatus[64];

    IWindow_GetWindowRect(pSender, &rcBtn);
    IHostWnd_ClientToScreen2(pWnd->host, &rcBtn);

    pMenu = ISouiFactory_CreateMenu(pWnd->app->factory, NULL);
    IMenu_LoadMenu(pMenu, UIRES.SMENU.menu_test);
    nCmd = IMenu_TrackPopupMenu(pMenu, TPM_RETURNCMD,
        rcBtn.left, rcBtn.bottom, IHostWnd_GetHwnd(pWnd->host), NULL, 100);
    IMenu_Release(pMenu);

    _stprintf(szStatus, _T("Standard menu: cmd %d"), nCmd);
    SetStatus(pWnd, szStatus);
    return TRUE;
}

/** 弹自绘菜单（IMenuEx）。*/
BOOL DemoControls_OnMenuEx(IEvtArgs *evt, void *ctx)
{
    IWindow *pSender = (IWindow *)IEvtArgs_Sender(evt);
    DemoWindow *pWnd = (DemoWindow *)ctx;
    IMenuEx *pMenu = NULL;
    RECT rcBtn;
    int nCmd = 0;
    TCHAR szStatus[64];

    IWindow_GetWindowRect(pSender, &rcBtn);
    IHostWnd_ClientToScreen2(pWnd->host, &rcBtn);

    pMenu = ISouiFactory_CreateMenuEx(pWnd->app->factory);
    IMenuEx_LoadMenu(pMenu, UIRES.SMENU.menuex_test);
    nCmd = IMenuEx_TrackPopupMenu(pMenu, TPM_RETURNCMD,
        rcBtn.left, rcBtn.bottom, IHostWnd_GetHwnd(pWnd->host), 0);
    IMenuEx_Release(pMenu);

    _stprintf(szStatus, _T("Skinned menu: cmd %d"), nCmd);
    SetStatus(pWnd, szStatus);
    return TRUE;
}

/* 对话框上下文：通过 Ctx 传递，避免使用全局变量。*/
typedef struct DemoDialogCtx
{
    IHostDialog *dlg;
    DemoWindow * wnd;
} DemoDialogCtx;

/** 对话框"确定"按钮：EndDialog 结束模式对话框。*/
static BOOL OnDialogOK(IEvtArgs *evt, void *ctx)
{
    DemoDialogCtx *pCtx = (DemoDialogCtx *)ctx;
    (void)evt;
    SetStatus(pCtx->wnd, _T("Dialog: OK"));
    IHostDialog_EndDialog(pCtx->dlg, IDOK);
    return TRUE;
}

/** 对话框"取消"按钮。*/
static BOOL OnDialogCancel(IEvtArgs *evt, void *ctx)
{
    DemoDialogCtx *pCtx = (DemoDialogCtx *)ctx;
    (void)evt;
    SetStatus(pCtx->wnd, _T("Dialog: Cancel"));
    IHostDialog_EndDialog(pCtx->dlg, IDCANCEL);
    return TRUE;
}

/** 对话框 WM_INITDIALOG：此时 UI 树已建好，给两个按钮订阅事件。*/
static BOOL OnDialogInit(const LPMSG pMsg, LRESULT *pRes, void *ctx)
{
    DemoDialogCtx *pCtx = (DemoDialogCtx *)ctx;
    IWindow *pRoot = NULL;
    IWindow *pBtn = NULL;
    IEvtSlot *pSlot = NULL;
    (void)pRes;

    if (pMsg->message != WM_INITDIALOG)
        return FALSE;

    /* IHostDialog 继承 IHostWnd，复用 IHostWnd_* 宏。*/
    pRoot = IHostWnd_GetIRoot((IHostWnd *)pCtx->dlg);

    pBtn = IWindow_FindIChildByName(pRoot, L"btn_ok");
    if (pBtn)
    {
        pSlot = ISouiFactory_CreateFuncSlot(pCtx->wnd->app->factory, OnDialogOK, pCtx);
        IWindow_SubscribeEvent(pBtn, EVT_CMD, pSlot);
        IEvtSlot_Release(pSlot);
    }

    pBtn = IWindow_FindIChildByName(pRoot, L"btn_cancel");
    if (pBtn)
    {
        pSlot = ISouiFactory_CreateFuncSlot(pCtx->wnd->app->factory, OnDialogCancel, pCtx);
        IWindow_SubscribeEvent(pBtn, EVT_CMD, pSlot);
        IEvtSlot_Release(pSlot);
    }
    return TRUE;
}

/** 打开模式对话框：工厂创建 -> 设消息回调 -> DoModal -> Release。*/
BOOL DemoControls_OnDialog(IEvtArgs *evt, void *ctx)
{
    DemoWindow *pWnd = (DemoWindow *)ctx;
    DemoDialogCtx dlgCtx;
    (void)evt;

    dlgCtx.dlg = ISouiFactory_CreateHostDialog(pWnd->app->factory,
        UIRES.LAYOUT.DLG_TEST);
    if (!dlgCtx.dlg)
        return FALSE;
    dlgCtx.wnd = pWnd;

    IHostWnd_SetMsgHandler((IHostWnd *)dlgCtx.dlg, OnDialogInit, &dlgCtx);
    IHostDialog_DoModal(dlgCtx.dlg, NULL, WS_POPUP | WS_CLIPCHILDREN, 0);
    IHostWnd_Release((IHostWnd *)dlgCtx.dlg);
    return TRUE;
}

/** 列表加一项：通过适配器通知 observer 刷新。*/
BOOL DemoControls_OnListAdd(IEvtArgs *evt, void *ctx)
{
    DemoWindow *pWnd = (DemoWindow *)ctx;
    ILvAdapter *pAdapter = GetListAdapter(pWnd);
    (void)evt;
    if (!pAdapter)
        return FALSE;
    TestLvAdapter_Add(pAdapter);
    UpdateCount(pWnd);
    SetStatus(pWnd, _T("Adapter: item added"));
    return TRUE;
}

/** 清空列表。*/
BOOL DemoControls_OnListClean(IEvtArgs *evt, void *ctx)
{
    DemoWindow *pWnd = (DemoWindow *)ctx;
    ILvAdapter *pAdapter = GetListAdapter(pWnd);
    (void)evt;
    if (!pAdapter)
        return FALSE;
    TestLvAdapter_Clean(pAdapter);
    UpdateCount(pWnd);
    SetStatus(pWnd, _T("Adapter: cleared"));
    return TRUE;
}

/** 滑块位置变化：EventSliderPos -> 更新文本控件。*/
BOOL DemoControls_OnSliderPos(IEvtArgs *evt, void *ctx)
{
    DemoWindow *pWnd = (DemoWindow *)ctx;
    StEventSliderPos *data = (StEventSliderPos *)IEvtArgs_Data(evt);
    TCHAR szPos[32];
    _stprintf(szPos, _T("%d"), data->nPos);
    DemoWindow_SetText(DemoWindow_FindById(pWnd, R.id.txt_pos), szPos);
    return TRUE;
}

/** 窗口抖动：拿到原生 HWND 后直接调用 Win32 API。*/
BOOL DemoControls_OnFlash(IEvtArgs *evt, void *ctx)
{
    DemoWindow *pWnd = (DemoWindow *)ctx;
    (void)evt;
    FlashWindow(IHostWnd_GetHwnd(pWnd->host), TRUE);
    SetStatus(pWnd, _T("Native HWND: FlashWindow()"));
    return TRUE;
}

void DemoControls_BindEvents(DemoWindow *pWnd)
{
    DemoWindow_Subscribe(pWnd, R.id.btn_flash,  EVT_CMD, DemoControls_OnFlash, pWnd);
    DemoWindow_Subscribe(pWnd, R.id.btn_menu,   EVT_CMD, DemoControls_OnMenu, pWnd);
    DemoWindow_Subscribe(pWnd, R.id.btn_menuex, EVT_CMD, DemoControls_OnMenuEx, pWnd);
    DemoWindow_Subscribe(pWnd, R.id.btn_dialog, EVT_CMD, DemoControls_OnDialog, pWnd);
    DemoWindow_Subscribe(pWnd, R.id.btn_add,    EVT_CMD, DemoControls_OnListAdd, pWnd);
    DemoWindow_Subscribe(pWnd, R.id.btn_clean,  EVT_CMD, DemoControls_OnListClean, pWnd);
    DemoWindow_Subscribe(pWnd, R.id.tst_slider, EVT_SLIDER_POS, DemoControls_OnSliderPos, pWnd);

    /* 初次绑定：挂上 C 实现的适配器，再给数量标签和状态条一个初值。*/
    AttachListAdapter(pWnd);
    UpdateCount(pWnd);
    SetStatus(pWnd, _T("Ready - click a control"));
}
