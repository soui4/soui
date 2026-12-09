#include "stdafx.h"
#include "MyDialog.h"

LRESULT CMyDialog::OnInitDialog(HWND hWnd, LPARAM lParam)
{
    // 控件树此时才建好，查找子控件放在这里，不要放构造函数
    SWindow *pTitle = FindChildByName(L"txt_title");
    if (pTitle)
        pTitle->SetWindowText(_T("示例窗口"));

    SStringW str = GETSTRING(R.string.app_name);
    SWindow *pName = FindChildByID(R.id.txt_name);
    if (pName)
        pName->SetWindowText(S_CW2T(str));

    return 0;
}

void CMyDialog::OnClose(void)
{
    DestroyWindow();
}

void CMyDialog::OnDestroy(void)
{
    // 按初始化逆序释放资源：适配器、new 出来的 ItemData、手动 new 的绑定器等
    SetMsgHandled(FALSE);   // 让 SHostWnd 继续默认处理
}

void CMyDialog::OnBtnOk(void)
{
    // EVENT_NAME_COMMAND 的处理函数无参数
}

void CMyDialog::OnBtnCancel(void)
{
    DestroyWindow();
}

void CMyDialog::OnValueChanged(IEvtArgs *pEvt)
{
    // EVENT_NAME_HANDLER 的处理函数收 IEvtArgs*
    EventMyCtrlValueChanged *pMyEvt = (EventMyCtrlValueChanged *)pEvt;
    float v = pMyEvt->value;
    (void)v;
}
