// 宿主窗口里使用 R.name / R.id / R.ID 的骨架。
// 生成头没有 R.ID 时，把所有 R.ID.xxx 换成 R.id.xxx（事件宏与 FindChild 都接受）。

#pragma once

#include <souistd.h>
#include <core/SHostWnd.h>
#include <event/SEventCrack.h>
#include "resource.h"

class CMyDlg : public SHostWnd
{
public:
    CMyDlg() : SHostWnd(UIRES.LAYOUT.dlg_main) {}

    // 构造函数里控件树尚未建立，禁止 FindChild；放到 OnInitDialog。
    LRESULT OnInitDialog(HWND hWnd, LPARAM lParam)
    {
        // 唯一控件：按 ID 找，带类型校验
        m_pBtnOk = FindChildByID2<SButton>(R.id.btn_ok);
        m_pEdit  = FindChildByName2<SEdit>(R.name.edit_username);

        // 运行时才知道 name 的控件
        SEdit *pDynamic = FindChildByName2<SEdit>(m_strDynamicName);
        (void)pDynamic;

        return 0;
    }

    EVENT_MAP_BEGIN()
        // 唯一控件：ID 版（R.id 运行期值 / R.ID 编译期常量）
        EVENT_ID_COMMAND(R.ID.btn_ok, OnBtnOk)
        // 多个同名控件或动态创建的控件：name 版，注意大小写与 XML 一致
        EVENT_NAME_COMMAND(R.name.btn_menu, OnBtnMenu)
        // 自定义事件仍按 ID 匹配
        EVENT_ID_HANDLER(R.id.slider_progress, EventSliderPos::EventID, OnProgress)
    EVENT_MAP_END()

    BEGIN_MSG_MAP_EX(CMyDlg)
        MSG_WM_INITDIALOG(OnInitDialog)
        CHAIN_MSG_MAP(SHostWnd)
    END_MSG_MAP()

private:
    void OnBtnOk()
    {
        // 回调里重新查找比长期持有裸指针更安全
        if (SWindow *p = FindChildByID(R.id.btn_ok))
            p->SetVisible(FALSE);
    }

    void OnBtnMenu() {}
    void OnProgress(IEvtArgs *pEvt) { (void)pEvt; }

private:
    SButton *m_pBtnOk;
    SEdit   *m_pEdit;
    SStringW m_strDynamicName;
};
