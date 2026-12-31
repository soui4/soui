///////////////////////////////////////////////////////////////////////
/** File Name: duicmnctrl.h */
///////////////////////////////////////////////////////////////////////

#include "souistd.h"
#include "control/SCmnCtrl.h"
#include "animation/SInterpolatorImpl.h"
#include <core/Svg.h>
#include <math.h>

SNSBEGIN

namespace
{
static float RadioClamp01(float f)
{
    if (f < 0.0f)
        return 0.0f;
    if (f > 1.0f)
        return 1.0f;
    return f;
}

class SRadioBezierInterpolator : public SInterpolatorBase {
  public:
    SRadioBezierInterpolator(float x1, float y1, float x2, float y2)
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

static COLORREF RadioBlendColor(COLORREF from, COLORREF to, float fWeight)
{
    fWeight = RadioClamp01(fWeight);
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

///////////////////////////////////////////////////////////////////////
/** Static Control */
//

SStatic::SStatic()
    : m_nLineInter(5)
    , m_bWordbreak(false)
    , m_bNoPrefix(false)
{
    m_msgTransparent = MSGTRANSPARENT_TRANSPARENT;
    m_style.SetAlign(DT_LEFT);
}

void SStatic::DrawText(IRenderTarget *pRT, LPCTSTR pszBuf, int cchText, LPRECT pRect, UINT uFormat)
{
    if (m_bNoPrefix)
        uFormat |= DT_NOPREFIX;
    if (!GetStyle().GetMultiLines())
    {
        DrawTextLine(pRT, pszBuf, 0, cchText, pRect, uFormat);
        return;
    }

    if (GetStyle().IsTextDistributedY() && !(uFormat & DT_CALCRECT))
    {
        // 分别用行距 0/1 测量：高度差即行数-1，从而反推自然高度与行数。
        CRect rcMeasure(pRect->left, pRect->top, pRect->right, pRect->top + 100000);
        CRect rcNatural = rcMeasure;
        DrawMultiLine(pRT, pszBuf, cchText, &rcNatural, uFormat | DT_CALCRECT, 0);
        CRect rcWithOne = rcMeasure;
        DrawMultiLine(pRT, pszBuf, cchText, &rcWithOne, uFormat | DT_CALCRECT, 1);
        int nLines = rcWithOne.Height() - rcNatural.Height() + 1;
        int nGap = CalcDistributeGap(pRect->bottom - pRect->top, rcNatural.Height(), nLines);
        if (nGap > 0)
        {
            DrawMultiLine(pRT, pszBuf, cchText, pRect, uFormat, nGap);
            return;
        }
        // 高度不足时回退到默认行距，保持原有裁剪语义。
        DrawMultiLine(pRT, pszBuf, cchText, pRect, uFormat, m_nLineInter);
        return;
    }

    if (uFormat & (DT_VCENTER | DT_BOTTOM) && !(uFormat & DT_CALCRECT))
    {
        // static multiline control supports vertical centering and bottom alignment
        CRect rcText = *pRect;
        DrawMultiLine(pRT, pszBuf, cchText, &rcText, uFormat | DT_CALCRECT, m_nLineInter);
        CSize szTxt = rcText.Size();
        rcText = *pRect;
        switch (GetStyle().GetTextAlign() & (DT_VCENTER | DT_BOTTOM))
        {
        case DT_VCENTER:
            rcText.DeflateRect(0, (rcText.Height() - szTxt.cy) / 2);
            break;
        case DT_BOTTOM:
            rcText.DeflateRect(0, (rcText.Height() - szTxt.cy));
            break;
        }
        DrawMultiLine(pRT, pszBuf, cchText, &rcText, uFormat, m_nLineInter);
    }
    else
    {
        DrawMultiLine(pRT, pszBuf, cchText, pRect, uFormat, m_nLineInter);
    }
}

void SStatic::OnDrawLine(IRenderTarget *pRT, LPCTSTR pszBuf, int iBegin, int cchText, LPRECT pRect, UINT uFormat)
{
    pRT->DrawText(pszBuf + iBegin, cchText, pRect, uFormat);
}

void SStatic::DrawTextLine(IRenderTarget *pRT, LPCTSTR pszBuf, int iBegin, int cchText, LPRECT pRect, UINT uFormat)
{
    if (GetStyle().IsTextDistributedX() && !(uFormat & DT_CALCRECT) && DrawDistributedText(pRT, pszBuf + iBegin, cchText, pRect, uFormat, this))
        return;
    OnDrawLine(pRT, pszBuf, iBegin, cchText, pRect, uFormat);
}

int SStatic::CalcDistributeGap(int nAvail, int nTextWidth, int nChars)
{
    if (nChars <= 1 || nAvail <= nTextWidth)
        return 0;
    return (nAvail - nTextWidth) / (nChars - 1);
}

static bool IsAsciiWordChar(TCHAR c)
{
    return (c >= _T('a') && c <= _T('z')) || (c >= _T('A') && c <= _T('Z')) || (c >= _T('0') && c <= _T('9')) || c == _T('_');
}

int SStatic::GetTextUnitLength(LPCTSTR pszText, int cchLeft)
{
    if (!pszText || cchLeft <= 0)
        return 0;
    LPCTSTR pEnd = pszText + cchLeft;
    if (!IsAsciiWordChar(*pszText))
    {
        int nLen = (int)(CharNext(pszText) - pszText);
        if (nLen <= 0)
            nLen = 1;
        return nLen < cchLeft ? nLen : cchLeft;
    }
    LPCTSTR p = pszText;
    while (p < pEnd && IsAsciiWordChar(*p))
        p = CharNext(p);
    if (p > pEnd)
        p = pEnd;
    return (int)(p - pszText);
}

BOOL SStatic::DrawDistributedText(IRenderTarget *pRT, LPCTSTR pszText, int cchText, LPRECT pRect, UINT uFormat, SStatic *pOwner)
{
    if (!pszText || !pRect)
        return FALSE;
    if (cchText < 0)
        cchText = (int)_tcslen(pszText);
    if (cchText <= 0)
        return FALSE;

    // 与 DrawMultiLine 一致：未设置 DT_NOPREFIX 时跳过 & 前缀标记。
    BOOL bNoPrefix = (uFormat & DT_NOPREFIX) != 0;
    LPCTSTR pEnd = pszText + cchText;
    int nChars = 0;
    int nTextWid = 0;
    LPCTSTR p = pszText;
    while (p < pEnd)
    {
        int nLen = GetTextUnitLength(p, (int)(pEnd - p));
        if (nLen <= 0)
            break;
        if (!bNoPrefix && *p == _T('&'))
        {
            p += nLen;
            continue;
        }
        SIZE sz;
        if (pOwner)
            sz = pOwner->OnMeasureText(pRT, p, nLen);
        else
            pRT->MeasureText(p, nLen, &sz);
        nTextWid += sz.cx;
        nChars++;
        p += nLen;
    }

    int nGap = CalcDistributeGap(pRect->right - pRect->left, nTextWid, nChars);
    if (nGap <= 0)
        return FALSE;

    // 分散对齐本身决定水平位置；保留 DT_VCENTER/DT_BOTTOM 等垂直格式。
    UINT uCharFmt = uFormat & ~(DT_CENTER | DT_RIGHT | DT_WORDBREAK);
    int x = pRect->left;
    p = pszText;
    while (p < pEnd)
    {
        int nLen = GetTextUnitLength(p, (int)(pEnd - p));
        if (nLen <= 0)
            break;
        if (!bNoPrefix && *p == _T('&'))
        {
            p += nLen;
            continue;
        }
        SIZE sz;
        if (pOwner)
            sz = pOwner->OnMeasureText(pRT, p, nLen);
        else
            pRT->MeasureText(p, nLen, &sz);
        CRect rcChar(x, pRect->top, x + sz.cx + nGap, pRect->bottom);
        if (pOwner)
            pOwner->OnDrawLine(pRT, pszText, (int)(p - pszText), nLen, &rcChar, uCharFmt);
        else
            pRT->DrawText(p, nLen, &rcChar, uCharFmt);
        x += sz.cx + nGap;
        p += nLen;
    }
    return TRUE;
}

BOOL SStatic::DrawDistributedTextV(IRenderTarget *pRT, LPCTSTR pszText, int cchText, LPRECT pRect)
{
    if (!pszText || !pRect)
        return FALSE;
    if (cchText < 0)
        cchText = (int)_tcslen(pszText);
    if (cchText <= 0)
        return FALSE;

    LPCTSTR pEnd = pszText + cchText;
    int nChars = 0;
    int nTextHei = 0;
    LPCTSTR p = pszText;
    while (p < pEnd)
    {
        int nLen = GetTextUnitLength(p, (int)(pEnd - p));
        if (nLen <= 0)
            break;
        SIZE sz;
        pRT->MeasureText(p, nLen, &sz);
        nTextHei += sz.cy;
        nChars++;
        p += nLen;
    }

    int nAvail = pRect->bottom - pRect->top;
    int nGap = CalcDistributeGap(nAvail, nTextHei, nChars);
    if (nGap <= 0)
        return FALSE;

    // 剩余不足一个像素的零头留在底部，整体保持垂直居中。
    int y = pRect->top + (nAvail - nTextHei - nGap * (nChars - 1)) / 2;
    p = pszText;
    while (p < pEnd)
    {
        int nLen = GetTextUnitLength(p, (int)(pEnd - p));
        if (nLen <= 0)
            break;
        SIZE sz;
        pRT->MeasureText(p, nLen, &sz);
        pRT->TextOut(pRect->left + (pRect->right - pRect->left - sz.cx) / 2, y, p, nLen);
        y += sz.cy + nGap;
        p += nLen;
    }
    return TRUE;
}

static bool IsAlpha(TCHAR c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool IsNumber(TCHAR c)
{
    return c >= '0' && c <= '9';
}

static bool IsHex(TCHAR c)
{
    return IsNumber(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static bool IsDigit(TCHAR c)
{
    return IsNumber(c) || c == '.' || c == ',';
}

static LPCTSTR SkipWord(LPCTSTR p)
{
    if (IsAlpha(*p))
    {
        while (*p)
        {
            p = CharNext(p);
            if (!IsAlpha(*p))
                break;
        }
    }
    return p;
}

static LPCTSTR SkipNumber(LPCTSTR p)
{
    if (*p && *(p + 1) && (_tcsncmp(p, _T("0x"), 2) == 0 || _tcsncmp(p, _T("0X"), 2) == 0))
    { // test for hex number
        p = p + 2;
        while (*p)
        {
            if (!IsHex(*p))
                break;
            p++;
        }
        return p;
    }
    else
    {
        while (*p)
        {
            if (!IsDigit(*p))
                break;
            p++;
        }
        return p;
    }
}

static LPCTSTR WordNext(LPCTSTR pszBuf, bool bWordbreak)
{
    SASSERT(pszBuf);
    LPCTSTR p = CharNext(pszBuf);
    if (!bWordbreak)
        return p;
    LPCTSTR pWord = SkipWord(pszBuf);
    if (pWord > pszBuf)
        return pWord;
    LPCTSTR pNum = SkipNumber(pszBuf);
    if (pNum > pszBuf)
        return pNum;
    return p;
}

void SStatic::DrawMultiLine(IRenderTarget *pRT, LPCTSTR pszBuf, int cchText, LPRECT pRect, UINT uFormat, int nLineInter)
{
    int i = 0, nLine = 1;
    if (cchText == -1)
        cchText = (int)_tcslen(pszBuf);
    LPCTSTR p1 = pszBuf;
    POINT pt = { pRect->left, pRect->top };
    SIZE szWord = OnMeasureText(pRT, _T("A"), 1);
    int nLineHei = szWord.cy;
    int nRight = pRect->right;
    pRect->right = pRect->left;

    LPCTSTR pLineHead = p1, pLineTail = p1;

    LPCTSTR pPrev = NULL;
    while (i < cchText)
    {
        LPCTSTR p2 = WordNext(p1, m_bWordbreak);
        SASSERT(p2 > p1);
        if ((*p1 == _T('\n') && p2))
        {
            if (pLineTail > pLineHead && !(uFormat & DT_CALCRECT))
            {
                CRect rcText(pRect->left, pt.y, nRight, pt.y + nLineHei);
                DrawTextLine(pRT, pszBuf, (int)(pLineHead - pszBuf), (int)(pLineTail - pLineHead), &rcText, uFormat);
            }
            pt.y += nLineHei + nLineInter;
            pt.x = pRect->left;
            nLine++;
            i += (int)(p2 - p1);
            p1 = p2;
            pLineHead = p2;
            continue;
        }
        if (m_bWordbreak && *p1 == 0x20 && pt.x == pRect->left && (!pPrev || *pPrev != 0x20))
        { // skip the first space for a new line.
            i += (int)(p2 - p1);
            pPrev = p1;
            p1 = p2;
            pLineTail = pLineHead = p2;
            continue;
        }
        if (*p1 == '&' && (uFormat & DT_NOPREFIX) == 0)
        { // skip the & if DT_NOPREFIX is not set
            p1 = p2;
            i++;
            continue;
        }
        szWord = OnMeasureText(pRT, p1, (int)(p2 - p1));
        if (pt.x + szWord.cx > nRight && pLineTail > pLineHead)
        { // 整词换行；当前行为空时保留整词并允许溢出裁剪，不拆开英文单词
            if (!(uFormat & DT_CALCRECT))
            {
                CRect rcText(pRect->left, pt.y, nRight, pt.y + nLineHei);
                DrawTextLine(pRT, pszBuf, (int)(pLineHead - pszBuf), (int)(pLineTail - pLineHead), &rcText, uFormat);
            }

            // modify by baozi 20190312
            // When displaying multi-line text, if the height of the next line exceeds the text box, do not output the next line's text.
            if (pt.y + nLineHei + nLineInter > pRect->bottom)
            { // Restrict drawing to the valid region.
                pLineHead = pLineTail;
                break;
            }

            pLineHead = p1;

            pt.y += nLineHei + nLineInter;
            pt.x = pRect->left;
            nLine++;

            continue;
        }
        pt.x += szWord.cx;
        if (pt.x > pRect->right && uFormat & DT_CALCRECT)
            pRect->right = pt.x;
        i += (int)(p2 - p1);
        pPrev = p1;
        pLineTail = p1 = p2;
    }

    if (uFormat & DT_CALCRECT)
    {
        if (pRect->bottom > pt.y + nLineHei)
            pRect->bottom = pt.y + nLineHei;
    }
    else if (pLineTail > pLineHead)
    {
        CRect rcText(pRect->left, pt.y, nRight, pt.y + nLineHei);
        DrawTextLine(pRT, pszBuf, (int)(pLineHead - pszBuf), (int)(pLineTail - pLineHead), &rcText, uFormat);
    }
}

SIZE SStatic::OnMeasureText(IRenderTarget *pRT, LPCTSTR pszBuf, int cchText)
{
    SIZE szRet = { 0 };
    pRT->MeasureText(pszBuf, cchText, &szRet);
    return szRet;
}

///////////////////////////////////////////////////////////////////////
/** Link Control */
/** Only For Header Drag Test */
/** Usage: <link>inner text example</link> */
//

SLink::SLink()
{
    m_style.SetAlign(DT_LEFT);
}

void SLink::DrawText(IRenderTarget *pRT, LPCTSTR pszBuf, int cchText, LPRECT pRect, UINT uFormat)
{
    if (!(uFormat & DT_CALCRECT))
    {
        CRect rc;
        pRT->DrawText(pszBuf, cchText, &rc, DT_LEFT | DT_CALCRECT);

        if (m_style.GetTextAlign() & DT_CENTER)
        {
            m_rcText.left = pRect->left + (pRect->right - pRect->left - rc.Width()) / 2;
            m_rcText.right = m_rcText.left + rc.Width();
        }
        else if (m_style.GetTextAlign() & DT_RIGHT)
        {
            m_rcText.left = pRect->right - rc.Width();
            m_rcText.right = pRect->right;
        }
        else
        {
            m_rcText.left = pRect->left;
            m_rcText.right = pRect->left + rc.Width();
        }

        if (m_style.GetTextAlign() & DT_VCENTER)
        {
            m_rcText.top = pRect->top + (pRect->bottom - pRect->top - rc.Height()) / 2;
            m_rcText.bottom = m_rcText.top + rc.Height();
        }
        else if (m_style.GetTextAlign() & DT_BOTTOM)
        {
            m_rcText.bottom = m_rcText.bottom;
            m_rcText.top = m_rcText.bottom - rc.Height();
        }
        else
        {
            m_rcText.top = m_rcText.top;
            m_rcText.bottom = m_rcText.top + rc.Height();
        }
    }
    __baseCls::DrawText(pRT, pszBuf, cchText, pRect, uFormat);
}

void SLink::OnInitFinished(IXmlNode *pNode)
{
    __baseCls::OnInitFinished(pNode);
    if (m_strToolTipText.GetText(TRUE).IsEmpty())
        m_strToolTipText.SetText(m_strLinkUrl);
}

BOOL SLink::OnSetCursor(const CPoint &pt)
{
    if (!m_rcText.PtInRect(pt))
        return FALSE;
    HCURSOR hCursor = GETRESPROVIDER->LoadCursor(m_style.m_strCursor);
    ::SetCursor(hCursor);
    return TRUE;
}

void SLink::OnLButtonDown(UINT nFlags, CPoint pt)
{
    if (!m_rcText.PtInRect(pt))
        return;
    __baseCls::OnLButtonDown(nFlags, pt);
}

void SLink::OnLButtonUp(UINT nFlags, CPoint pt)
{
    if (!m_rcText.PtInRect(pt))
    {
        ReleaseCapture();
        return;
    }
    __baseCls::OnLButtonUp(nFlags, pt);

    SStringT strUrl = m_strLinkUrl;
    if (m_strLinkUrl.IsEmpty())
        strUrl = GetWindowText();
    ::ShellExecute(NULL, _T("open"), strUrl, NULL, NULL, SW_SHOWNORMAL);
}

void SLink::OnMouseMove(UINT nFlags, CPoint pt)
{
    if (!m_rcText.PtInRect(pt))
    {
        if (m_dwState & WndState_Hover)
            OnMouseLeave();
    }
    else
    {
        if (!(m_dwState & WndState_Hover))
            OnMouseHover(nFlags, pt);
    }
}

void SLink::OnMouseHover(WPARAM wParam, CPoint pt)
{
    if (!m_rcText.PtInRect(pt))
        return;
    SWindow::OnMouseHover((UINT)wParam, pt);
}
///////////////////////////////////////////////////////////////////////
/** Button Control */
/** Use id attribute to process click event */
//
/** Usage: <button name=xx skin=xx>inner text example</button> */
//

SButton::SButton()
    : m_accel(0)
    , m_bAnimate(FALSE)
    , m_byAlphaAni(0xFF)
    , m_bDisableAccelIfInvisible(FALSE)
{
    m_pBgSkin = GETBUILTINSKIN(SKIN_SYS_BTN_NORMAL);
    m_bFocusable = TRUE;

    // Create Hover state animator, managing alpha from 50-255
    m_pHoverAni.Attach(new SByteAnimator());
    m_pHoverAni->setDuration(250);
    m_pHoverAni->addUpdateListener(this);
}

void SButton::OnPaint(IRenderTarget *pRT)
{
    if (m_pBgSkin)
    {
        CRect rcClient;
        GetClientRect(&rcClient);
        if (m_byAlphaAni == 0xFF)
        { // Not in the animation process
            m_pBgSkin->DrawByState(pRT, rcClient, GetState());
        }
        else
        { // In the animation process
            if (GetState() & WndState_Hover)
            {
                // hovering
                m_pBgSkin->DrawByState2(pRT, rcClient, WndState_Normal, 255 - m_byAlphaAni);
                m_pBgSkin->DrawByState2(pRT, rcClient, WndState_Hover, m_byAlphaAni);
            }
            else
            {
                // leaving
                m_pBgSkin->DrawByState2(pRT, rcClient, WndState_Hover, 255 - m_byAlphaAni);
                m_pBgSkin->DrawByState2(pRT, rcClient, WndState_Normal, m_byAlphaAni);
            }
        }
    }
    SWindow::OnPaint(pRT);
}

void SButton::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == VK_SPACE || nChar == VK_RETURN)
    {
        ModifyState(WndState_PushDown, 0, TRUE);
    }
    else
    {
        SetMsgHandled(FALSE);
    }
}

void SButton::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == VK_SPACE || nChar == VK_RETURN)
    {
        if (GetState() & WndState_PushDown)
        {
            ModifyState(0, WndState_PushDown, TRUE);
            FireCommand();
        }
    }
    else
    {
        SetMsgHandled(FALSE);
    }
}

BOOL SButton::OnAcceleratorPressed(const IAccelerator *accelerator)
{
    if (IsDisabled(TRUE))
        return FALSE;
    if (m_bDisableAccelIfInvisible && !IsVisible(TRUE))
        return FALSE;
    FireCommand();
    return TRUE;
}

BOOL SButton::InitFromXml(IXmlNode *pNode)
{
    BOOL bRet = SWindow::InitFromXml(pNode);
    SStringT strText = GetWindowText(TRUE);

    if (!strText.IsEmpty() && (strText[strText.GetLength() - 1] == _T(')')))
    {
        int pos = strText.ReverseFind(_T('('));
        if ((pos != -1) && (strText[++pos] == _T('&')))
        {
            SStringT strAccelT = _T("alt+");
            strAccelT += strText[++pos];
            m_accel = SAccelerator::TranslateAccelKey(strAccelT);
            if (m_accel)
            {
                SAccelerator acc(m_accel);
                GetContainer()->GetAcceleratorMgr()->RegisterAccelerator(&acc, this);
            }
        }
    }
    return bRet;
}

void SButton::OnDestroy()
{
    if (m_accel)
    {
        SAccelerator acc(m_accel);
        GetContainer()->GetAcceleratorMgr()->UnregisterAccelerator(&acc, this);
    }
    StopCurAnimate();
    __baseCls::OnDestroy();
}

HRESULT SButton::OnAttrAccel(SStringW strAccel, BOOL bLoading)
{
    SStringT strAccelT = S_CW2T(strAccel);
    if (m_accel)
    {
        SAccelerator acc(m_accel);
        GetContainer()->GetAcceleratorMgr()->UnregisterAccelerator(&acc, this);
    }
    m_accel = SAccelerator::TranslateAccelKey(strAccelT);
    if (m_accel)
    {
        SAccelerator acc(m_accel);
        GetContainer()->GetAcceleratorMgr()->RegisterAccelerator(&acc, this);
    }
    return S_FALSE;
}

void SButton::OnStateChanged(DWORD dwOldState, DWORD dwNewState)
{
    __baseCls::OnStateChanged(dwOldState, dwNewState);
    StopCurAnimate();

    if (GetCapture() == m_swnd) // Clicked
        return;

    if (m_bAnimate && ((dwOldState == WndState_Normal && dwNewState == WndState_Hover) || (dwOldState == WndState_Hover && dwNewState == WndState_Normal)))
    {
        m_pHoverAni->setRange(50, 255);
        m_pHoverAni->start(GetContainer());
    }
}

void SButton::OnSize(UINT nType, CSize size)
{
    __baseCls::OnSize(nType, size);
    StopCurAnimate();
}

/** Abort the previous animation */
void SButton::StopCurAnimate()
{
    m_pHoverAni->end();
    m_byAlphaAni = 0xFF;
}

void SButton::onAnimationUpdate(IValueAnimator *p)
{
    if (p != m_pHoverAni)
        return;
    BYTE byAlpha = m_pHoverAni->getValue(); // Range 50-255
    if (byAlpha != m_byAlphaAni)
    {
        m_byAlphaAni = byAlpha;
        Invalidate();
    }
}

void SButton::OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer)
{
    if (m_pHoverAni)
        m_pHoverAni->end();
    SWindow::OnContainerChanged(pOldContainer, pNewContainer);
}

///////////////////////////////////////////////////////////////////////
SImageButton::SImageButton()
{
    m_bDrawFocusRect = FALSE;
}

SIZE SImageButton::MeasureContent(int wid, int hei)
{
    if (!m_pBgSkin)
        return CSize(0, 0);
    return m_pBgSkin->GetSkinSize();
}
///////////////////////////////////////////////////////////////////////
/** Image Control */
/** Use src attribute specify a resource id */
//
/** Usage: <img skin="skin" sub="0"/> */
//
SImageWnd::SImageWnd()
    : m_iIcon(0)
    , m_pSkin(NULL)
    , m_fl(kNone_FilterLevel)
    , m_bManaged(FALSE)
    , m_bKeepAspect(FALSE)
    , m_bFitImage(FALSE)
{
    m_msgTransparent = MSGTRANSPARENT_TRANSPARENT;
}

SImageWnd::~SImageWnd()
{
    if (m_bManaged && m_pSkin)
    {
        m_pSkin->Release();
    }
    m_pSkin = NULL;
}

void SImageWnd::OnPaint(IRenderTarget *pRT)
{
    CRect rcWnd = GetWindowRect();
    if (rcWnd.IsRectEmpty())
        return;
    if (m_bKeepAspect)
    {
        CSize szImg;
        if (m_pImg)
            szImg = m_pImg->Size();
        else if (m_pSvg)
            szImg = m_pSvg->Size();
        else if (m_pSkin)
            szImg = m_pSkin->GetSkinSize();
        if (szImg.cx == 0 || szImg.cy == 0)
            return;

        float fWndRatio = rcWnd.Width() * 1.0f / rcWnd.Height();
        float fImgRatio = szImg.cx * 1.0f / szImg.cy;
        if (fWndRatio > fImgRatio)
        {
            int nWid = (int)(rcWnd.Height() * fImgRatio);
            rcWnd.DeflateRect((rcWnd.Width() - nWid) / 2, 0);
        }
        else
        {
            int nHei = (int)(rcWnd.Width() / fImgRatio);
            rcWnd.DeflateRect(0, (rcWnd.Height() - nHei) / 2);
        }
    }

    if (m_pImg)
    {
        CRect rcImg(CPoint(0, 0), m_pImg->Size());
        pRT->DrawBitmapEx(rcWnd, m_pImg, &rcImg, MAKELONG(EM_STRETCH, m_fl), 0xff);
    }
    else if (m_pSvg)
    {
        pRT->DrawSVG(m_pSvg, &rcWnd, NULL);
    }
    else if (m_pSkin)
    {
        m_pSkin->DrawByIndex(pRT, rcWnd, m_iIcon);
    }
}

BOOL SImageWnd::SetSkin(ISkinObj *pSkin, int iFrame /**< =0 */, BOOL bAutoFree /**< =TRUE */)
{
    if (IsVisible(TRUE))
        Invalidate();
    if (m_bManaged && m_pSkin)
    {
        m_pSkin->Release();
        m_pSkin = NULL;
        m_bManaged = FALSE;
    }
    m_pSkin = pSkin;
    m_iIcon = iFrame;
    m_pImg = NULL;
    m_pSvg = NULL;
    if (bAutoFree && m_pSkin)
    {
        m_pSkin->AddRef();
        m_bManaged = TRUE;
    }
    else
    {
        m_bManaged = FALSE;
    }

    if (GetLayoutParam()->IsWrapContent(Any) && GetParent())
    {
        // Recompute coordinates
        RequestRelayout();
    }
    if (IsVisible(TRUE))
        Invalidate();
    return TRUE;
}

void SImageWnd::SetImage(IBitmapS *pBitmap, FilterLevel fl)
{
    m_pImg = pBitmap;
    m_fl = fl;
    m_pSvg = NULL;
    OnContentChanged();
}

IBitmapS *SImageWnd::GetImage()
{
    return m_pImg;
}

BOOL SImageWnd::SetIcon(int nSubID)
{
    if (!m_pSkin)
        return FALSE;
    if (nSubID < 0 || nSubID > m_pSkin->GetStates() - 1)
        return FALSE;
    m_iIcon = nSubID;
    Invalidate();
    return TRUE;
}

int SImageWnd::GetIcon() const
{
    return m_iIcon;
}

SIZE SImageWnd::MeasureContent(int wid, int hei)
{
    CSize szRet;
    if (m_pImg)
        szRet = m_pImg->Size();
    else if (m_pSvg)
        szRet = m_pSvg->Size();
    else if (m_pSkin)
        szRet = m_pSkin->GetSkinSize();
    CRect rcPadding = GetStyle().GetPadding();
    szRet.cx += rcPadding.left + rcPadding.right;
    szRet.cy += rcPadding.top + rcPadding.bottom;
    return szRet;
}

void SImageWnd::GetDesiredSize(SIZE *pSize, int nParentWid, int nParentHei)
{
    if (m_bFitImage)
    {
        *pSize = MeasureContent(nParentWid, nParentHei);
    }
    else
    {
        __baseCls::GetDesiredSize(pSize, nParentWid, nParentHei);
    }
}

void SImageWnd::OnColorize(COLORREF cr)
{
    __baseCls::OnColorize(cr);
    if (m_pSkin)
        m_pSkin->OnColorize(cr);
}

void SImageWnd::OnScaleChanged(int scale)
{
    __baseCls::OnScaleChanged(scale);
    if (!m_bManaged)
        GetScaleSkin(m_pSkin, scale);
}

ISkinObj *SImageWnd::GetSkin() const
{
    return m_pSkin;
}

ISvgObj *SImageWnd::GetSvg() const
{
    return m_pSvg;
}

void SImageWnd::SetSvg(ISvgObj *pSvg)
{
    m_pSvg = pSvg;
    m_pImg = NULL;
    OnContentChanged();
}

SAnimateImgWnd::SAnimateImgWnd()
    : m_pSkin(NULL)
    , m_iCurFrame(0)
    , m_nSpeed(50)
    , m_bAutoStart(TRUE)
    , m_bPlaying(FALSE)
    , m_iTimeFrame(0)
    , m_nRepeat(-1)
    , m_iRepeat(0)
{
    m_msgTransparent = MSGTRANSPARENT_TRANSPARENT;
    GetEventSet()->addEvent(EVENTID(EventImageAnimateStart));
    GetEventSet()->addEvent(EVENTID(EventImageAnimateStop));
    GetEventSet()->addEvent(EVENTID(EventImageAnimateRepeat));
}

void SAnimateImgWnd::OnPaint(IRenderTarget *pRT)
{
    if (m_pSkin)
        m_pSkin->DrawByIndex(pRT, GetWindowRect(), m_iCurFrame);
}

void SAnimateImgWnd::Start()
{
    if (!m_bPlaying)
    {
        if (IsVisible(TRUE))
            GetContainer()->RegisterTimelineHandler(this);
        m_iRepeat = 0;
        m_bPlaying = TRUE;
        m_iCurFrame = 0;
        EventImageAnimateStart evt(this);
        FireEvent(evt);
    }
}

void SAnimateImgWnd::Stop()
{
    if (m_bPlaying)
    {
        m_bPlaying = FALSE;
        EventImageAnimateStop evt(this);
        FireEvent(evt);
    }
    GetContainer()->UnregisterTimelineHandler(this);
}

void SAnimateImgWnd::OnDestroy()
{
    Stop();
    __baseCls::OnDestroy();
}

SIZE SAnimateImgWnd::MeasureContent(int wid, int hei)
{
    CSize szRet;
    if (m_pSkin)
        szRet = m_pSkin->GetSkinSize();
    return szRet;
}

void SAnimateImgWnd::OnShowWindow(BOOL bShow, UINT nStatus)
{
    __baseCls::OnShowWindow(bShow, nStatus);
    if (!bShow)
    {
        if (IsPlaying())
            GetContainer()->UnregisterTimelineHandler(this);
    }
    else
    {
        if (IsPlaying())
            GetContainer()->RegisterTimelineHandler(this);
        else if (m_bAutoStart)
            Start();
    }
}

void SAnimateImgWnd::OnNextFrame()
{
    if (!m_pSkin)
        GetContainer()->UnregisterTimelineHandler(this);
    else
    {
        if (m_iTimeFrame > (m_nSpeed / 10))
            m_iTimeFrame = 0;
        if (m_iTimeFrame == 0)
        {
            int nStates = m_pSkin->GetStates();
            m_iCurFrame++;
            Invalidate();

            if (m_iCurFrame == nStates)
            {
                m_iCurFrame = 0;
                if (m_nRepeat != -1 && ++m_iRepeat == m_nRepeat)
                { // Check repeat count
                    Stop();
                }
                else
                {
                    EventImageAnimateRepeat evt(this);
                    FireEvent(evt);
                }
            }
        }
        m_iTimeFrame++;
    }
}

void SAnimateImgWnd::OnColorize(COLORREF cr)
{
    __baseCls::OnColorize(cr);
    if (m_pSkin)
        m_pSkin->OnColorize(cr);
}

void SAnimateImgWnd::OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer)
{
    if (IsPlaying())
    {
        if (pOldContainer)
            pOldContainer->UnregisterTimelineHandler(this);
        if (pNewContainer)
            pNewContainer->RegisterTimelineHandler(this);
    }
    SWindow::OnContainerChanged(pOldContainer, pNewContainer);
}

