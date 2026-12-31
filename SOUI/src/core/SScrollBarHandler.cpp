#include <souistd.h>
#include <core/SScrollBarHandler.h>
#include <core/SSkin.h>

SNSBEGIN

namespace
{
const DWORD kHoverAnimationDuration = 180;

static char ScrollBarHoverTimerId(bool bVert)
{
    return bVert ? (char)IScrollBarHost::Timer_HoverDelay : (char)IScrollBarHost::Timer_HoverDelayHorz;
}

static float ScrollBarHoverEase(float x)
{
    if (x <= 0.0f)
        return 0.0f;
    if (x >= 1.0f)
        return 1.0f;
    // cubic-bezier(0.25, 0.1, 0.25, 1): gentle ease-out over a visible duration.
    float fLower = 0.0f;
    float fUpper = 1.0f;
    for (int i = 0; i < 24; ++i)
    {
        const float fT = (fLower + fUpper) * 0.5f;
        const float fU = 1.0f - fT;
        const float fCurveX = 3.0f * fU * fU * fT * 0.25f + 3.0f * fU * fT * fT * 0.25f + fT * fT * fT;
        if (fCurveX < x)
            fLower = fT;
        else
            fUpper = fT;
    }
    const float fT = (fLower + fUpper) * 0.5f;
    const float fU = 1.0f - fT;
    return 3.0f * fU * fU * fT * 0.1f + 3.0f * fU * fT * fT + fT * fT * fT;
}
} // namespace

SScrollBarHandler::SScrollBarHandler(IScrollBarHost *pCB, bool bVert)
    : m_bVert(bVert)
    , m_pSbHost(pCB)
    , m_iFrame(0)
    , m_fadeMode(FADE_STOP)
    , m_iHitPart(-1)
    , m_iClickPart(-1)
    , m_nClickPos(-1)
    , m_fHoverProgress(0.0f)
    , m_fHoverFrom(0.0f)
    , m_fHoverTarget(0.0f)
    , m_dwHoverStart(0)
    , m_bHoverAnimating(FALSE)
    , m_fHoverPendingTarget(0.0f)
    , m_bHoverPending(FALSE)
{
    SASSERT(m_pSbHost);
}

void SScrollBarHandler::SetVertical(bool bVert)
{
    m_bVert = bVert;
}

void SScrollBarHandler::OnNextFrame()
{
    bool bKeep = false;
    if (m_fadeMode != FADE_STOP)
    {
        if (m_iFrame > 0 && m_iFrame < m_pSbHost->GetScrollFadeFrames())
        {
            m_iFrame += GetFadeStep();
            m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
            bKeep = true;
        }
        else
        {
            m_fadeMode = FADE_STOP;
        }
    }
    if (m_bHoverAnimating)
    {
        const DWORD dwElapsed = GetTickCount() - m_dwHoverStart;
        const float fRaw = dwElapsed >= kHoverAnimationDuration ? 1.0f : (float)dwElapsed / kHoverAnimationDuration;
        const float fEased = ScrollBarHoverEase(fRaw);
        m_fHoverProgress = m_fHoverFrom + (m_fHoverTarget - m_fHoverFrom) * fEased;
        if (fRaw >= 1.0f)
        {
            m_fHoverProgress = m_fHoverTarget;
            m_bHoverAnimating = FALSE;
        }
        else
        {
            bKeep = true;
        }
        m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
    }
    if (!bKeep)
    {
        ISwndContainer *pContainer = GetContainer();
        if (pContainer)
            pContainer->UnregisterTimelineHandler(this);
    }
}

/**
 * @def        THUMB_MINSIZE
 * @brief      Minimum size for the scrollbar thumb.
 */
#define THUMB_MINSIZE 18.f
int SScrollBarHandler::GetThumbMinSize() const
{
    static SLayoutSize kMinThumbSize(THUMB_MINSIZE);
    int nScale = 100;
    ISwndContainer *pContainer = m_pSbHost->GetScrollBarContainer();
    if (pContainer)
        nScale = pContainer->GetScale();
    return kMinThumbSize.toPixelSize(nScale);
}

