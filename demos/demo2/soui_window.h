/**
* @file       soui_window.h
* @brief      demo2 教学模块二：窗口、控件查找与事件订阅（纯 C + capi 宏）
*
* Describe   对应 C++ 版 SHostWnd/SHostDialog 的用法：
*               - IHostWnd 创建 / 显示 / 消息循环 / 释放
*               - IWindow::FindIChildByID / FindIChildByName 查找控件
*               - IEvtSlot + ISouiFactory::CreateFuncSlot 订阅事件（C 回调函数）
*/
#ifndef SOUI_WINDOW_H_
#define SOUI_WINDOW_H_

#include <windows.h>
#include <interface/SWindow-i.h>
#include <interface/SCtrls-i.h>
#include <event/SEvents.h>
#include "soui_app.h"

typedef struct DemoWindow
{
    IHostWnd *host;       /* 主窗口宿主 */
    IWindow * root;       /* 主窗口的 UI 根控件 */
    DemoApp * app;        /* 回指应用上下文（工厂、App） */
    ILvAdapter *adapter;  /* 列表适配器，随窗口一起释放 */
} DemoWindow;

/* 创建并显示主窗口；布局用 uires.idx 的 XML_MAINWND。成功返回 TRUE。*/
BOOL DemoWindow_Create(DemoWindow *pWnd, DemoApp *pApp);

/* 运行消息循环，返回退出码。*/
int  DemoWindow_Run(DemoWindow *pWnd);

/* 释放主窗口接口。*/
void DemoWindow_Destroy(DemoWindow *pWnd);

/* 在宿主窗口里按控件名查找子窗口（找不到返回 NULL）。*/
IWindow * DemoWindow_FindByName(DemoWindow *pWnd, LPCWSTR name);

/* 按资源 ID 查找子窗口；R.id.* 由 uiresbuilder 生成。*/
IWindow * DemoWindow_FindById(DemoWindow *pWnd, int ctrlId);

/* 设置控件的文本（capi 宏 IWindow_SetWindowText 的薄封装）。*/
void DemoWindow_SetText(IWindow *pCtrl, LPCTSTR text);

/* 订阅某个控件的事件：fun 为 C 函数，ctx 会原样回传给回调。*/
void DemoWindow_Subscribe(DemoWindow *pWnd, int ctrlId, int eventId,
                          FunCallback fun, void *ctx);

/* 按控件名订阅事件（用于 R.id 中没有登记的控件）。*/
void DemoWindow_SubscribeByName(DemoWindow *pWnd, LPCWSTR name, int eventId,
                                FunCallback fun, void *ctx);

#endif /* SOUI_WINDOW_H_ */