void SAnimateImgWnd::OnScaleChanged(int scale)
{
    __baseCls::OnScaleChanged(scale);
    GetScaleSkin(m_pSkin, scale);
}

///////////////////////////////////////////////////////////////////////
/** Progress Control */
/** Use id attribute to process click event */
//
/** Usage: <progress bgskin=xx posskin=xx min=0 max=100 value=10,showpercent=0/> */
//

SProgress::SProgress()
    : m_nMinValue(0)
    , m_nMaxValue(100)
    , m_nValue(0)
    , m_fDisplayValue(0.0f)
    , m_bUseDisplayValue(FALSE)
    , m_bShowText(FALSE)
    , m_pSkinBg(NULL)
    , m_pSkinPos(NULL)
    , m_bVertical(FALSE)
    , m_pSkinWaveEffect(NULL)
    , m_fWaveEffectPos(0.0f)
    , m_nWaveEffectDir(1)
{
    m_bFocusable = TRUE;
}

SIZE SProgress::MeasureContent(int nParentWid, int nParentHei)
{
    if (!m_pSkinBg)
    {
        return CSize(0, 0);
    }
    SIZE szRet = m_pSkinBg->GetSkinSize();
    if (IsVertical())
    {
        szRet.cy = 100;
    }
    else
    {
        szRet.cx = 100;
    }
    return szRet;
}

