/**
* @file       demo2.c
* @brief      demo2 主流程：纯 C 语言使用 SOUI 的教学主线（capi 宏版）
*
* Describe   本示例全部用 C 编写，通过 <interface/capi/soui-capi.h> 提供的
*             Interface_Method(obj, ...) 宏调用 SOUI 的 C 接口，不写一行 C++。
*             阅读顺序建议：
*               1. soui_app.c         应用环境与资源加载
*               2. soui_customctrl.c  纯 C 自定义控件（IRenderTarget 自绘）
*               3. soui_window.c      窗口创建与事件订阅
*               4. soui_controls.c    菜单/对话框/列表/滑块等常用控件
*               5. TestLvAdapter.c    C 实现的列表适配器
*
*             主线只有初始化 -> 建窗口 -> 绑事件 -> 消息循环 -> 清理五步，
*             每一步都封装在上述模块中，便于逐段学习。
*/
#include <windows.h>
#include <tchar.h>
#include <stdio.h>
#include <string.h>

#include "soui_app.h"
#include "soui_customctrl.h"
#include "soui_window.h"
#include "soui_controls.h"

/* 全局唯一的 R/UIRES 实例；其他模块 extern 引用 */
#define INIT_R_DATA
#include "res/resource.h"

/**
* @brief 把当前目录切到源码所在目录，便于从文件加载资源
*
* Describe 仅调试/非 Windows 从文件加载资源时需要；发布版资源打进 PE。
*/
static void SetDefaultDir(void)
{
    char szPath[MAX_PATH];
    char *p = NULL;
    strncpy(szPath, __FILE__, sizeof(szPath) - 1);
    szPath[sizeof(szPath) - 1] = 0;
    p = strrchr(szPath, PATH_SLASH);
    if (p)
        *p = 0;
    SetCurrentDirectoryA(szPath);
}

/**
* @brief 程序入口：串起 demo2 的五个步骤
*/
int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                     LPTSTR lpstrCmdLine, int nCmdShow)
{
    int nRet = 0;
    HRESULT hRes = OleInitialize(NULL);

    DemoApp     app;
    DemoWindow  wnd;

    (void)hRes;
    (void)hPrevInstance;
    (void)lpstrCmdLine;
    (void)nCmdShow;

    /* 步骤 0：定位资源目录（非 Windows 下从文件加载必需）。*/
    SetDefaultDir();

    /* 步骤 1：初始化应用环境——渲染工厂、解码器、App、系统/用户资源。*/
    if (!DemoApp_Init(&app, hInstance))
        return -1;

    /* 步骤 2：注册纯 C 自定义控件 <testCtrl>。*/
    DemoCustomCtrl_Register(&app);

    /* 步骤 3：创建主窗口。*/
    if (!DemoWindow_Create(&wnd, &app))
    {
        DemoApp_Uninit(&app);
        return -2;
    }

    /* 步骤 4：给界面控件订阅事件（菜单、对话框、列表、滑块等）。*/
    DemoControls_BindEvents(&wnd);

    /* 步骤 5：运行消息循环，直到主窗口关闭。*/
    nRet = DemoWindow_Run(&wnd);

    /* 清理：顺序与创建相反——先窗口，再应用。*/
    DemoWindow_Destroy(&wnd);
    DemoApp_Uninit(&app);

    OleUninitialize();
    return nRet;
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
