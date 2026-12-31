///////////////////////////////////////////////////////////////////////
/** File Name: SPanel.h */
///////////////////////////////////////////////////////////////////////
#include "souistd.h"
#include "core/SPanel.h"

#define DEF_UPDATEINTERVAL 0

/** 高精度滚动标记：WM_MOUSEWHEEL 的 wParam 低位（MK_* 掩码）带这一位时，
 *  delta 的单位是像素而不是行。触控板 / Magic Mouse 这类设备一次手势会连发
 *  几十个事件，只有按像素滚才能和系统其它滚动区域手感一致。
 *  由平台后端（当前是 macOS 的 scrollWheel）设置，Windows 后端不带这一位，
 *  行为完全不变。 */
#ifndef MK_PRECISE_SCROLL
#define MK_PRECISE_SCROLL 0x0100
#endif

SNSBEGIN

namespace
{
/**
 * @brief Cubic Bezier timing curve with implicit endpoints (0,0) and (1,1).
 */
class SCubicBezierInterpolator : public SInterpolatorBase {
  public:
    SCubicBezierInterpolator(float x1, float y1, float x2, float y2)
        : m_fX1(x1)
        , m_fY1(y1)
        , m_fX2(x2)
        , m_fY2(y2)
    {
    }

    STDMETHOD_(float, getInterpolation)(THIS_ float input) SCONST OVERRIDE
    {
        if (input <= 0.0f)
            return 0.0f;
        if (input >= 1.0f)
            return 1.0f;
        float fLower = 0.0f;
        float fUpper = 1.0f;
        for (int i = 0; i < 24; ++i)
        {
            float fT = (fLower + fUpper) * 0.5f;
            float fU = 1.0f - fT;
            float fX = 3.0f * fU * fU * fT * m_fX1 + 3.0f * fU * fT * fT * m_fX2 + fT * fT * fT;
            if (fX < input)
                fLower = fT;
            else
                fUpper = fT;
        }
        float fT = (fLower + fUpper) * 0.5f;
        float fU = 1.0f - fT;
        return 3.0f * fU * fU * fT * m_fY1 + 3.0f * fU * fT * fT * m_fY2 + fT * fT * fT;
    }

  private:
    float m_fX1;
    float m_fY1;
    float m_fX2;
    float m_fY2;
};
} // namespace

CRect SPanel::GetScrollBarRect(BOOL bVert) const
{
    CRect rcSb;
    if (!HasScrollBar(bVert))
        return rcSb;

    SWindow::GetClientRect(&rcSb);

    if (bVert)
    {
        rcSb.left = rcSb.right - GetSbWidth();
    }
    else
    {
        rcSb.top = rcSb.bottom - GetSbWidth();
    }
    if (HasScrollBar(!bVert))
    {
        if (bVert)
        {
            rcSb.bottom -= GetSbWidth();
        }
        else
        {
            rcSb.right -= GetSbWidth();
        }
    }

    if (bVert)
    {
        rcSb.top += m_nSbTop.toPixelSize(GetScale());
        rcSb.bottom -= m_nSbBottom.toPixelSize(GetScale());
    }
    else
    {
        rcSb.left += m_nSbLeft.toPixelSize(GetScale());
        rcSb.right -= m_nSbRight.toPixelSize(GetScale());
    }
    return rcSb;
}

ISkinObj *SPanel::GetScrollBarSkin(BOOL bVert) const
{
    return m_pSkinSb;
}

const SCROLLINFO *SPanel::GetScrollBarInfo(BOOL bVert) const
{
    return bVert ? (&m_siVer) : (&m_siHoz);
}

int SPanel::GetScrollBarArrowSize(BOOL bVert) const
{
    if (m_nSbArrowSize.isValid())
        return m_nSbArrowSize.toPixelSize(GetScale());
    if (!m_pSkinSb || !m_pSkinSb->HasArrow())
        return 0;
    return m_pSkinSb->GetIdealSize();
}

void SPanel::OnScrollUpdatePart(BOOL bVert, int iPart)
{
    SScrollBarHandler &sbHandler = bVert ? m_sbVert : m_sbHorz;
    if (iPart == -1)
    {
        CRect rc = GetScrollBarRect(bVert);
        InvalidateRect(&rc);
    }
    else if (iPart == SB_THUMBTRACK)
    {
        CRect rcRail = sbHandler.GetPartRect(SScrollBarHandler::kSbRail);
        InvalidateRect(&rcRail);
    }
    else if (iPart == SB_PAGEDOWN || iPart == SB_PAGEUP)
    {
        CRect rc = sbHandler.GetPartRect(iPart);
        InvalidateRect(&rc);
    }
    else
    {
        CRect rc = sbHandler.GetPartRect(iPart);
        InvalidateRect(&rc);
    }
}

ISwndContainer *SPanel::GetScrollBarContainer()
{
    return GetContainer();
}

void SPanel::OnScrollUpdateThumbTrack(BOOL bVert, int nPos)
{
    StopWheelAnimation();
    SScrollBarHandler &sbHandler = bVert ? m_sbVert : m_sbHorz;
    SCROLLINFO &si = bVert ? m_siVer : m_siHoz;
    CRect rcOldThumb = sbHandler.GetPartRect(SB_THUMBTRACK);
    si.nTrackPos = nPos;
    CRect rcThumb = sbHandler.GetPartRect(SB_THUMBTRACK);
    CRect rcUnion;
    rcUnion.UnionRect(rcOldThumb, rcThumb);
    InvalidateRect(&rcUnion);
    OnScroll(bVert, SB_THUMBTRACK, nPos);
}

void SPanel::OnScrollCommand(BOOL bVert, int iCmd, int nPos)
{
    SASSERT(iCmd != SB_THUMBTRACK);
    OnScroll(bVert, iCmd, nPos);
}

void SPanel::OnScrollSetTimer(BOOL bVert, char id, UINT uElapse)
{
    SetTimer(id, uElapse);
}

void SPanel::OnScrollKillTimer(BOOL bVert, char id)
{
    KillTimer(id);
}

const IInterpolator *SPanel::GetScrollInterpolator() const
{
    if (m_fadeFrames > 0 && !m_fadeInterpolator)
    {
        m_fadeInterpolator.Attach(CREATEINTERPOLATOR(L"Accelerate"));
    }
    return m_fadeInterpolator;
}

int SPanel::GetScrollFadeFrames() const
{
    return m_fadeFrames;
}

BYTE SPanel::GetScrollThumbTrackMinAlpha() const
{
    return m_bySbThumbTrackMinAlpha;
}

SPanel::SPanel()
    : m_dragSb(SSB_NULL)
    , m_hitSb(SSB_NULL)
    , m_wBarVisible(0)
    , m_wBarEnable(SSB_BOTH)
    , m_dwUpdateTime(0)
    , m_dwUpdateInterval(DEF_UPDATEINTERVAL)
    , m_nScrollSpeed(40)
    , m_bSmoothScroll(FALSE)
    , m_nWheelLines(5)
    , m_fWheelTargetV(0.0f)
    , m_fWheelTargetH(0.0f)
    , m_zDelta(0)
    , m_sbVert(this, true)
    , m_sbHorz(this, false)
    , m_fadeFrames(0)
    , m_bySbThumbTrackMinAlpha(128)
    , m_gesture(this)
    , m_bDragPending(FALSE)
    , m_bDragScrolling(FALSE)
    , m_bItemDragScrollEnabled(TRUE)
    , m_dwGestureFlags(0)
    , m_bGestureFling(FALSE)
    , m_fFlingVStartPos(0.0f)
    , m_fFlingVTargetPos(0.0f)
    , m_fFlingHStartPos(0.0f)
    , m_fFlingHTargetPos(0.0f)
    , m_bRubberBandActive(FALSE)
    , m_bBandEnable(FALSE)
    , m_pSkinBand(GETBUILTINSKIN(SKIN_SYS_SELBAND))
    , m_bBandAdd(FALSE)
    , m_nBandScrollV(0)
    , m_nBandScrollH(0)
    , m_bBandTimerOn(FALSE)
{
    m_nSbWid.setInvalid();
    m_nSbArrowSize.setInvalid();

    ISkinObj *pSkin = GETBUILTINSKIN(SKIN_SYS_SCROLLBAR);
    if (pSkin && pSkin->IsClass(SSkinScrollbar::GetClassName()))
        m_pSkinSb = (SSkinScrollbar *)pSkin;

    memset(&m_siHoz, 0, sizeof(SCROLLINFO));
    memset(&m_siVer, 0, sizeof(SCROLLINFO));
    m_siHoz.nTrackPos = (DWORD)-1;
    m_siVer.nTrackPos = (DWORD)-1;
}

BOOL SPanel::ShowScrollBar(int wBar, BOOL bShow)
{
    if (bShow)
        m_wBarVisible |= wBar;
    else
        m_wBarVisible &= ~wBar;
    SSendMessage(WM_NCCALCSIZE);
    Invalidate();
    return TRUE;
}

BOOL SPanel::EnableScrollBar(int wBar, BOOL bEnable)
{
    if (bEnable)
        m_wBarEnable |= wBar;
    else
        m_wBarEnable &= ~wBar;
    if (wBar & SSB_VERT)
    {
        CRect rcSb = GetScrollBarRect(TRUE);
        InvalidateRect(rcSb);
    }
    if (wBar & SSB_HORZ)
    {
        CRect rcSb = GetScrollBarRect(FALSE);
        InvalidateRect(rcSb);
    }
    return TRUE;
}

BOOL SPanel::IsScrollBarEnable(BOOL bVertical) const
{
    return m_wBarEnable & (bVertical ? SSB_VERT : SSB_HORZ);
}

