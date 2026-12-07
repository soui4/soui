/**
* @file       soui_customctrl.c
* @brief      demo2 教学模块四实现：纯 C 自定义控件 testCtrl
*
* Describe   这是整个 demo2 最能体现"C 语言扩展 SOUI"的部分：
*             自定义控件是一个 C 结构体 + 一组 C 回调函数，通过 IWindow 的
*             lpVtbl 挂接，完全不依赖 C++ 继承。绘制代码全部使用
*             IRenderTarget_* capi 宏，展示如何在 C 里使用 SOUI 渲染对象。
*/
#include <windows.h>
#include <tchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "soui_customctrl.h"

#define CTRL_TEXT_MAX 100

/* 自定义控件对象：第一个成员必须是 IWindow*，后面是自己的数据。*/
typedef struct TestCtrl
{
    IWindow *base;          /* 聚合的 SOUI 基础窗口对象 */
    wchar_t  szText[CTRL_TEXT_MAX]; /* 自定义属性 text */
    int      nClicks;       /* 点击次数，用于演示自绘状态更新 */
} TestCtrl;

/* 调色板：与 uires/values/color.xml 的浅色主题保持一致。*/
#define CTRL_BG        RGBA(0xF4, 0xF9, 0xF9,0xFF)
#define CTRL_ACCENT    RGBA(0x0E, 0x9F, 0x9F,0xFF)
#define CTRL_TEXT      RGBA(0x1F, 0x23, 0x29,0xFF)
#define CTRL_TEXT_SOFT RGBA(0x5F, 0x66, 0x72,0xFF)

static TestCtrl *GetTestCtrl(IWindow *pWnd)
{
    return (TestCtrl *)IWindow_GetUserData(pWnd);
}

/** 用实色画一个矩形：IRenderTarget 画笔对象的创建/选用/释放全流程。*/
static void TestCtrl_FillRect(IRenderTarget *pRT, const RECT *prc, COLORREF cr)
{
    IBrushS *pBrush = NULL;
    IRenderObj *pOld = NULL;

    if (SOUI_FAILED(IRenderTarget_CreateSolidColorBrush(pRT, cr, &pBrush)) || !pBrush)
        return;

    IRenderTarget_SelectObject(pRT, (IRenderObj *)pBrush, &pOld);
    IRenderTarget_FillRectangle(pRT, prc);
    if (pOld)
        IRenderTarget_SelectObject(pRT, pOld, NULL);
    IBrushS_Release(pBrush);
}