CRect SProgress::GetPartRect2(UINT uSBCode) const
{
    CRect rcClient = GetClientRect();
    return GetPartRect(rcClient, uSBCode);
}

CRect SProgress::GetPartRect(const CRect &rcClient, UINT uSBCode) const
{
    if (uSBCode == PC_RAIL)
        return rcClient;
    else if (uSBCode == PC_SELECT)
    {
        CRect rcValue = rcClient;
        const float value = GetDisplayValue();
        const float span = static_cast<float>(m_nMaxValue - m_nMinValue);
        float ratio = span > 0.0f ? (value - static_cast<float>(m_nMinValue)) / span : 0.0f;
        if (ratio < 0.0f)
            ratio = 0.0f;
        else if (ratio > 1.0f)
            ratio = 1.0f;
        if (IsVertical())
        {
            rcValue.top = rcValue.bottom - static_cast<int>(rcValue.Height() * ratio + 0.5f);
        }
        else
        {
            rcValue.right = rcValue.left + static_cast<int>(rcValue.Width() * ratio + 0.5f);
        }
        return rcValue;
    }
    else
    {
        SASSERT(FALSE);
        return CRect();
    }
}

void SProgress::DrawRail(IRenderTarget *pRT, const CRect &rcClient)
{
    CRect rcRail = GetPartRect(rcClient, PC_RAIL);
    if (m_pSkinBg)
        m_pSkinBg->DrawByState(pRT, rcRail, WndState_Normal);
}
void SProgress::DrawPos(IRenderTarget *pRT, const CRect &rcClient)
{
    if (GetDisplayValue() <= static_cast<float>(m_nMinValue))
        return;
    CRect rcValue = GetPartRect(rcClient, PC_SELECT);
    if (m_pSkinPos)
    {
        m_pSkinPos->DrawByState(pRT, rcValue, WndState_Normal);
    }

    // Draw wave effect
    if (m_pSkinWaveEffect)
    {
        CRect rcWave = rcValue;
        if (IsVertical())
        {
            rcWave.bottom = rcWave.top + (int)(rcWave.Height() * m_fWaveEffectPos);
        }
        else
        {
            rcWave.right = rcWave.left + (int)(rcWave.Width() * m_fWaveEffectPos);
        }
        m_pSkinWaveEffect->DrawByState(pRT, rcWave, WndState_Normal);
    }
}