void SPanel::SetScrollInfo(SCROLLINFO si, BOOL bVertical)
{
    SCROLLINFO *psi = bVertical ? (&m_siVer) : (&m_siHoz);
    if (si.fMask & SIF_RANGE)
    {
        psi->nMin = si.nMin;
        psi->nMax = si.nMax;
    }
    if (si.fMask & SIF_PAGE)
        psi->nPage = si.nPage;
    if (si.fMask & SIF_POS)
        psi->nPos = si.nPos;
    if (si.fMask & SIF_TRACKPOS)
        psi->nTrackPos = si.nTrackPos;
    if (si.nPage == 0)
        psi->nPos = 0;
    else
    {
        if (psi->nPos > (psi->nMax - (int)psi->nPage + 1))
            psi->nPos = (psi->nMax - psi->nPage + 1);
        if (psi->nPos < psi->nMin)
            psi->nPos = psi->nMin;
    }
}

BOOL SPanel::SetScrollPos(BOOL bVertical, int nNewPos, BOOL bRedraw)
{
    StopWheelAnimation();
    SCROLLINFO *psi = bVertical ? (&m_siVer) : (&m_siHoz);

    // make sure nNewPos is valid.
    if (nNewPos < psi->nMin)
        nNewPos = psi->nMin;
    if (nNewPos > psi->nMax - (int)psi->nPage + 1)
        nNewPos = psi->nMax - psi->nPage + 1;

    LockUpdate();
    BOOL bRet = OnScroll(bVertical, SB_THUMBPOSITION, nNewPos);
    UnlockUpdate();
    if (bRet)
    {
        if (bRedraw)
        {
            CRect rcSb = GetScrollBarRect(!!bVertical);
            InvalidateRect(rcSb);
        }
        Invalidate();
    }
    return bRet;
}

int SPanel::GetScrollPos(BOOL bVertical) const
{
    const SCROLLINFO &si = bVertical ? m_siVer : m_siHoz;
    return si.nTrackPos != -1 ? si.nTrackPos : si.nPos;
}

BOOL SPanel::SetScrollRange(BOOL bVertical, int nMinPos, int nMaxPos, BOOL bRedraw)
{
    SCROLLINFO *psi = bVertical ? (&m_siVer) : (&m_siHoz);

    bRedraw = bRedraw || psi->nMin != nMinPos || psi->nMax != nMaxPos;
    psi->nMin = nMinPos;
    psi->nMax = nMaxPos;

    if (psi->nPos < psi->nMin)
        psi->nPos = psi->nMin;
    if (psi->nPos > psi->nMax - (int)psi->nPage + 1)
        psi->nPos = psi->nMax - psi->nPage + 1;

    if (bRedraw)
    {
        CRect rcSb = GetScrollBarRect(!!bVertical);
        InvalidateRect(rcSb);
    }
    return TRUE;
}

BOOL SPanel::GetScrollRange(BOOL bVertical, LPINT lpMinPos, LPINT lpMaxPos) const
{
    const SCROLLINFO *psi = bVertical ? (&m_siVer) : (&m_siHoz);
    if (lpMaxPos)
        *lpMaxPos = psi->nMax;
    if (lpMinPos)
        *lpMinPos = psi->nMin;
    return TRUE;
}

BOOL SPanel::HasScrollBar(BOOL bVertical) const
{
    return m_wBarVisible & (bVertical ? SSB_VERT : SSB_HORZ);
}

BOOL SPanel::ScrollToPos(BOOL bVertical, int nPos)
{
    return OnScroll(bVertical, SB_THUMBTRACK, nPos);
}

void SPanel::NotifyScrollBarActivity(BOOL bVertical)
{
    if (bVertical)
        m_sbVert.OnMouseWheel();
    else
        m_sbHorz.OnMouseWheel();
}

void SPanel::OnDestroy()
{
    ClearDragState();
    m_sbHorz.OnDestroy();
    m_sbVert.OnDestroy();
    SWindow::OnDestroy();
}

void SPanel::OnNcPaint(IRenderTarget *pRT)
{
    __baseCls::OnNcPaint(pRT);
    if(!m_pSkinSb)
        return;
    CRect rcDest;
    // Draw the scroll bar
    if (HasScrollBar(TRUE))
    {
        m_sbVert.OnDraw(pRT, SB_LINEUP);
        m_sbVert.OnDraw(pRT, SScrollBarHandler::kSbRail);
        m_sbVert.OnDraw(pRT, SB_THUMBTRACK);
        m_sbVert.OnDraw(pRT, SB_LINEDOWN);
    }
    if (HasScrollBar(FALSE))
    {
        m_sbHorz.OnDraw(pRT, SB_LINEUP);
        m_sbHorz.OnDraw(pRT, SScrollBarHandler::kSbRail);
        m_sbHorz.OnDraw(pRT, SB_THUMBTRACK);
        m_sbHorz.OnDraw(pRT, SB_LINEDOWN);
    }

    if (HasScrollBar(TRUE) && HasScrollBar(FALSE))
    {
        CRect rcDest;
        __baseCls::GetClientRect(&rcDest);
        rcDest.left = rcDest.right - GetSbWidth();
        rcDest.top = rcDest.bottom - GetSbWidth();
        m_pSkinSb->DrawByState(pRT, rcDest, SB_CORNOR);
    }
}

void SPanel::GetClientRect(LPRECT pRect) const
{
    *pRect = m_rcClient;
}

CRect SPanel::GetClientRect() const
{
    return m_rcClient;
}

void SPanel::OffsetWindow(int dx, int dy)
{
    __baseCls::OffsetWindow(dx, dy);
    m_rcClient.OffsetRect(dx, dy);
}

UINT SPanel::OnNcHitTest(const CPoint &pt)
{
    if (m_dragSb == SSB_VERT)
        return HTVSCROLL;
    else if (m_dragSb == SSB_HORZ)
        return HTHSCROLL;
    else
    {
        if (HasScrollBar(TRUE) && GetScrollBarRect(TRUE).PtInRect(pt))
            return HTVSCROLL;
        else if (HasScrollBar(FALSE) && GetScrollBarRect(FALSE).PtInRect(pt))
            return HTHSCROLL;
        else
            return __baseCls::OnNcHitTest(pt);
    }
}

void SPanel::OnNcLButtonDown(UINT nFlags, CPoint point)
{
    // A press on the scrollbar must take over from an in-flight fling. The
    // animator writes m_si*.nPos on every frame while thumb tracking writes
    // SCROLLINFO::nTrackPos; leaving it running makes the thumb and the content
    // diverge during the drag and keeps the content moving after the mouse is
    // released. HandleMouseDrag() already cancels fling on client presses, so
    // the NC (scrollbar) path needs the same treatment.
    StopFlingAnimation();
    StopWheelAnimation();
    CancelDragGesture();

    if (GetContainer())
    {
        SWND hFocus = GetContainer()->GetFocus();
        if (hFocus && hFocus != GetSwnd())
            GetContainer()->OnSetSwndFocus(0);
    }

    SetCapture();
    if (m_sbVert.OnMouseDown(point))
        m_dragSb = SSB_VERT;
    else if (m_sbHorz.OnMouseDown(point))
        m_dragSb = SSB_HORZ;
    else
        m_dragSb = SSB_NULL;
}

void SPanel::OnNcLButtonUp(UINT nFlags, CPoint pt)
{
    if (m_dragSb != SSB_NULL)
    {
        SScrollBarHandler &sbHandler = m_dragSb == SSB_VERT ? m_sbVert : m_sbHorz;
        sbHandler.OnMouseUp(pt);
        m_dragSb = SSB_NULL;
        OnNcMouseMove(nFlags, pt);
    }
    ReleaseCapture();
}

void SPanel::OnNcMouseMove(UINT nFlags, CPoint point)
{
    if (m_dragSb != SSB_NULL)
    {
        SScrollBarHandler &sbHandler = m_dragSb == SSB_VERT ? m_sbVert : m_sbHorz;
        CRect rcSb = GetScrollBarRect(m_dragSb == SSB_VERT);
        BOOL bInSbNew = rcSb.PtInRect(point);
        BOOL bInSbOld = sbHandler.GetHitPart() != -1;
        if (bInSbNew != bInSbOld)
        {
            if (bInSbOld)
                sbHandler.OnMouseLeave();
            else
                sbHandler.OnMouseHover(point);
        }
        sbHandler.OnMouseMove(point);

        m_hitSb = bInSbNew ? m_dragSb : SSB_NULL;
    }
    else
    {
        if (m_sbVert.HitTest(point) != -1)
        {
            if (m_hitSb == SSB_NULL)
                m_sbVert.OnMouseHover(point);
            else
                m_sbVert.OnMouseMove(point);
            m_hitSb = SSB_VERT;
        }
        else if (m_sbHorz.HitTest(point) != -1)
        {
            if (m_hitSb == SSB_NULL)
                m_sbHorz.OnMouseHover(point);
            else
                m_sbHorz.OnMouseMove(point);
            m_hitSb = SSB_HORZ;
        }
        else
        {
            if (m_hitSb != SSB_NULL)
            {
                SScrollBarHandler &sbHandler = m_hitSb == SSB_VERT ? m_sbVert : m_sbHorz;
                sbHandler.OnMouseLeave();
            }
            m_hitSb = SSB_NULL;
        }
    }
}