CRect SScrollBarHandler::GetPartRect(int iPart) const
{
    SASSERT(m_pSbHost->GetScrollBarSkin(m_bVert));
    const SCROLLINFO *pSi = m_pSbHost->GetScrollBarInfo(m_bVert);
    __int64 nTrackPos = pSi->nTrackPos;
    if (pSi->nPage == 0)
        return CRect();
    int nMax = pSi->nMax;
    if (nMax < pSi->nMin + (int)pSi->nPage - 1)
        nMax = pSi->nMin + pSi->nPage - 1;

    if (nTrackPos == -1)
        nTrackPos = pSi->nPos;
    CRect rcAll = m_pSbHost->GetScrollBarRect(m_bVert);
    int nLength = (IsVertical() ? rcAll.Height() : rcAll.Width());
    if (nLength <= 0)
        return CRect();

    int nArrowHei = m_pSbHost->GetScrollBarArrowSize(m_bVert);
    int nInterHei = nLength - 2 * nArrowHei;
    if (nInterHei < 0)
        nInterHei = 0;
    int nSlideHei = pSi->nPage * nInterHei / (nMax - pSi->nMin + 1);
    if (nMax == (int)(pSi->nMin + pSi->nPage - 1))
        nSlideHei = nInterHei;
    int nThumbMinSize = GetThumbMinSize();
    if (nSlideHei < nThumbMinSize)
        nSlideHei = nThumbMinSize;
    if (nInterHei < nThumbMinSize)
        nSlideHei = 0;
    int nEmptyHei = nInterHei - nSlideHei;
    if (nInterHei == 0)
        nArrowHei = nLength / 2;
    CRect rcRet(0, 0, rcAll.Width(), nArrowHei);
    if (iPart == kSbRail)
    {
        rcRet = CRect(0, 0, rcAll.Width(), nLength);
        rcRet.DeflateRect(0, nArrowHei);
        goto end;
    }
    if (iPart == SB_LINEUP)
        goto end;
    rcRet.top = rcRet.bottom;
    if ((pSi->nMax - pSi->nMin - pSi->nPage + 1) == 0)
        rcRet.bottom += nEmptyHei / 2;
    else
        rcRet.bottom += (int)(nEmptyHei * nTrackPos / (pSi->nMax - pSi->nMin - pSi->nPage + 1));
    if (iPart == SB_PAGEUP)
        goto end;
    rcRet.top = rcRet.bottom;
    rcRet.bottom += nSlideHei;
    if (iPart == SB_THUMBTRACK)
        goto end;
    rcRet.top = rcRet.bottom;
    rcRet.bottom = nLength - nArrowHei;
    if (iPart == SB_PAGEDOWN)
        goto end;
    rcRet.top = rcRet.bottom;
    rcRet.bottom = nLength;
    if (iPart == SB_LINEDOWN)
        goto end;
end:
    if (!IsVertical())
    {
        rcRet.left = rcRet.top;
        rcRet.right = rcRet.bottom;
        rcRet.top = 0;
        rcRet.bottom = rcAll.Height();
    }
    rcRet.OffsetRect(rcAll.TopLeft());
    return rcRet;
}

bool SScrollBarHandler::IsVertical() const
{
    return m_bVert;
}

ISwndContainer *SScrollBarHandler::GetContainer()
{
    return m_pSbHost->GetScrollBarContainer();
}

const IInterpolator *SScrollBarHandler::GetInterpolator() const
{
    return m_pSbHost->GetScrollInterpolator();
    ;
}

int SScrollBarHandler::HitTest(CPoint pt) const
{
    static const int parts[] = {
        SB_LINEUP, SB_PAGEUP, SB_THUMBTRACK, SB_PAGEDOWN, SB_LINEDOWN,
    };
    for (int i = 0; i < ARRAYSIZE(parts); i++)
    {
        CRect rc = GetPartRect(parts[i]);
        if (rc.PtInRect(pt))
            return parts[i];
    }
    return -1;
}

void SScrollBarHandler::OnDraw(IRenderTarget *pRT, int iPart) const
{
    CRect rcPart = GetPartRect(iPart);
    DWORD dwState = GetPartState(iPart);
    if (iPart == kSbRail)
        iPart = SB_PAGEUP;
    BYTE byAlpha = GetAlpha(iPart);
    const DWORD dwSbState = MAKESBSTATE(iPart, dwState, IsVertical());
    ISkinObj *pSkin = m_pSbHost->GetScrollBarSkin(IsVertical());
    if (!pSkin)
        return;
    if (pSkin->IsClass(SSkinScrollbar::GetClassName()))
    {
        const BOOL bEnabled = m_pSbHost->IsScrollBarEnable(IsVertical());
        const float fHover = (bEnabled && dwState != SBST_INACTIVE) ? m_fHoverProgress : 0.0f;
        static_cast<SSkinScrollbar *>(pSkin)->DrawByStateAnimated(pRT, rcPart, dwSbState, byAlpha, fHover);
    }
    else
    {
        pSkin->DrawByState2(pRT, rcPart, dwSbState, byAlpha);
    }
}

