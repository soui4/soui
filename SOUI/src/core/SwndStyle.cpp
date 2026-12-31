///////////////////////////////////////////////////////////////////////
/** File Name: SwndStyle.h */
///////////////////////////////////////////////////////////////////////

#include "souistd.h"
#include "core/SWndStyle.h"
#include "core/SWnd.h"
#include "helper/SplitString.h"

SNSBEGIN

SwndStyle::SwndStyle()
    : m_uAlign(Align_Center)
    , m_uVAlign(VAlign_Middle)
    , m_nTextAlign(0)
    , m_crBg(CR_INVALID)
    , m_crBorder(CR_INVALID)
    , m_strCursor(_T("arrow"))
    , m_bDotted(0)
    , m_bTrackMouseEvent(0)
    , m_bVideoCanvas(0)
    , m_nScale(100)
    , m_bMultiLines(FALSE)
{
    for (int i = 0; i < 4; i++)
    {
        m_crText[i] = CR_INVALID;
    }
}

UINT SwndStyle::GetAlign() const
{
    return m_uAlign | m_uVAlign;
}

UINT SwndStyle::GetTextAlign() const
{
    if (m_nTextAlign)
        return m_nTextAlign;
    UINT uRet = 0;
    switch (m_uAlign)
    {
    case Align_Distribute:
        // 字距分散由控件逐字符绘制，不向渲染后端传水平对齐标志。
        break;
    case Align_Center:
        uRet |= DT_CENTER;
        break;
    case Align_Right:
        uRet |= DT_RIGHT;
        break;
    }
    switch (m_uVAlign)
    {
    case VAlign_Distribute:
        // 按行分散由控件调整行距，不向渲染后端传垂直对齐标志。
        break;
    case VAlign_Middle:
        uRet |= DT_VCENTER;
        break;
    case VAlign_Bottom:
        uRet |= DT_BOTTOM;
        break;
    }
    if (!m_bMultiLines)
        uRet |= DT_SINGLELINE;
    if (m_bDotted)
        uRet |= DT_END_ELLIPSIS;
    return uRet;
}

int SwndStyle::GetStates() const
{
    int fonts = 1, colors = 1;
    for (int i = 1; i < 4; i++)
    {
        if (m_ftText[i].GetFontPtr() != NULL)
            fonts++;
        if (m_crText[i] != CR_INVALID)
            colors++;
    }
    return smax(fonts, colors);
}

COLORREF SwndStyle::GetTextColor(int iState) const
{
    iState %= 4;
    if (m_crText[iState] == CR_INVALID)
    {
        // WinUI switches the pressed foreground to its secondary text tone.
        // When colorTextPush was not authored, approximate that slight shift
        // by nudging the normal color 20% toward the opposite luminance.
        if (iState == 2 && m_crText[0] != CR_INVALID)
        {
            const COLORREF cr = m_crText[0];
            const int r = GetRValue(cr);
            const int g = GetGValue(cr);
            const int b = GetBValue(cr);
            const int luma = (r * 299 + g * 587 + b * 114) / 1000;
            const int target = luma >= 128 ? 0 : 255;
            return RGBA(r + (target - r) / 5, g + (target - g) / 5, b + (target - b) / 5, GetAValue(cr));
        }
        iState = 0;
    }
    return m_crText[iState];
}

IFontPtr SwndStyle::GetTextFont(int iState) const
{
    iState %= 4;
    if (!m_ftText[iState].GetFontPtr())
        iState = 0;
    return m_ftText[iState].GetFontPtr();
}

HRESULT SwndStyle::OnAttrMargin(const SStringW &strValue, BOOL bLoading)
{
    _ParseLayoutSize4(strValue, m_rcMargin);
    return !bLoading ? S_OK : S_FALSE;
}

HRESULT SwndStyle::OnAttrMarginX(const SStringW &strValue, BOOL bLoading)
{
    m_rcMargin[0] = m_rcMargin[2] = GETLAYOUTSIZE(strValue);
    return !bLoading ? S_OK : S_FALSE;
}

HRESULT SwndStyle::OnAttrMarginY(const SStringW &strValue, BOOL bLoading)
{
    m_rcMargin[1] = m_rcMargin[3] = GETLAYOUTSIZE(strValue);

    return !bLoading ? S_OK : S_FALSE;
}

void SwndStyle::_ParseLayoutSize4(const SStringW &strValue, SLayoutSize layoutSizes[])
{
    SStringWList values;
    size_t nValues = SplitString(strValue, L',', values);
    if (nValues == 1)
    {
        layoutSizes[0] = layoutSizes[1] = layoutSizes[2] = layoutSizes[3] = GETLAYOUTSIZE(values[0]);
    }
    else if (nValues == 2)
    {
        layoutSizes[0] = layoutSizes[2] = GETLAYOUTSIZE(values[0]);
        layoutSizes[1] = layoutSizes[3] = GETLAYOUTSIZE(values[1]);
    }
    else if (nValues == 4)
    {
        layoutSizes[0] = GETLAYOUTSIZE(values[0]);
        layoutSizes[1] = GETLAYOUTSIZE(values[1]);
        layoutSizes[2] = GETLAYOUTSIZE(values[2]);
        layoutSizes[3] = GETLAYOUTSIZE(values[3]);
    }
}

HRESULT SwndStyle::OnAttrPadding(const SStringW &strValue, BOOL bLoading)
{
    _ParseLayoutSize4(strValue, m_rcInset);
    return bLoading ? S_FALSE : S_OK;
}

void SwndStyle::SetScale(int nScale)
{
    m_nScale = nScale;
    for (int i = 0; i < 4; i++)
    {
        m_ftText[i].UpdateFont(nScale);
    }
}

int SwndStyle::GetScale() const
{
    return m_nScale;
}

CRect SwndStyle::GetMargin() const
{
    CRect rcRet;
    rcRet.left = m_rcMargin[0].toPixelSize(GetScale());
    rcRet.top = m_rcMargin[1].toPixelSize(GetScale());
    rcRet.right = m_rcMargin[2].toPixelSize(GetScale());
    rcRet.bottom = m_rcMargin[3].toPixelSize(GetScale());
    return rcRet;
}

CRect SwndStyle::GetPadding() const
{
    CRect rcRet;
    rcRet.left = m_rcInset[0].toPixelSize(GetScale());
    rcRet.top = m_rcInset[1].toPixelSize(GetScale());
    rcRet.right = m_rcInset[2].toPixelSize(GetScale());
    rcRet.bottom = m_rcInset[3].toPixelSize(GetScale());
    return rcRet;
}

void SwndStyle::SetAlign(UINT uAlign)
{
    m_uAlign = uAlign;
}

void SwndStyle::SetVAlign(UINT uAlign)
{
    m_uVAlign = uAlign;
}

void SwndStyle::UpdateFont()
{
    for (int i = 0; i < 4; i++)
    {
        m_ftText[i].UpdateFont(m_nScale);
    }
}

void SwndStyle::SetPadding(int iBorder, SLayoutSize size)
{
    if (iBorder >= 0 && iBorder < 4)
        m_rcInset[iBorder] = size;
}

SNSEND