void SPanel::OnNcMouseLeave()
{
    if (m_dragSb != SSB_NULL)
    {
        if (m_hitSb == m_dragSb)
        {
            SScrollBarHandler &sbHandler = m_dragSb == SSB_VERT ? m_sbVert : m_sbHorz;
            sbHandler.OnMouseLeave();
            m_hitSb = SSB_NULL;
        }
    }
    else if (m_hitSb != SSB_NULL)
    {
        SScrollBarHandler &sbHandler = m_hitSb == SSB_VERT ? m_sbVert : m_sbHorz;
        sbHandler.OnMouseLeave();
        m_hitSb = SSB_NULL;
    }
}

/** This message is sent when the scroll bar is shown or hidden */
LRESULT SPanel::OnNcCalcSize(BOOL bCalcValidRects, LPARAM lParam)
{
    SWindow::GetClientRect(&m_rcClient);

    if (HasScrollBar(TRUE))
        m_rcClient.right -= GetSbWidth();
    if (HasScrollBar(FALSE))
        m_rcClient.bottom -= GetSbWidth();
    InvalidateRect(NULL);
    return 0;
}

BOOL SPanel::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
    // Scrolling while a rubber band is active would desynchronize the band
    // rectangle from the content it covers; swallow the wheel until mouse up.
    if (m_bRubberBandActive)
        return TRUE;

    BOOL bVertScroll = HasScrollBar(TRUE);
    BOOL bPrecise = (nFlags & MK_PRECISE_SCROLL) != 0;
    // 只把 MK_* 的真实按键状态继续往下传，精确滚动的标记位不能混进鼠标消息。
    UINT nMods = nFlags & ~MK_PRECISE_SCROLL;

    // 一次滚轮事件必须合并成"一次"位置变更。
    // 每调用一次 OnScroll，SScrollView 就要按新 origin 重排内容：内容真的变了
    // （切页、加控件）时这是一次全量 measure + layout，设置界面 460 个窗口、
    // 130 多个文本，单次就是几十毫秒；把事件拆成 N 行循环等于一个事件做 N 次。
    // 这里先算出总位移，再一次性提交 —— 稳态下走的是纯平移（见
    // SScrollView::OnViewOriginChanged），单次只有几十微秒。
    int nPixels = 0; // 本次事件请求的位移（滚动位置单位，正=向下）
    // WM_MOUSEWHEEL 的 delta 表示滚动方向：正=向上滚，对应滚动位置减小。
    // 旧代码用 SB_LINEUP/SB_LINEDOWN 表达这一语义，合并成一次位置变更后
    // 必须保留这个负号，否则所有平台（Windows/Linux/macOS/...）方向都会反过来。
    if (bPrecise)
    { // 高精度设备：delta 已经是像素
        nPixels = -zDelta;
    }
    else
    { // 传统滚轮：delta 是 WHEEL_DELTA(120) 的倍数，一行 = GetScrollLineSize() 像素
        m_zDelta += zDelta;
        int nLines = m_zDelta / WHEEL_DELTA;
        m_zDelta %= WHEEL_DELTA;
        if (nLines != 0)
        {
            int nLineSize = GetScrollLineSize(bVertScroll);
            if (nLineSize <= 0)
                nLineSize = 1;
            int nLinesPerNotch = 1;
            if (m_bSmoothScroll && m_nWheelLines > 0)
                nLinesPerNotch = m_nWheelLines;
            nPixels = -nLines * nLineSize * nLinesPerNotch;
        }
    }

    BOOL bConsumed = FALSE;
    if (nPixels != 0)
    {
        SCROLLINFO *psi = bVertScroll ? (&m_siVer) : (&m_siHoz);
        int nOldPos = psi->nPos;
        int nLeft = 0;
        if (m_bSmoothScroll && !bPrecise)
        {
            StopFlingAnimation();
            nOldPos = psi->nPos;
            SFloatAnimator *pWheelAnimator = bVertScroll ? m_pWheelAnimatorV : m_pWheelAnimatorH;
            float fOldTarget = bVertScroll ? m_fWheelTargetV : m_fWheelTargetH;
            int nTargetBase = pWheelAnimator ? (int)floorf(fOldTarget + 0.5f) : nOldPos;
            int nMaxPos = psi->nMax - (int)psi->nPage + 1;
            if (nMaxPos < psi->nMin)
                nMaxPos = psi->nMin;
            int nNewTarget = nTargetBase + nPixels;
            if (nNewTarget < psi->nMin)
                nNewTarget = psi->nMin;
            else if (nNewTarget > nMaxPos)
                nNewTarget = nMaxPos;
            int nApplied = nNewTarget - nTargetBase;
            nLeft = nPixels - nApplied;
            if (nApplied != 0)
            {
                StartWheelAnimation(bVertScroll, (float)nOldPos, (float)nNewTarget);
                bConsumed = TRUE;
            }
        }
        else
        {
            if (m_bSmoothScroll)
            {
                StopWheelAnimation();
                nOldPos = psi->nPos;
            }
            if (OnScroll(bVertScroll, SB_THUMBTRACK, nOldPos + nPixels))
            {
                OnScrollUpdatePart(bVertScroll, SB_THUMBTRACK);
                bConsumed = TRUE;
            }
            nLeft = nOldPos + nPixels - psi->nPos;
        }
        // Forward the amount that this panel could not consume to an outer scroller.
        if (nLeft != 0)
        {
            if (bPrecise)
            {
                if (SWindow::OnMouseWheel(nMods | MK_PRECISE_SCROLL, (short)-nLeft, pt))
                    bConsumed = TRUE;
            }
            else
            {
                int nLineSize = GetScrollLineSize(bVertScroll);
                if (nLineSize <= 0)
                    nLineSize = 1;
                int nLeftLines = nLeft / nLineSize;
                if (nLeftLines != 0 && SWindow::OnMouseWheel(nMods, (short)(-nLeftLines * WHEEL_DELTA), pt))
                    bConsumed = TRUE;
            }
        }
    }
    if (nPixels != 0)
    {
        // Show scrollbar with fade-in and auto-hide on wheel scroll
        if (bVertScroll)
            m_sbVert.OnMouseWheel();
        else if (HasScrollBar(FALSE))
            m_sbHorz.OnMouseWheel();

        HWND hHost = GetContainer()->GetHostHwnd();
        ::SendMessage(hHost, WM_MOUSEMOVE, nMods, MAKELPARAM(pt.x, pt.y));
        ::SendMessage(hHost, WM_SETCURSOR, WPARAM(hHost), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    }
    return bConsumed;
}

BOOL SPanel::OnScroll(BOOL bVertical, UINT uCode, int nPos)
{
    SCROLLINFO *psi = bVertical ? (&m_siVer) : (&m_siHoz);
    int nNewPos = psi->nPos;
    switch (uCode)
    {
    case SB_LINEUP:
        nNewPos -= GetScrollLineSize(bVertical);
        break;
    case SB_LINEDOWN:
        nNewPos += GetScrollLineSize(bVertical);
        break;
    case SB_PAGEUP:
        nNewPos -= psi->nPage;
        break;
    case SB_PAGEDOWN:
        nNewPos += psi->nPage;
        break;
    case SB_THUMBTRACK:
        nNewPos = nPos;
        break;
    case SB_THUMBPOSITION:
        nNewPos = nPos;
        break;
    case SB_TOP:
        nNewPos = psi->nMin;
        break;
    case SB_BOTTOM:
        nNewPos = psi->nMax - psi->nPage + 1;
        break;
    }

    if (nNewPos < psi->nMin)
        nNewPos = psi->nMin;
    if (nNewPos > psi->nMax - (int)psi->nPage + 1)
        nNewPos = psi->nMax - psi->nPage + 1;
    if (psi->nPage == 0)
        nNewPos = 0;

    if (nNewPos == psi->nPos)
        return FALSE;

    psi->nPos = nNewPos;
    if (IsVisible(TRUE) && HasScrollBar(bVertical) && uCode != SB_THUMBTRACK)
    {
        OnScrollUpdatePart(!!bVertical, SB_THUMBTRACK);
    }
    Invalidate();
    return TRUE;
}

void SPanel::OnTimer(char cTimerID)
{
    if (cTimerID == IScrollBarHost::Timer_Go || cTimerID == IScrollBarHost::Timer_Wait)
    {
        SASSERT(m_dragSb != SSB_NULL);
        SScrollBarHandler &sbHandler = m_dragSb == SSB_VERT ? m_sbVert : m_sbHorz;
        sbHandler.OnTimer(cTimerID);
    }
    else if (cTimerID == IScrollBarHost::Timer_WheelHide)
    {
        // Route to both handlers; each decides whether to fade out
        m_sbVert.OnTimer(cTimerID);
        m_sbHorz.OnTimer(cTimerID);
    }
    else if (cTimerID == IScrollBarHost::Timer_HoverDelay)
    {
        m_sbVert.OnTimer(cTimerID);
    }
    else if (cTimerID == IScrollBarHost::Timer_HoverDelayHorz)
    {
        m_sbHorz.OnTimer(cTimerID);
    }
    else if (cTimerID == Timer_BandAutoScroll)
    {
        OnBandAutoScroll();
    }
}

void SPanel::ScrollUpdate()
{
    DWORD dwTime = GetTickCount();
    if (dwTime - m_dwUpdateTime >= m_dwUpdateInterval)
    {
        Update();
        m_dwUpdateTime = dwTime;
    }
}

void SPanel::ClearDragState()
{
    if (m_dragSb != SSB_NULL)
    {
        OnNcLButtonUp(0, CPoint(-1, -1));
    }
    StopFlingAnimation();
    StopWheelAnimation();
    EndRubberBandSel(TRUE);
    if (m_bDragPending || m_bDragScrolling)
        ReleaseCapture();
    CancelDragGesture();
}

