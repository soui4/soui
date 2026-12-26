#include "stdafx.h"
#include "SRatingBar.h"

SNSBEGIN

SRatingBar::SRatingBar(void)
    : m_pStar(NULL)
    , m_nStars(5)
    , m_fValue(0.0f)
{
}

SRatingBar::~SRatingBar(void)
{
}

void SRatingBar::OnPaint(IRenderTarget *pRT)
{
    CRect rcClient = GetClientRect();
    if (!m_pStar || m_nStars <= 0)
        return;

    // Draw square star cells centered in the client rect so a non-square
    // control size does not stretch the stars.
    int nCell = smin(rcClient.Width() / m_nStars, rcClient.Height());
    if (nCell <= 0)
        return;
    int nStarsWid = nCell * m_nStars;
    int nLeft = rcClient.left + (rcClient.Width() - nStarsWid) / 2;
    int nTop = rcClient.top + (rcClient.Height() - nCell) / 2;
    CRect rcStars(nLeft, nTop, nLeft + nStarsWid, nTop + nCell);
    int nWid = (int)(rcStars.Width() * m_fValue / m_nStars);
    CRect rcFore = rcStars;
    rcFore.right = rcFore.left + nWid;
    pRT->PushClipRect(rcFore, RGN_AND);
    DrawStars(pRT, rcStars, TRUE);
    pRT->PopClip();
    CRect rcBack = rcStars;
    rcBack.left = rcFore.right;
    pRT->PushClipRect(rcBack, RGN_AND);
    DrawStars(pRT, rcStars, FALSE);
    pRT->PopClip();
}

SIZE SRatingBar::MeasureContent(int wid, int hei)
{
    if (!m_pStar)
        return CSize(16, 16);
    CSize szStar = m_pStar->GetSkinSize();
    szStar.cx *= m_nStars;
    return szStar;
}

void SRatingBar::DrawStars(IRenderTarget *pRT, CRect rc, BOOL bForeground)
{
    if (!m_pStar)
        return;

    CSize szStar = rc.Size();
    szStar.cx /= m_nStars;
    CRect rcStar(rc.TopLeft(), szStar);

    for (int i = 0; i < m_nStars; i++)
    {
        m_pStar->DrawByIndex(pRT, rcStar, bForeground ? 0 : 1);
        rcStar.OffsetRect(szStar.cx, 0);
    }
}

void SRatingBar::SetValue(float fValue)
{
    m_fValue = fValue;
    if (m_fValue > (float)m_nStars)
        m_fValue = (float)m_nStars;
    Invalidate();
}

SNSEND