void SProgress::DrawOthers(IRenderTarget *pRT, const CRect &rcClient)
{
    if (m_bShowText && !IsVertical())
    {
        SStringT strPercent;
        const float span = static_cast<float>(m_nMaxValue - m_nMinValue);
        const int percent = span > 0.0f ? static_cast<int>((GetDisplayValue() - static_cast<float>(m_nMinValue)) * 100.0f / span + 0.5f) : 0;
        strPercent.Format(_T("%d%%"), percent);
        CRect rcText = GetWindowRect();
        CRect rcValue = GetPartRect(rcClient, PC_SELECT);
        if (rcValue.right > rcValue.left)
        {
            // The part of the percent text over the filled area is drawn in
            // white so it stays readable on the accent-colored bar; the rest
            // keeps the control's normal text color.
            COLORREF crText = pRT->GetTextColor();
            pRT->PushClipRect(&rcValue, RGN_AND);
            pRT->SetTextColor(RGBA(0xFF, 0xFF, 0xFF, 0xFF));
            pRT->DrawText(strPercent, strPercent.GetLength(), rcText, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
            pRT->PopClip();
            pRT->PushClipRect(&rcValue, RGN_DIFF);
            pRT->SetTextColor(crText);
            pRT->DrawText(strPercent, strPercent.GetLength(), rcText, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
            pRT->PopClip();
            pRT->SetTextColor(crText);
        }
        else
        {
            pRT->DrawText(strPercent, strPercent.GetLength(), rcText, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
        }
    }
}

void SProgress::OnPaint(IRenderTarget *pRT)
{
    SPainter painter;
    BeforePaint(pRT, painter);
    CRect rcClient = GetClientRect();
    DrawRail(pRT, rcClient);
    DrawPos(pRT, rcClient);
    DrawOthers(pRT, rcClient);
    AfterPaint(pRT, painter);
}

int SProgress::OnCreate(void *)
{
    int nRet = __baseCls::OnCreate(NULL);
    if (nRet != 0)
        return nRet;
    if (!m_pSkinBg)
        m_pSkinBg = GETBUILTINSKIN(IsVertical() ? SKIN_SYS_VERT_PROG_BKGND : SKIN_SYS_PROG_BKGND);
    if (!m_pSkinPos)
        m_pSkinPos = GETBUILTINSKIN(IsVertical() ? SKIN_SYS_VERT_PROG_BAR : SKIN_SYS_PROG_BAR);
    if (m_pSkinWaveEffect)
        GetContainer()->RegisterTimelineHandler(this);
    return 0;
}

void SProgress::OnDestroy()
{
    if (m_pSkinWaveEffect)
        GetContainer()->UnregisterTimelineHandler(this);
    __baseCls::OnDestroy();
}

void SProgress::OnNextFrame()
{
    BOOL bNeedInvalidate = FALSE;

    // Handle wave effect
    if (m_pSkinWaveEffect)
    {
        m_fWaveEffectPos += 0.02f * m_nWaveEffectDir;
        if (m_fWaveEffectPos >= 1.0f || m_fWaveEffectPos <= 0.0f)
        {
            m_nWaveEffectDir *= -1;
        }
        m_fWaveEffectPos = smax(0.0f, smin(1.0f, m_fWaveEffectPos));
        bNeedInvalidate = TRUE;
    }

    if (bNeedInvalidate)
    {
        Invalidate();
    }
}

void SProgress::OnValueChanged(int nValue, int reason)
{
    m_nValue = nValue;
    m_fDisplayValue = static_cast<float>(nValue);
    m_bUseDisplayValue = FALSE;
    Invalidate();
}

void SProgress::SetDisplayValue(float fValue)
{
    if (fValue < static_cast<float>(m_nMinValue))
        fValue = static_cast<float>(m_nMinValue);
    else if (fValue > static_cast<float>(m_nMaxValue))
        fValue = static_cast<float>(m_nMaxValue);
    const int nRounded = static_cast<int>(fValue + (fValue < 0.0f ? -0.5f : 0.5f));
    if (m_bUseDisplayValue && m_nValue == nRounded && fabs(m_fDisplayValue - fValue) < 0.0001f)
        return;
    m_bUseDisplayValue = TRUE;
    m_fDisplayValue = fValue;
    m_nValue = nRounded;
    Invalidate();
}

float SProgress::GetDisplayValue() const
{
    return m_bUseDisplayValue ? m_fDisplayValue : static_cast<float>(m_nValue);
}

BOOL SProgress::SetValue(int nValue)
{
    if (nValue < m_nMinValue)
        nValue = m_nMinValue;
    if (nValue > m_nMaxValue)
        nValue = m_nMaxValue;
    if (nValue == m_nValue && !m_bUseDisplayValue)
        return TRUE;
    OnValueChanged(nValue, -1);
    return TRUE;
}

void SProgress::SetRange(int nMin, int nMax)
{
    if (nMax <= nMin)
    {
        SSLOGW() << "invalid range: min=" << nMin << " max=" << nMax;
        return;
    }
    m_nMaxValue = nMax;
    m_nMinValue = nMin;
    if (m_nValue > m_nMaxValue)
        m_nValue = m_nMaxValue;
    if (m_nValue < nMin)
        m_nValue = m_nMinValue;
    if (m_bUseDisplayValue)
    {
        if (m_fDisplayValue > static_cast<float>(m_nMaxValue))
            m_fDisplayValue = static_cast<float>(m_nMaxValue);
        if (m_fDisplayValue < static_cast<float>(m_nMinValue))
            m_fDisplayValue = static_cast<float>(m_nMinValue);
    }
    Invalidate();
}

void SProgress::GetRange(int *pMin, int *pMax) const
{
    if (pMin)
        *pMin = m_nMinValue;
    if (pMax)
        *pMax = m_nMaxValue;
}

void SProgress::OnColorize(COLORREF cr)
{
    __baseCls::OnColorize(cr);
    if (m_pSkinBg)
        m_pSkinBg->OnColorize(cr);
    if (m_pSkinPos)
        m_pSkinPos->OnColorize(cr);
    if (m_pSkinWaveEffect)
        m_pSkinWaveEffect->OnColorize(cr);
}

void SProgress::OnScaleChanged(int scale)
{
    __baseCls::OnScaleChanged(scale);
    GetScaleSkin(m_pSkinBg, scale);
    GetScaleSkin(m_pSkinPos, scale);
    GetScaleSkin(m_pSkinWaveEffect, scale);
}

void SProgress::OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer)
{
    if (pOldContainer)
    {
        pOldContainer->UnregisterTimelineHandler(this);
    }
    if (pNewContainer)
    {
        if (m_pSkinWaveEffect)
        {
            pNewContainer->RegisterTimelineHandler(this);
        }
    }
    __baseCls::OnContainerChanged(pOldContainer, pNewContainer);
}

HRESULT SProgress::OnAttrRange(const SStringW &strValue, BOOL bLoading)
{
    int nMin, nMax;
    if (2 == swscanf_s(strValue, L"%d,%d", &nMin, &nMax))
    {
        SetRange(nMin, nMax);
    }
    return bLoading ? S_FALSE : S_OK;
}

///////////////////////////////////////////////////////////////////////
/** Line Control */
/** Simple HTML "HR" tag */

SHrLine::SHrLine()
    : m_nLineStyle(PS_SOLID)
    , m_nLineSize(1)
    , m_mode(HR_HORZ)
    , m_crLine(RGBA(0, 0, 0, 255))
{
}

void SHrLine::OnPaint(IRenderTarget *pRT)
{
    CPoint pts[2];
    CRect rcWnd = GetWindowRect();
    pts[0] = rcWnd.TopLeft();
    switch (m_mode)
    {
    case HR_HORZ:
        pts[1].x = rcWnd.right, pts[1].y = rcWnd.top;
        break;
    case HR_VERT:
        pts[1].x = rcWnd.left, pts[1].y = rcWnd.bottom;
        break;
    case HR_TILT:
        pts[1] = rcWnd.BottomRight();
        break;
    }
    SAutoRefPtr<IPenS> curPen, oldPen;
    pRT->CreatePen(m_nLineStyle, m_crLine, m_nLineSize, &curPen);
    pRT->SelectObject(curPen, (IRenderObj **)&oldPen);
    pRT->DrawLines(pts, 2);
    pRT->SelectObject(oldPen, NULL);
}

///////////////////////////////////////////////////////////////////////
/** Check Box */

SCheckBox::SCheckBox()
    : m_pSkin(GETBUILTINSKIN(SKIN_SYS_CHECKBOX))
    , m_pFocusSkin(GETBUILTINSKIN(SKIN_SYS_FOCUSCHECKBOX))
    , m_nCheckBoxSpacing(CheckBoxSpacing)
{
    m_style.SetAlign(DT_LEFT);
    m_bFocusable = TRUE;
}

CRect SCheckBox::GetCheckRect()
{
    CRect rcClient;
    GetClientRect(rcClient);
    if (!m_pSkin)
        return CRect();
    CSize szCheck = m_pSkin->GetSkinSize();
    CRect rcCheckBox(rcClient.TopLeft(), szCheck);
    rcCheckBox.OffsetRect(0, (rcClient.Height() - szCheck.cy) / 2);
    return rcCheckBox;
}

void SCheckBox::GetTextRect(LPRECT pRect)
{
    GetClientRect(pRect);
    CSize szCheck;
    if (m_pSkin)
        szCheck = m_pSkin->GetSkinSize();
    pRect->left += szCheck.cx + m_nCheckBoxSpacing;
}

void SCheckBox::OnPaint(IRenderTarget *pRT)
{
    CRect rcCheckBox = GetCheckRect();
    if (m_pSkin)
        m_pSkin->DrawByState(pRT, rcCheckBox, GetState());
    __baseCls::OnPaint(pRT);
}

void SCheckBox::DrawFocus(IRenderTarget *pRT)
{
    if (m_pFocusSkin)
    {
        CRect rcCheckBox = GetCheckRect();
        m_pFocusSkin->DrawByIndex(pRT, rcCheckBox, 0);
    }
    else
    {
        __baseCls::DrawFocus(pRT);
    }
}

void SCheckBox::GetChildrenLayoutRect(THIS_ RECT *prc) SCONST
{
    __baseCls::GetChildrenLayoutRect(prc);
    if (!m_pSkin)
        return;
    CSize szCheck = m_pSkin->GetSkinSize();
    prc->left += szCheck.cx + m_nCheckBoxSpacing;
}

SIZE SCheckBox::MeasureContent(int wid, int hei)
{
    CSize szRet = __baseCls::MeasureContent(wid, hei);
    if (m_pSkin)
    {
        CSize szCheck = m_pSkin->GetSkinSize();
        szRet.cx += szCheck.cx + m_nCheckBoxSpacing;
        szRet.cy = smax(szRet.cy, szCheck.cy);
    }
    return szRet;
}

SIZE SCheckBox::MeasureChildren(int wid, int hei)
{
    CSize szRet = __baseCls::MeasureChildren(wid, hei);
    if (m_pSkin)
    {
        CSize szCheck = m_pSkin->GetSkinSize();
        szRet.cx += szCheck.cx + m_nCheckBoxSpacing;
        szRet.cy = smax(szRet.cy, szCheck.cy);
    }
    return szRet;
}

void SCheckBox::OnLButtonUp(UINT nFlags, CPoint point)
{
    if ((GetState() & WndState_PushDown) && GetWindowRect().PtInRect(point))
    {
        SetCheck(!IsChecked());
    }
    SWindow::OnLButtonUp(nFlags, point);
}

void SCheckBox::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == VK_SPACE)
    {
        if (IsChecked())
            ModifyState(0, WndState_Check, TRUE);
        else
            ModifyState(WndState_Check, 0, TRUE);

        FireCommand();
    }
    else if (nChar == VK_ESCAPE)
    {
        SetMsgHandled(FALSE);
    }
}