void SPanel::OnShowWindow(BOOL bShow, UINT nStatus)
{
    SWindow::OnShowWindow(bShow, nStatus);
    if (!IsVisible(TRUE))
    {
        ClearDragState();
    }
}

void SPanel::OnEnable(BOOL bEnable, UINT uStatus)
{
    SWindow::OnEnable(bEnable, uStatus);
    if (IsDisabled(TRUE))
    {
        ClearDragState();
    }
}

HRESULT SPanel::OnAttrScrollbarSkin(SStringW strValue, BOOL bLoading)
{
    ISkinObj *pSbSkin = GETSKIN(strValue, GetScale());
    if (!pSbSkin || !pSbSkin->IsClass(SSkinScrollbar::GetClassName()))
        return E_FAIL;
    m_pSkinSb = (SSkinScrollbar *)pSbSkin;
    return bLoading ? S_FALSE : S_OK;
}

int SPanel::GetScrollLineSize(BOOL bVertical)
{
    // scrollSpeed 以 100% DPI 下的像素计，随窗口 DPI 缩放，
    // 否则高 DPI 屏上滚轮和滚动条箭头的一行位移会相对内容越来越小。
    int nScale = GetScale();
    if (nScale <= 0)
        nScale = 100;
    return (m_nScrollSpeed * nScale + 50) / 100;
}

void SPanel::OnVScroll(UINT nSBCode, UINT nPos, HWND)
{
    OnScroll(TRUE, nSBCode, nPos);
}

void SPanel::OnHScroll(UINT nSBCode, UINT nPos, HWND)
{
    OnScroll(FALSE, nSBCode, nPos);
}

void SPanel::OnColorize(COLORREF cr)
{
    __baseCls::OnColorize(cr);
    if (m_pSkinSb)
        m_pSkinSb->OnColorize(cr);
}

void SPanel::OnScaleChanged(int nScale)
{
    __baseCls::OnScaleChanged(nScale);
    PrepareGesture(); // touchSlop follows the new DPI scale
    if (m_pSkinSb)
    {
        SAutoRefPtr<ISkinObj> pSkin = (ISkinObj *)m_pSkinSb;
        GetScaleSkin(pSkin, nScale);
        m_pSkinSb = (SSkinScrollbar *)(ISkinObj *)pSkin;
        SSendMessage(WM_NCCALCSIZE);
    }
}

int SPanel::GetSbWidth() const
{
    if (m_nSbWid.isValid())
        return m_nSbWid.toPixelSize(GetScale());
    return m_pSkinSb ? m_pSkinSb->GetIdealSize() : 0;
}

void SPanel::OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer)
{
    CancelDragGesture(); // the gesture stream belongs to the old container
    m_sbHorz.OnContainerChanged(pOldContainer, pNewContainer);
    m_sbVert.OnContainerChanged(pOldContainer, pNewContainer);
    SWindow::OnContainerChanged(pOldContainer, pNewContainer);
}

///////////////////////////////////////////////////////////////////////
SScrollView::SScrollView()
{
    m_ptOrigin = CPoint();
    m_szView = CSize();
    m_bClipClient = TRUE;
    m_viewSize[0].setInvalid();
    m_viewSize[1].setInvalid();

    GetEventSet()->addEvent(EVENTID(EventScrollViewOriginChanged));
    GetEventSet()->addEvent(EVENTID(EventScrollViewSizeChanged));
    GetEventSet()->addEvent(EVENTID(EventScroll));
}

void SScrollView::OnSize(UINT nType, CSize size)
{
    __baseCls::OnSize(nType, size);
    UpdateScrollBar();
}

/** 所有可见后代是否都已经排过版。
 *
 * 平移不做测量，它假定"每个孩子的矩形都是对着当前 origin 排好的"。只要有一个
 * 可见后代还处于 dirty 状态就说明这个前提不成立，必须回落到完整重排：
 *   - 切页时新页可能从未布局过（隐藏页不参与布局，脏标记一直停在 dirty_self），
 *     平移会把它留在旧位置/空位置上，表现就是切过去的整页空白；
 *   - 内容尺寸真的变了（改文字、加控件）会经 RequestRelayout 把脏标记冒泡到
 *     SScrollView 自己身上，由 m_layoutDirty 那一层判定拦下。
 * 不可见子树直接跳过：它不参与显示，脏不脏不影响这次滚动；等它 SetVisible
 * 时会重新 RequestRelayout，那时再走完整重排。
 */
static BOOL _IsVisibleSubtreeLaidOut(const SWindow *pWnd)
{
    if (!pWnd->IsVisible(FALSE))
        return TRUE;
    if (pWnd->IsLayoutDirty())
        return FALSE;
    const SWindow *pChild = pWnd->GetWindow(GSW_FIRSTCHILD);
    while (pChild)
    {
        if (!_IsVisibleSubtreeLaidOut(pChild))
            return FALSE;
        pChild = pChild->GetWindow(GSW_NEXTSIBLING);
    }
    return TRUE;
}

void SScrollView::OnViewOriginChanged(CPoint ptOld, CPoint ptNew)
{
    // 滚动只是"把已经排好版的内容整体平移"：内容几何一点没变，没必要重新测量
    // 和排版。走完整重排时代价随内容规模线性增长（设置界面 10 个页面 / 460 个
    // 窗口 / 130 多个文本要重新 MeasureText，单次几十毫秒），滚轮事件一密集就
    // 冻住；平移只改坐标，单次几十微秒。
    if (m_layoutDirty == dirty_clean && m_szView.cx > 0 && m_szView.cy > 0 && _IsVisibleSubtreeLaidOut(this))
    {
        int dx = ptOld.x - ptNew.x;
        int dy = ptOld.y - ptNew.y;
        SWindow *pChild = GetWindow(GSW_FIRSTCHILD);
        while (pChild)
        {
            pChild->OffsetWindow(dx, dy);
            pChild = pChild->GetWindow(GSW_NEXTSIBLING);
        }
    }
    else
    { // 还没排过版，或内容已脏：交给完整布局按新 origin 重新摆放
        m_layoutDirty = dirty_self;
        UpdateChildrenPosition();
        // 与 SWindow::OnRelayout 的收尾保持一致：可见时才认为布局已同步，
        // 这样后续滚动才能回到平移路径；不可见就保持脏，等真正显示时再排。
        m_layoutDirty = IsVisible(FALSE) ? dirty_clean : dirty_self;
    }
    EventScrollViewOriginChanged evt(this);
    evt.ptOldOrigin = ptOld;
    evt.ptNewOrigin = ptNew;
    FireEvent(evt);
}

void SScrollView::OnViewSizeChanged(CSize szOld, CSize szNew)
{
    EventScrollViewSizeChanged evt(this);
    evt.szOldViewSize = szOld;
    evt.szNewViewSize = szNew;
    FireEvent(evt);
}

void SScrollView::SetViewOrigin(POINT pt)
{
    if (pt.x < 0)
        pt.x = 0;
    if (pt.y < 0)
        pt.y = 0;
    if (pt.x > (int)(m_siHoz.nMax - m_siHoz.nPage + 1))
        pt.x = (int)(m_siHoz.nMax - m_siHoz.nPage + 1);
    if (pt.y > (int)(m_siVer.nMax - m_siVer.nPage + 1))
        pt.y = (int)(m_siVer.nMax - m_siVer.nPage + 1);
    if (m_ptOrigin.x == pt.x && m_ptOrigin.y == pt.y)
        return;
    POINT ptOld = m_ptOrigin;
    m_ptOrigin = pt;
    if (GetScrollPos(FALSE) != pt.x)
        SetScrollPos(FALSE, m_ptOrigin.x, TRUE);
    if (GetScrollPos(TRUE) != pt.y)
        SetScrollPos(TRUE, m_ptOrigin.y, TRUE);

    OnViewOriginChanged(ptOld, pt);

    Invalidate();
}

void SScrollView::GetViewOrigin(POINT *ptOri) const
{
    SASSERT(ptOri);
    *ptOri = m_ptOrigin;
}

void SScrollView::SetViewSize(SIZE szView)
{
    if (szView.cx == m_szView.cx && szView.cy == m_szView.cy)
        return;

    CSize oldViewSize = m_szView;
    m_szView = szView;
    UpdateScrollBar();
    OnViewSizeChanged(oldViewSize, szView);
}

void SScrollView::GetViewSize(SIZE *szView) const
{
    SASSERT(szView);
    *szView = m_szView;
}