void SScrollBarHandler::OnTimer(char id)
{
    if (id == IScrollBarHost::Timer_Wait)
    {
        m_pSbHost->OnScrollKillTimer(m_bVert, IScrollBarHost::Timer_Wait);
        m_pSbHost->OnScrollSetTimer(m_bVert, IScrollBarHost::Timer_Go, IScrollBarHost::kTime_Go);
    }
    else if (id == IScrollBarHost::Timer_Go)
    {
        SASSERT(m_iClickPart != -1);
        SASSERT(m_iClickPart != SB_THUMBTRACK);
        if (m_iClickPart == m_iHitPart)
        {
            if (m_iClickPart == SB_PAGEUP || m_iClickPart == SB_PAGEDOWN)
            {
                int iHitPart = HitTest(m_ptCursor);
                if (iHitPart == SB_THUMBTRACK)
                    return;
            }
            m_pSbHost->OnScrollCommand(m_bVert, m_iClickPart, 0);
        }
    }
    else if (id == IScrollBarHost::Timer_WheelHide)
    {
        m_pSbHost->OnScrollKillTimer(m_bVert, IScrollBarHost::Timer_WheelHide);
        // Only hide if not being dragged, not hovered, and currently visible
        if (m_iClickPart == -1 && m_iHitPart == -1 && m_iFrame > 0 && m_fadeMode != FADEOUT)
        {
            if (m_fadeMode == FADEIN)
            {
                m_fadeMode = FADEOUT; // reverse from current position
            }
            else
            {
                m_iFrame = m_pSbHost->GetScrollFadeFrames() - 1;
                m_fadeMode = FADEOUT;
                GetContainer()->RegisterTimelineHandler(this);
            }
        }
    }
    else if (id == IScrollBarHost::Timer_HoverDelay || id == IScrollBarHost::Timer_HoverDelayHorz)
    {
        m_pSbHost->OnScrollKillTimer(m_bVert, id);
        if (!m_bHoverPending)
            return;
        m_bHoverPending = FALSE;
        const bool bEnabled = m_pSbHost->IsScrollBarEnable(m_bVert) ? true : false;
        const bool bHover = bEnabled && (m_iHitPart != -1 || m_iClickPart != -1);
        if ((m_fHoverPendingTarget > 0.5f) != bHover)
            return;
        StartHoverAnimation(m_fHoverPendingTarget);
    }
}

void SScrollBarHandler::OnDestroy()
{
    m_pSbHost->OnScrollKillTimer(m_bVert, IScrollBarHost::Timer_WheelHide);
    CancelHoverPendingAnimation();
    if (m_fadeMode != FADE_STOP || m_bHoverAnimating)
    {
        m_fadeMode = FADE_STOP;
        m_bHoverAnimating = FALSE;
        ISwndContainer *pContainer = GetContainer();
        if (pContainer)
            pContainer->UnregisterTimelineHandler(this);
    }
}

void SScrollBarHandler::OnMouseHover(CPoint pt)
{
    if (!m_pSbHost->IsScrollBarEnable(m_bVert))
        return;

    if (m_iClickPart == SB_THUMBTRACK)
        return;

    if (m_iClickPart == -1)
    {
        m_ptCursor = pt;
        int iNewHit = HitTest(pt);
        if (iNewHit != m_iHitPart)
        {
            m_iHitPart = iNewHit;
            m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
        }
        if (m_pSbHost->GetScrollFadeFrames() > 0)
        {
            // Kill pending wheel hide timer when hovering
            m_pSbHost->OnScrollKillTimer(m_bVert, IScrollBarHost::Timer_WheelHide);
            m_iFrame = 1;
            m_fadeMode = FADEIN; // to show
            GetContainer()->RegisterTimelineHandler(this);
        }
    }
    else
    {
        m_ptCursor = pt;
        m_iHitPart = HitTest(pt); // update hit part.
        m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
    }
    UpdateHoverAnimation();
}

