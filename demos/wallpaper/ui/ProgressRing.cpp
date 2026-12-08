#include "stdafx.h"
#include "ProgressRing.h"

SNSBEGIN

CWallpaperRing::CWallpaperRing(void)
    : m_crSpin(RGBA(255, 255, 255, 210))
    , m_fAngle(0.f)
    , m_bSpinEnabled(false)
    , m_bSpinning(false)
{
}

CWallpaperRing::~CWallpaperRing(void)
{
}

void CWallpaperRing::startSpin()
{
    if (m_bSpinning || !GetContainer())
        return;
    GetContainer()->RegisterTimelineHandler(this);
    m_bSpinning = true;
}

void CWallpaperRing::stopSpin()
{
    if (!m_bSpinning || !GetContainer())
        return;
    GetContainer()->UnregisterTimelineHandler(this);
    m_bSpinning = false;
}

void CWallpaperRing::SetSpinEnabled(bool bEnable)
{
    if (m_bSpinEnabled == bEnable)
        return;
    m_bSpinEnabled = bEnable;
    updateSpin();
}

void CWallpaperRing::updateSpin()
{
    if (m_bSpinEnabled && IsVisible(TRUE))
        startSpin();
    else
        stopSpin();
}

void CWallpaperRing::OnNextFrame()
{
    SProgress::OnNextFrame();
    if (!m_bSpinning)
        return;
    m_fAngle += 14.f;
    if (m_fAngle >= 360.f)
        m_fAngle -= 360.f;
    Invalidate();
}

void CWallpaperRing::OnShowWindow(BOOL bShow, UINT nStatus)
{
    __baseCls::OnShowWindow(bShow, nStatus);
    updateSpin();
}

void CWallpaperRing::OnDestroy()
{
    stopSpin();
    __baseCls::OnDestroy();
}

void CWallpaperRing::OnPaint(IRenderTarget *pRT)
{
    // 基类画背景环、真实百分比弧和文本。
    SProgressRing::OnPaint(pRT);

    if (!IsVisible(TRUE))
        return;

    CRect rcClient = GetClientRect();
    int nAdj = (rcClient.Width() - rcClient.Height()) / 2;
    if (nAdj > 0)
        rcClient.DeflateRect(nAdj, 0);
    else
        rcClient.DeflateRect(0, nAdj);
    int radius = rcClient.Width() / 2;
    int arcWid = (int)(radius * m_fArcRate);
    if (radius <= 1 || arcWid <= 0)
        return;

    CRect rcArc = rcClient;
    rcArc.DeflateRect(arcWid / 2, arcWid / 2);

    SAutoRefPtr<IPenS> pen, oldPen;
    pRT->CreatePen(PS_SOLID | PS_GEOMETRIC | PS_ENDCAP_FLAT, m_crSpin, arcWid / 2, &pen);
    pRT->SelectObject(pen, (IRenderObj **)&oldPen);
    pRT->DrawArc(&rcArc, m_fAngle, m_fAngle + 42.f, false);
    pRT->SelectObject(oldPen, NULL);
}

SNSEND