void SScrollView::UpdateScrollBar()
{
    CRect rcClient;
    SWindow::GetClientRect(&rcClient);

    CSize size = rcClient.Size();
    m_wBarVisible = SSB_NULL;     // Close scrollbar
    CPoint ptOrigin = m_ptOrigin; // backup

    if (size.cy < m_szView.cy || (size.cy < m_szView.cy + GetSbWidth() && size.cx < m_szView.cx))
    {
        // Need vertical scrollbar
        m_wBarVisible |= SSB_VERT;
        m_siVer.nMin = 0;
        m_siVer.nMax = m_szView.cy - 1;
        m_siVer.nPage = size.cy;
        if (m_siVer.nPos + (int)m_siVer.nPage > m_siVer.nMax)
        {
            m_siVer.nPos = m_siVer.nMax - m_siVer.nPage;
            m_ptOrigin.y = m_siVer.nPos;
        }
        if (size.cx < m_szView.cx + GetSbWidth())
        {
            // Need horizontal scrollbar
            m_wBarVisible |= SSB_HORZ;
            m_siVer.nPage = size.cy - GetSbWidth() > 0 ? size.cy - GetSbWidth() : 0;

            m_siHoz.nMin = 0;
            m_siHoz.nMax = m_szView.cx - 1;
            m_siHoz.nPage = size.cx - GetSbWidth() > 0 ? size.cx - GetSbWidth() : 0;
            if (m_siHoz.nPos + (int)m_siHoz.nPage > m_siHoz.nMax)
            {
                m_siHoz.nPos = m_siHoz.nMax - m_siHoz.nPage;
                m_ptOrigin.x = m_siHoz.nPos;
            }
        }
        else
        {
            // No horizontal scrollbar needed
            m_siHoz.nPage = size.cx;
            m_siHoz.nMin = 0;
            m_siHoz.nMax = m_siHoz.nPage - 1;
            m_siHoz.nPos = 0;
            m_ptOrigin.x = 0;
        }
    }
    else
    {
        // No vertical scrollbar needed
        m_siVer.nPage = size.cy;
        m_siVer.nMin = 0;
        m_siVer.nMax = size.cy - 1;
        m_siVer.nPos = 0;
        m_ptOrigin.y = 0;

        if (size.cx < m_szView.cx)
        {
            // Need horizontal scrollbar
            m_wBarVisible |= SSB_HORZ;
            m_siHoz.nMin = 0;
            m_siHoz.nMax = m_szView.cx - 1;
            m_siHoz.nPage = size.cx;
            if (m_siHoz.nPos + (int)m_siHoz.nPage > m_siHoz.nMax)
            {
                m_siHoz.nPos = m_siHoz.nMax - m_siHoz.nPage;
                m_ptOrigin.x = m_siHoz.nPos;
            }
        }
        // No horizontal scrollbar needed
        else
        {
            m_siHoz.nPage = size.cx;
            m_siHoz.nMin = 0;
            m_siHoz.nMax = m_siHoz.nPage - 1;
            m_siHoz.nPos = 0;
            m_ptOrigin.x = 0;
        }
    }

    SetScrollPos(TRUE, m_siVer.nPos, TRUE);
    SetScrollPos(FALSE, m_siHoz.nPos, TRUE);

    SSendMessage(WM_NCCALCSIZE);

    if (m_ptOrigin.x != ptOrigin.x || m_ptOrigin.y != ptOrigin.y)
    {
        m_layoutDirty = dirty_self;
        OnViewOriginChanged(ptOrigin, m_ptOrigin);
    }
    Invalidate();
}

BOOL SScrollView::OnScroll(BOOL bVertical, UINT uCode, int nPos)
{
    BOOL bRet = __baseCls::OnScroll(bVertical, uCode, nPos);
    if (bRet)
    {
        int nPos = GetScrollPos(bVertical);
        CPoint ptOrigin = m_ptOrigin;

        if (bVertical)
            ptOrigin.y = nPos;
        else
            ptOrigin.x = nPos;

        if (ptOrigin != m_ptOrigin)
            SetViewOrigin(ptOrigin);

        // 只有用户实际拖动滚动条滑块时才同步强制刷新；滚轮复用
        // SB_THUMBTRACK 定位，但每格都强制 Update() 会与 Invalidate 的
        // 异步重绘叠加成两次绘制，造成滚轮滚动迟滞/卡顿。
        if (uCode == SB_THUMBTRACK && m_dragSb != SSB_NULL)
            ScrollUpdate();

        EventScroll evt(this);
        evt.bVertical = bVertical;
        evt.nSbCode = uCode;
        evt.nPos = nPos;
        FireEvent(evt);
    }
    return bRet;
}

void SScrollView::UpdateViewSize()
{
    if (!(m_viewSize[0].isValid() && m_viewSize[1].isValid()))
        return;
    CRect rcWnd = SWindow::GetClientRect();
    CRect rcPadding = GetStyle().GetPadding();
    rcWnd.DeflateRect(rcPadding);

    CSize szView;
    if (m_viewSize[0].isMatchParent())
        szView.cx = rcWnd.Width();
    else if (m_viewSize[0].isWrapContent())
        szView.cx = -1;
    else
        szView.cx = m_viewSize[0].toPixelSize(GetScale());

    if (m_viewSize[1].isMatchParent())
        szView.cy = rcWnd.Height();
    else if (m_viewSize[1].isWrapContent())
        szView.cy = -1;
    else
        szView.cy = m_viewSize[1].toPixelSize(GetScale());

    if (m_viewSize[0].isWrapContent() || m_viewSize[1].isWrapContent())
    {
        CSize szCalc = GetLayout()->MeasureChildren(this, szView.cx, szView.cy);
        if (m_viewSize[0].isWrapContent())
            szView.cx = szCalc.cx;
        if (m_viewSize[1].isWrapContent())
            szView.cy = szCalc.cy;
    }

    if (szView.cy > rcWnd.Height() && m_viewSize[0].isMatchParent())
    {
        szView.cx -= GetSbWidth();
        if (m_viewSize[1].isWrapContent())
        {
            // recalc height
            CSize szCalc = GetLayout()->MeasureChildren(this, szView.cx, -1);
            szView.cy = szCalc.cy;
        }
    }
    else if (szView.cx > rcWnd.Width() && m_viewSize[1].isMatchParent())
    {
        szView.cy -= GetSbWidth();
        if (m_viewSize[0].isWrapContent())
        {
            // recalc width
            CSize szCalc = GetLayout()->MeasureChildren(this, -1, szView.cy);
            szView.cx = szCalc.cx;
        }
    }
    if (!m_viewSize[0].isSpecifiedSize())
        szView.cx += rcPadding.left + rcPadding.right;
    if (!m_viewSize[1].isSpecifiedSize())
        szView.cy += rcPadding.top + rcPadding.bottom;

    SetViewSize(szView);
}

HRESULT SScrollView::OnAttrViewSize(const SStringW &strValue, BOOL bLoading)
{
    SStringWList values;
    if (SplitString(strValue, L',', values) != 2)
        return E_INVALIDARG;
    m_viewSize[0] = GETLAYOUTSIZE(values[0]);
    m_viewSize[1] = GETLAYOUTSIZE(values[1]);

    if (!bLoading)
    {
        UpdateViewSize();
    }
    return S_FALSE;
}

void SScrollView::GetChildrenLayoutRect(RECT *prc) const
{
    CRect rcRet;
    __baseCls::GetChildrenLayoutRect(&rcRet);
    CRect rcPadding = GetStyle().GetPadding();
    rcRet.OffsetRect(-m_ptOrigin.x, -m_ptOrigin.y);
    rcRet.right = rcRet.left + m_szView.cx - rcPadding.left - rcPadding.right;
    rcRet.bottom = rcRet.top + m_szView.cy - rcPadding.top - rcPadding.bottom;
    *prc = rcRet;
}

void SScrollView::UpdateChildrenPosition()
{
    UpdateViewSize();
    __baseCls::UpdateChildrenPosition();
}

/** === Drag scroll implementation === */

void SPanel::StartDragPending(const CPoint &pt)
{
    m_bDragPending = TRUE;
    m_ptDragStart = pt;
    SetCapture();
}

void SPanel::PrepareGesture()
{
    // 8dp keeps the legacy 8px feel at 100% scale while following DPI scale,
    // exactly like STabCtrl's dragThreshold. A plain panel scrolls X and Y in
    // the same gesture; a single-axis view overrides GetGestureAxis() instead
    // of re-implementing the recognizer.
    m_gesture.SetAxis(GetGestureAxis());
    m_gesture.SetTouchSlop(SLayoutSize(8.f, dp).toPixelSize(GetScale()));
    // SPanel historically started a fling for almost any non-zero release
    // velocity (>0.01 px/ms). Keep that sensitivity; the detector contributes
    // the 100ms velocity-window freshness check instead of a single-frame delta.
    m_gesture.SetMinFlingVelocity(0.01f);
}

void SPanel::CancelDragGesture()
{
    m_gesture.Reset();
    m_bDragPending = FALSE;
    m_bDragScrolling = FALSE;
    m_bGestureFling = FALSE;
    m_dwGestureFlags = 0;
}

SGestureDetector::Axis SPanel::GetGestureAxis() const
{
    return SGestureDetector::AxisBoth;
}

BOOL SPanel::CanInterceptTouchGesture() const
{
    // Off by default: panels that did not opt in keep relying on
    // CancelCaptureMode() to veto an outer interceptor.
    return FALSE;
}

void SPanel::OnGestureIntercepted()
{
}

void SPanel::OnTouchGestureEnd()
{
}

BOOL SPanel::CanScrollTowardsDrag(BOOL bVertical, int nDelta) const
{
    if (!HasScrollBar(bVertical) || nDelta == 0)
        return FALSE;
    const SCROLLINFO *psi = GetScrollBarInfo(bVertical);
    if (!psi)
        return FALSE;
    int nMaxPos = psi->nMax - (int)psi->nPage + 1;
    int nPos = GetScrollPos(bVertical);
    // Finger up / left (delta < 0) grows the scroll position.
    return nDelta < 0 ? nPos < nMaxPos : nPos > psi->nMin;
}

BOOL SPanel::CanScrollByGesture(const CPoint &ptDelta) const
{
    int nDx = ptDelta.x < 0 ? -ptDelta.x : ptDelta.x;
    int nDy = ptDelta.y < 0 ? -ptDelta.y : ptDelta.y;
    // Vertical first, and only when the panel can still move that way: a
    // horizontal drag (or a drag already at the edge) must remain available
    // to an enclosing page / tab container instead of being swallowed here.
    if (HasScrollBar(TRUE))
        return nDy > nDx && CanScrollTowardsDrag(TRUE, ptDelta.y);
    if (HasScrollBar(FALSE))
        return nDx > nDy && CanScrollTowardsDrag(FALSE, ptDelta.x);
    return FALSE;
}