void SScrollBarHandler::OnMouseWheel()
{
    if (!m_pSbHost->IsScrollBarEnable(m_bVert))
        return;

    if (m_iClickPart == SB_THUMBTRACK)
        return;

    if (m_pSbHost->GetScrollFadeFrames() <= 0)
        return;

    // Kill pending hide timer
    m_pSbHost->OnScrollKillTimer(m_bVert, IScrollBarHost::Timer_WheelHide);

    // Fade in if not fully visible
    if (m_fadeMode == FADEOUT)
    {
        m_fadeMode = FADEIN; // reverse direction, keep current frame
    }
    else if (m_fadeMode == FADE_STOP && m_iFrame < m_pSbHost->GetScrollFadeFrames())
    {
        m_iFrame = 1;
        m_fadeMode = FADEIN;
        GetContainer()->RegisterTimelineHandler(this);
    }
    // else: already fading in or fully visible

    // Restart hide timer (2s after last wheel event)
    m_pSbHost->OnScrollSetTimer(m_bVert, IScrollBarHost::Timer_WheelHide, IScrollBarHost::kTime_WheelHide);
}

void SScrollBarHandler::OnMouseLeave()
{
    if (!m_pSbHost->IsScrollBarEnable(m_bVert))
        return;

    if (m_iClickPart == SB_THUMBTRACK)
        return;

    int iOldHit = m_iHitPart;
    m_iHitPart = -1;

    if (m_iClickPart == -1)
    {
        // Kill pending wheel hide timer, mouse leave takes over
        m_pSbHost->OnScrollKillTimer(m_bVert, IScrollBarHost::Timer_WheelHide);
        if (m_pSbHost->GetScrollFadeFrames() == 0)
        {
            if (iOldHit != -1)
                m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
        }
        else
        {
            m_iFrame = m_pSbHost->GetScrollFadeFrames() - 1;
            m_fadeMode = FADEOUT; // to hide
            GetContainer()->RegisterTimelineHandler(this);
        }
    }
    else
    {
        m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
    }
    UpdateHoverAnimation();
}

void SScrollBarHandler::OnMouseMove(CPoint pt)
{
    if (!m_pSbHost->IsScrollBarEnable(m_bVert))
        return;

    m_ptCursor = pt;
    int iNewHit = HitTest(pt);
    if (m_iClickPart == -1)
    {
        if (iNewHit != m_iHitPart)
        {
            m_iHitPart = iNewHit;
            m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
        }
    }
    else if (m_iClickPart == SB_THUMBTRACK)
    { // draging.
        CRect rcWnd = m_pSbHost->GetScrollBarRect(m_bVert);
        int nInterHei = (IsVertical() ? rcWnd.Height() : rcWnd.Width()) - 2 * m_pSbHost->GetScrollBarArrowSize(m_bVert);
        const SCROLLINFO *psi = m_pSbHost->GetScrollBarInfo(m_bVert);
        int nSlideHei = psi->nPage * nInterHei / (psi->nMax - psi->nMin + 1);
        int nThumbMinSize = GetThumbMinSize();
        if (nSlideHei < nThumbMinSize)
            nSlideHei = nThumbMinSize;
        if (nInterHei < nThumbMinSize)
            nSlideHei = 0;
        int nEmptyHei = nInterHei - nSlideHei;
        int nDragLen = IsVertical() ? (pt.y - m_ptClick.y) : (pt.x - m_ptClick.x);
        int nSlide = (int)((nEmptyHei == 0) ? 0 : (nDragLen * (__int64)(psi->nMax - psi->nMin - psi->nPage + 1) / nEmptyHei));
        int nNewTrackPos = m_nClickPos + nSlide;
        if (nNewTrackPos < psi->nMin)
        {
            nNewTrackPos = psi->nMin;
        }
        else if (nNewTrackPos > (int)(psi->nMax - psi->nMin - psi->nPage + 1))
        {
            nNewTrackPos = psi->nMax - psi->nMin - psi->nPage + 1;
        }
        if (nNewTrackPos != psi->nTrackPos)
        {
            m_pSbHost->OnScrollUpdateThumbTrack(m_bVert, nNewTrackPos);
        }
        m_iHitPart = iNewHit;
    }
    else if (m_iHitPart != iNewHit)
    {
        m_iHitPart = iNewHit;
        if (m_iHitPart == m_iClickPart)
        {
            m_pSbHost->OnScrollSetTimer(m_bVert, IScrollBarHost::Timer_Go, IScrollBarHost::kTime_Go);
        }
        else
        {
            m_pSbHost->OnScrollKillTimer(m_bVert, IScrollBarHost::Timer_Go);
        }
        m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
    }
    UpdateHoverAnimation();
}

