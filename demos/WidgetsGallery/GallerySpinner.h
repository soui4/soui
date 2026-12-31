#pragma once

#include <core/SWnd.h>
#include <interface/STimelineHandler-i.h>

SNSBEGIN

// Demo-local code-drawn spinner. It deliberately owns no image resource: the
// track ring and rotating accent arc are painted directly with the active
// theme's color tokens every frame.
class GallerySpinner
    : public SWindow
    , public ITimelineHandler {
    DEF_SOBJECT(SWindow, L"animateimg")

  public:
    GallerySpinner()
        : m_crTrack(RGBA(0x3A, 0x3A, 0x3A, 0xFF))
        , m_crAccent(RGBA(0x60, 0xCD, 0xFF, 0xFF))
        , m_nPeriod(1000)
        , m_dwStart(0)
        , m_bSpinning(FALSE)
    {
        m_msgTransparent = MSGTRANSPARENT_TRANSPARENT;
    }

    SOUI_ATTRS_BEGIN()
        ATTR_COLOR(L"colorTrack", m_crTrack, TRUE)
        ATTR_COLOR(L"colorAccent", m_crAccent, TRUE)
        ATTR_INT(L"period", m_nPeriod, FALSE)
    SOUI_ATTRS_END()

  protected:
    STDMETHOD_(void, OnNextFrame)(THIS_) OVERRIDE
    {
        if (m_bSpinning)
            Invalidate();
    }

    void OnShowWindow(BOOL bShow, UINT nStatus)
    {
        SWindow::OnShowWindow(bShow, nStatus);
        if (bShow)
            StartSpin();
        else
            StopSpin();
    }

    void OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer) OVERRIDE
    {
        if (pOldContainer && m_bSpinning)
            pOldContainer->UnregisterTimelineHandler(this);
        SWindow::OnContainerChanged(pOldContainer, pNewContainer);
        if (pNewContainer && m_bSpinning)
            pNewContainer->RegisterTimelineHandler(this);
    }

    void OnDestroy()
    {
        StopSpin();
        SWindow::OnDestroy();
    }

    void OnPaint(IRenderTarget *pRT)
    {
        CRect rc = GetClientRect();
        const int side = smin(rc.Width(), rc.Height());
        if (side <= 0)
            return;
        const CPoint center = rc.CenterPoint();
        const int radius = MulDiv(side, 8, 24);
        int thickness = MulDiv(side, 2, 24);
        if (radius <= 0 || thickness <= 0)
            return;
        if (thickness < 1)
            thickness = 1;
        const CRect arcRect(center.x - radius, center.y - radius, center.x + radius, center.y + radius);

        SAutoRefPtr<IPenS> trackPen, accentPen, oldPen;
        pRT->CreatePen(PS_SOLID | PS_GEOMETRIC | PS_ENDCAP_ROUND, m_crTrack, thickness, &trackPen);
        pRT->CreatePen(PS_SOLID | PS_GEOMETRIC | PS_ENDCAP_ROUND, m_crAccent, thickness, &accentPen);
        pRT->SelectObject(trackPen, (IRenderObj **)&oldPen);
        pRT->DrawEllipse(&arcRect);

        const int period = m_nPeriod > 0 ? m_nPeriod : 1000;
        const DWORD elapsed = GetTickCount() - m_dwStart;
        const float angle = static_cast<float>(elapsed % period) * 360.0f / period;
        pRT->SelectObject(accentPen, NULL);
        pRT->DrawArc(&arcRect, angle - 90.0f, 270.0f, FALSE);
        pRT->SelectObject(oldPen, NULL);
    }

    void StartSpin()
    {
        m_dwStart = GetTickCount();
        m_bSpinning = TRUE;
        if (GetContainer())
            GetContainer()->RegisterTimelineHandler(this);
    }

    void StopSpin()
    {
        m_bSpinning = FALSE;
        if (GetContainer())
            GetContainer()->UnregisterTimelineHandler(this);
    }

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
        MSG_WM_SHOWWINDOW(OnShowWindow)
        MSG_WM_DESTROY(OnDestroy)
    SOUI_MSG_MAP_END()

    COLORREF m_crTrack;
    COLORREF m_crAccent;
    int m_nPeriod;
    DWORD m_dwStart;
    BOOL m_bSpinning;
};

SNSEND