BOOL SPanel::OnInterceptTouchEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (!CanInterceptTouchGesture())
        return FALSE;
    if (uMsg == WM_LBUTTONDOWN)
    {
        // When the panel itself was hit, the message map already fed DOWN.
        // As an ancestor we only see DOWN here and must arm the detector.
        if (!m_gesture.IsDown())
        {
            PrepareGesture();
            m_gesture.OnInterceptTouchEvent(uMsg, wParam, lParam);
        }
        return FALSE; // ACTION_DOWN is never intercepted
    }
    if (uMsg != WM_MOUSEMOVE || !m_gesture.IsDown())
        return FALSE;
    if (!m_gesture.OnInterceptTouchEvent(uMsg, wParam, lParam))
        return FALSE; // touch slop / axis not crossed yet
    CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
    if (!CanScrollByGesture(pt - m_gesture.GetDownPoint()))
        return FALSE;
    OnGestureIntercepted();
    return TRUE;
}

BOOL SPanel::OnTouchEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (!m_gesture.IsDown() && !m_bDragScrolling)
        return FALSE;
    LRESULT lRet = 0;
    if (uMsg == WM_LBUTTONDOWN)
        PrepareGesture();
    // The very same detector / HandleMouseDrag used when the panel is hit
    // directly: drag scroll, capture, release and fling live in one place.
    BOOL bRet = HandleMouseDrag(uMsg, wParam, lParam, lRet);
    if (uMsg == WM_LBUTTONUP || uMsg == WM_CANCELMODE)
    {
        m_gesture.Reset();
        OnTouchGestureEnd();
    }
    return bRet;
}

void SPanel::OnCancelMode()
{
    // Sent by SwndContainerImpl when an ancestor intercepted the gesture, or
    // by the platform when the gesture is aborted. Never start a fling here.
    if (m_gesture.IsDown())
        m_gesture.OnTouchEvent(WM_CANCELMODE, 0, 0);
    EndRubberBandSel(TRUE);
    CancelDragGesture();
    ReleaseCapture();
}

BOOL SPanel::HandleMouseDrag(UINT uMsg, WPARAM wParam, LPARAM lParam, LRESULT &lRet)
{
    CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
    m_dwGestureFlags = (DWORD)wParam;

    // === Rubber band selection active: consume left button events ===
    if (m_bRubberBandActive)
    {
        if (uMsg == WM_MOUSEMOVE)
            UpdateRubberBandSel(pt, (wParam & MK_CONTROL) != 0);
        else if (uMsg == WM_LBUTTONUP)
            EndRubberBandSel(FALSE);
        if (uMsg == WM_MOUSEMOVE || uMsg == WM_LBUTTONUP)
            return TRUE;
        return FALSE;
    }

    // === A press while the fling animation runs stops the inertia. The press
    // is still consumed (no item click), but it feeds the detector so a
    // following drag goes through the very same touch slop / velocity path.
    BOOL bFlingRunning = (m_pFlingAnimatorV && m_pFlingAnimatorV->isRunning()) || (m_pFlingAnimatorH && m_pFlingAnimatorH->isRunning());
    BOOL bWheelRunning = (m_pWheelAnimatorV != NULL) || (m_pWheelAnimatorH != NULL);
    if ((bFlingRunning || bWheelRunning) && uMsg == WM_LBUTTONDOWN)
    {
        StopFlingAnimation();
        StopWheelAnimation();
        m_bDragPending = FALSE;
        m_bDragScrolling = FALSE;
        m_bGestureFling = FALSE;
    }

    // The legacy state machine only armed a gesture when a rubber band or a
    // real scrollbar needed one. Keep that gate: otherwise every plain drag on
    // a non-scrollable panel would swallow MOVE/UP once it moves 8px, and the
    // derived classes would lose their own click / hover logic.
    // Once a gesture is armed the gate must not be re-evaluated: a scrollbar
    // can disappear while dragging, and the matching UP still has to be
    // consumed instead of turning into a click.
    if (!m_gesture.IsDown() && !m_bDragScrolling && !IsRubberBandSelEnabled() && !IsEnableDragMode())
        return (uMsg == WM_LBUTTONDOWN && (bFlingRunning || bWheelRunning)) ? TRUE : FALSE;

    if (uMsg == WM_LBUTTONDOWN)
        PrepareGesture();

    BOOL bRet = m_gesture.OnTouchEvent(uMsg, wParam, lParam);
    if (uMsg == WM_LBUTTONDOWN && (bFlingRunning || bWheelRunning))
        return TRUE;
    return bRet;
}

void SPanel::OnGestureDown(const CPoint &pt)
{
    m_ptDragStart = pt;
    m_bGestureFling = FALSE;
}

void SPanel::OnGestureScroll(const CPoint &ptDown, const CPoint &ptCur, int dx, int dy)
{
    if (!m_bDragScrolling)
    {
        // First MOVE past the touch slop: decide once who owns this gesture.
        BOOL bAdd = (m_dwGestureFlags & MK_CONTROL) != 0;
        if (IsRubberBandSelEnabled())
        {
            if (StartRubberBandSel(ptDown, bAdd))
            {
                UpdateRubberBandSel(ptCur, bAdd);
                // The band owns capture until its own LBUTTONUP. Leave the
                // detector dragging so this MOVE is consumed (returns TRUE);
                // the next DOWN feeds a fresh state anyway.
                return;
            }
            // Refused by the item: abandon the gesture like the legacy path.
            CancelDragGesture();
            return;
        }
        // Both axes set: this panel owns the whole gesture, no axis is known yet.
        if (!OnDragCancelCapture(CANCEL_REASON_SCROLL_H | CANCEL_REASON_SCROLL_V))
        {
            CancelDragGesture();
            return;
        }
        m_bDragPending = FALSE;
        m_bDragScrolling = TRUE;
        SetCapture();
        OnDragScrollStart();
        return; // the threshold-crossing MOVE never scrolls (legacy behaviour)
    }

    float fVx = m_gesture.GetVelocityX();
    float fVy = m_gesture.GetVelocityY();
    if (dy != 0)
        ScrollByDrag(TRUE, dy, fVy);
    if (dx != 0)
        ScrollByDrag(FALSE, dx, fVx);
}

void SPanel::OnGestureFling(float, float)
{
    m_bGestureFling = TRUE;
}

void SPanel::OnGestureUp(const CPoint &, float fVelocityX, float fVelocityY)
{
    if (m_bDragScrolling)
    {
        m_bDragScrolling = FALSE;
        OnDragScrollEnd();
        ReleaseCapture();
        if (m_bGestureFling)
            StartFlingAnimation(fVelocityX, fVelocityY);
    }
    else if (m_bDragPending)
    {
        m_bDragPending = FALSE;
        ReleaseCapture();
    }
    m_bGestureFling = FALSE;
    m_dwGestureFlags = 0;
}

void SPanel::OnGestureCancel()
{
    m_bDragScrolling = FALSE;
    m_bDragPending = FALSE;
    m_bGestureFling = FALSE;
    EndRubberBandSel(TRUE);
    ReleaseCapture();
}

void SPanel::ScrollByDrag(BOOL bVert, int delta, float fVelocity)
{
    float fMultiplier = 1.0f;
    float fAbsV = (float)fabs(fVelocity);

    if (fAbsV > 5.0f)
        fMultiplier = 2.5f;
    else if (fAbsV > 3.0f)
        fMultiplier = 1.8f;
    else if (fAbsV > 1.5f)
        fMultiplier = 1.2f;
    else if (fAbsV < 0.3f && fAbsV > 0.0f)
        fMultiplier = 0.7f;

    OnDragScroll(bVert, (int)(delta * fMultiplier));
}

void SPanel::OnDragScrollStart()
{
    if (HasScrollBar(TRUE))
        NotifyScrollBarActivity(TRUE);
    if (HasScrollBar(FALSE))
        NotifyScrollBarActivity(FALSE);
}

void SPanel::OnDragScroll(BOOL bVert, int delta)
{
    if (HasScrollBar(bVert))
    {
        int nNewPos = GetScrollPos(bVert) - delta;
        ScrollToPos(bVert, nNewPos);
        OnScrollUpdatePart(bVert, -1);
        NotifyScrollBarActivity(bVert);
    }
}

void SPanel::OnDragScrollEnd()
{
}

BOOL SPanel::CancelCaptureMode(int reason)
{
    if (CANCEL_REASON_IS_SCROLL(reason))
    {
        // Rubber band selection (multi-select) has priority over scrolling:
        // refuse to cancel while banding, even if an outer container starts scrolling.
        if (m_bRubberBandActive)
            return FALSE;
        // A rubber band can start along ANY axis. The container asks for
        // cancellation during the probe phase of the very MOVE that crosses
        // touchSlop, before OnGestureScroll() has set m_bRubberBandActive, so
        // checking only the axis on which this panel can scroll would let an
        // outer tabctrl steal a horizontal drag from a vertically scrolling,
        // multi-select list. When rubber band is enabled, veto every takeover.
        if (IsRubberBandSelEnabled())
            return FALSE;
        // Only veto when this panel can actually scroll along the direction the
        // parent is taking over. Refusing a horizontal page switch merely because
        // a vertical scrollbar is visible would make a tabCtrl unusable over a list.
        // reason is a bitmask; both bits set means an axis-agnostic takeover, which
        // must veto whenever either scrollbar is present (legacy untyped behaviour).
        if ((reason & CANCEL_REASON_SCROLL_H) && HasScrollBar(FALSE))
            return FALSE;
        if ((reason & CANCEL_REASON_SCROLL_V) && HasScrollBar(TRUE))
            return FALSE;
    }
    // really cancelled: give up an in-progress rubber band
    EndRubberBandSel(TRUE);
    return __baseCls::CancelCaptureMode(reason);
}

