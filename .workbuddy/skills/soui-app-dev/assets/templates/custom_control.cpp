#include "stdafx.h"
#include "SMyCtrl.h"

SNSBEGIN

SMyCtrl::SMyCtrl(void)
    : m_crText(0xFF000000)
    , m_min(0.0f)
    , m_max(100.0f)
    , m_value(0.0f)
{
    // 自定义事件必须注册，否则 FireEvent 不会分发
    GetEventSet()->addEvent(EVENTID(EventMyCtrlValueChanged));
}

SMyCtrl::~SMyCtrl(void)
{
}

float SMyCtrl::GetValue() const
{
    return m_value;
}

void SMyCtrl::SetValue(float v)
{
    if (m_value == v)
        return;
    m_value = v;
    EventMyCtrlValueChanged evt(this);
    evt.value = v;
    FireEvent(evt);
    Invalidate();
}

void SMyCtrl::OnPaint(IRenderTarget *pRT)
{
    CRect rcClient;
    GetClientRect(&rcClient);

    // 用 IRenderTarget 绘制，兼容 Skia/GDI 两种后端，不要直接用 HDC
    pRT->FillRect(&rcClient, m_crText);
    if (!m_strText.IsEmpty())
    {
        pRT->DrawText(m_strText, -1, &rcClient, DT_CENTER | DT_VCENTER | DT_SINGLELINE, 0);
    }
}

void SMyCtrl::OnLButtonDown(UINT nFlags, CPoint pt)
{
    // 点击时按位置更新值（示例逻辑，按实际需求改写）
    CRect rcClient;
    GetClientRect(&rcClient);
    if (rcClient.Width() > 0)
    {
        float ratio = (float)(pt.x - rcClient.left) / (float)rcClient.Width();
        SetValue(m_min + ratio * (m_max - m_min));
    }
    __super::OnLButtonDown(nFlags, pt);
}

SNSEND
