/**
* Copyright (C) 2014-2050
* All rights reserved.
*
* @file       MainDlg_LightButton.cpp
* @brief      发光按钮(SLightButton)页演示实现
*
* Describe    由独立 lightbutton_demo 合并而来,现在是「基础控件」分区下的
*             「发光按钮」内嵌页面(uires/xml/page_lightbutton.xml),不再另开
*             宿主窗口。6 个按钮各代表一种预设效果,点击先选中目标,再由右侧
*             面板按钮改变颜色、报警、形状与遮罩。
*             SLightButton 由 SCtrlsRegister::RegisterCtrls 统一注册,无需手动注册。
*/

#include "stdafx.h"
#include "MainDlg.h"

#define kLogTag "lightbutton"

/**
* @brief      设置 6 个发光按钮的初始预设效果
*
* Describe    页面随主布局一起创建,这里在 OnInitDialog 里直接按名字查找。
*             找不到时静默跳过——运行时点击按钮仍可选中并改效果,不影响演示。
*/
void CMainDlg::InitLightButtonDemo()
{
	SLightButton *p1 = FindChildByName2<SLightButton>(L"lightbutton1");
	SLightButton *p2 = FindChildByName2<SLightButton>(L"lightbutton2");
	SLightButton *p3 = FindChildByName2<SLightButton>(L"lightbutton3");
	SLightButton *p4 = FindChildByName2<SLightButton>(L"lightbutton4");
	SLightButton *p5 = FindChildByName2<SLightButton>(L"lightbutton5");
	SLightButton *p6 = FindChildByName2<SLightButton>(L"lightbutton6");

	if(p1)
	{
		p1->SetLightBlue();
		m_pLightButton = p1;    //默认选中第一个
	}
	if(p2) p2->SetLightRed();
	if(p3) p3->SetLightGreen();
	if(p4)
	{
		p4->SetYellow();
		p4->SetShowRect(TRUE);
	}
	if(p5) p5->SetGray();
	if(p6)
	{
		p6->SetRed();
		p6->StartAlarm();
	}
}

/**
* @brief      点击发光按钮:把它记为后续操作的目标
*/
void CMainDlg::OnLightButtonClick(IEvtArgs *e)
{
	SLightButton *pBtn = sobj_cast<SLightButton>(sobj_cast<SWindow>(e->Sender()));
	if(pBtn)
		m_pLightButton = pBtn;
}

/**
* @brief      控制面板按钮统一分派
*
* Describe    13 个面板按钮的响应都是"对当前选中按钮调用一个方法",按 sender
*             的名字分派可以避免在 EVENT_MAP 里为每个按钮各写一个空壳函数。
*/
void CMainDlg::OnLightButtonCmd(IEvtArgs *e)
{
	SWindow *pSender = sobj_cast<SWindow>(e->Sender());
	if(!pSender || !m_pLightButton)
		return;

	const SStringW &strName = pSender->GetName();
	if(strName == L"btn_green")             m_pLightButton->SetGreen();
	else if(strName == L"btn_red")          m_pLightButton->SetRed();
	else if(strName == L"btn_yellow")       m_pLightButton->SetYellow();
	else if(strName == L"btn_blue")         m_pLightButton->SetBlue();
	else if(strName == L"btn_black")        m_pLightButton->SetBlack();
	else if(strName == L"btn_gray")         m_pLightButton->SetGray();
	else if(strName == L"btn_light_blue")   m_pLightButton->SetLightBlue();
	else if(strName == L"btn_light_red")    m_pLightButton->SetLightRed();
	else if(strName == L"btn_light_green")  m_pLightButton->SetLightGreen();
	else if(strName == L"btn_start_alarm")  m_pLightButton->StartAlarm();
	else if(strName == L"btn_stop_alarm")   m_pLightButton->StopAlarm();
	else if(strName == L"btn_toggle_rect")  m_pLightButton->SetShowRect(!m_pLightButton->GetShowRect());
	else if(strName == L"btn_toggle_overlay") m_pLightButton->SetShowOverlay(!m_pLightButton->GetShowOverlay());
}
