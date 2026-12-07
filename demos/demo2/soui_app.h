/**
* @file       soui_app.h
* @brief      demo2 教学模块一：应用环境与资源加载（纯 C + capi 宏）
*
* Describe   用 SOUI 的 C 接口完成一个应用能跑起来的最小准备：
*               1. 加载渲染工厂与图片解码器（COM 组件）
*               2. 创建 IApplication
*               3. 加载系统命名资源与用户资源
*               4. 注册窗口名到整型 ID 的映射（R.id / R.name）
*
*             所有 SOUI 调用统一走 <interface/capi/soui-capi.h> 提供的
*             Interface_Method(obj, ...) 宏，不再直接写 obj->lpVtbl->Method(obj, ...)。
*             本头文件被其它模块包含，因此它们也自动获得全部 capi 宏。
*/
#ifndef SOUI_APP_H_
#define SOUI_APP_H_

#include <windows.h>
#include <config.h>
#include <interface/obj-ref-i.h>
#include <interface/SRender-i.h>
#include <interface/SFactory-i.h>

/* soui-capi.h 是全部 capi 宏的总入口。其中 sipcobj-capi.h 包含的底层接口
   是 C++ 专用的，demo2 不使用 IPC，因此预先定义它的 include guard 跳过该段；
   其余接口头都是 C 兼容的。*/
#ifndef __SIPCOBJ_CAPI_H__
#define __SIPCOBJ_CAPI_H__
#endif
#include <interface/capi/soui-capi.h>

/* 应用上下文：主线 demo2.c 持有，各模块共用这几个接口指针。*/
typedef struct DemoApp
{
    IApplication *      app;        /* SOUI 应用，负责消息循环与资源注册 */
    ISouiFactory *      factory;    /* 工厂：创建窗口、事件槽、菜单等对象 */
    IRenderFactory *    render;     /* 渲染工厂（GDI） */
} DemoApp;

/* 初始化应用与资源；成功返回 TRUE。内部按需加载各 COM 组件。*/
BOOL DemoApp_Init(DemoApp *pApp, HINSTANCE hInstance);

/* 释放 DemoApp_Init 创建的全部接口，顺序与创建相反。*/
void DemoApp_Uninit(DemoApp *pApp);

#endif /* SOUI_APP_H_ */