HRESULT SCheckBox::OnAttrCheck(const SStringW &strValue, BOOL bLoading)
{
    if (bLoading)
        GetEventSet()->setMutedState(TRUE);
    SetCheck(STRINGASBOOL(strValue));
    if (bLoading)
        GetEventSet()->setMutedState(FALSE);
    return S_FALSE;
}

void SCheckBox::OnColorize(COLORREF cr)
{
    __baseCls::OnColorize(cr);
    if (m_pFocusSkin)
        m_pFocusSkin->OnColorize(cr);
    if (m_pSkin)
        m_pSkin->OnColorize(cr);
}

void SCheckBox::OnScaleChanged(int nScale)
{
    __baseCls::OnScaleChanged(nScale);
    GetScaleSkin(m_pSkin, nScale);
    GetScaleSkin(m_pFocusSkin, nScale);
}

///////////////////////////////////////////////////////////////////////
/** Icon Control */

SIconWnd::SIconWnd()
    : m_theIcon(0)
{
}

SIconWnd::~SIconWnd()
{
    if (m_theIcon)
        DestroyIcon(m_theIcon);
}

void SIconWnd::OnPaint(IRenderTarget *pRT)
{
    CRect rcClient;
    GetClientRect(&rcClient);
    if (m_theIcon)
        pRT->DrawIconEx(rcClient.left, rcClient.top, m_theIcon, rcClient.Width(), rcClient.Height(), DI_NORMAL);
}

