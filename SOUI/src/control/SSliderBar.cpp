#include "souistd.h"
#include "control/SSliderBar.h"
#include "animation/SInterpolatorImpl.h"
#include <core/Svg.h>
#include <math.h>
SNSBEGIN

namespace
{
static float SliderClamp01(float f)
{
    if (f < 0.0f)
        return 0.0f;
    if (f > 1.0f)
        return 1.0f;
    return f;
}

class SSliderBezierInterpolator : public SInterpolatorBase {
  public:
    SSliderBezierInterpolator(float x1, float y1, float x2, float y2)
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

static COLORREF SliderBlendColor(COLORREF from, COLORREF to, float fWeight)
{
    fWeight = SliderClamp01(fWeight);
    int r = (int)(GetRValue(from) + (GetRValue(to) - GetRValue(from)) * fWeight + 0.5f);
    int g = (int)(GetGValue(from) + (GetGValue(to) - GetGValue(from)) * fWeight + 0.5f);
    int b = (int)(GetBValue(from) + (GetBValue(to) - GetBValue(from)) * fWeight + 0.5f);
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
    return RGBA(r, g, b, 255);
}
} // namespace

#define TIMERID_NOTIFY1 1
#define TIMERID_DELAY1  2

///////////////////////////////////////////////////////////////////////
/** SSliderBar */
SSliderBar::SSliderBar()
    : m_bDrag(FALSE)
    , m_uHtPrev(-1)
    , m_pSkinThumb(GETBUILTINSKIN(SKIN_SYS_SLIDER_THUMB))
    , m_bThumbInRail(FALSE)
    , m_bDrawRail(TRUE)
    , m_bDrawValue(TRUE)
    , m_bDragTip(FALSE)
    , m_crSep(RGBA(0, 0, 0, 255))
    , m_byThumbAlphaAni(0)
    , m_bEnableAnimate(TRUE)
    , m_crThumbBg(CR_INVALID)
    , m_crThumbBorder(CR_INVALID)
    , m_crThumbNormal(CR_INVALID)
    , m_crThumbHover(CR_INVALID)
    , m_crThumbPressed(CR_INVALID)
    , m_crThumbDisabled(CR_INVALID)
    , m_fThumbDotRadius(5.0f)
    , m_fThumbDotHoverRadius(6.0f)
    , m_fThumbDotPressedRadius(4.0f)
    , m_fThumbHoverProgress(0.0f)
    , m_fThumbHoverTarget(0.0f)
    , m_fThumbPressProgress(0.0f)
    , m_fThumbPressTarget(0.0f)
    , m_bThumbPressed(FALSE)
{
    m_evtSet.addEvent(EVENTID(EventSliderPos));
    m_evtSet.addEvent(EVENTID(EventSliderValueTip));
    m_thumbAni.Attach(new SByteAnimator);
    m_thumbAni->addUpdateListener(this);
    m_thumbAni->setDuration(200);
    m_valueAni.Attach(new SIntAnimator());
    m_valueAni->setDuration(100);
    m_valueAni->addUpdateListener(this);
    m_valueAni->addListener(this);

    SAutoRefPtr<IInterpolator> pCurve(new SSliderBezierInterpolator(0.1f, 0.9f, 0.2f, 1.0f), FALSE);
    m_thumbHoverAni.Attach(new SFloatAnimator());
    m_thumbHoverAni->setDuration(180);
    m_thumbHoverAni->setInterpolator(pCurve);
    m_thumbHoverAni->addUpdateListener(this);
    m_thumbPressAni.Attach(new SFloatAnimator());
    m_thumbPressAni->setDuration(150);
    m_thumbPressAni->setInterpolator(pCurve);
    m_thumbPressAni->addUpdateListener(this);
}

SSliderBar::~SSliderBar()
{
}

int SSliderBar::HitTest(CPoint pt)
{
    CRect rc;
    CRect rcClient = GetClientRect();
    rc = GetPartRect(rcClient, SC_THUMB);
    if (rc.PtInRect(pt))
        return SC_THUMB;

    rc = GetPartRect(rcClient, SC_SELECT);
    if (rc.PtInRect(pt))
        return SC_SELECT;

    rc = GetPartRect(rcClient, SC_RAIL);
    if (rc.PtInRect(pt))
        return SC_RAIL;

    return SC_NULL;
}

SSliderBar::RANGE SSliderBar::_GetPartRange(int nLength, int nThumbSize, BOOL bThumbInRail, int nMin, int nMax, int nValue, UINT uSBCode) const
{
    int64_t nRailLen = nLength - nThumbSize;

    int nHalfThumb = nThumbSize / 2;
    int64_t nSelect = nRailLen * (nValue - nMin) / (nMax - nMin);

    RANGE rRet = { 0 };
    switch (uSBCode)
    {
    case SC_RAILBACK: // Track background
        rRet.value1 = 0;
        rRet.value2 = nLength;
        if (!bThumbInRail)
        {
            rRet.value1 += nHalfThumb;
            rRet.value2 -= nHalfThumb;
        }
        break;
    case SC_RAIL: // Track area
        rRet.value1 = 0;
        rRet.value2 = nLength;
        rRet.value1 += nHalfThumb;
        rRet.value2 -= nHalfThumb;
        break;
    case SC_SELECT:
        // 与轨道起点对齐：轨道从 halfThumb 开始铺设，选中条也从 halfThumb
        // 开始；否则 thumbInRail 时选中条会与轨道错开半个滑块宽度。
        rRet.value1 = nHalfThumb;
        rRet.value2 = (int)nSelect + nHalfThumb;
        break;
    case SC_THUMB:
        rRet.value1 = (int)nSelect;
        rRet.value2 = (int)nSelect + nThumbSize;
        break;
    }

    return rRet;
}

CRect SSliderBar::GetPartRect(const CRect &rcClient, UINT uSBCode) const
{
    int nValue = GetValue();
    SIZE szThumb = { 0 };
    SIZE szRail = m_pSkinBg->GetSkinSize();
    if (m_pSkinThumb)
        szThumb = m_pSkinThumb->GetSkinSize();
    if (IsVertical())
    {
        RANGE r = _GetPartRange(rcClient.Height(), szThumb.cy, m_bThumbInRail, m_nMinValue, m_nMaxValue, nValue, uSBCode);
        CRect rc(rcClient.left, rcClient.Height() - r.value2, rcClient.right, rcClient.Height() - r.value1);
        rc.OffsetRect(0, rcClient.top);
        int nSliderSize = smax(szThumb.cx, szRail.cx);
        rc.DeflateRect((rcClient.Width() - nSliderSize) / 2, 0);
        if (uSBCode != SC_THUMB)
        {
            rc.DeflateRect((nSliderSize - szRail.cx) / 2, 0);
        }
        return rc;
    }
    else
    {
        RANGE r = _GetPartRange(rcClient.Width(), szThumb.cx, m_bThumbInRail, m_nMinValue, m_nMaxValue, nValue, uSBCode);
        CRect rc(r.value1, rcClient.top, r.value2, rcClient.bottom);
        rc.OffsetRect(rcClient.left, 0);
        int nSliderSize = smax(szThumb.cy, szRail.cy);
        rc.DeflateRect(0, (rcClient.Height() - nSliderSize) / 2);
        if (uSBCode != SC_THUMB)
        {
            rc.DeflateRect(0, (nSliderSize - szRail.cy) / 2);
        }
        return rc;
    }
}

void SSliderBar::DrawRail(IRenderTarget *pRT, const CRect &rcClient)
{
    if (!m_bDrawRail || !m_pSkinBg)
        return;
    // 轨道只铺在滑块中心可移动的区间内（两端各缩进半个滑块）：滑块位于
    // 最小/最大值时，轨道端点落在滑块中心下方，不会从圆形滑块外侧露出来。
    CRect rcRail = GetPartRect(rcClient, SC_RAIL);
    m_pSkinBg->DrawByState(pRT, rcRail, WndState_Normal);
}

void SSliderBar::DrawPos(IRenderTarget *pRT, const CRect &rcClient)
{
    if (!m_bDrawValue)
        return;
    __baseCls::DrawPos(pRT, rcClient);
}
void SSliderBar::DrawOthers(IRenderTarget *pRT, const CRect &rcClient)
{
    if (!m_segments.IsEmpty())
    {
        CRect rcRail = GetPartRect(rcClient, SC_RAIL);
        SAutoRefPtr<IPenS> pen;
        SAutoRefPtr<IRenderObj> oldPen;
        pRT->CreatePen(PS_SOLID, m_crSep, 1, (IPenS **)&pen);
        pRT->SelectObject(pen, &oldPen);
        for (int i = 0; i < m_segments.GetCount(); i++)
        {
            SEGMENT &segment = m_segments.GetAt(i);
            int r1 = segment.value;
            int r2 = i < m_segments.GetCount() - 1 ? m_segments.GetAt(i + 1).value : m_nMaxValue;
            CRect rcSeg = _GetSegmentRect(rcRail, r1, r2);
            if (IsVertical())
            {
                pRT->DrawLine(rcSeg.TopLeft(), CPoint(rcSeg.right, rcSeg.top));
            }
            else
            {
                pRT->DrawLine(CPoint(rcSeg.right, rcSeg.top), rcSeg.BottomRight());
                if (m_bShowText)
                {
                    pRT->DrawText(segment.szDesc, -1, rcSeg, DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);
                }
            }
        }
        pRT->SelectObject(oldPen);
    }
    if (!m_pSkinThumb)
        return;
    CRect rcThumb = GetPartRect(rcClient, SC_THUMB);
    DWORD dwState = GetState();
    if (m_bDrag)
        dwState |= WndState_PushDown;
    else if ((dwState & WndState_PushDown) && m_uHtPrev != SC_THUMB)
        dwState &= ~WndState_PushDown;
    if (HasVectorThumb())
    {
        DrawVectorThumb(pRT, rcThumb, dwState);
        return;
    }

    if ((dwState & WndState_Disable) || (dwState & WndState_PushDown))
    {
        m_pSkinThumb->DrawByState(pRT, rcThumb, dwState);
    }
    else if (m_byThumbAlphaAni >= 255)
    {
        m_pSkinThumb->DrawByState(pRT, rcThumb, WndState_Hover);
    }
    else if (m_byThumbAlphaAni == 0)
    {
        m_pSkinThumb->DrawByState(pRT, rcThumb, WndState_Normal);
    }
    else
    {
        // hover 过渡：normal 帧作底，hover 帧按当前 alpha 叠上去；
        // 进入/离开双向都从当前 alpha 接着补间，快速切入切出不会跳回。
        m_pSkinThumb->DrawByIndex(pRT, rcThumb, 0);
        m_pSkinThumb->DrawByIndex2(pRT, rcThumb, 1, m_byThumbAlphaAni);
    }
}

BOOL SSliderBar::HasVectorThumb() const
{
    return m_crThumbBg != CR_INVALID && m_crThumbBorder != CR_INVALID && m_crThumbNormal != CR_INVALID
           && m_crThumbHover != CR_INVALID && m_crThumbPressed != CR_INVALID && m_crThumbDisabled != CR_INVALID;
}

void SSliderBar::DrawVectorThumb(IRenderTarget *pRT, const CRect &rcThumb, DWORD dwState)
{
    if (!pRT || rcThumb.Width() <= 0 || rcThumb.Height() <= 0)
        return;
    const BOOL bDisabled = (dwState & WndState_Disable) ? TRUE : FALSE;
    COLORREF crInner;
    float fRadius;
    if (bDisabled)
    {
        crInner = m_crThumbDisabled;
        fRadius = m_fThumbDotRadius;
    }
    else
    {
        const float fHover = SliderClamp01(m_fThumbHoverProgress);
        const float fPress = SliderClamp01(m_fThumbPressProgress);
        crInner = SliderBlendColor(SliderBlendColor(m_crThumbNormal, m_crThumbHover, fHover), m_crThumbPressed, fPress);
        const float fHoverRadius = m_fThumbDotRadius + (m_fThumbDotHoverRadius - m_fThumbDotRadius) * fHover;
        fRadius = fHoverRadius + (m_fThumbDotPressedRadius - fHoverRadius) * fPress;
    }
    SStringA strSvg;
    strSvg.Format(
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">"
        "<circle cx=\"12\" cy=\"12\" r=\"10\" fill=\"#%02X%02X%02X\" stroke=\"#%02X%02X%02X\" stroke-width=\"1\"/>"
        "<circle cx=\"12\" cy=\"12\" r=\"%.3f\" fill=\"#%02X%02X%02X\"/></svg>",
        GetRValue(m_crThumbBg),
        GetGValue(m_crThumbBg),
        GetBValue(m_crThumbBg),
        GetRValue(m_crThumbBorder),
        GetGValue(m_crThumbBorder),
        GetBValue(m_crThumbBorder),
        fRadius,
        GetRValue(crInner),
        GetGValue(crInner),
        GetBValue(crInner));
    char *pszSvg = strSvg.GetBuffer(0);
    SAutoRefPtr<ISvgObj> pSvg(CreateSvgObj(pszSvg), FALSE);
    if (pSvg)
        pRT->DrawSVG(pSvg, &rcThumb);
}

void SSliderBar::StartThumbHoverAnimation(float fTarget)
{
    if (!m_thumbHoverAni)
        return;
    fTarget = SliderClamp01(fTarget);
    if (fabs(m_fThumbHoverTarget - fTarget) < 0.0001f)
        return;
    m_fThumbHoverTarget = fTarget;
    float fFrom = SliderClamp01(m_fThumbHoverProgress);
    if (m_thumbHoverAni->isRunning())
    {
        fFrom = SliderClamp01(m_thumbHoverAni->getValue());
        m_thumbHoverAni->end();
    }
    m_fThumbHoverProgress = fFrom;
    if (fabs(fTarget - fFrom) < 0.0001f || !GetContainer())
    {
        m_fThumbHoverProgress = fTarget;
        Invalidate();
        return;
    }
    m_thumbHoverAni->setRange(fFrom, fTarget);
    m_thumbHoverAni->start(GetContainer());
}

void SSliderBar::StartThumbPressAnimation(float fTarget)
{
    if (!m_thumbPressAni)
        return;
    fTarget = SliderClamp01(fTarget);
    if (fabs(m_fThumbPressTarget - fTarget) < 0.0001f)
        return;
    m_fThumbPressTarget = fTarget;
    float fFrom = SliderClamp01(m_fThumbPressProgress);
    if (m_thumbPressAni->isRunning())
    {
        fFrom = SliderClamp01(m_thumbPressAni->getValue());
        m_thumbPressAni->end();
    }
    m_fThumbPressProgress = fFrom;
    if (fabs(fTarget - fFrom) < 0.0001f || !GetContainer())
    {
        m_fThumbPressProgress = fTarget;
        Invalidate();
        return;
    }
    m_thumbPressAni->setRange(fFrom, fTarget);
    m_thumbPressAni->start(GetContainer());
}

void SSliderBar::StopThumbAnimations()
{
    if (m_thumbHoverAni && m_thumbHoverAni->isRunning())
        m_thumbHoverAni->end();
    if (m_thumbPressAni && m_thumbPressAni->isRunning())
        m_thumbPressAni->end();
    m_fThumbHoverProgress = 0.0f;
    m_fThumbHoverTarget = 0.0f;
    m_fThumbPressProgress = 0.0f;
    m_fThumbPressTarget = 0.0f;
    m_bThumbPressed = FALSE;
}

void SSliderBar::OnLButtonUp(UINT nFlags, CPoint point)
{
    const BOOL bInside = GetClientRect().PtInRect(point) ? TRUE : FALSE;
    ReleaseCapture();
    if (m_bThumbPressed)
    {
        m_bThumbPressed = FALSE;
        if (HasVectorThumb())
        {
            StartThumbPressAnimation(0.0f);
            StartThumbHoverAnimation(bInside ? 1.0f : 0.0f);
        }
    }
    if (m_bDrag)
    {
        m_bDrag = FALSE;
        CRect rcThumb = GetPartRect2(SC_THUMB);
        InvalidateRect(rcThumb);
        NotifyPos(SBA_MOUSE_UP, m_nValue);
        if (m_bDragTip)
        {
            // hide tooltip
            GetContainer()->SetToolTip(NULL, TA_AUTO, NULL);
        }
    }
    OnMouseMove(nFlags, point);
}

BOOL SSliderBar::CancelCaptureMode(int reason)
{
    if (CANCEL_REASON_IS_SCROLL(reason) && m_bDrag)
        return FALSE;
    if (m_bThumbPressed)
    {
        m_bThumbPressed = FALSE;
        if (HasVectorThumb())
        {
            StartThumbPressAnimation(0.0f);
            StartThumbHoverAnimation(0.0f);
        }
    }
    return __baseCls::CancelCaptureMode(reason);
}

void SSliderBar::OnLButtonDown(UINT nFlags, CPoint point)
{
    SetCapture();
    if (HasVectorThumb())
    {
        m_bThumbPressed = TRUE;
        StartThumbHoverAnimation(1.0f);
        StartThumbPressAnimation(1.0f);
    }
    UINT uHit = HitTest(point);
    if (uHit == SC_THUMB)
    {
        m_bDrag = TRUE;
        m_ptDrag = point;
        m_nDragValue = m_nValue;
        Invalidate();
        ShowValueInTip(m_nValue);
    }
    else
    {
        CRect rcRail = GetPartRect2(PC_RAIL);
        int nValue = 0;
        if (IsVertical())
        {
            nValue = ((int64_t)(rcRail.bottom - point.y)) * (m_nMaxValue - m_nMinValue + 1) / rcRail.Height() + m_nMinValue;
        }
        else
        {
            nValue = ((int64_t)(point.x - rcRail.left)) * (m_nMaxValue - m_nMinValue + 1) / rcRail.Width() + m_nMinValue;
        }

        // Handle segment logic
        if (m_segments.GetCount() > 0)
        {
            int iCurSegment = FindSegmentByValue(m_nValue);
            int nClickSegment = FindSegmentByValue(nValue);
            if (nClickSegment != iCurSegment)
            {
                nValue = m_segments[nClickSegment].value;
            }
        }

        if (m_bEnableAnimate)
        {
            if (m_valueAni->isRunning())
                m_valueAni->end();
            m_valueAni->setRange(m_nValue, nValue);
            // Register to the timeline handler and start the animation
            m_valueAni->start(GetContainer());
        }
        else
        {
            OnValueChanged(nValue, SBA_MOUSE_DOWN);
        }
    }
}

void SSliderBar::OnMouseMove(UINT nFlags, CPoint point)
{
    __baseCls::OnMouseMove(nFlags, point);
    if (m_bDrag)
    {
        CRect rcRail = GetPartRect2(SC_RAIL);

        int nInterHei = (IsVertical() ? rcRail.Height() : rcRail.Width());
        int nDragLen = IsVertical() ? (m_ptDrag.y - point.y) : (point.x - m_ptDrag.x);
        int nSlide = nDragLen * (m_nMaxValue - m_nMinValue + 1) / nInterHei;

        int nNewTrackPos = m_nDragValue + nSlide;
        if (nNewTrackPos < m_nMinValue)
        {
            nNewTrackPos = m_nMinValue;
        }
        else if (nNewTrackPos > m_nMaxValue)
        {
            nNewTrackPos = m_nMaxValue;
        }
        if (nNewTrackPos != m_nValue)
        {
            OnValueChanged(nNewTrackPos, SBA_MOUSE_MOVING);
            ShowValueInTip(nNewTrackPos);
        }
    }
}

void SSliderBar::OnMouseHover(UINT uHitTest, CPoint point)
{
    __baseCls::OnMouseHover(uHitTest, point);
    if (m_bDrag)
        return;
    m_uHtPrev = HitTest(point);
    if (HasVectorThumb())
    {
        StartThumbHoverAnimation(1.0f);
        return;
    }
    if (m_byThumbAlphaAni >= 255)
        return;
    // 从当前 hover alpha 接着补间到完全不透明，快速切回时不会闪断
    m_thumbAni->setRange(m_byThumbAlphaAni, 255);
    m_thumbAni->start(GetContainer());
}

void SSliderBar::OnMouseLeave()
{
    __baseCls::OnMouseLeave();
    if (m_bDrag)
        return;
    m_uHtPrev = SC_NULL;
    if (HasVectorThumb())
    {
        StartThumbHoverAnimation(0.0f);
        return;
    }
    if (m_byThumbAlphaAni == 0)
        return;
    // 从当前 alpha 补间回 0（normal 帧），而不是重置回固定值跳变
    m_thumbAni->setRange(m_byThumbAlphaAni, 0);
    m_thumbAni->start(GetContainer());
}

void SSliderBar::OnValueChanged(int nValue, int reason)
{
    __baseCls::OnValueChanged(nValue, reason);
    if (reason != -1)
    {
        NotifyPos((SliderBarAction)reason, nValue);
    }
}
LRESULT SSliderBar::NotifyPos(SliderBarAction action, int nPos)
{
    EventSliderPos evt(this);
    evt.nPos = nPos;
    evt.action = action;
    return FireEvent(evt);
}

SIZE SSliderBar::MeasureContent(int wid, int hei)
{
    if (!m_pSkinBg)
        return CSize();
    CSize szRet;
    SIZE sizeBg = m_pSkinBg->GetSkinSize();
    SIZE sizeThumb = { 0 };
    if (m_pSkinThumb)
        sizeThumb = m_pSkinThumb->GetSkinSize();

    if (IsVertical())
    {
        szRet.cx = smax(sizeBg.cx, sizeThumb.cx);
        szRet.cy = 100;
    }
    else
    {
        szRet.cy = smax(sizeBg.cy, sizeThumb.cy);
        szRet.cx = 100;
    }
    return szRet;
}

void SSliderBar::OnColorize(COLORREF cr)
{
    __baseCls::OnColorize(cr);
    if (m_pSkinThumb)
        m_pSkinThumb->OnColorize(cr);
}

void SSliderBar::OnScaleChanged(int scale)
{
    __baseCls::OnScaleChanged(scale);
    GetScaleSkin(m_pSkinThumb, scale);
}

CRect SSliderBar::_GetSegmentRect(const CRect &rcRail, int r1, int r2) const
{
    CRect rc = rcRail;
    if (IsVertical())
    {
        rc.top = rcRail.top + MulDiv(r1, rcRail.Height(), m_nMaxValue - m_nMinValue + 1);
        rc.bottom = rcRail.top + MulDiv(r2, rcRail.Height(), m_nMaxValue - m_nMinValue + 1);
    }
    else
    {
        rc.left = rcRail.left + MulDiv(r1, rcRail.Width(), m_nMaxValue - m_nMinValue + 1);
        rc.right = rcRail.left + MulDiv(r2, rcRail.Width(), m_nMaxValue - m_nMinValue + 1);
    }
    return rc;
}

BOOL SSliderBar::GetSegmentRect(int iSeg, RECT &rc) const
{
    if (iSeg >= m_segments.GetCount())
        return FALSE;
    CRect rcClient = GetClientRect();
    CRect rcRail = GetPartRect(rcClient, SC_RAIL);
    rc = rcRail;
    const SEGMENT &seg = m_segments[iSeg];
    int r1 = seg.value;
    int r2 = iSeg < m_segments.GetCount() - 1 ? m_segments[iSeg + 1].value : m_nMaxValue;
    rc = _GetSegmentRect(rcRail, r1, r2);
    return TRUE;
}

BOOL SSliderBar::UpdateToolTip(CPoint pt, SwndToolTipInfo &tipInfo)
{
    if (m_segments.IsEmpty())
        return __baseCls::UpdateToolTip(pt, tipInfo);
    CRect rcRail = GetPartRect2(PC_RAIL);
    int nValue = 0;
    if (IsVertical())
    {
        nValue = ((int64_t)(rcRail.bottom - pt.y)) * (m_nMaxValue - m_nMinValue + 1) / rcRail.Height() + m_nMinValue;
    }
    else
    {
        nValue = ((int64_t)(pt.x - rcRail.left)) * (m_nMaxValue - m_nMinValue + 1) / rcRail.Width() + m_nMinValue;
    }
    int iSegment = FindSegmentByValue(nValue);
    if (iSegment == -1)
        return FALSE;

    tipInfo.swnd = m_swnd;
    tipInfo.dwCookie = iSegment + 1;
    GetSegmentRect(iSegment, tipInfo.rcTarget);
    tipInfo.strTip = m_segments[iSegment].szDesc;
    return tipInfo.rcTarget.PtInRect(pt);
}

void SSliderBar::OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer)
{
    if (pOldContainer)
    {
        m_thumbAni->end();
        m_valueAni->end();
    }
    StopThumbAnimations();
    __baseCls::OnContainerChanged(pOldContainer, pNewContainer);
}

