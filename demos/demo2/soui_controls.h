/**
* @file       soui_controls.h
* @brief      demo2 教学模块三：常用控件操作（纯 C + capi 宏）
*
* Describe    演示通过 C 接口操作 SOUI 内置控件：
*               - IMenu / IMenuEx 弹出菜单
*               - IHostDialog 模式对话框及其消息回调
*               - IListView + ILvAdapter 数据绑定与增删
*               - sliderbar 的 EventSliderPos 事件
*             所有回调统一是 BOOL(IEvtArgs*, void*) 形式，Ctx 传入上下文。
*/
#ifndef SOUI_CONTROLS_H_
#define SOUI_CONTROLS_H_

#include "soui_window.h"

/* 把主窗口上的一组按钮/控件绑定到对应回调（在创建窗口后调用一次）。*/
void DemoControls_BindEvents(DemoWindow *pWnd);

/* 菜单按钮：弹出普通菜单 / 自绘菜单（IMenu / IMenuEx）。*/
BOOL DemoControls_OnMenu(IEvtArgs *evt, void *ctx);
BOOL DemoControls_OnMenuEx(IEvtArgs *evt, void *ctx);

/* 对话框按钮：打开一个模式对话框，演示 IHostDialog 与消息处理回调。*/
BOOL DemoControls_OnDialog(IEvtArgs *evt, void *ctx);

/* 列表增删按钮：通过 ILvAdapter 通知数据变化。*/
BOOL DemoControls_OnListAdd(IEvtArgs *evt, void *ctx);
BOOL DemoControls_OnListClean(IEvtArgs *evt, void *ctx);

/* 滑块位置变化：EventSliderPos -> 更新文本控件。*/
BOOL DemoControls_OnSliderPos(IEvtArgs *evt, void *ctx);

/* 窗口抖动：直接调用原生 Win32 API 操作宿主窗口句柄。*/
BOOL DemoControls_OnFlash(IEvtArgs *evt, void *ctx);

#endif /* SOUI_CONTROLS_H_ */