SIZE SIconWnd::MeasureContent(int wid, int hei)
{
    if (!m_theIcon)
        return CSize();
    ICONINFO iconInfo = { 0 };
    GetIconInfo(m_theIcon, &iconInfo);
    if (iconInfo.hbmColor)
        DeleteObject(iconInfo.hbmColor);
    if (iconInfo.hbmMask)
        DeleteObject(iconInfo.hbmMask);

    return CSize(iconInfo.xHotspot * 2, iconInfo.yHotspot * 2);
}

void SIconWnd::SetIcon(HICON hIcon)
{
    if (m_theIcon == hIcon)
        return;
    if (m_theIcon)
        DestroyIcon(m_theIcon);
    m_theIcon = hIcon;
    Invalidate();
}

HRESULT SIconWnd::OnAttrIcon(const SStringW &value, BOOL bLoading)
{
    m_theIcon = LOADICON2(value);
    m_strIconSrc = value;
    return bLoading ? S_FALSE : S_OK;
}

void SIconWnd::OnScaleChanged(int scale)
{
    if (!m_strIconSrc.IsEmpty())
    {
        SStringT strIconID2 = S_CW2T(m_strIconSrc);
        SStringTList strLst;
        int nSegs = ParseResID(strIconID2, strLst);
        if (nSegs == 2)
        {
            int cx = _ttoi(strLst[1]) * scale / 100;
            HICON hNew = SApplication::getSingletonPtr()->GetResProviderMgr()->LoadIcon(strLst[0], cx, cx);
            if (hNew)
            {
                if (m_theIcon)
                    DestroyIcon(m_theIcon);
                m_theIcon = hNew;
            }
        }
    }
}

///////////////////////////////////////////////////////////////////////
/** Radio Box */
//
/** Usage: <radio state=1>This is a check-box</radio> */
//

SRadioBox::SRadioBox()
    : m_pSkin(GETBUILTINSKIN(SKIN_SYS_RADIO))
    , m_pFocusSkin(GETBUILTINSKIN(SKIN_SYS_FOCUSRADIO))
    , m_uIconAlign(SwndStyle::Align_Left)
    , m_uIconVAlign(SwndStyle::VAlign_Middle)
    , m_nRadioBoxSpacing(RadioBoxSpacing)
    , m_crCheckedColor(CR_INVALID)
    , m_crCheckedHoverColor(CR_INVALID)
    , m_crCheckedPressedColor(CR_INVALID)
    , m_crCheckedDotColor(CR_INVALID)
    , m_fDotRadius(4.0f)
    , m_fDotHoverRadius(5.0f)
    , m_fHoverProgress(0.0f)
    , m_fHoverTarget(0.0f)
    , m_fPressProgress(0.0f)
    , m_fPressTarget(0.0f)
    , m_hoverAnimator(NULL)
    , m_pressAnimator(NULL)
{
    m_style.SetAlign(DT_LEFT);
    m_bFocusable = TRUE;

    SAutoRefPtr<IInterpolator> pCurve(new SRadioBezierInterpolator(0.1f, 0.9f, 0.2f, 1.0f), FALSE);
    m_hoverAnimator.Attach(new SFloatAnimator());
    m_hoverAnimator->setDuration(180);
    m_hoverAnimator->setInterpolator(pCurve);
    m_hoverAnimator->addUpdateListener(this);

    m_pressAnimator.Attach(new SFloatAnimator());
    m_pressAnimator->setDuration(150);
    m_pressAnimator->setInterpolator(pCurve);
    m_pressAnimator->addUpdateListener(this);
}

CRect SRadioBox::GetRadioRect()
{
    CRect rcClient;
    GetClientRect(rcClient);
    if (!m_pSkin)
        return CRect();
    CSize szRadioBox = m_pSkin->GetSkinSize();
    CRect rcRadioBox = rcClient;

    switch (m_uIconAlign)
    {
    case SwndStyle::Align_Center:
        rcRadioBox.left += (rcClient.Width() - szRadioBox.cx) / 2;
        break;
    case SwndStyle::Align_Right:
        rcRadioBox.left = rcClient.right - szRadioBox.cx;
        break;
    }
    switch (m_uIconVAlign)
    {
    case SwndStyle::VAlign_Middle:
        rcRadioBox.top += (rcClient.Height() - szRadioBox.cy) / 2;
        break;
    case SwndStyle::VAlign_Bottom:
        rcRadioBox.top = rcClient.bottom - szRadioBox.cy;
        break;
    }
    rcRadioBox.right = rcRadioBox.left + szRadioBox.cx;
    rcRadioBox.bottom = rcRadioBox.top + szRadioBox.cy;

    return rcRadioBox;
}

void SRadioBox::GetTextRect(LPRECT pRect)
{
    GetClientRect(pRect);
    CSize szRadioBox;
    if (m_pSkin)
        szRadioBox = m_pSkin->GetSkinSize();

    switch (m_uIconAlign)
    {
    case SwndStyle::Align_Left:
        pRect->left += (szRadioBox.cx + m_nRadioBoxSpacing);
        break;
    case SwndStyle::Align_Right:
        pRect->right -= (szRadioBox.cx + m_nRadioBoxSpacing);
        break;
    }
    switch (m_uIconVAlign)
    {
    case SwndStyle::VAlign_Top:
        pRect->top += (szRadioBox.cy + m_nRadioBoxSpacing);
        break;
    case SwndStyle::VAlign_Bottom:
        pRect->bottom -= (szRadioBox.cy + m_nRadioBoxSpacing);
        break;
    }
}

BOOL SRadioBox::HasCheckedVectorColors() const
{
    return m_crCheckedColor != CR_INVALID && m_crCheckedHoverColor != CR_INVALID
           && m_crCheckedPressedColor != CR_INVALID && m_crCheckedDotColor != CR_INVALID;
}

