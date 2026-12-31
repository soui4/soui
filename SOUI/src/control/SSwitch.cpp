#include <souistd.h>
#include "control/SSwitch.h"
#include <animation/SInterpolatorImpl.h>
#include <core/Svg.h>
#include <math.h>

SNSBEGIN

namespace
{
// Fraction of the thumb travel that may overshoot toward the target state.
static const float kMaxSwitchOverscroll = 0.18f;
// Gallery thumb geometry in the 21x21 skin cell.
static const float kSwitchThumbNormalRadius = 6.5f;
static const float kSwitchCapsuleHeight = 14.0f;
static const float kSwitchCapsuleMaxWidth = 18.0f;
// Press-in matches the capsule expansion; press-out shares the colour fade
// window so the circle resolves in step with the accent colour transition.
static const long kSwitchColorDuration = 120;
static const long kSwitchPressInDuration = 180;
static const long kSwitchPressOutDuration = 120;

static float Clamp01(float f)
{
    if (f < 0.0f)
        return 0.0f;
    if (f > 1.0f)
        return 1.0f;
    return f;
}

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

        // x(t) is monotonic in [0, 1] for the control points used here. Solve
        // x(t) = input, then evaluate y(t) on the same parameter.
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

SSwitch::SSwitch()
    : m_pSkin(GETBUILTINSKIN(SKIN_SYS_SWITCH_BG))
    , m_pSkinForce(GETBUILTINSKIN(SKIN_SYS_SWITCH))
    , m_crThumbColor(CR_INVALID)
    , m_crThumbCheckedColor(CR_INVALID)
    , m_animator(NULL)
    , m_hoverAnimator(NULL)
    , m_colorAnimator(NULL)
    , m_pressAnimator(NULL)
    , m_fHoverScale(1.0f)
    , m_fHoverProgress(0.0f)
    , m_fHoverTarget(0.0f)
    , m_fColorProgress(1.0f)
    , m_fPressProgress(0.0f)
    , m_fPressTarget(0.0f)
    , m_fToggleFrom(0.0f)
    , m_fToggleTo(0.0f)
    , m_fDragFraction(0.0f)
    , m_ptDragStart(0, 0)
    , m_nDragOffset(0)
    , m_bTrackStates(FALSE)
    , m_bTogglePressed(FALSE)
    , m_bColorFromPressed(FALSE)
    , m_bDragging(FALSE)
    , m_bDragMoved(FALSE)
    , m_bPendingToggle(FALSE)
{
    m_animator.Attach(SApplication::getSingletonPtr()->CreateValueAnimatorByName(SFloatAnimator::GetClassName()));
    m_animator->setDuration(200);
    m_animator->addListener(this);
    m_animator->addUpdateListener(this);

    m_hoverAnimator.Attach(new SFloatAnimator());
    m_hoverAnimator->setDuration(180);
    m_hoverAnimator->addUpdateListener(this);

    // Colour changes finish before the 200ms slide completes.
    m_colorAnimator.Attach(new SFloatAnimator());
    m_colorAnimator->setDuration(kSwitchColorDuration);
    m_colorAnimator->addUpdateListener(this);

    m_pressAnimator.Attach(new SFloatAnimator());
    m_pressAnimator->setDuration(kSwitchPressInDuration);
    m_pressAnimator->addUpdateListener(this);

    // Fluent standard curve cubic-bezier(0.8, 0, 0.2, 1) for the slide and
    // decelerate curve cubic-bezier(0.1, 0.9, 0.2, 1) for hover/colour fades.
    SAutoRefPtr<IInterpolator> pSlideCurve(new SCubicBezierInterpolator(0.8f, 0.0f, 0.2f, 1.0f), FALSE);
    SAutoRefPtr<IInterpolator> pFadeCurve(new SCubicBezierInterpolator(0.1f, 0.9f, 0.2f, 1.0f), FALSE);
    m_animator->setInterpolator(pSlideCurve);
    m_hoverAnimator->setInterpolator(pFadeCurve);
    m_colorAnimator->setInterpolator(pFadeCurve);
    m_pressAnimator->setInterpolator(pSlideCurve);
}

SSwitch::~SSwitch()
{
}

void SSwitch::onAnimationEnd(IValueAnimator *pAnimator)
{
    if (pAnimator != m_animator)
        return;
    SLOGI2("switch") << "fraction:" << pAnimator->getAnimatedFraction();
    m_bTogglePressed = FALSE;
    m_bColorFromPressed = FALSE;
    SetCheck(m_fToggleTo > 0.5f);
    // The release press-out animation runs alongside the colour fade from
    // StartToggle, so nothing is left to snap back here.
    ResetPressAnimation();
    Invalidate();
    if (m_bPendingToggle)
    {
        // 当前动画结束后再启动积压的那一次 toggle。不能在 onAnimationEnd 里同步
        // start 同一个 animator：endAnimation 收尾还会 removeAnimationCallback，
        // 会把新注册的 timeline 回调摘掉，所以延到下一拍定时器里启动。
        SetTimer(1, 1);
    }
}

void SSwitch::OnTimer(char cTimerID)
{
    if (cTimerID != 1)
        return;
    KillTimer(1);
    if (!m_bPendingToggle)
        return;
    m_bPendingToggle = FALSE;
    // DoToggle 若发现动画仍在跑，会重新记下这次积压，并在该动画结束时再排一拍。
    DoToggle();
}

void SSwitch::DoToggle()
{
    if (!m_animator || !GetContainer())
        return;
    // 动画期间只积压一次 toggle：当前动画完整播完后自动再触发一次；
    // 已有积压事件时继续输入直接丢弃，避免高频点击把状态队列无限拉长。
    // 鼠标和键盘必须走同一条路径：运行中直接 start 同一个 animator 会重置
    // 进度并重复注册 timeline 回调，而 IsChecked() 在动画结束前还是旧值。
    if (m_animator->isRunning())
    {
        if (!m_bPendingToggle)
            m_bPendingToggle = TRUE;
        return;
    }
    if (m_bPendingToggle)
        return; // 已排队等待下一拍启动，新的输入直接丢弃
    BOOL bChecked = IsChecked();
    m_animator->SetID(bChecked);
    StartToggle(bChecked ? 1.0f : 0.0f, !bChecked);
}

void SSwitch::StartToggle(float fFrom, BOOL bToChecked)
{
    if (!m_animator)
        return;
    if (m_animator->isRunning())
        m_animator->end();

    if (m_bTrackStates)
    {
        float fMin = -kMaxSwitchOverscroll;
        float fMax = 1.0f + kMaxSwitchOverscroll;
        if (fFrom < fMin)
            fFrom = fMin;
        else if (fFrom > fMax)
            fFrom = fMax;
    }
    else
    {
        fFrom = Clamp01(fFrom);
    }
    float fTo = bToChecked ? 1.0f : 0.0f;
    BOOL bOldChecked = IsChecked();
    BOOL bColorChange = (bOldChecked != bToChecked) ? TRUE : FALSE;
    m_fToggleFrom = fFrom;
    m_fToggleTo = fTo;
    if (!GetContainer() || (!bColorChange && fabs(fTo - fFrom) < 0.0001f))
    {
        m_bTogglePressed = FALSE;
        m_bColorFromPressed = FALSE;
        m_fColorProgress = 1.0f;
        SetCheck(bToChecked);
        if (m_bTrackStates && m_fPressProgress > 0.0001f)
        {
            m_fPressTarget = -1.0f;
            StartPressAnimation(0.0f);
        }
        else
        {
            ResetPressAnimation();
        }
        Invalidate();
        return;
    }
    BOOL bFromPressed = m_bTogglePressed;
    m_bTogglePressed = FALSE;
    if (m_bTrackStates && bColorChange)
        StartColorTransition(bOldChecked, bToChecked, bFromPressed);
    else
        m_fColorProgress = 1.0f;
    // Release the capsule in the same 120ms window as the colour fade.
    if (m_bTrackStates && m_fPressProgress > 0.0001f)
    {
        m_fPressTarget = -1.0f;
        StartPressAnimation(0.0f);
    }
    else
    {
        ResetPressAnimation();
    }
    m_animator->SetID(bOldChecked);
    m_animator->start(GetContainer());
    Invalidate();
}

void SSwitch::StartColorTransition(BOOL bFromChecked, BOOL bToChecked, BOOL bFromPressed)
{
    if (!m_colorAnimator)
    {
        m_fColorProgress = 1.0f;
        return;
    }
    if (m_colorAnimator->isRunning())
        m_colorAnimator->end();
    m_bColorFromPressed = bFromPressed ? TRUE : FALSE;
    m_fColorProgress = 0.0f;
    if (bFromChecked == bToChecked || !GetContainer())
    {
        m_fColorProgress = 1.0f;
        return;
    }
    m_colorAnimator->setRange(0.0f, 1.0f);
    m_colorAnimator->start(GetContainer());
    Invalidate();
}

void SSwitch::StartHoverAnimation(float fTarget)
{
    if (!m_hoverAnimator)
        return;
    fTarget = Clamp01(fTarget);
    if (fabs(m_fHoverTarget - fTarget) < 0.0001f)
        return;
    m_fHoverTarget = fTarget;

    float fFrom = GetHoverFraction();
    if (m_hoverAnimator->isRunning())
    {
        fFrom = Clamp01(m_hoverAnimator->getValue());
        m_hoverAnimator->end();
    }
    m_fHoverProgress = fFrom;
    if (fabs(fTarget - fFrom) < 0.0001f || !GetContainer())
    {
        m_fHoverProgress = fTarget;
        Invalidate();
        return;
    }
    m_hoverAnimator->setRange(fFrom, fTarget);
    m_hoverAnimator->start(GetContainer());
}

void SSwitch::StartPressAnimation(float fTarget)
{
    if (!m_pressAnimator)
        return;
    fTarget = Clamp01(fTarget);
    if (fabs(m_fPressTarget - fTarget) < 0.0001f)
        return;
    m_fPressTarget = fTarget;
    float fFrom = Clamp01(m_fPressProgress);
    if (m_pressAnimator->isRunning())
    {
        fFrom = Clamp01(m_pressAnimator->getValue());
        m_pressAnimator->end();
    }
    m_fPressProgress = fFrom;
    if (fabs(fTarget - fFrom) < 0.0001f || !GetContainer())
    {
        m_fPressProgress = fTarget;
        Invalidate();
        return;
    }
    m_pressAnimator->setDuration(fTarget < 0.5f ? kSwitchPressOutDuration : kSwitchPressInDuration);
    SAutoRefPtr<IInterpolator> pCurve;
    if (fTarget < 0.5f)
        pCurve.Attach(new SCubicBezierInterpolator(0.1f, 0.9f, 0.2f, 1.0f));
    else
        pCurve.Attach(new SCubicBezierInterpolator(0.8f, 0.0f, 0.2f, 1.0f));
    m_pressAnimator->setInterpolator(pCurve);
    m_pressAnimator->setRange(fFrom, fTarget);
    m_pressAnimator->start(GetContainer());
}

void SSwitch::ResetPressAnimation()
{
    if (m_pressAnimator && m_pressAnimator->isRunning())
        m_pressAnimator->end();
    m_fPressProgress = 0.0f;
    m_fPressTarget = 0.0f;
}

void SSwitch::onAnimationUpdate(IValueAnimator *pAnimator)
{
    if (pAnimator == m_hoverAnimator)
    {
        float fProgress = Clamp01(m_hoverAnimator->getValue());
        if (fabs(fProgress - m_fHoverProgress) > 0.0001f)
        {
            m_fHoverProgress = fProgress;
            Invalidate();
        }
        return;
    }
    if (pAnimator == m_colorAnimator)
    {
        float fProgress = Clamp01(m_colorAnimator->getValue());
        if (fabs(fProgress - m_fColorProgress) > 0.0001f)
        {
            m_fColorProgress = fProgress;
            Invalidate();
        }
        return;
    }
    if (pAnimator == m_pressAnimator)
    {
        float fProgress = Clamp01(m_pressAnimator->getValue());
        if (fabs(fProgress - m_fPressProgress) > 0.0001f)
        {
            m_fPressProgress = fProgress;
            Invalidate();
        }
        return;
    }
    Invalidate();
}

BOOL SSwitch::IsColorChangeActive() const
{
    return m_bTrackStates && m_animator && m_animator->isRunning()
           && ((m_fToggleTo > 0.5f) != (IsChecked() != FALSE));
}

float SSwitch::GetColorWeight() const
{
    if (!IsColorChangeActive())
        return 1.0f;
    if (m_colorAnimator && m_colorAnimator->isRunning())
        return Clamp01(m_colorAnimator->getValue());
    return 1.0f;
}

float SSwitch::GetHoverFraction() const
{
    return Clamp01(m_fHoverProgress);
}

float SSwitch::GetThumbFraction() const
{
    if (m_bDragging)
        return m_bTrackStates ? m_fDragFraction : Clamp01(m_fDragFraction);
    if (m_animator && m_animator->isRunning())
    {
        float fProgress = Clamp01(m_animator->getAnimatedFraction());
        float fFraction = m_fToggleFrom + (m_fToggleTo - m_fToggleFrom) * fProgress;
        return m_bTrackStates ? fFraction : Clamp01(fFraction);
    }
    return IsChecked() ? 1.0f : 0.0f;
}

float SSwitch::CalculateDragFraction(CPoint pt) const
{
    CRect rcWnd = GetWindowRect();
    if (!m_pSkinForce)
        return IsChecked() ? 1.0f : 0.0f;
    SIZE skSize = m_pSkinForce->GetSkinSize();
    int nTravel = rcWnd.Width() - skSize.cx;
    if (nTravel <= 0)
        return IsChecked() ? 1.0f : 0.0f;
    int nMinCenter = rcWnd.left + skSize.cx / 2;
    int nCenter = pt.x - m_nDragOffset;
    float fFraction = (float)(nCenter - nMinCenter) / (float)nTravel;
    if (!m_bTrackStates)
        return Clamp01(fFraction);
    if (IsChecked())
    {
        // On -> Off drags left; only the target direction may overshoot the edge.
        if (fFraction > 1.0f)
            fFraction = 1.0f;
        else if (fFraction < -kMaxSwitchOverscroll)
            fFraction = -kMaxSwitchOverscroll;
    }
    else
    {
        // Off -> On drags right; only the target direction may overshoot the edge.
        if (fFraction < 0.0f)
            fFraction = 0.0f;
        else if (fFraction > 1.0f + kMaxSwitchOverscroll)
            fFraction = 1.0f + kMaxSwitchOverscroll;
    }
    return fFraction;
}

void SSwitch::DrawTrackState(IRenderTarget *pRT, const CRect &rcWnd, DWORD dwState, BYTE byAlpha)
{
    if (m_pSkin)
        m_pSkin->DrawByState2(pRT, rcWnd, dwState, byAlpha);
}

void SSwitch::DrawTrackSingle(IRenderTarget *pRT, const CRect &rcWnd, BOOL bChecked, DWORD dwState)
{
    DWORD dwBase = bChecked ? WndState_Check : 0;
    if (dwState & WndState_Disable)
    {
        DrawTrackState(pRT, rcWnd, dwBase | WndState_Disable, 255);
        return;
    }
    if (dwState & WndState_PushDown)
    {
        DrawTrackState(pRT, rcWnd, dwBase | WndState_PushDown, 255);
        return;
    }
    float fHover = GetHoverFraction();
    if (fHover <= 0.001f)
    {
        DrawTrackState(pRT, rcWnd, dwBase, 255);
    }
    else if (fHover >= 0.999f)
    {
        DrawTrackState(pRT, rcWnd, dwBase | WndState_Hover, 255);
    }
    else
    {
        DrawTrackState(pRT, rcWnd, dwBase, 255);
        BYTE byHover = (BYTE)(fHover * 255.0f + 0.5f);
        if (byHover > 0)
            DrawTrackState(pRT, rcWnd, dwBase | WndState_Hover, byHover);
    }
}

void SSwitch::DrawTrack(IRenderTarget *pRT, const CRect &rcWnd, DWORD dwState)
{
    if (!m_pSkin)
        return;
    if (!m_bTrackStates)
    {
        m_pSkin->DrawByState(pRT, rcWnd, 0);
        return;
    }
    if (!IsColorChangeActive())
    {
        DrawTrackSingle(pRT, rcWnd, IsChecked(), dwState);
        return;
    }
    BOOL bFromChecked = IsChecked();
    BOOL bToChecked = (m_fToggleTo > 0.5f) ? TRUE : FALSE;
    float fWeight = GetColorWeight();
    if (fWeight >= 0.999f)
    {
        DrawTrackSingle(pRT, rcWnd, bToChecked, dwState);
        return;
    }
    DWORD dwTargetFlags = 0;
    if (dwState & WndState_Disable)
        dwTargetFlags = WndState_Disable;
    else if (dwState & WndState_PushDown)
        dwTargetFlags = WndState_PushDown;
    else if (dwState & WndState_Hover)
        dwTargetFlags = WndState_Hover;
    DWORD dwFromFlags = dwTargetFlags;
    if (m_bColorFromPressed)
        dwFromFlags = WndState_PushDown;
    DWORD dwFrom = (bFromChecked ? WndState_Check : 0) | dwFromFlags;
    DrawTrackState(pRT, rcWnd, dwFrom, 255);
    BYTE byNew = (BYTE)(fWeight * 255.0f + 0.5f);
    if (byNew > 0)
    {
        DWORD dwTo = (bToChecked ? WndState_Check : 0) | dwTargetFlags;
        DrawTrackState(pRT, rcWnd, dwTo, byNew);
    }
}

void SSwitch::DrawThumbByChecked(IRenderTarget *pRT, const CRect &rcDst, DWORD dwState, BOOL bChecked, BYTE byAlpha)
{
    if (!m_pSkinForce)
        return;
    DWORD dwCheckBit = bChecked ? WndState_Check : 0;
    BOOL bDisabled = (dwState & WndState_Disable) ? TRUE : FALSE;
    BOOL bCapsule = m_bTrackStates && !bDisabled
                    && (m_bTogglePressed || (dwState & WndState_PushDown) || m_fPressProgress > 0.0001f);
    if (m_bTrackStates && !bDisabled
        && m_crThumbColor != CR_INVALID && m_crThumbCheckedColor != CR_INVALID)
    {
        COLORREF cr = bChecked ? m_crThumbCheckedColor : m_crThumbColor;
        if (bCapsule)
        {
            // Keep the full hover height when fully pressed; while easing back, blend
            // toward the current circular radius so the shape resolves seamlessly.
            float fPress = Clamp01(m_fPressProgress);
            float fRestRadius = kSwitchThumbNormalRadius * (1.0f + (m_fHoverScale - 1.0f) * GetHoverFraction());
            float fHalfWidth = fRestRadius + (kSwitchCapsuleMaxWidth * 0.5f - fRestRadius) * fPress;
            float fRadiusY = fRestRadius + (kSwitchCapsuleHeight * 0.5f - fRestRadius) * fPress;
            float fWidth = fHalfWidth * 2.0f;
            float fHeight = fRadiusY * 2.0f;
            float fFraction = Clamp01(GetThumbFraction());
            float fOffset = (fHalfWidth - fRestRadius - (kSwitchCapsuleHeight * 0.5f - fRestRadius) * fPress)
                            * (1.0f - 2.0f * fFraction);
            float fX = 10.5f + fOffset - fHalfWidth;
            float fY = 10.5f - fRadiusY;
            SStringA strSvg;
            strSvg.Format(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"25\" height=\"21\" viewBox=\"-2 0 25 21\">"
                "<rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\" rx=\"%.3f\" fill=\"#%02X%02X%02X\"/></svg>",
                fX,
                fY,
                fWidth,
                fHeight,
                fRadiusY,
                GetRValue(cr),
                GetGValue(cr),
                GetBValue(cr));
            char *pszSvg = strSvg.GetBuffer(0);
            SAutoRefPtr<ISvgObj> pSvg(CreateSvgObj(pszSvg), FALSE);
            if (pSvg)
            {
                float fCellScale = (float)rcDst.Width() / 21.0f;
                int nOuterWidth = (int)floorf(25.0f * fCellScale + 0.5f);
                int nExtra = nOuterWidth - rcDst.Width();
                if (nExtra < 0)
                    nExtra = 0;
                int nLeftMargin = (int)floorf(2.0f * fCellScale + 0.5f);
                if (nLeftMargin > nExtra)
                    nLeftMargin = nExtra;
                int nRightMargin = nExtra - nLeftMargin;
                CRect rcCapsule(rcDst.left - nLeftMargin, rcDst.top, rcDst.right + nRightMargin, rcDst.bottom);
                pRT->DrawSVG(pSvg, &rcCapsule, NULL, byAlpha);
                return;
            }
        }
        else
        {
            // Draw the circular thumb as a live vector so the eased radius grows
            // continuously at sub-pixel precision without re-rasterizing the skin.
            float fRadius = kSwitchThumbNormalRadius * (1.0f + (m_fHoverScale - 1.0f) * GetHoverFraction());
            SStringA strSvg;
            strSvg.Format(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"21\" height=\"21\" viewBox=\"0 0 21 21\">"
                "<circle cx=\"10.5\" cy=\"10.5\" r=\"%.3f\" fill=\"#%02X%02X%02X\"/></svg>",
                fRadius,
                GetRValue(cr),
                GetGValue(cr),
                GetBValue(cr));
            char *pszSvg = strSvg.GetBuffer(0);
            SAutoRefPtr<ISvgObj> pSvg(CreateSvgObj(pszSvg), FALSE);
            if (pSvg)
            {
                pRT->DrawSVG(pSvg, &rcDst, NULL, byAlpha);
                return;
            }
        }
    }
    CRect rcDraw = rcDst;
    DWORD dwSkinState;
    if (bCapsule)
    {
        dwSkinState = dwCheckBit | WndState_PushDown;
    }
    else if (bDisabled)
    {
        dwSkinState = dwCheckBit | WndState_Disable;
    }
    else if (m_fHoverScale > 1.0001f)
    {
        dwSkinState = dwCheckBit;
        float fScale = 1.0f + (m_fHoverScale - 1.0f) * GetHoverFraction();
        if (fScale > 1.0001f)
        {
            int nWidth = rcDst.Width();
            int nHeight = rcDst.Height();
            if (nWidth > 0 && nHeight > 0)
            {
                // Keep the scaled frame's pixel parity equal to the base frame so
                // its centre stays on the exact same pixel centre (no vertical bias
                // on odd-sized controls such as 150% DPI).
                float fScaledH = (float)nHeight * fScale;
                int nNewHeight = (int)floorf(fScaledH + 0.5f);
                if ((nNewHeight & 1) != (nHeight & 1))
                    nNewHeight += (fScaledH >= (float)nNewHeight) ? 1 : -1;
                float fScaledW = (float)nWidth * (float)nNewHeight / (float)nHeight;
                int nNewWidth = (int)floorf(fScaledW + 0.5f);
                if ((nNewWidth & 1) != (nWidth & 1))
                    nNewWidth += (fScaledW >= (float)nNewWidth) ? 1 : -1;
                if (nNewWidth <= 0)
                    nNewWidth = nWidth;
                if (nNewHeight <= 0)
                    nNewHeight = nHeight;
                float fCenterX = ((float)rcDst.left + (float)rcDst.right) * 0.5f;
                float fCenterY = ((float)rcDst.top + (float)rcDst.bottom) * 0.5f;
                rcDraw.left = (int)floorf(fCenterX - (float)nNewWidth * 0.5f + 0.5f);
                rcDraw.top = (int)floorf(fCenterY - (float)nNewHeight * 0.5f + 0.5f);
                rcDraw.right = rcDraw.left + nNewWidth;
                rcDraw.bottom = rcDraw.top + nNewHeight;
            }
        }
    }
    else
    {
        dwSkinState = (dwState & ~WndState_Check) | dwCheckBit;
    }
    m_pSkinForce->DrawByState2(pRT, rcDraw, dwSkinState, byAlpha);
}

BOOL SSwitch::DrawOverscrollThumb(IRenderTarget *pRT, const CRect &rcWnd, const CRect &rcDst, float fFraction, DWORD dwState)
{
    if (m_crThumbColor == CR_INVALID || m_crThumbCheckedColor == CR_INVALID)
        return FALSE;
    if (dwState & WndState_Disable)
        return FALSE;

    COLORREF crFrom = IsChecked() ? m_crThumbCheckedColor : m_crThumbColor;
    COLORREF crTo = crFrom;
    float fWeight = 0.0f;
    if (IsColorChangeActive())
    {
        crTo = (m_fToggleTo > 0.5f) ? m_crThumbCheckedColor : m_crThumbColor;
        fWeight = GetColorWeight();
    }
    int r = GetRValue(crFrom);
    int g = GetGValue(crFrom);
    int b = GetBValue(crFrom);
    if (fWeight > 0.0f)
    {
        r = (int)(GetRValue(crFrom) + (GetRValue(crTo) - GetRValue(crFrom)) * fWeight + 0.5f);
        g = (int)(GetGValue(crFrom) + (GetGValue(crTo) - GetGValue(crFrom)) * fWeight + 0.5f);
        b = (int)(GetBValue(crFrom) + (GetBValue(crTo) - GetBValue(crFrom)) * fWeight + 0.5f);
    }
    if (r < 0)
        r = 0;
    else if (r > 255)
        r = 255;
    if (g < 0)
        g = 0;
    else if (g > 255)
        g = 255;
    if (b < 0)
        b = 0;
    else if (b > 255)
        b = 255;

    const float fWinW = (float)rcWnd.Width();
    const float fWinH = (float)rcWnd.Height();
    if (fWinW <= 0.0f || fWinH <= 0.0f)
        return FALSE;

    // Clip to the track's outer pill contour so the dragged thumb can touch the edge.
    const float fTrackInsetX = fWinW * (0.25f / 46.0f);
    const float fTrackInsetY = fWinH * (0.25f / 21.0f);
    const float fTrackRadius = (fWinH - 2.0f * fTrackInsetY) * 0.5f;
    if (fTrackRadius <= 0.0f)
        return FALSE;
    const float fTrackLeftCenter = fTrackInsetX + fTrackRadius;
    const float fTrackRightCenter = fWinW - fTrackInsetX - fTrackRadius;
    const float fTrackCenterY = fWinH * 0.5f;

    // Capsule inside its 21x21 skin cell, anchored to grow inward at each end.
    const float fCellW = (float)rcDst.Width();
    const float fCellH = (float)rcDst.Height();
    if (fCellW <= 0.0f || fCellH <= 0.0f)
        return FALSE;
    const float fRestRadius = kSwitchThumbNormalRadius * (1.0f + (m_fHoverScale - 1.0f) * GetHoverFraction());
    const float fPress = Clamp01(m_fPressProgress);
    const float fHalfWidthUnits = fRestRadius + (kSwitchCapsuleMaxWidth * 0.5f - fRestRadius) * fPress;
    const float fHeightUnits = 2.0f * (fRestRadius + (kSwitchCapsuleHeight * 0.5f - fRestRadius) * fPress);
    const float fWidthUnits = fHalfWidthUnits * 2.0f;
    const float fThumbWidth = fCellW * (fWidthUnits / 21.0f);
    const float fThumbHeight = fCellH * (fHeightUnits / 21.0f);
    const float fThumbRadius = fThumbHeight * 0.5f;
    const float fCellCenterX = (float)(rcDst.left - rcWnd.left) + fCellW * 0.5f;
    const float fCellCenterY = (float)(rcDst.top - rcWnd.top) + fCellH * 0.5f;
    const float fOffsetUnits = (fHalfWidthUnits - fRestRadius - (kSwitchCapsuleHeight * 0.5f - fRestRadius) * fPress)
                               * (1.0f - 2.0f * Clamp01(fFraction));
    const float fThumbCenterX = fCellCenterX + fOffsetUnits * (fCellW / 21.0f);
    const float fHalfSpan = fThumbWidth * 0.5f - fThumbRadius;
    const float fThumbLeftCenter = fThumbCenterX - fHalfSpan;
    const float fThumbRightCenter = fThumbCenterX + fHalfSpan;
    const float fThumbTop = fCellCenterY - fThumbHeight * 0.5f;
    const float fThumbCenterY = fCellCenterY;

    enum
    {
        kSteps = 32
    };
    float aLeft[kSteps + 1];
    float aRight[kSteps + 1];
    for (int i = 0; i <= kSteps; ++i)
    {
        float fY = fThumbTop + fThumbHeight * (float)i / (float)kSteps;
        float fThumbDy = fY - fThumbCenterY;
        float fTrackDy = fY - fTrackCenterY;
        float fThumbSq = fThumbRadius * fThumbRadius - fThumbDy * fThumbDy;
        float fTrackSq = fTrackRadius * fTrackRadius - fTrackDy * fTrackDy;
        float fThumbHalf = fThumbSq > 0.0f ? sqrtf(fThumbSq) : 0.0f;
        float fTrackHalf = fTrackSq > 0.0f ? sqrtf(fTrackSq) : 0.0f;
        float fThumbL = fThumbLeftCenter - fThumbHalf;
        float fThumbR = fThumbRightCenter + fThumbHalf;
        float fTrackL = fTrackLeftCenter - fTrackHalf;
        float fTrackR = fTrackRightCenter + fTrackHalf;
        float fL = fThumbL > fTrackL ? fThumbL : fTrackL;
        float fR = fThumbR < fTrackR ? fThumbR : fTrackR;
        if (fR < fL)
            fR = fL;
        aLeft[i] = fL;
        aRight[i] = fR;
    }

    SStringA strPath;
    for (int i = 0; i <= kSteps; ++i)
    {
        float fY = fThumbTop + fThumbHeight * (float)i / (float)kSteps;
        if (i == 0)
            strPath.Format("M%.2f %.2f", aRight[i], fY);
        else
            strPath.AppendFormat("L%.2f %.2f", aRight[i], fY);
    }
    for (int i = kSteps; i >= 0; --i)
    {
        float fY = fThumbTop + fThumbHeight * (float)i / (float)kSteps;
        strPath.AppendFormat("L%.2f %.2f", aLeft[i], fY);
    }
    strPath.AppendFormat("Z");

    int nW = rcWnd.Width();
    int nH = rcWnd.Height();
    SStringA strSvg;
    strSvg.Format(
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">"
        "<path d=\"",
        nW,
        nH,
        nW,
        nH);
    strSvg += strPath;
    strSvg.AppendFormat("\" fill=\"#%02X%02X%02X\"/></svg>", r, g, b);
    char *pszSvg = strSvg.GetBuffer(0);
    SAutoRefPtr<ISvgObj> pSvg(CreateSvgObj(pszSvg), FALSE);
    if (!pSvg)
        return FALSE;
    pRT->DrawSVG(pSvg, &rcWnd);
    return TRUE;
}

void SSwitch::DrawThumb(IRenderTarget *pRT, const CRect &rcWnd, const CRect &rcDst, DWORD dwState)
{
    if (!m_pSkinForce)
        return;
    BOOL bClipped = FALSE;
    int nClipState = -1;
    BOOL bCapsule = m_bTrackStates && !(dwState & WndState_Disable)
                    && (m_bTogglePressed || (dwState & WndState_PushDown) || m_fPressProgress > 0.0001f);
    if (bCapsule)
    {
        float fFraction = GetThumbFraction();
        if (fFraction < -0.0001f || fFraction > 1.0001f)
        {
            if (DrawOverscrollThumb(pRT, rcWnd, rcDst, fFraction, dwState))
                return;
            IRenderFactory *pFactory = GETRENDERFACTORY;
            SAutoRefPtr<IPathS> pClipPath;
            if (pFactory && pFactory->CreatePath(&pClipPath) && pClipPath && rcWnd.Width() > 0 && rcWnd.Height() > 0)
            {
                float fScaleX = (float)rcWnd.Width() / 46.0f;
                float fScaleY = (float)rcWnd.Height() / 21.0f;
                float fInsetX = 0.25f * fScaleX;
                float fInsetY = 0.25f * fScaleY;
                float fRadius = ((float)rcWnd.Height() - 2.0f * fInsetY) * 0.5f;
                pClipPath->addRoundRect2(
                    (float)rcWnd.left + fInsetX,
                    (float)rcWnd.top + fInsetY,
                    (float)rcWnd.right - fInsetX,
                    (float)rcWnd.bottom - fInsetY,
                    fRadius,
                    fRadius);
                pRT->SaveClip(&nClipState);
                if (SUCCEEDED(pRT->PushClipPath(pClipPath, RGN_AND, TRUE)))
                    bClipped = TRUE;
                else
                    pRT->RestoreClip(nClipState);
            }
        }
    }

    if (IsColorChangeActive())
    {
        BOOL bFromChecked = IsChecked();
        BOOL bToChecked = (m_fToggleTo > 0.5f) ? TRUE : FALSE;
        float fWeight = GetColorWeight();
        if (fWeight >= 0.999f)
        {
            DrawThumbByChecked(pRT, rcDst, dwState, bToChecked, 255);
        }
        else
        {
            DrawThumbByChecked(pRT, rcDst, dwState, bFromChecked, 255);
            BYTE byNew = (BYTE)(fWeight * 255.0f + 0.5f);
            if (byNew > 0)
                DrawThumbByChecked(pRT, rcDst, dwState, bToChecked, byNew);
        }
    }
    else if (!m_bTrackStates && m_animator && m_animator->isRunning())
    {
        BOOL bOldChecked = IsChecked();
        BOOL bTargetChecked = (m_fToggleTo > 0.5f) ? TRUE : FALSE;
        if (bOldChecked != bTargetChecked)
        {
            float fProgress = Clamp01(m_animator->getAnimatedFraction());
            BYTE byNew = (BYTE)(fProgress * 255.0f + 0.5f);
            BYTE byOld = 255 - byNew;
            if (byOld > 0)
                DrawThumbByChecked(pRT, rcDst, dwState, bOldChecked, byOld);
            if (byNew > 0)
                DrawThumbByChecked(pRT, rcDst, dwState, bTargetChecked, byNew);
        }
        else
        {
            DrawThumbByChecked(pRT, rcDst, dwState, bOldChecked, 255);
        }
    }
    else
    {
        DrawThumbByChecked(pRT, rcDst, dwState, IsChecked() ? TRUE : FALSE, 255);
    }

    if (bClipped)
        pRT->RestoreClip(nClipState);
}

void SSwitch::OnPaint(IRenderTarget *pRT)
{
    CRect rcWnd = GetWindowRect();
    DWORD dwState = GetState();
    if (m_bDragging)
        dwState |= WndState_PushDown;
    DrawTrack(pRT, rcWnd, dwState);
    if (!m_pSkinForce)
        return;
    SIZE skSize = m_pSkinForce->GetSkinSize();
    if (skSize.cx <= 0 || skSize.cy <= 0)
        return;
    int nTravel = rcWnd.Width() - skSize.cx;
    if (nTravel < 0)
        nTravel = 0;
    float fFraction = GetThumbFraction();
    int nLeft = rcWnd.left + (int)(fFraction * nTravel + 0.5f);
    int nTop = rcWnd.top + (rcWnd.Height() - skSize.cy) / 2;
    CRect rcDst(nLeft, nTop, nLeft + skSize.cx, nTop + skSize.cy);
    DrawThumb(pRT, rcWnd, rcDst, dwState);
}

void SSwitch::GetDesiredSize(SIZE *ret, int wid, int hei)
{
    if (m_pSkin)
        *ret = m_pSkin->GetSkinSize();
    else
        __baseCls::GetDesiredSize(ret, wid, hei);
}

void SSwitch::OnLButtonDown(UINT nFlags, CPoint point)
{
    __baseCls::OnLButtonDown(nFlags, point);
    m_bDragMoved = FALSE;
    m_ptDragStart = point;
    m_bDragging = FALSE;
    // Leave queued click handling to DoToggle while a slide animation is in flight.
    if (!m_animator || m_animator->isRunning())
        return;

    m_bTogglePressed = FALSE;
    m_bColorFromPressed = FALSE;
    if (m_bTrackStates)
        StartPressAnimation(1.0f);
    float fFraction = GetThumbFraction();
    m_fDragFraction = fFraction;
    CRect rcWnd = GetWindowRect();
    SIZE skSize = { 0, 0 };
    if (m_pSkinForce)
        skSize = m_pSkinForce->GetSkinSize();
    int nTravel = rcWnd.Width() - skSize.cx;
    if (nTravel <= 0)
        return;
    int nCenterX = rcWnd.left + skSize.cx / 2 + (int)(fFraction * nTravel + 0.5f);
    m_nDragOffset = point.x - nCenterX;
    m_bDragging = TRUE;
    Invalidate();
}

void SSwitch::OnMouseMove(UINT nFlags, CPoint point)
{
    __baseCls::OnMouseMove(nFlags, point);
    if (!m_bDragging)
        return;
    if (!m_bDragMoved)
    {
        int nThreshold = 4 * GetScale() / 100;
        if (nThreshold < 2)
            nThreshold = 2;
        int nDx = point.x - m_ptDragStart.x;
        if (nDx > nThreshold || nDx < -nThreshold)
            m_bDragMoved = TRUE;
    }
    if (!m_bDragMoved)
        return;
    float fFraction = CalculateDragFraction(point);
    if (fabs(fFraction - m_fDragFraction) > 0.0001f)
    {
        m_fDragFraction = fFraction;
        Invalidate();
    }
}

void SSwitch::OnLButtonUp(UINT nFlags, CPoint point)
{
    if (m_bDragging)
    {
        float fFraction = CalculateDragFraction(point);
        BOOL bWasMoved = m_bDragMoved;
        BOOL bInside = GetWindowRect().PtInRect(point) ? TRUE : FALSE;
        ReleaseCapture();
        ModifyState(0, WndState_PushDown, TRUE);
        m_bDragging = FALSE;
        m_bDragMoved = FALSE;
        if (!bWasMoved)
        {
            if (bInside)
            {
                if (m_bTrackStates)
                    m_bTogglePressed = TRUE;
                DoToggle();
            }
            else
            {
                m_bTogglePressed = FALSE;
                ResetPressAnimation();
                Invalidate();
            }
        }
        else
        {
            if (m_bTrackStates)
                m_bTogglePressed = TRUE;
            StartToggle(fFraction, fFraction >= 0.5f);
        }
        StartHoverAnimation(bInside ? 1.0f : 0.0f);
        return;
    }
    if (!(GetState() & WndState_PushDown))
        return;
    ReleaseCapture();
    ModifyState(0, WndState_PushDown, TRUE);
    if (!m_bTogglePressed)
        ResetPressAnimation();
    DoToggle();
}

void SSwitch::OnMouseHover(UINT nFlags, CPoint ptPos)
{
    __baseCls::OnMouseHover(nFlags, ptPos);
    StartHoverAnimation(1.0f);
}

void SSwitch::OnMouseLeave()
{
    __baseCls::OnMouseLeave();
    if (m_bDragging)
        return;
    StartHoverAnimation(0.0f);
}

void SSwitch::OnDestroy()
{
    if (m_hoverAnimator)
    {
        m_hoverAnimator->removeUpdateListener(this);
        m_hoverAnimator->end();
    }
    if (m_colorAnimator)
    {
        m_colorAnimator->removeUpdateListener(this);
        m_colorAnimator->end();
    }
    if (m_pressAnimator)
    {
        m_pressAnimator->removeUpdateListener(this);
        m_pressAnimator->end();
    }
    m_fPressProgress = 0.0f;
    m_fPressTarget = 0.0f;
    if (m_animator)
    {
        m_animator->removeUpdateListener(this);
        m_animator->removeListener(this);
        m_animator->end();
    }
    m_bTogglePressed = FALSE;
    m_bColorFromPressed = FALSE;
    m_bDragging = FALSE;
    m_bDragMoved = FALSE;
    m_bPendingToggle = FALSE;
    KillTimer(1);
    __baseCls::OnDestroy();
}

BOOL SSwitch::CancelCaptureMode(int reason)
{
    BOOL bWasDragging = m_bDragging;
    float fFraction = m_fDragFraction;
    m_bDragging = FALSE;
    BOOL bRet = __baseCls::CancelCaptureMode(reason);
    if (bWasDragging)
    {
        if (m_bTrackStates)
            m_bTogglePressed = TRUE;
        StartToggle(fFraction, IsChecked());
        StartHoverAnimation(0.0f);
    }
    else if (!m_bTogglePressed)
    {
        ResetPressAnimation();
    }
    return bRet;
}

void SSwitch::OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer)
{
    if (m_hoverAnimator)
    {
        if (m_hoverAnimator->isRunning())
            m_hoverAnimator->end();
        m_fHoverTarget = (GetState() & WndState_Hover) ? 1.0f : 0.0f;
        m_fHoverProgress = m_fHoverTarget;
    }
    if (m_colorAnimator && m_colorAnimator->isRunning())
        m_colorAnimator->end();
    if (m_pressAnimator)
    {
        if (m_pressAnimator->isRunning())
            m_pressAnimator->end();
        m_fPressProgress = 0.0f;
        m_fPressTarget = 0.0f;
    }
    if (m_animator && m_animator->isRunning())
        m_animator->end();
    m_fColorProgress = 1.0f;
    m_bTogglePressed = FALSE;
    m_bColorFromPressed = FALSE;
    m_bDragging = FALSE;
    m_bDragMoved = FALSE;
    __baseCls::OnContainerChanged(pOldContainer, pNewContainer);
}

void SSwitch::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == VK_SPACE)
    {
        // 与鼠标抬起共用 DoToggle：空格快速连按同样按"动画中最多积压一次"处理。
        DoToggle();
    }
    else if (nChar == VK_ESCAPE)
    {
        SetMsgHandled(FALSE);
    }
}

HRESULT SSwitch::OnAttrAnimator(const SStringW &value, BOOL bLoading)
{
    m_animator.Attach(SApplication::getSingletonPtr()->LoadValueAnimator(S_CW2T(value)));
    m_animator->addListener(this);
    m_animator->addUpdateListener(this);
    return S_FALSE;
}

HRESULT SSwitch::OnAttrCheck(const SStringW &strValue, BOOL bLoading)
{
    SetCheck(STRINGASBOOL(strValue));
    return bLoading ? S_OK : S_FALSE;
}

void SSwitch::OnScaleChanged(int scale)
{
    SWindow::OnScaleChanged(scale);
    GetScaleSkin(m_pSkin, scale);
    GetScaleSkin(m_pSkinForce, scale);
}
SNSEND