BOOL SSliderBar::SetValue(THIS_ int nValue)
{
    if (m_bDrag)
        return FALSE;
    if (m_bEnableAnimate && m_valueAni->isRunning())
    {
        return FALSE;
    }
    return __baseCls::SetValue(nValue);
}

void SSliderBar::ShowValueInTip(int nValue)
{
    if (m_bDragTip)
    {
        CRect rcThumb = GetPartRect2(SC_THUMB);
        rcThumb.InflateRect(5, 5);
        SStringT buf = SStringT().Format(_T("%d"), nValue);
        EventSliderValueTip evt(this);
        evt.nPos = nValue;
        evt.buf = &buf;
        FireEvent(&evt);
        UINT tipAlign = IsVertical() ? (TA_X_RIGHT | TA_Y_CENTER) : (TA_X_CENTER | TA_Y_TOP);
        GetContainer()->SetToolTip(&rcThumb, tipAlign, buf);
    }
}

void SSliderBar::onAnimationEnd(IValueAnimator *p)
{
    if (p != m_valueAni)
        return;
    int nAniValue = m_valueAni->getValue();
    OnValueChanged(nAniValue, SBA_MOUSE_DOWN);
}

void SSliderBar::onAnimationUpdate(IValueAnimator *p)
{
    if (p == m_valueAni)
    {
        int nAniValue = m_valueAni->getValue();
        if (nAniValue != m_nValue)
        {
            m_nValue = nAniValue;
            Invalidate();
        }
    }
    else if (p == m_thumbAni)
    {
        BYTE byAlpha = m_thumbAni->getValue();
        if (byAlpha == m_byThumbAlphaAni)
            return;
        m_byThumbAlphaAni = byAlpha;
        CRect rcThumb = GetPartRect2(SC_THUMB);
        InvalidateRect(rcThumb);
    }
    else if (p == m_thumbHoverAni)
    {
        float fProgress = SliderClamp01(m_thumbHoverAni->getValue());
        if (fabs(fProgress - m_fThumbHoverProgress) < 0.0001f)
            return;
        m_fThumbHoverProgress = fProgress;
        CRect rcThumb = GetPartRect2(SC_THUMB);
        InvalidateRect(rcThumb);
    }
    else if (p == m_thumbPressAni)
    {
        float fProgress = SliderClamp01(m_thumbPressAni->getValue());
        if (fabs(fProgress - m_fThumbPressProgress) < 0.0001f)
            return;
        m_fThumbPressProgress = fProgress;
        CRect rcThumb = GetPartRect2(SC_THUMB);
        InvalidateRect(rcThumb);
    }
}