BOOL SPanel::IsRubberBandSelEnabled() const
{
    return FALSE;
}

void SPanel::OnRubberBandStart()
{
}

void SPanel::OnRubberBandSelect(const CRect &rcBand, BOOL bAdd)
{
}

void SPanel::OnRubberBandEnd(const CRect &rcBand, BOOL bCancelled)
{
}

BOOL SPanel::StartRubberBandSel(const CPoint &pt, BOOL bAdd)
{
    // Ask the view to release the captured item first; a refused item keeps
    // its own drag operation and the band will not start.
    // Both axes set: a rubber band can start along any axis.
    if (!OnDragCancelCapture(CANCEL_REASON_SCROLL_H | CANCEL_REASON_SCROLL_V))
    {
        m_bDragPending = FALSE;
        return FALSE;
    }
    OnDragClearItemCapture();
    // The band replaces the drag-pending state entirely; a leftover pending
    // flag would let button-less mouse moves re-trigger a band after mouse up.
    m_bDragPending = FALSE;
    // Own the capture for the whole band session. Idempotent when the press
    // already captured us (drag-pending path); required for the fling path
    // where the press was consumed without capturing.
    SetCapture();
    // Take focus so ESC (cancel band) reaches this window even when the host
    // routes keyboard messages through the focus chain.
    if (!IsFocused())
        SetFocus();
    m_ptBandLast = pt;
    m_bBandAdd = bAdd;
    m_nBandScrollV = 0;
    m_nBandScrollH = 0;
    m_bBandTimerOn = FALSE;
    m_bRubberBandActive = TRUE;
    m_ptBandStart = pt;
    // Anchor the band in content coordinates (client + scroll position). When
    // edge auto-scrolling later moves the content under a stationary mouse,
    // the band keeps covering everything between this anchor and the current
    // point, so views re-derive exactly the accumulated selection instead of
    // dropping the items that scrolled out of the viewport.
    m_ptBandAnchorContent = m_ptBandStart + CPoint(m_siHoz.nPos, m_siVer.nPos);
    // Keep the initial band at least 1x1 pixel so it can already intersect
    // the item under the press point.
    m_rcBand.SetRect(pt.x, pt.y, pt.x + 1, pt.y + 1);
    OnRubberBandStart();
    OnRubberBandSelect(m_rcBand, bAdd);
    Invalidate();
    return TRUE;
}

void SPanel::UpdateRubberBandSel(const CPoint &pt, BOOL bAdd)
{
    // remember the raw (unclamped) point and the modifier state: both are
    // needed by the edge auto-scroll timer while the mouse rests at an edge.
    m_ptBandLast = pt;
    m_bBandAdd = bAdd;
    // Build the band from the content-space anchor: content = client + scroll
    // position. While auto-scrolling the mouse stands still but nPos grows, so
    // the band extends toward the scrolled direction and, crucially, keeps
    // covering every item selected since the band started. The rect handed to
    // OnRubberBandSelect is expressed back in client coordinates and may
    // extend beyond the client rect on purpose - views map it onto their items
    // (off-screen ones included), which re-derives the accumulated selection.
    CPoint ptContent(pt.x + m_siHoz.nPos, pt.y + m_siVer.nPos);
    CRect rcNew(smin(m_ptBandAnchorContent.x, ptContent.x), smin(m_ptBandAnchorContent.y, ptContent.y), smax(m_ptBandAnchorContent.x, ptContent.x), smax(m_ptBandAnchorContent.y, ptContent.y));
    rcNew.OffsetRect(-m_siHoz.nPos, -m_siVer.nPos);
    // A zero-width/height band (e.g. dragging straight down a vertical list)
    // would never intersect any item; keep it at least 1x1 pixel.
    rcNew.right = smax(rcNew.right, rcNew.left + 1);
    rcNew.bottom = smax(rcNew.bottom, rcNew.top + 1);
    BOOL bBandMoved = (rcNew != m_rcBand);
    if (bBandMoved)
    {
        m_rcBand = rcNew;
        OnRubberBandSelect(m_rcBand, bAdd);
        Invalidate();
    }
    // The auto-scroll zone only depends on the mouse position, so evaluate it
    // on every move even when the band rectangle itself did not change.
    UpdateBandAutoScrollTimer();
}

void SPanel::UpdateBandAutoScrollTimer()
{
    if (!m_bRubberBandActive)
        return;
    CRect rcClient;
    GetClientRect(&rcClient);
    const int EDGE = 24; // width of the auto-scroll zone in pixels
    m_nBandScrollV = 0;
    m_nBandScrollH = 0;
    if (HasScrollBar(TRUE))
    {
        if (m_ptBandLast.y < rcClient.top + EDGE)
            m_nBandScrollV = -(1 + smin((rcClient.top + EDGE - m_ptBandLast.y) / EDGE, 3));
        else if (m_ptBandLast.y > rcClient.bottom - EDGE)
            m_nBandScrollV = 1 + smin((m_ptBandLast.y - (rcClient.bottom - EDGE)) / EDGE, 3);
    }
    if (HasScrollBar(FALSE))
    {
        if (m_ptBandLast.x < rcClient.left + EDGE)
            m_nBandScrollH = -(1 + smin((rcClient.left + EDGE - m_ptBandLast.x) / EDGE, 3));
        else if (m_ptBandLast.x > rcClient.right - EDGE)
            m_nBandScrollH = 1 + smin((m_ptBandLast.x - (rcClient.right - EDGE)) / EDGE, 3);
    }
    // Win32 SetTimer resets an existing timer, so it must only be called on
    // the off->on transition - otherwise constant mouse moves would starve it.
    if ((m_nBandScrollV || m_nBandScrollH) && !m_bBandTimerOn)
    {
        m_bBandTimerOn = TRUE;
        SetTimer(Timer_BandAutoScroll, 40);
    }
    else if (!(m_nBandScrollV || m_nBandScrollH) && m_bBandTimerOn)
    {
        m_bBandTimerOn = FALSE;
        KillTimer(Timer_BandAutoScroll);
    }
}

void SPanel::OnBandAutoScroll()
{
    if (!m_bRubberBandActive)
    {
        m_bBandTimerOn = FALSE;
        KillTimer(Timer_BandAutoScroll);
        return;
    }
    BOOL bScrolled = FALSE;
    for (int i = 0; i < abs(m_nBandScrollV); i++)
    {
        if (!OnScroll(TRUE, m_nBandScrollV > 0 ? SB_LINEDOWN : SB_LINEUP, 0))
            break; // reached the scroll edge
        bScrolled = TRUE;
    }
    for (int i = 0; i < abs(m_nBandScrollH); i++)
    {
        if (!OnScroll(FALSE, m_nBandScrollH > 0 ? SB_LINEDOWN : SB_LINEUP, 0))
            break;
        bScrolled = TRUE;
    }
    if (!bScrolled)
        return; // at the edge already; the timer keeps polling until the mouse leaves the zone
    // The content moved under the fixed band rectangle: re-run the mapping so
    // the selection extends toward the scrolled direction.
    UpdateRubberBandSel(m_ptBandLast, m_bBandAdd);
}

void SPanel::EndRubberBandSel(BOOL bCancelled)
{
    if (!m_bRubberBandActive)
        return;
    m_bRubberBandActive = FALSE;
    m_bDragPending = FALSE;
    m_bBandTimerOn = FALSE;
    KillTimer(Timer_BandAutoScroll);
    m_nBandScrollV = 0;
    m_nBandScrollH = 0;
    OnRubberBandEnd(m_rcBand, bCancelled);
    m_rcBand = CRect();
    Invalidate();
    ReleaseCapture();
}

void SPanel::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == VK_ESCAPE && m_bRubberBandActive)
    {
        // Cancel the band and restore the selection snapshot taken at
        // OnRubberBandStart (the view does the restore in OnRubberBandEnd).
        EndRubberBandSel(TRUE);
        return;
    }
    SWindow::OnKeyDown(nChar, nRepCnt, nFlags);
}

void SPanel::DrawRubberBandSel(IRenderTarget *pRT)
{
    if (!m_bRubberBandActive || m_rcBand.IsRectEmpty())
        return;
    CRect rcBand = m_rcBand;
    CRect rcClient;
    GetClientRect(&rcClient);
    rcBand.IntersectRect(rcBand, rcClient);
    if (rcBand.IsRectEmpty())
        return;
    if (m_pSkinBand)
        m_pSkinBand->DrawByIndex(pRT, rcBand, 0);
}

void SPanel::OnFlingScroll()
{
    if (HasScrollBar(TRUE))
        NotifyScrollBarActivity(TRUE);
    if (HasScrollBar(FALSE))
        NotifyScrollBarActivity(FALSE);
}

BOOL SPanel::OnDragCancelCapture(int reason)
{
    return TRUE;
}

void SPanel::OnDragClearItemCapture()
{
}