void SRadioBox::DrawCheckedVector(IRenderTarget *pRT, const CRect &rcRadioBox)
{
    float fHover = RadioClamp01(m_fHoverProgress);
    float fPress = RadioClamp01(m_fPressProgress);
    COLORREF crOuter = RadioBlendColor(m_crCheckedColor, m_crCheckedHoverColor, fHover);
    crOuter = RadioBlendColor(crOuter, m_crCheckedPressedColor, fPress);
    float fDotRadius = m_fDotRadius + (m_fDotHoverRadius - m_fDotRadius) * fHover * (1.0f - fPress);
    SStringA strSvg;
    strSvg.Format(
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"20\" height=\"20\" viewBox=\"0 0 20 20\">"
        "<circle cx=\"10\" cy=\"10\" r=\"8.5\" fill=\"#%02X%02X%02X\" stroke=\"#%02X%02X%02X\" stroke-width=\"1\"/>"
        "<circle cx=\"10\" cy=\"10\" r=\"%.3f\" fill=\"#%02X%02X%02X\"/></svg>",
        GetRValue(crOuter),
        GetGValue(crOuter),
        GetBValue(crOuter),
        GetRValue(crOuter),
        GetGValue(crOuter),
        GetBValue(crOuter),
        fDotRadius,
        GetRValue(m_crCheckedDotColor),
        GetGValue(m_crCheckedDotColor),
        GetBValue(m_crCheckedDotColor));
    char *pszSvg = strSvg.GetBuffer(0);
    SAutoRefPtr<ISvgObj> pSvg(CreateSvgObj(pszSvg), FALSE);
    if (pSvg)
        pRT->DrawSVG(pSvg, &rcRadioBox);
}

void SRadioBox::OnPaint(IRenderTarget *pRT)
{
    CRect rcRadioBox = GetRadioRect();
    if (m_pSkin)
    {
        DWORD dwState = GetState();
        if ((dwState & WndState_Check) && !(dwState & WndState_Disable) && HasCheckedVectorColors())
            DrawCheckedVector(pRT, rcRadioBox);
        else
            m_pSkin->DrawByState(pRT, rcRadioBox, dwState);
    }
    __baseCls::OnPaint(pRT);
}

