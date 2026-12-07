/**
* @file       soui_customctrl.h
* @brief      demo2 教学模块四：纯 C 实现自定义控件（testCtrl）
*
* Describe   演示不写一行 C++ 就能扩展 SOUI 控件：
*               - 用 IApplication::CreateObject 创建基础 window 对象
*               - SetUserData 把 C 结构体挂到 IWindow 上
*               - SetSwndProc 接管 WM_PAINT / WM_LBUTTONDOWN /
*                 UM_GETDESIREDSIZE / WM_NCDESTROY
*               - SetAttrHandler 让 XML 属性（text=）能设置到自定义结构
*               - SetCreateObjectCallback 把 <testCtrl> 标签注册到应用
*
*             新版本用 IRenderTarget_* 的 capi 宏完成自绘（色块 + 文本），
*             点击控件还能看到状态变化，比旧版居中文本更有演示效果。
*/
#ifndef SOUI_CUSTOMCTRL_H_
#define SOUI_CUSTOMCTRL_H_

#include "soui_app.h"

/* 把 <testCtrl> 窗口类注册到应用（在创建任何窗口之前调用）。*/
void DemoCustomCtrl_Register(DemoApp *pApp);

#endif /* SOUI_CUSTOMCTRL_H_ */