void SPanel::StartFlingAnimation(float fVelocityX, float fVelocityY)
{
    StopFlingAnimation();
    StopWheelAnimation();

    int nVMin = 0, nVMax = 0, nHMin = 0, nHMax = 0;
    int nCurV = GetScrollPos(TRUE);
    int nCurH = GetScrollPos(FALSE);
    GetScrollRange(TRUE, &nVMin, &nVMax);
    GetScrollRange(FALSE, &nHMin, &nHMax);

    const float kDecelFactor = 2.0f;
    const long kMinDuration = 150;
    const long kMaxDuration = 500;

    if (fabs(fVelocityY) > 0.01f)
    {
        long nDuration = (long)(fabs(fVelocityY) * 200.0f);
        if (nDuration < kMinDuration)
            nDuration = kMinDuration;
        if (nDuration > kMaxDuration)
            nDuration = kMaxDuration;

        float fDistance = fVelocityY * (float)nDuration / kDecelFactor;
        m_fFlingVStartPos = (float)nCurV;
        m_fFlingVTargetPos = m_fFlingVStartPos - fDistance;

        if (m_fFlingVTargetPos < (float)nVMin)
            m_fFlingVTargetPos = (float)nVMin;
        if (m_fFlingVTargetPos > (float)nVMax)
            m_fFlingVTargetPos = (float)nVMax;

        if (fabs(m_fFlingVTargetPos - m_fFlingVStartPos) >= 1.0f)
        {
            SFloatAnimator *pAni = new SFloatAnimator();
            pAni->setRange(m_fFlingVStartPos, m_fFlingVTargetPos);
            pAni->setDuration(nDuration);
            SAutoRefPtr<IInterpolator> pInterpolator(SApplication::getSingletonPtr()->CreateInterpolatorByName(SDecelerateInterpolator::GetClassName()), FALSE);
            pAni->setInterpolator(pInterpolator);
            pAni->addUpdateListener(this);
            pAni->addListener(this);
            m_pFlingAnimatorV.Attach(pAni);
            m_pFlingAnimatorV->start(GetTimelineHandlersMgr());
        }
    }

    if (fabs(fVelocityX) > 0.01f)
    {
        long nDuration = (long)(fabs(fVelocityX) * 200.0f);
        if (nDuration < kMinDuration)
            nDuration = kMinDuration;
        if (nDuration > kMaxDuration)
            nDuration = kMaxDuration;

        float fDistance = fVelocityX * (float)nDuration / kDecelFactor;
        m_fFlingHStartPos = (float)nCurH;
        m_fFlingHTargetPos = m_fFlingHStartPos - fDistance;

        if (m_fFlingHTargetPos < (float)nHMin)
            m_fFlingHTargetPos = (float)nHMin;
        if (m_fFlingHTargetPos > (float)nHMax)
            m_fFlingHTargetPos = (float)nHMax;

        if (fabs(m_fFlingHTargetPos - m_fFlingHStartPos) >= 1.0f)
        {
            SFloatAnimator *pAni = new SFloatAnimator();
            pAni->setRange(m_fFlingHStartPos, m_fFlingHTargetPos);
            pAni->setDuration(nDuration);
            SAutoRefPtr<IInterpolator> pInterpolator(SApplication::getSingletonPtr()->CreateInterpolatorByName(SDecelerateInterpolator::GetClassName()), FALSE);
            pAni->setInterpolator(pInterpolator);
            pAni->addUpdateListener(this);
            pAni->addListener(this);
            m_pFlingAnimatorH.Attach(pAni);
            m_pFlingAnimatorH->start(GetTimelineHandlersMgr());
        }
    }

    OnFlingScroll();
}

void SPanel::StopFlingAnimation()
{
    if (m_pFlingAnimatorV && m_pFlingAnimatorV->isRunning())
        m_pFlingAnimatorV->end();
    m_pFlingAnimatorV = NULL;

    if (m_pFlingAnimatorH && m_pFlingAnimatorH->isRunning())
        m_pFlingAnimatorH->end();
    m_pFlingAnimatorH = NULL;
}

void SPanel::StartWheelAnimation(BOOL bVert, float fFrom, float fTo)
{
    SAutoRefPtr<SFloatAnimator> &pAnimator = bVert ? m_pWheelAnimatorV : m_pWheelAnimatorH;
    float &fTarget = bVert ? m_fWheelTargetV : m_fWheelTargetH;
    if (pAnimator)
    {
        SAutoRefPtr<SFloatAnimator> pOld = pAnimator;
        float fCurrent = pOld->isRunning() ? pOld->getValue() : fFrom;
        pOld->setRange(fCurrent, fCurrent);
        pOld->end();
        pAnimator = NULL;
    }
    fTarget = fTo;
    if (fabs(fTo - fFrom) < 0.01f)
    {
        ScrollToPos(bVert, (int)floorf(fTo + 0.5f));
        if (HasScrollBar(bVert))
            OnScrollUpdatePart(bVert, SB_THUMBTRACK);
        return;
    }
    const long kSmoothScrollDuration = 220;
    SFloatAnimator *pNew = new SFloatAnimator();
    pNew->setRange(fFrom, fTo);
    pNew->setDuration(kSmoothScrollDuration);
    // Fluent decelerate curve: quick initial response with a soft landing.
    SAutoRefPtr<IInterpolator> pCurve(new SCubicBezierInterpolator(0.1f, 0.9f, 0.2f, 1.0f), FALSE);
    pNew->setInterpolator(pCurve);
    pNew->addUpdateListener(this);
    pNew->addListener(this);
    pAnimator.Attach(pNew);
    ITimelineHandlersMgr *pTimeline = GetTimelineHandlersMgr();
    if (!pTimeline)
    {
        ScrollToPos(bVert, (int)floorf(fTo + 0.5f));
        if (HasScrollBar(bVert))
            OnScrollUpdatePart(bVert, SB_THUMBTRACK);
        pAnimator = NULL;
        return;
    }
    pAnimator->start(pTimeline);
}

void SPanel::StopWheelAnimation()
{
    if (m_pWheelAnimatorV)
    {
        SAutoRefPtr<SFloatAnimator> pOld = m_pWheelAnimatorV;
        float fCurrent = pOld->isRunning() ? pOld->getValue() : (float)m_siVer.nPos;
        pOld->setRange(fCurrent, fCurrent);
        pOld->end();
        m_pWheelAnimatorV = NULL;
    }
    if (m_pWheelAnimatorH)
    {
        SAutoRefPtr<SFloatAnimator> pOld = m_pWheelAnimatorH;
        float fCurrent = pOld->isRunning() ? pOld->getValue() : (float)m_siHoz.nPos;
        pOld->setRange(fCurrent, fCurrent);
        pOld->end();
        m_pWheelAnimatorH = NULL;
    }
}

void SPanel::onAnimationUpdate(IValueAnimator *pAnimator)
{
    if (!IsVisible(TRUE))
    {
        return;
    }
    // Thumb tracking owns the scroll position for the whole drag. A fling frame
    // writing nPos behind the thumb's back would desync the thumb from content.
    if (m_sbVert.IsThumbTracking() || m_sbHorz.IsThumbTracking())
        return;
    if (pAnimator == m_pFlingAnimatorV)
    {
        ScrollToPos(TRUE, (int)m_pFlingAnimatorV->getValue());
        if (HasScrollBar(TRUE))
            OnScrollUpdatePart(TRUE, -1);
        OnFlingScroll();
    }
    else if (pAnimator == m_pFlingAnimatorH)
    {
        ScrollToPos(FALSE, (int)m_pFlingAnimatorH->getValue());
        if (HasScrollBar(FALSE))
            OnScrollUpdatePart(FALSE, -1);
        OnFlingScroll();
    }
    else if (pAnimator == m_pWheelAnimatorV)
    {
        ScrollToPos(TRUE, (int)floorf(m_pWheelAnimatorV->getValue() + 0.5f));
        if (HasScrollBar(TRUE))
            OnScrollUpdatePart(TRUE, SB_THUMBTRACK);
    }
    else if (pAnimator == m_pWheelAnimatorH)
    {
        ScrollToPos(FALSE, (int)floorf(m_pWheelAnimatorH->getValue() + 0.5f));
        if (HasScrollBar(FALSE))
            OnScrollUpdatePart(FALSE, SB_THUMBTRACK);
    }
}

void SPanel::onAnimationEnd(IValueAnimator *pAnimator)
{
    if (pAnimator == m_pFlingAnimatorV)
        m_pFlingAnimatorV = NULL;
    else if (pAnimator == m_pFlingAnimatorH)
        m_pFlingAnimatorH = NULL;
    else if (pAnimator == m_pWheelAnimatorV)
        m_pWheelAnimatorV = NULL;
    else if (pAnimator == m_pWheelAnimatorH)
        m_pWheelAnimatorH = NULL;
}

BOOL SPanel::IsEnableDragMode() const
{
    return m_bItemDragScrollEnabled && (HasScrollBar(TRUE) || HasScrollBar(FALSE));
}

BOOL SPanel::OnLButtonDown(UINT nFlags, CPoint pt)
{
    LRESULT lRet = 0;
    if (HandleMouseDrag(WM_LBUTTONDOWN, nFlags, MAKELPARAM(pt.x, pt.y), lRet))
        return TRUE;
    __baseCls::OnLButtonDown(nFlags, pt);
    if (IsRubberBandSelEnabled() || IsEnableDragMode())
    {
        StartDragPending(pt);
    }
    return FALSE;
}

BOOL SPanel::OnMouseMove(UINT nFlags, CPoint pt)
{
    LRESULT lRet = 0;
    if (HandleMouseDrag(WM_MOUSEMOVE, nFlags, MAKELPARAM(pt.x, pt.y), lRet))
        return TRUE;
    __baseCls::OnMouseMove(nFlags, pt);
    return FALSE;
}

BOOL SPanel::OnLButtonUp(UINT nFlags, CPoint pt)
{
    LRESULT lRet = 0;
    if (HandleMouseDrag(WM_LBUTTONUP, nFlags, MAKELPARAM(pt.x, pt.y), lRet))
        return TRUE;
    __baseCls::OnLButtonUp(nFlags, pt);
    return FALSE;
}

SNSEND