void SRadioBox::StartHoverAnimation(float fTarget)
{
    if (!m_hoverAnimator)
        return;
    fTarget = RadioClamp01(fTarget);
    if (fabs(m_fHoverTarget - fTarget) < 0.0001f)
        return;
    m_fHoverTarget = fTarget;
    float fFrom = RadioClamp01(m_fHoverProgress);
    if (m_hoverAnimator->isRunning())
    {
        fFrom = RadioClamp01(m_hoverAnimator->getValue());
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

void SRadioBox::StartPressAnimation(float fTarget)
{
    if (!m_pressAnimator)
        return;
    fTarget = RadioClamp01(fTarget);
    if (fabs(m_fPressTarget - fTarget) < 0.0001f)
        return;
    m_fPressTarget = fTarget;
    float fFrom = RadioClamp01(m_fPressProgress);
    if (m_pressAnimator->isRunning())
    {
        fFrom = RadioClamp01(m_pressAnimator->getValue());
        m_pressAnimator->end();
    }
    m_fPressProgress = fFrom;
    if (fabs(fTarget - fFrom) < 0.0001f || !GetContainer())
    {
        m_fPressProgress = fTarget;
        Invalidate();
        return;
    }
    m_pressAnimator->setRange(fFrom, fTarget);
    m_pressAnimator->start(GetContainer());
}

void SRadioBox::OnStateChanged(DWORD dwOldState, DWORD dwNewState)
{
    __baseCls::OnStateChanged(dwOldState, dwNewState);
    BOOL bDisabled = (dwNewState & WndState_Disable) ? TRUE : FALSE;
    BOOL bHover = !bDisabled && (dwNewState & WndState_Hover) ? TRUE : FALSE;
    BOOL bPress = !bDisabled && (dwNewState & WndState_PushDown) ? TRUE : FALSE;
    StartHoverAnimation(bHover ? 1.0f : 0.0f);
    StartPressAnimation(bPress ? 1.0f : 0.0f);
}

void SRadioBox::OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer)
{
    if (m_hoverAnimator)
    {
        if (m_hoverAnimator->isRunning())
            m_hoverAnimator->end();
        m_fHoverTarget = (GetState() & WndState_Hover) ? 1.0f : 0.0f;
        m_fHoverProgress = m_fHoverTarget;
    }
    if (m_pressAnimator)
    {
        if (m_pressAnimator->isRunning())
            m_pressAnimator->end();
        m_fPressTarget = (GetState() & WndState_PushDown) ? 1.0f : 0.0f;
        m_fPressProgress = m_fPressTarget;
    }
    __baseCls::OnContainerChanged(pOldContainer, pNewContainer);
}

void SRadioBox::OnDestroy()
{
    if (m_hoverAnimator)
    {
        m_hoverAnimator->removeUpdateListener(this);
        m_hoverAnimator->end();
    }
    if (m_pressAnimator)
    {
        m_pressAnimator->removeUpdateListener(this);
        m_pressAnimator->end();
    }
    __baseCls::OnDestroy();
}

void SRadioBox::onAnimationUpdate(IValueAnimator *p)
{
    if (p == m_hoverAnimator)
    {
        float fProgress = RadioClamp01(m_hoverAnimator->getValue());
        if (fabs(fProgress - m_fHoverProgress) > 0.0001f)
        {
            m_fHoverProgress = fProgress;
            Invalidate();
        }
        return;
    }
    if (p == m_pressAnimator)
    {
        float fProgress = RadioClamp01(m_pressAnimator->getValue());
        if (fabs(fProgress - m_fPressProgress) > 0.0001f)
        {
            m_fPressProgress = fProgress;
            Invalidate();
        }
    }
}

void SRadioBox::DrawFocus(IRenderTarget *pRT)
{
    if (m_pFocusSkin && m_bDrawFocusRect && IsFocusable())
    {
        CRect rcCheckBox = GetRadioRect();
        m_pFocusSkin->DrawByIndex(pRT, rcCheckBox, 0);
    }
    else
    {
        __baseCls::DrawFocus(pRT);
    }
}

void SRadioBox::GetChildrenLayoutRect(THIS_ RECT *prc) SCONST
{
    __baseCls::GetChildrenLayoutRect(prc);
    if (!m_pSkin)
        return;
    CSize szCheck = m_pSkin->GetSkinSize();
    prc->left += szCheck.cx + m_nRadioBoxSpacing;
}

SIZE SRadioBox::MeasureContent(int wid, int hei)
{
    CSize szRet = __baseCls::MeasureContent(wid, hei);
    if (m_pSkin)
    {
        CSize szRaio = m_pSkin->GetSkinSize();
        szRet.cx += szRaio.cx + m_nRadioBoxSpacing;
        szRet.cy = smax(szRet.cy, szRaio.cy);
    }
    return szRet;
}

SIZE SRadioBox::MeasureChildren(int wid, int hei)
{
    CSize szRet = __baseCls::MeasureChildren(wid, hei);
    if (m_pSkin)
    {
        CSize szRaio = m_pSkin->GetSkinSize();
        szRet.cx += szRaio.cx + m_nRadioBoxSpacing;
        szRet.cy = smax(szRet.cy, szRaio.cy);
    }
    return szRet;
}

BOOL SRadioBox::NeedRedrawWhenStateChange()
{
    return TRUE;
}

void SRadioBox::OnSetFocus(SWND wndOld, SFocusManager::FocusChangeReason reason)
{
    if (reason != SFocusManager::kReasonFocusRestore)
    {
        if (!IsChecked())
            SetCheck(TRUE);
    }
    __baseCls::OnSetFocus(wndOld);
}

void SRadioBox::OnLButtonUp(UINT nFlags, CPoint pt)
{
    if ((GetState() & WndState_PushDown) && GetWindowRect().PtInRect(pt))
    {
        if (!IsChecked())
            SetCheck(TRUE);
    }
    SWindow::OnLButtonUp(nFlags, pt);
}

SWindow *SRadioBox::GetSelectedSiblingInGroup()
{
    SWindow *pParent = GetParent();
    SASSERT(pParent);
    SWindow *pSibling = pParent->GetWindow(GSW_FIRSTCHILD);
    while (pSibling)
    {
        if (pSibling->IsClass(GetClassName()))
        {
            SRadioBox *pRadio = (SRadioBox *)pSibling;
            if (pRadio->IsChecked())
                return pRadio;
        }
        pSibling = pSibling->GetWindow(GSW_NEXTSIBLING);
    }
    return NULL;
}

HRESULT SRadioBox::OnAttrCheck(const SStringW &strValue, BOOL bLoading)
{
    if (bLoading)
    {
        GetEventSet()->setMutedState(true);
        SetCheck(strValue != L"0");
        GetEventSet()->setMutedState(false);
    }
    else
    {
        SetCheck(strValue != L"0");
    }
    return S_FALSE;
}

void SRadioBox::OnStateChanging(DWORD dwOldState, DWORD dwNewState)
{
    if ((dwNewState & WndState_Check) && !(dwOldState & WndState_Check))
    {
        SRadioBox *pCurChecked = (SRadioBox *)GetSelectedSiblingInGroup();
        if (pCurChecked)
        {
            pCurChecked->GetEventSet()->setMutedState(true);
            pCurChecked->SetCheck(FALSE);
            pCurChecked->GetEventSet()->setMutedState(false);
        }
    }
}

void SRadioBox::OnColorize(COLORREF cr)
{
    __baseCls::OnColorize(cr);
    if (m_pFocusSkin)
        m_pFocusSkin->OnColorize(cr);
    if (m_pSkin)
        m_pSkin->OnColorize(cr);
}

void SRadioBox::OnScaleChanged(int nScale)
{
    __baseCls::OnScaleChanged(nScale);
    GetScaleSkin(m_pSkin, nScale);
    GetScaleSkin(m_pFocusSkin, nScale);
}

///////////////////////////////////////////////////////////////////////
/** SRadioGroup */
SRadioGroup::SRadioGroup()
{
    GetEventSet()->addEvent(EVENTID(EventRadioGroupCheckChanged));
}

BOOL SRadioGroup::Check(int nID)
{
    SWindow *pChild = FindChildByID(nID);
    if (!pChild)
        return FALSE;
    pChild->SetCheck(TRUE);
    return TRUE;
}

BOOL SRadioGroup::Check(LPCTSTR pszName)
{
    SWindow *pChild = FindChildByName(pszName);
    if (!pChild)
        return FALSE;
    pChild->SetCheck(TRUE);
    return TRUE;
}

BOOL SRadioGroup::ClearCheck()
{
    SWindow *pChild = GetWindow(GSW_FIRSTCHILD);
    while (pChild)
    {
        SRadioBox *pRadio = sobj_cast<SRadioBox>(pChild);
        if (pRadio && pRadio->IsChecked())
        {
            pRadio->SetCheck(FALSE);
            return TRUE;
        }
        pChild = pChild->GetWindow(GSW_NEXTSIBLING);
    }
    return FALSE;
}

BOOL SRadioGroup::FireEvent(IEvtArgs *evt)
{
    if (evt->Sender() == this)
    {
        return SWindow::FireEvent(evt);
    }
    if (evt->GetID() == EventSwndStateChanged::EventID && evt->Sender() && evt->Sender()->IsClass(SRadioBox::GetClassName()))
    {
        EventSwndStateChanged *evt2 = sobj_cast<EventSwndStateChanged>(evt);
        if (EventSwndStateChanged_CheckState(evt2, WndState_Check))
        {
            EventRadioGroupCheckChanged evt3(this);
            SRadioBox *pSender = sobj_cast<SRadioBox>(evt->Sender());
            evt3.pChecked = pSender->IsChecked() ? pSender : NULL;
            return SWindow::FireEvent(evt3);
        }
    }
    return GetContainer()->OnFireEvent(evt);
}

void SRadioGroup::OnAfterInsertChild(SWindow *pChild)
{
    pChild->SetOwner(this);
}

void SRadioGroup::OnBeforeRemoveChild(SWindow *pChild)
{
    pChild->SetOwner(NULL);
}

///////////////////////////////////////////////////////////////////////
/** SToggle */
SToggle::SToggle()
{
    m_pSkin = GETBUILTINSKIN(SKIN_SYS_TREE_TOGGLE);
    m_nCheckBoxSpacing = 0;
}

void SToggle::SetToggle(BOOL bToggle, BOOL bUpdate /**< =TRUE */)
{
    SetCheck(bToggle);
    if (bUpdate)
        Invalidate();
}

BOOL SToggle::GetToggle()
{
    return IsChecked();
}

void SToggle::OnPaint(IRenderTarget *pRT)
{
    if (!m_pSkin)
        return;
    m_pSkin->DrawByState(pRT, GetClientRect(), GetState());
}

SIZE SToggle::MeasureContent(int wid, int hei)
{
    CSize sz;
    if (m_pSkin)
        sz = m_pSkin->GetSkinSize();
    return sz;
}

#define GROUP_HEADER      20
#define GROUP_ROUNDCORNOR 4

SGroup::SGroup()
    : m_crLine1(RGBA(0xF0, 0xF0, 0xF0, 0xFF))
    , m_crLine2(RGBA(0xA0, 0xA0, 0xA0, 0xFF))
{
    m_nRound.setSize(GROUP_ROUNDCORNOR, dp);
    m_nHeaderHeight.setSize(GROUP_HEADER, dp);
}

void SGroup::OnPaint(IRenderTarget *pRT)
{

    SPainter painter;

    BeforePaint(pRT, painter);

    CSize szFnt;
    pRT->MeasureText(m_strText.GetText(FALSE), m_strText.GetText(FALSE).GetLength(), &szFnt);

    CRect rcText = GetClientRect();
    rcText.left += GROUP_HEADER, rcText.right -= GROUP_HEADER;
    rcText.bottom = rcText.top + szFnt.cy + 2;
    if (GetTextAlign() & DT_CENTER)
    {
        rcText.left += (rcText.Width() - szFnt.cx) / 2;
        rcText.right = rcText.left + szFnt.cx;
    }
    else if (GetTextAlign() & DT_RIGHT)
    {
        rcText.left = rcText.right - szFnt.cx;
    }
    else
    {
        rcText.right = rcText.left + szFnt.cx;
    }

    if (!m_strText.GetText(FALSE).IsEmpty())
    {
        CRect rcClip = rcText;
        rcClip.InflateRect(5, 5, 5, 5);
        pRT->PushClipRect(&rcClip, RGN_DIFF);
    }

    {
        CRect rcGroupBox = GetClientRect();

        if (!m_strText.GetText(FALSE).IsEmpty())
            rcGroupBox.top += szFnt.cy / 2;
        rcGroupBox.DeflateRect(1, 1, 1, 0);

        SAutoRefPtr<IPenS> pen1, pen2, oldPen;
        pRT->CreatePen(PS_SOLID, m_crLine1, 1, &pen1);
        pRT->CreatePen(PS_SOLID, m_crLine2, 1, &pen2);
        pRT->SelectObject(pen1, (IRenderObj **)&oldPen);

        int nRound = m_nRound.toPixelSize(GetScale());
        pRT->DrawRoundRect(&rcGroupBox, CPoint(nRound, nRound));

        pRT->SelectObject(pen2, NULL);
        rcGroupBox.InflateRect(1, 1, 1, -1);
        pRT->DrawRoundRect(&rcGroupBox, CPoint(nRound, nRound));

        pRT->SelectObject(oldPen, NULL);
    }

    if (!m_strText.GetText(FALSE).IsEmpty())
    {
        pRT->PopClip();
        pRT->DrawText(m_strText.GetText(FALSE), m_strText.GetText(FALSE).GetLength(), rcText, DT_SINGLELINE | DT_VCENTER);
    }

    AfterPaint(pRT, painter);
}

void SGroup::GetChildrenLayoutRect(RECT *prc) const
{
    __baseCls::GetChildrenLayoutRect(prc);
    prc->top += m_nHeaderHeight.toPixelSize(GetScale());
}

void SGroup::GetDesiredSize(SIZE *psz, int nParentWid, int nParentHei)
{
    __baseCls::GetDesiredSize(psz, nParentWid, nParentHei);
    if (GetLayoutParam()->IsWrapContent(Vert))
        psz->cy += m_nHeaderHeight.toPixelSize(GetScale());
}

//-------------------------------------------------------------------
SKeyboardSpacer::SKeyboardSpacer()
{
    m_bFocusable = FALSE;
    m_bVisible = FALSE;
}

void SKeyboardSpacer::OnKeyboardHeight(int height)
{
    // 键盘高度是广播到整棵窗口树的。本控件构造时 m_bVisible=FALSE，加载时
    // WM_SHOWWINDOW(ParentShow) 据此置 WndState_Invisible，IsVisible(TRUE) 恒为
    // FALSE；只有业务层在目标 edit 获得焦点时 SetVisible(TRUE) 才激活本占位。
    // 这样其它输入框（例如基金代码 edit_code）弹出的键盘不会把页面顶起来。
    // 键盘收起(height==0)后自动回到未激活态，等下一次 EventSetFocus 再打开。
    if (!IsVisible(TRUE))
        return;
    SSLOGI() << "OnKeyboardHeight, height=" << height;
    if (height < 0)
        height = 0;
    SLayoutSize oldHei;
    m_pLayoutParam->GetSpecifiedSize(Vert, &oldHei);
    int nOldHei = oldHei.isSpecifiedSize() ? oldHei.toPixelSize(GetScale()) : 0;
    int nDelta = height - nOldHei;
    if (nDelta == 0)
        return;
    // Java 层上报的 imeHeight 已是物理像素，布局度量同样是物理像素，用 px 直接落值。
    SLayoutSize hei(height, px);
    m_pLayoutParam->SetSpecifiedSize(Vert, &hei);

    SWindow *pParent = GetParent();
    if (!pParent)
        return;
    pParent->RequestRelayout();

    IScrollView *pScrollView = NULL;
    if (SUCCEEDED(pParent->QueryInterface(IID_IScrollView, (IObjRef **)&pScrollView)) && pScrollView)
    {
        pParent->UpdateLayout();
        POINT ptOrigin = { 0, 0 };
        pScrollView->GetViewOrigin(&ptOrigin);
        ptOrigin.y += nDelta;
        pScrollView->SetViewOrigin(ptOrigin);
        pScrollView->Release();
    }

    // 高度归零后恢复未激活：后续键盘若由其它输入框唤起，本控件不再响应。
    if (height == 0 && nOldHei > 0)
    {
        SetVisible(FALSE);
        SSLOGI() << "OnKeyboardHeight, hide keyboard spacer";
    }
}

SNSEND
