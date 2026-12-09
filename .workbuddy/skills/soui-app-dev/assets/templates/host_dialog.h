#ifndef __MYDIALOG_H__
#define __MYDIALOG_H__

#include <core/SHostWnd.h>

// 非模式窗口从 SHostWnd 派生，模式窗口从 SHostDialog 派生。
// 布局资源名来自 uiresbuilder 生成的 UIRES.LAYOUT，也可直接传 XML 路径。
class CMyDialog : public SHostWnd
{
  public:
    CMyDialog(void) : SHostWnd(UIRES.LAYOUT.mydlg)
    {
    }

  protected:
    LRESULT OnInitDialog(HWND hWnd, LPARAM lParam);
    void OnClose(void);
    void OnDestroy(void);

    // UI 控件事件映射表：处理按钮点击、自定义事件
    EVENT_MAP_BEGIN()
        EVENT_NAME_COMMAND(L"btn_ok", OnBtnOk)
        EVENT_NAME_COMMAND(L"btn_cancel", OnBtnCancel)
        EVENT_NAME_HANDLER(L"myctrl1", EventMyCtrlValueChanged::EventID, OnValueChanged)
    EVENT_MAP_END2(SHostWnd)

    // 宿主消息映射表：处理原生窗口消息
    BEGIN_MSG_MAP_EX(CMyDialog)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        MSG_WM_DESTROY(OnDestroy)
        CHAIN_MSG_MAP(SHostWnd)
        REFLECT_NOTIFICATIONS_EX()
    END_MSG_MAP()

  private:
    void OnBtnOk(void);
    void OnBtnCancel(void);
    void OnValueChanged(IEvtArgs *pEvt);
};

#endif // __MYDIALOG_H__