/** WM_PAINT：画底色、左侧强调条、底部进度条和居中文字。*/
static void TestCtrl_OnPaint(TestCtrl *pCtrl, IRenderTarget *pRT)
{
    RECT rc;
    RECT bar;
    RECT progress;
    RECT rcText;
    COLORREF oldColor;

    IWindow_GetClientRect(pCtrl->base, &rc);

    /* 卡片底色 + 左侧 4px 强调条。*/
    TestCtrl_FillRect(pRT, &rc, CTRL_BG);
    bar = rc;
    bar.right = bar.left + 4;
    TestCtrl_FillRect(pRT, &bar, CTRL_ACCENT);

    /* 底部细进度条：随点击次数变化，直观看到自绘刷新。*/
    progress = rc;
    progress.top = rc.bottom - 3;
    progress.right = rc.left + (rc.right - rc.left) * ((pCtrl->nClicks % 10) + 1) / 10;
    TestCtrl_FillRect(pRT, &progress, CTRL_ACCENT);

    /* 1px 描边，让浅色卡片在渐变背景上仍有清晰边界。*/
    {
        IPenS *pPen = NULL;
        IRenderObj *pOldPen = NULL;
        if (SOUI_SUCCEEDED(IRenderTarget_CreatePen(pRT, PS_SOLID, CTRL_ACCENT, 1, &pPen)) && pPen)
        {
            IRenderTarget_SelectObject(pRT, (IRenderObj *)pPen, &pOldPen);
            IRenderTarget_DrawRectangle(pRT, &rc);
            if (pOldPen)
                IRenderTarget_SelectObject(pRT, pOldPen, NULL);
            IPenS_Release(pPen);
        }
    }

    /* 文本：先保存旧颜色，画完恢复，避免影响后续控件。*/
    oldColor = IRenderTarget_GetTextColor(pRT);
    IRenderTarget_SetTextColor(pRT, pCtrl->nClicks ? CTRL_TEXT : CTRL_TEXT_SOFT);
    rcText = rc;
    rcText.left += 12;
    rcText.bottom -= 3;
#ifdef _UNICODE
    IRenderTarget_DrawText(pRT, pCtrl->szText, -1, &rcText,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);
#else
    {
        char szBuf[CTRL_TEXT_MAX * 2];
        WideCharToMultiByte(CP_ACP, 0, pCtrl->szText, -1,
            szBuf, sizeof(szBuf), NULL, NULL);
        IRenderTarget_DrawText(pRT, szBuf, -1, &rcText,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
#endif
    IRenderTarget_SetTextColor(pRT, oldColor);
}

/**
* @brief 自定义窗口过程：SOUI 把原生消息通过 SwndProc 回调出来
*
* Describe 处理四类消息：
*           WM_PAINT          -> 用 IRenderTarget_* 宏自绘
*           WM_LBUTTONDOWN    -> 改变状态并请求重绘
*           UM_GETDESIREDSIZE -> 返回期望尺寸（参与自动布局）
*           WM_NCDESTROY      -> 窗口销毁，释放 C 结构体
*           返回 FALSE 表示其余消息交回默认处理。
*/
static BOOL TestCtrl_SwndProc(IWindow *pWnd, UINT uMsg,
                              WPARAM wParam, LPARAM lParam, LRESULT *lResult)
{
    TestCtrl *pCtrl = GetTestCtrl(pWnd);
    (void)lParam;

    if (uMsg == WM_PAINT)
    {
        IRenderTarget *pRT = (IRenderTarget *)wParam;
        TestCtrl_OnPaint(pCtrl, pRT);
        *lResult = 0;
        return TRUE;
    }
    else if (uMsg == WM_LBUTTONDOWN)
    {
        pCtrl->nClicks++;
        swprintf(pCtrl->szText, CTRL_TEXT_MAX, L"C API  %d clicks", pCtrl->nClicks);
        IWindow_Invalidate(pWnd);
        *lResult = 0;
        return TRUE;
    }
    else if (uMsg == WM_NCDESTROY)
    {
        free(pCtrl);
        return TRUE;
    }
    else if (uMsg == UM_GETDESIREDSIZE)
    {
        SIZE *pRet = (SIZE *)lResult;
        pRet->cx = 230;
        pRet->cy = 56;
        return TRUE;
    }
    return FALSE;
}

/**
* @brief 属性处理器：XML 里的 text="..." 会走到这里。
*
* Describe IStringW 目前不在 capi 宏覆盖范围内，这里保留两处直接虚表调用；
*           其余 SOUI 调用全部使用 capi 宏。
*/
static HRESULT TestCtrl_OnAttr(IObject *pObj, const IStringW *attrName,
                               const IStringW *attrValue, BOOL bLoading)
{
    (void)bLoading;
    if (attrName->lpVtbl->CompareNoCase(attrName, L"text") == 0)
    {
        IWindow *pWnd = (IWindow *)pObj;
        TestCtrl *pCtrl = GetTestCtrl(pWnd);
        wcsncpy(pCtrl->szText, attrValue->lpVtbl->c_str(attrValue), CTRL_TEXT_MAX - 1);
        pCtrl->szText[CTRL_TEXT_MAX - 1] = 0;
        return S_OK;
    }
    return E_INVALIDARG;
}

/** 创建 <testCtrl>：由应用的 CreateObject 回调调用。*/
static IObject *TestCtrl_Create(const IApplication *pApp)
{
    TestCtrl *pCtrl = (TestCtrl *)malloc(sizeof(TestCtrl));
    if (!pCtrl)
        return NULL;

    memset(pCtrl, 0, sizeof(TestCtrl));
    pCtrl->base = (IWindow *)IApplication_CreateObject(pApp, L"window", Window);
    if (!pCtrl->base)
    {
        free(pCtrl);
        return NULL;
    }

    IWindow_SetUserData(pCtrl->base, (ULONG_PTR)pCtrl);
    IWindow_SetSwndProc(pCtrl->base, TestCtrl_SwndProc);
    IWindow_SetAttrHandler(pCtrl->base, TestCtrl_OnAttr);
    wcsncpy(pCtrl->szText, L"C API READY", CTRL_TEXT_MAX - 1);
    return (IObject *)pCtrl->base;
}

/** 应用级 CreateObject 回调：只认识 testCtrl，其余交回 SOUI 默认创建。*/
static IObject *DemoC_CreateObject(const IApplication *pApp, LPCWSTR pszName, SObjectType nType)
{
    (void)nType;
    if (wcscmp(pszName, L"testCtrl") == 0)
        return TestCtrl_Create(pApp);
    return NULL;
}

void DemoCustomCtrl_Register(DemoApp *pApp)
{
    /* 注册后，XML 中 <testCtrl .../> 就会走 TestCtrl_Create。*/
    IApplication_SetCreateObjectCallback(pApp->app, DemoC_CreateObject);
}