void SSliderBar::OnDestroy()
{
    m_thumbAni->end();
    m_valueAni->end();
    if (m_thumbHoverAni)
    {
        m_thumbHoverAni->removeUpdateListener(this);
        m_thumbHoverAni->end();
    }
    if (m_thumbPressAni)
    {
        m_thumbPressAni->removeUpdateListener(this);
        m_thumbPressAni->end();
    }
    __baseCls::OnDestroy();
}

void SSliderBar::SetSegments(const SEGMENT *segments, int count)
{
    m_segments.RemoveAll();
    m_segments.SetCount(count);
    for (int i = 0; i < count; i++)
    {
        m_segments.SetAt(i, segments[i]);
    }
}

int SSliderBar::GetSegmentCount() const
{
    return m_segments.GetCount();
}

BOOL SSliderBar::GetSegment(int index, SEGMENT *pSegment) const
{
    if (index < 0 || index >= m_segments.GetCount() || !pSegment)
        return FALSE;
    *pSegment = m_segments[index];
    return TRUE;
}

int SSliderBar::FindSegmentByValue(int value) const
{
    if (m_segments.GetCount() == 0)
        return -1;

    // Find the segment where the value lies
    // Segment range: [current segment value, next segment value)
    for (int i = 0; i < m_segments.GetCount(); i++)
    {
        int nSegStart = m_segments[i].value;
        int nSegEnd = (i + 1 < m_segments.GetCount()) ? m_segments[i + 1].value : m_nMaxValue + 1;

        if (value >= nSegStart && value < nSegEnd)
        {
            return i;
        }
    }

    // If the value is greater than or equal to the start of the last segment, it belongs to the last segment
    if (m_segments.GetCount() > 0 && value >= m_segments[m_segments.GetCount() - 1].value)
    {
        return m_segments.GetCount() - 1;
    }

    return -1;
}

SNSEND