void SScrollBarHandler::OnMouseUp(CPoint pt)
{
    if (!m_pSbHost->IsScrollBarEnable(m_bVert))
        return;

    int iClickPart = m_iClickPart;
    SASSERT(iClickPart != -1);
    m_iClickPart = -1;
    m_nClickPos = -1;
    m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
    m_pSbHost->OnScrollKillTimer(m_bVert, IScrollBarHost::Timer_Wait);
    m_pSbHost->OnScrollKillTimer(m_bVert, IScrollBarHost::Timer_Go);

    if (iClickPart == SB_THUMBTRACK)
    {
        SCROLLINFO *psi = const_cast<SCROLLINFO *>(m_pSbHost->GetScrollBarInfo(m_bVert));
        if (psi->nTrackPos != -1)
        {
            m_pSbHost->OnScrollCommand(m_bVert, SB_THUMBPOSITION, psi->nTrackPos);
            psi->nTrackPos = -1;
        }
    }

    if (iClickPart != -1 && m_iHitPart == -1)
    {
        OnMouseLeave();
    }
    UpdateHoverAnimation();
}

bool SScrollBarHandler::OnMouseDown(CPoint pt)
{
    if (!m_pSbHost->IsScrollBarEnable(m_bVert))
        return false;
    int iClickPart = HitTest(pt);
    if (iClickPart == -1)
        return false;
    m_iClickPart = iClickPart;
    m_ptClick = pt;
    if (m_fadeMode != FADE_STOP)
    {
        m_iFrame = m_pSbHost->GetScrollFadeFrames(); // stop animate
        m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
    }
    else
    {
        m_pSbHost->OnScrollUpdatePart(m_bVert, -1);
    }

    const SCROLLINFO *psi = m_pSbHost->GetScrollBarInfo(m_bVert);
    if (iClickPart != SB_THUMBTRACK)
        m_pSbHost->OnScrollCommand(m_bVert, iClickPart, 0);

    m_nClickPos = psi->nPos;

    switch (m_iClickPart)
    {
    case SB_LINEUP:
    case SB_LINEDOWN:
    case SB_PAGEUP:
    case SB_PAGEDOWN:
        m_pSbHost->OnScrollSetTimer(m_bVert, IScrollBarHost::Timer_Wait, IScrollBarHost::kTime_Wait);
        break;
    }
    UpdateHoverAnimation();
    return true;
}

BYTE SScrollBarHandler::GetAlpha(int iPart) const
{
    if (m_pSbHost->GetScrollFadeFrames() <= 0)
        return 0xFF;
    float fProg = GetInterpolator()->getInterpolation(m_iFrame * 1.0f / m_pSbHost->GetScrollFadeFrames());
    if (iPart == SB_THUMBTRACK)
    {
        return (BYTE)(fProg * (0xFF - m_pSbHost->GetScrollThumbTrackMinAlpha()) + m_pSbHost->GetScrollThumbTrackMinAlpha());
    }
    else
    {
        return (BYTE)(fProg * 0xFF);
    }
}

int SScrollBarHandler::GetFadeStep() const
{
    switch (m_fadeMode)
    {
    case FADEIN:
        return 1;
    case FADEOUT:
        return -1;
    case FADE_STOP:
    default:
        return 0;
    }
}

int SScrollBarHandler::GetHitPart() const
{
    return m_iHitPart;
}

int SScrollBarHandler::GetClickPart() const
{
    return m_iClickPart;
}

DWORD SScrollBarHandler::GetPartState(int iPart) const
{
    if (iPart == kSbRail)
    {
        if (!m_pSbHost->IsScrollBarEnable(m_bVert))
            return SBST_NORMAL;
        if (m_iClickPart != -1)
            return SBST_PUSHDOWN;
        if (m_iHitPart != -1)
            return SBST_HOVER;
        return SBST_NORMAL;
    }
    if (!m_pSbHost->IsScrollBarEnable(m_bVert))
        return SBST_INACTIVE;

    DWORD dwState = SBST_NORMAL;
    if (iPart == m_iClickPart && (m_iClickPart == m_iHitPart || m_iClickPart == SB_THUMBTRACK))
        dwState = SBST_PUSHDOWN;
    else if (m_iHitPart != -1 || m_iClickPart != -1)
        dwState = SBST_HOVER;
    return dwState;
}

void SScrollBarHandler::UpdateHoverAnimation()
{
    const bool bEnabled = m_pSbHost->IsScrollBarEnable(m_bVert) ? true : false;
    const bool bHovered = m_iHitPart != -1 || m_iClickPart != -1;
    if (!bEnabled)
    {
        CancelHoverPendingAnimation();
        if (m_fHoverProgress > 0.0f || (m_bHoverAnimating && m_fHoverTarget > 0.0f))
            StartHoverAnimation(0.0f);
        return;
    }
    if (bHovered)
    {
        const bool bImmediate = m_iClickPart != -1;
        if (m_bHoverPending)
        {
            if (m_fHoverPendingTarget > 0.5f && !bImmediate)
                return;
            CancelHoverPendingAnimation();
        }
        if (m_bHoverAnimating)
        {
            if (m_fHoverTarget == 1.0f)
                return;
            StartHoverAnimation(1.0f);
            return;
        }
        if (m_fHoverProgress >= 1.0f)
            return;
        if (m_fHoverProgress > 0.0f || bImmediate)
            StartHoverAnimation(1.0f);
        else
            ScheduleHoverAnimation(1.0f, IScrollBarHost::kTime_HoverEnter);
        return;
    }
    // Leaving: wait briefly before collapsing so edge jitter and quick re-entry
    // do not repeatedly restart the transition.
    if (m_bHoverPending)
    {
        if (m_fHoverPendingTarget < 0.5f)
            return;
        CancelHoverPendingAnimation();
        if (m_fHoverProgress <= 0.0f && !m_bHoverAnimating)
            return;
    }
    if (m_bHoverAnimating)
    {
        if (m_fHoverTarget == 0.0f)
            return;
        ScheduleHoverAnimation(0.0f, IScrollBarHost::kTime_HoverLeave);
        return;
    }
    if (m_fHoverProgress <= 0.0f)
        return;
    ScheduleHoverAnimation(0.0f, IScrollBarHost::kTime_HoverLeave);
}

void SScrollBarHandler::StartHoverAnimation(float fTarget)
{
    if (m_bHoverAnimating)
    {
        if (m_fHoverTarget == fTarget)
            return;
    }
    else if (m_fHoverProgress == fTarget)
    {
        return;
    }
    m_fHoverFrom = m_fHoverProgress;
    m_fHoverTarget = fTarget;
    m_dwHoverStart = GetTickCount();
    m_bHoverAnimating = TRUE;
    ISwndContainer *pContainer = GetContainer();
    if (pContainer)
    {
        pContainer->RegisterTimelineHandler(this);
    }
    else
    {
        m_fHoverProgress = fTarget;
        m_bHoverAnimating = FALSE;
    }
}

void SScrollBarHandler::ScheduleHoverAnimation(float fTarget, UINT uDelay)
{
    if (m_bHoverPending)
    {
        if (m_fHoverPendingTarget == fTarget)
            return;
        CancelHoverPendingAnimation();
    }
    m_bHoverPending = TRUE;
    m_fHoverPendingTarget = fTarget;
    m_pSbHost->OnScrollSetTimer(m_bVert, ScrollBarHoverTimerId(m_bVert), uDelay);
}

void SScrollBarHandler::CancelHoverPendingAnimation()
{
    if (!m_bHoverPending)
        return;
    m_bHoverPending = FALSE;
    m_pSbHost->OnScrollKillTimer(m_bVert, ScrollBarHoverTimerId(m_bVert));
}

void SScrollBarHandler::OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer)
{
    if (pOldContainer)
        pOldContainer->UnregisterTimelineHandler(this);
    if (pNewContainer && (m_fadeMode != FADE_STOP || m_bHoverAnimating))
        pNewContainer->RegisterTimelineHandler(this);
}

BOOL SScrollBarHandler::IsThumbTracking() const
{
    return m_iClickPart == SB_THUMBTRACK;
}
SNSEND
