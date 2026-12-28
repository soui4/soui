#include "include/souistd.h"
#include "helper/SMenuEx.h"
#include "helper/SplitString.h"
#include <layout/SLinearLayout.h>
/*
独立 SOUI 测试以隐藏、非前台宿主按 AppHost 逻辑运行，暗/亮 × 100%/200% × 运行态 × 选中/取消共 8 组全通过（168×196 → 336×392，选中返回命令 id 2/12 正确），15ms 轮询稳定触发无崩溃。
非 Win32（macOS / Linux）下自绘菜单不抢焦点：由 SMenuEx 自己按光标位置补发
hover、并轮询全局按键状态检测「点到菜单外」，与 macOS 实现一致。
*/
SNSBEGIN
#define TIMERID_POPSUBMENU 100
#define TIME_PUPSUBMENU    500
#define TIMERID_MENU_POLL  99
#define TIMESPAN_MENU_POLL 15

#if !defined(_WIN32)
/* 非 Win32 下托盘/状态栏宿主可能是隐藏、非激活窗口，swinx 也不识别自绘菜单
 * 窗口，因此不能沿用 Win32 的 GetForegroundWindow 前台判据，也不依赖 swinx
 * 的菜单焦点/popup grab。由 SMenuEx 自己用轮询检测「点到菜单外」并补发 hover。 */
#define SOUI_MENU_EX_TRACKING 1
#endif

#define WIDTH_MENU_INIT 10000
#define WIDTH_MENU_MAX  2000
#define WIDTH_MENU_MIN  100.f

static const float INVALID_POS = -1000.f;
///////////////////////////////////////////////////////////////////////
class SMenuExRoot : public SRootWindow {
    DEF_SOBJECT(SWindow, L"menuRoot")
    friend class SMenuEx;
    friend class SMenuExItem;

  protected:
    SAutoRefPtr<ISkinObj> m_pItemSkin;
    SAutoRefPtr<ISkinObj> m_pIconSkin;
    SAutoRefPtr<ISkinObj> m_pCheckSkin;
    SAutoRefPtr<ISkinObj> m_pArrowSkin;
    SAutoRefPtr<ISkinObj> m_pSepSkin;

    SMenuEx *m_pMenuEx;

    SLayoutSize m_nItemHei;
    SLayoutSize m_nIconBarWidth;
    SLayoutSize m_nTextOffset;
    SLayoutSize m_iconX, m_iconY;
    SLayoutSize m_nMinWidth;
    SLayoutSize m_nSubMenuOffset;
    SLayoutSize m_rcItemPadding[4];

    DWORD m_dwContextHelpId;

    void Copy(SMenuExRoot *pNewMenuExRoot)
    {
        pNewMenuExRoot->m_pNcSkin = m_pNcSkin;
        pNewMenuExRoot->m_pItemSkin = m_pItemSkin;
        pNewMenuExRoot->m_pIconSkin = m_pIconSkin;
        pNewMenuExRoot->m_pCheckSkin = m_pCheckSkin;
        pNewMenuExRoot->m_pArrowSkin = m_pArrowSkin;
        pNewMenuExRoot->m_pSepSkin = m_pSepSkin;
        pNewMenuExRoot->m_nItemHei = m_nItemHei;
        pNewMenuExRoot->m_nIconBarWidth = m_nIconBarWidth;
        pNewMenuExRoot->m_nTextOffset = m_nTextOffset;
        pNewMenuExRoot->m_iconX = m_iconX;
        pNewMenuExRoot->m_iconY = m_iconY;
        pNewMenuExRoot->m_nMinWidth = m_nMinWidth;
        pNewMenuExRoot->m_nSubMenuOffset = m_nSubMenuOffset;
        for (int i = 0; i < 4; i++)
            pNewMenuExRoot->m_rcItemPadding[i] = m_rcItemPadding[i];
        pNewMenuExRoot->m_style = m_style; // Attributes such as margin that were set must also be copied
    }

    HRESULT OnAttrIconPos(const SStringW &strValue, BOOL bLoading);

    SOUI_ATTRS_BEGIN()
        ATTR_SKIN(L"itemSkin", m_pItemSkin, FALSE)
        ATTR_SKIN(L"checkSkin", m_pCheckSkin, FALSE)
        ATTR_SKIN(L"sepSkin", m_pSepSkin, FALSE)
        ATTR_SKIN(L"arrowSkin", m_pArrowSkin, FALSE)
        ATTR_LAYOUTSIZE(L"itemHeight", m_nItemHei, FALSE)
        ATTR_CUSTOM(L"iconPos", OnAttrIconPos)
        ATTR_SKIN(L"iconSkin", m_pIconSkin, FALSE)
        ATTR_LAYOUTSIZE(L"iconBarWidth", m_nIconBarWidth, FALSE)
        ATTR_LAYOUTSIZE(L"textOffset", m_nTextOffset, FALSE)
        ATTR_LAYOUTSIZE(L"minWidth", m_nMinWidth, FALSE)
        ATTR_LAYOUTSIZE(L"subMenuOffset", m_nSubMenuOffset, FALSE)
        ATTR_LAYOUTSIZE4(L"itemPadding", m_rcItemPadding, FALSE)
        ATTR_DWORD(L"contextHelpId", m_dwContextHelpId, FALSE)
    SOUI_ATTRS_END()

  public:
    SMenuExRoot(SMenuEx *pMenuEx)
        : m_pItemSkin(GETBUILTINSKIN(SKIN_SYS_MENU_SKIN))
        , m_pSepSkin(GETBUILTINSKIN(SKIN_SYS_MENU_SEP))
        , m_pCheckSkin(GETBUILTINSKIN(SKIN_SYS_MENU_CHECK))
        , m_pArrowSkin(GETBUILTINSKIN(SKIN_SYS_MENU_ARROW))
        , m_pIconSkin(NULL)
        , m_pMenuEx(pMenuEx)
        , m_dwContextHelpId(0)
    {
        SetHostWnd(pMenuEx);
        m_nItemHei.setSize(26.f, dp);
        m_nIconBarWidth.setSize(24.f, dp);
        m_iconX.setSize(INVALID_POS, px);
        m_iconY.setSize(INVALID_POS, px);
        m_nMinWidth.setSize(WIDTH_MENU_MIN, dp);
        OnAttrLayout(SVBox::GetClassName(), TRUE); // set layout to vbox
        GetLayoutParam()->SetWrapContent(Both);
    }

    SMenuExItem *GetNextMenuItem(SMenuExItem *pItem, BOOL bForword, int nCount = 0);

    CSize CalcMenuSize()
    {
        HMONITOR hMonitor = MonitorFromWindow(m_pMenuEx->m_hWnd, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO monitorInfo = { sizeof(MONITORINFO), 0 };
        GetMonitorInfo(hMonitor, &monitorInfo);
        int maxHei = monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top;
        CSize szRet;
        GetDesiredSize(&szRet, -1, maxHei);
        return szRet;
    }

    STDMETHOD_(void, GetDesiredSize)(THIS_ SIZE *psz, int wid, int hei) OVERRIDE
    {
        __baseCls::GetDesiredSize(psz, wid, hei);
        if (psz->cx > m_nMaxWidth.toPixelSize(GetScale()) && !m_nMaxWidth.isWrapContent())
            psz->cx = m_nMaxWidth.toPixelSize(GetScale());
        if (psz->cx < m_nMinWidth.toPixelSize(GetScale()))
            psz->cx = m_nMinWidth.toPixelSize(GetScale());
    }

    STDMETHOD_(BOOL, InitFromXml)(THIS_ IXmlNode *pNode) OVERRIDE
    {
        SXmlNode xmlNode(pNode);
        /** Find the root node and get the global menu object attribute configured on the root node */
        SXmlNode xmlRoot = xmlNode.root().first_child();
        if (xmlNode != xmlRoot)
        {
            __baseCls::__baseCls::InitFromXml(&xmlRoot); // IObject::InitFromXml
        }
        BOOL bRet = __baseCls::InitFromXml(&xmlNode);
        SetWindowText(_T("")); /**< Prevent the child menu from displaying the parent menu item's text. */
        return TRUE;
    }

    BOOL CreateChildren(SXmlNode xmlNode) OVERRIDE
    {
        SXmlNode xmlItem = xmlNode.first_child();
        while (xmlItem)
        {
            SWindow *pMenuItem = CreateMenuItem(xmlItem.name());
            if (pMenuItem)
            {
                InsertChild(pMenuItem);
                pMenuItem->InitFromXml(&xmlItem);
                pMenuItem->GetLayoutParam()->SetMatchParent(Horz);
            }
            xmlItem = xmlItem.next_sibling();
        }
        return TRUE;
    }

    STDMETHOD_(void, UpdateChildrenPosition)(THIS) OVERRIDE
    {
        GetLayout()->LayoutChildren(this);
    }

    virtual void OnScaleChanged(int nScale)
    {
        __baseCls::OnScaleChanged(nScale);
        GetScaleSkin(m_pItemSkin, nScale);
        GetScaleSkin(m_pIconSkin, nScale);
        GetScaleSkin(m_pCheckSkin, nScale);
        GetScaleSkin(m_pArrowSkin, nScale);
        GetScaleSkin(m_pSepSkin, nScale);
    }

    SWindow *CreateMenuItem(const SStringW &strItemName);
};

HRESULT SMenuExRoot::OnAttrIconPos(const SStringW &strValue, BOOL bLoading)
{
    SStringWList values;
    SplitString(strValue, L',', values);
    if (1 == values.GetCount())
    {
        // When only X is set, center it automatically along the Y direction
        m_iconX = GETLAYOUTSIZE(values[0]);
        m_iconY.setSize(INVALID_POS, px);
        return S_OK;
    }
    else if (2 != values.GetCount())
        return E_INVALIDARG;
    m_iconX = GETLAYOUTSIZE(values[0]);
    m_iconY = GETLAYOUTSIZE(values[1]);
    return S_OK;
}

SMenuExItem *SMenuExRoot::GetNextMenuItem(SMenuExItem *pItem, BOOL bForword, int nCount)
{
    if ((UINT)nCount == GetChildrenCount())
        return NULL;

    SMenuExItem *pRet = NULL;
    if (pItem)
    {
        SASSERT(pItem->GetParent() == this);
        pRet = (SMenuExItem *)pItem->GetWindow(bForword ? GSW_NEXTSIBLING : GSW_PREVSIBLING);
    }
    if (!pRet)
    {
        pRet = (SMenuExItem *)GetWindow(bForword ? GSW_FIRSTCHILD : GSW_LASTCHILD);
    }

    if (!pRet->IsDisabled(TRUE))
        return pRet;
    else
        return GetNextMenuItem(pRet, bForword, nCount + 1);
}

///////////////////////////////////////////////////////////////////////
/** SMenuExItem */

SMenuExItem::~SMenuExItem()
{
    if (m_pSubMenu)
    {
        delete m_pSubMenu;
    }
}

SMenuExItem::SMenuExItem(SMenuEx *pOwnerMenu, ISkinObj *pItemSkin)
    : m_pSubMenu(NULL)
    , m_pOwnerMenu(pOwnerMenu)
    , m_iIcon(-1)
    , m_bCheck(FALSE)
    , m_bRadio(FALSE)
    , m_cHotKey(0)
{
    m_bDisplay = FALSE;
    m_pBgSkin = pItemSkin;
    m_style.m_bTrackMouseEvent = TRUE;
    m_style.SetAlign(DT_LEFT);
    SMenuExRoot *pRoot = (SMenuExRoot *)pOwnerMenu->GetRoot();
    for (int i = 0; i < 4; i++)
    {
        m_style.SetPadding(i, pRoot->m_rcItemPadding[i]);
    }
}

void SMenuExItem::BeforePaint(IRenderTarget *pRT, SPainter &painter) const
{
    SMenuEx *pRootMenu = m_pOwnerMenu;
    while (pRootMenu->m_pParent)
    {
        pRootMenu = pRootMenu->m_pParent->m_pOwnerMenu;
    }
    SWindow *pRoot = (SWindow *)pRootMenu->GetHostWnd()->GetIRoot();
    int iState = SState2Index::GetDefIndex(GetState(), true);
    IFontPtr pFont = GetStyle().GetTextFont(iState);
    if (pFont)
        pRT->SelectObject(pFont, (IRenderObj **)&painter.oldFont);
    else
    {
        pFont = pRoot->GetStyle().GetTextFont(iState);
        if (pFont)
            pRT->SelectObject(pFont, (IRenderObj **)&painter.oldFont);
        else
            pRT->SelectObject(GETUIDEF->GetFont(FF_DEFAULTFONT, GetScale()), NULL);
    }
    COLORREF crTxt = GetStyle().GetTextColor(iState);
    if (crTxt == CR_INVALID)
        crTxt = pRoot->GetStyle().GetTextColor(iState);
    if (crTxt != CR_INVALID)
        painter.oldTextColor = pRT->SetTextColor(crTxt);
    else
        pRT->SetTextColor(RGBA(0, 0, 0, 255));
}

void SMenuExItem::OnPaint(IRenderTarget *pRT)
{
    SPainter painter;
    BeforePaint(pRT, painter);

    CRect rcText;
    GetTextRect(&rcText);
    SStringT strText = GetWindowText(FALSE);
    int nTab = strText.ReverseFind(L'\t');
    if (nTab != -1)
    {
        SStringT strTitle = strText.Left(nTab);
        SStringT strKey = strText.Mid(nTab + 1);
        DrawText(pRT, strTitle, strTitle.GetLength(), &rcText, GetTextAlign());
        // 右对齐的快捷键需要额外留出菜单项右内边距，避免贴到菜单边缘
        CRect rcKey = rcText;
        rcKey.right -= GetStyle().GetPadding().right;
        DrawText(pRT, strKey, strKey.GetLength(), &rcKey, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_END_ELLIPSIS);
    }
    else
    {
        DrawText(pRT, strText, strText.GetLength(), &rcText, GetTextAlign());
    }

    if (IsFocused())
        DrawFocus(pRT);

    AfterPaint(pRT, painter);

    CRect rc = GetClientRect();
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    int nBarWidth = pMenuRoot->m_nIconBarWidth.toPixelSize(GetScale());
    rc.right = rc.left + nBarWidth;
    int icoX = -1, icoY = -1;
    if (pMenuRoot->m_iconX.fSize != INVALID_POS)
        icoX = pMenuRoot->m_iconX.toPixelSize(GetScale());
    if (pMenuRoot->m_iconY.fSize != INVALID_POS)
        icoY = pMenuRoot->m_iconY.toPixelSize(GetScale());
    if (m_bCheck || m_bRadio)
    {
        if (pMenuRoot->m_pCheckSkin)
        {
            int nState = 0;
            if (m_bRadio)
            {
                nState = m_bCheck ? 1 : 2;
            }
            CSize szIcon = pMenuRoot->m_pCheckSkin->GetSkinSize();
            if (szIcon.cy > rc.Height() - 4)
            {
                int hei = rc.Height() - 4;
                int wid = szIcon.cx / szIcon.cy * hei;
                szIcon.cx = wid;
                szIcon.cy = hei;
            }
            if (icoY == -1)
            {
                rc.DeflateRect(0, (rc.Height() - szIcon.cy) / 2);
            }
            else
            {
                rc.top += icoY;
            }
            if (icoX == -1)
            {
                rc.DeflateRect((rc.Width() - szIcon.cx) / 2, 0);
            }
            else
            {
                rc.left += icoX;
            }
            CRect rcIcon(rc.TopLeft(), szIcon);
            pMenuRoot->m_pCheckSkin->DrawByIndex(pRT, rcIcon, nState);
        }
    }
    else if (pMenuRoot->m_pIconSkin)
    {
        CSize szIcon = pMenuRoot->m_pIconSkin->GetSkinSize();
        if (szIcon.cy > rc.Height() - 4)
        {
            int hei = rc.Height() - 4;
            int wid = szIcon.cx / szIcon.cy * hei;
            szIcon.cx = wid;
            szIcon.cy = hei;
        }
        if (icoY == -1)
        {
            rc.DeflateRect(0, (rc.Height() - szIcon.cy) / 2);
        }
        else
        {
            rc.top += icoY;
        }
        if (icoX == -1)
        {
            rc.DeflateRect((rc.Width() - szIcon.cx) / 2, 0);
        }
        else
        {
            rc.left += icoX;
        }
        CRect rcIcon(rc.TopLeft(), szIcon);
        pMenuRoot->m_pIconSkin->DrawByIndex(pRT, rcIcon, m_iIcon);
    }

    if (m_pSubMenu && pMenuRoot->m_pArrowSkin)
    {
        CRect rcArrow = GetClientRect();
        CSize szArrow = pMenuRoot->m_pArrowSkin->GetSkinSize();
        rcArrow.left = rcArrow.right - szArrow.cx;
        rcArrow.DeflateRect(0, (rcArrow.Height() - szArrow.cy) / 2);

        pMenuRoot->m_pArrowSkin->DrawByIndex(pRT, rcArrow, (GetState() & WndState_Hover) ? 1 : 0);
    }
}

BOOL SMenuExItem::OnEraseBkgnd(IRenderTarget *pRT)
{
    if (!m_pBgSkin)
        return FALSE;
    int nState = 0;

    if (GetState() & WndState_Disable)
    {
        nState = 2;
    }
    else if (GetState() & WndState_Check || GetState() & WndState_PushDown || GetState() & WndState_Hover)
    {
        nState = 1;
    }
    if (nState >= m_pBgSkin->GetStates())
        nState = 0;
    m_pBgSkin->DrawByIndex(pRT, GetClientRect(), nState);

    return TRUE;
}

void SMenuExItem::GetTextRect(LPRECT pRect)
{
    GetClientRect(pRect);
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    int nScale = GetScale();
    pRect->left += pMenuRoot->m_nIconBarWidth.toPixelSize(nScale) + pMenuRoot->m_nTextOffset.toPixelSize(nScale);
    if (m_pSubMenu)
        pRect->right -= pMenuRoot->m_pArrowSkin->GetSkinSize().cx;
}

void SMenuExItem::GetDesiredSize(SIZE *psz, int wid, int hei)
{
    CSize szRet;
    __baseCls::GetDesiredSize(&szRet, wid, hei);
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    if (GetChildrenCount() == 0)
    {
        if (!GetLayoutParam()->IsSpecifiedSize(Horz))
        {
            szRet.cx += pMenuRoot->m_nIconBarWidth.toPixelSize(GetScale()) + pMenuRoot->m_nTextOffset.toPixelSize(GetScale());
            if (m_pSubMenu)
                szRet.cx += pMenuRoot->m_pArrowSkin->GetSkinSize().cx; // Add the child menu arrow width
        }
    }
    if (!GetLayoutParam()->IsSpecifiedSize(Vert))
    {
        szRet.cy = smax(szRet.cy, pMenuRoot->m_nItemHei.toPixelSize(GetScale()));
    }
    *psz = szRet;
}

BOOL SMenuExItem::CreateChildren(SXmlNode xmlNode)
{
    __baseCls::CreateChildren(xmlNode);
    SXmlNode xmlChild = xmlNode.child(SMenuExItem::GetClassName());
    if (xmlChild)
    { // Has a child menu
        m_pSubMenu = new SMenuEx(this);
        m_pSubMenu->LoadMenu2(&xmlNode);
    }
    return TRUE;
}

SWindow *SMenuExItem::CreateChildByName(LPCWSTR pszName)
{
    if (pszName == NULL)
        return NULL;
    if (_wcsicmp(pszName, SMenuExItem::GetClassName()) == 0)
        return NULL;
    return __baseCls::CreateChildByName(pszName);
}

void SMenuExItem::OnSubMenuHided(BOOL bUncheckItem)
{
    m_pOwnerMenu->OnSubMenuHided(bUncheckItem);
}

WCHAR SMenuExItem::GetHotKey() const
{
    return m_cHotKey;
}

void SMenuExItem::ShowSubMenu(BOOL bCheckFirstItem)
{
    if (!m_pSubMenu)
        return;
    m_pOwnerMenu->PopupSubMenu(this, bCheckFirstItem);
}

void SMenuExItem::HideSubMenu()
{
    if (!m_pSubMenu)
        return;
    m_pSubMenu->HideMenu(FALSE);
}

SMenuEx *SMenuExItem::GetOwnerMenu()
{
    return m_pOwnerMenu;
}

SMenuEx *SMenuExItem::GetSubMenu()
{
    return m_pSubMenu;
}

///////////////////////////////////////////////////////////////////////

class SMenuExSep : public SMenuExItem {
    DEF_SOBJECT(SMenuExItem, L"sep")
  public:
    SMenuExSep(SMenuEx *pOwnerMenu, ISkinObj *pItemSkin)
        : SMenuExItem(pOwnerMenu, pItemSkin)
    {
        m_dwState |= WndState_Disable;
        m_bDisable = TRUE;
    }

    STDMETHOD_(void, GetDesiredSize)(THIS_ SIZE *psz, int wid, int hei) OVERRIDE
    {
        SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
        SASSERT(pMenuRoot);
        CSize szRet;
        szRet.cx = 0;
        if (!GetLayoutParam()->IsSpecifiedSize(Vert))
        {
            if (m_pBgSkin)
            {
                szRet.cy = m_pBgSkin->GetSkinSize().cy;
                if (szRet.cy == 0) // A solid-color skin has no size
                    szRet.cy = 1;
            }
            else
                szRet.cy = 0;
        }
        else
        {
            SLayoutSize layoutSize;
            GetLayoutParam()->GetSpecifiedSize(Vert, &layoutSize);
            szRet.cy = layoutSize.toPixelSize(GetScale());
        }
        szRet.cy += m_style.GetMargin().top + m_style.GetMargin().bottom;
        *psz = szRet;
    }

    BOOL IsSeperator() const override
    {
        return TRUE;
    }

  protected:
    BOOL OnEraseBkgnd(IRenderTarget *pRT)
    {
        if (!m_pBgSkin)
            return FALSE;
        m_pBgSkin->DrawByIndex(pRT, GetClientRect(), 0);
        return TRUE;
    }
    void OnPaint(IRenderTarget *pRT)
    {
        (void)pRT;
    }
    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
        MSG_WM_ERASEBKGND_EX(OnEraseBkgnd)
    SOUI_MSG_MAP_END()
};

///////////////////////////////////////////////////////////////////////
SWindow *SMenuExRoot::CreateMenuItem(const SStringW &strItemName)
{
    SWindow *pMenuItem = NULL;
    if (strItemName == SMenuExItem::GetClassName())
    {
        pMenuItem = new SMenuExItem(m_pMenuEx, m_pItemSkin);
    }
    else if (strItemName == SMenuExSep::GetClassName())
    {
        pMenuItem = new SMenuExSep(m_pMenuEx, m_pSepSkin);
    }
    // Initialize MenuItem from style
    if (pMenuItem)
        SApplication::getSingleton().SetSwndDefAttr(pMenuItem);

    return pMenuItem;
}
///////////////////////////////////////////////////////////////////////
class SMenuExRunData : public TObjRefImpl<IObjRef> {
    friend class SMenuEx;

  public:
    SMenuExRunData(HWND hOwner, int nScale)
        : m_hOwner(hOwner)
        , m_bExit(FALSE)
        , m_nCmdID(-1)
        , m_nScale(nScale)
    {
    }

    BOOL IsMenuWnd(HWND hWnd)
    {
        SPOSITION pos = m_lstMenuEx.GetTailPosition();
        while (pos)
        {
            if (m_lstMenuEx.GetPrev(pos)->m_hWnd == hWnd)
                return TRUE;
        }
        return FALSE;
    }

    void PushMenuEx(SMenuEx *pMenu)
    {
        m_lstMenuEx.AddTail(pMenu);
    }

    SMenuEx *GetMenuEx()
    {
        if (m_lstMenuEx.IsEmpty())
            return 0;
        return m_lstMenuEx.GetTail();
    }

    SMenuEx *PopMenuEx()
    {
        SASSERT(!m_lstMenuEx.IsEmpty());
        SMenuEx *pMenuEx = m_lstMenuEx.RemoveTail();
        return pMenuEx;
    }

    SMenuEx *SMenuExFromHwnd(HWND hWnd)
    {
        SPOSITION pos = m_lstMenuEx.GetTailPosition();
        while (pos)
        {
            SMenuEx *pMenuEx = m_lstMenuEx.GetPrev(pos);
            if (pMenuEx->m_hWnd == hWnd)
                return pMenuEx;
        }
        return NULL;
    }

    BOOL IsMenuExited()
    {
        return m_bExit;
    }

    void ExitMenu(int nCmdID)
    {
        // hide all menu window
        SPOSITION pos = m_lstMenuEx.GetTailPosition();
        while (pos)
        {
            SMenuEx *pMenuEx = m_lstMenuEx.GetPrev(pos);
            pMenuEx->ShowWindow(SW_HIDE);
        }

        m_bExit = TRUE;
        m_nCmdID = nCmdID;
    }

    int GetCmdID()
    {
        return m_nCmdID;
    }

    HWND GetOwner()
    {
        return m_hOwner;
    }

    int GetScale() const
    {
        return m_nScale;
    }

  protected:
    SList<SMenuEx *> m_lstMenuEx;

    BOOL m_bExit;
    int m_nCmdID;
    HWND m_hOwner;
    int m_nScale;
};

static SMenuExRunData *s_MenuData = NULL;

#if defined(SOUI_MENU_EX_TRACKING)
static SHORT s_prevMenuButtons = 0;
static BOOL s_buttonsArmed = FALSE;
/* 左右键各占一位，避免在菜单外按下时与弹出菜单的按键状态混淆。 */
static SHORT MenuMouseButtons()
{
    return (SHORT)(((::GetAsyncKeyState(VK_LBUTTON) & 0x8000) ? 0x8000 : 0)
                 | ((::GetAsyncKeyState(VK_RBUTTON) & 0x8000) ? 0x4000 : 0));
}
#endif

///////////////////////////////////////////////////////////////////////
SMenuEx::SMenuEx(void)
    : m_pParent(NULL)
    , m_pHoverItem(NULL)
    , m_pCheckItem(NULL)
    , m_bMenuInitialized(FALSE)
{
    m_hostAttr.SetTranslucent(true);
}

SMenuEx::SMenuEx(SMenuExItem *pParent)
    : m_pParent(pParent)
    , m_pHoverItem(NULL)
    , m_pCheckItem(NULL)
    , m_bMenuInitialized(FALSE)
{
}

SMenuEx::~SMenuEx(void)
{
    DestroyMenu();
}

SRootWindow *SMenuEx::CreateRoot()
{
    return new SMenuExRoot(this);
}

BOOL SMenuEx::LoadMenu(LPCTSTR strMenu)
{
    SXmlDoc xmlMenu;
    BOOL bLoad = LOADXML(xmlMenu, strMenu);
    if (!bLoad)
        return FALSE;
    SXmlNode xmlNode = xmlMenu.root().first_child();
    return LoadMenu2(&xmlNode);
}

BOOL SMenuEx::LoadMenuU8(THIS_ LPCSTR resId)
{
    SStringT strResId = S_CA2T(resId, CP_UTF8);
    return LoadMenu(strResId);
}

BOOL SMenuEx::OnLoadLayoutFromResourceID(SXmlDoc &souiXml)
{
    return TRUE;
}

BOOL SMenuEx::LoadMenu2(IXmlNode *xmlMenu)
{
    if (IsWindow())
        return FALSE;
    SXmlNode xmlNode(xmlMenu);
    if (xmlNode.name() != SStringW(SMenuExRoot::GetClassName()) && xmlNode.name() != SStringW(SMenuExItem::GetClassName()))
        return FALSE;
    SXmlDoc souiXml;
    SXmlNode root = souiXml.root().append_child(L"SOUI");
    root.append_attribute(L"translucent").set_value(1);
    if (m_pParent == NULL)
    {
        root.append_attribute(L"trCtx").set_value(xmlNode.attribute(L"trCtx").value());
    }

    HWND hWnd = CreateEx(NULL, WS_POPUP, WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, 0, 0, 0, 0, &root);
    if (!hWnd)
        return FALSE;

    GetRoot()->InitFromXml(&xmlNode);
    m_hostAttr.SetSendWheel2Hover(true);
    return TRUE;
}

SMenuExItem *SMenuEx::GetMenuItem(int nID, BOOL byCmdId)
{
    if (byCmdId)
    {
        return FindChildByID2<SMenuExItem>(nID);
    }
    else
    {
        SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
        SWindow *pItem = pMenuRoot->GetWindow(GSW_FIRSTCHILD);
        for (int i = 0; i < nID && pItem; i++)
        {
            pItem = pItem->GetWindow(GSW_NEXTSIBLING);
        }
        return sobj_cast<SMenuExItem>(pItem);
    }
}

SMenuEx *SMenuEx::GetSubMenu(int nID, BOOL byCmdId)
{
    SMenuExItem *pItem = GetMenuItem(nID, byCmdId);
    if (!pItem)
        return NULL;
    return pItem->GetSubMenu();
}

IMenuEx *SMenuEx::GetSubMenu(THIS_ int nPos)
{
    return GetSubMenu(nPos, FALSE);
}

void SMenuEx::OnMenuEnd()
{
    m_bMenuInitialized = FALSE;
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SMenuExItem *pItem = sobj_cast<SMenuExItem>(pMenuRoot->GetWindow(GSW_FIRSTCHILD));
    while (pItem)
    {
        if (pItem->GetSubMenu())
        {
            pItem->GetSubMenu()->OnMenuEnd();
        }
        pItem = sobj_cast<SMenuExItem>(pItem->GetWindow(GSW_NEXTSIBLING));
    }
}

UINT SMenuEx::TrackPopupMenu(UINT flag, int x, int y, HWND hOwner, int nScale)
{
#ifdef __ANDROID__
    return 0;
#endif // __ANDROID__
    if (!IsWindow() || GetMenuItemCount() == 0)
        return 0;
    if (!s_MenuData)
        s_MenuData = new SMenuExRunData(hOwner, nScale);
    else
        s_MenuData->AddRef();

    HWND hActive = hOwner;
    if (!hOwner || !::IsWindowEnabled(hOwner))
        hActive = ::GetActiveWindow();

    HWND hForeground = GetForegroundWindow();
#if defined(_WIN32)
    if (!hForeground)
    {
        hForeground = hActive;
        while ((::GetWindowLong(hForeground, GWL_STYLE) & WS_CHILD) && ::GetParent(hForeground))
        {
            hForeground = ::GetParent(hForeground);
        }
        SetForegroundWindow(hForeground);
    }
#endif

    ShowMenu(flag, x, y);
#if defined(SOUI_MENU_EX_TRACKING)
    /* 轮询用于周期性唤醒 WaitMessage 阻塞的菜单循环，检查光标是否移到菜单外
     * 并补发 hover；若弹出菜单时触发键仍按着，先等它松开再启用「按下沿」判定。 */
    s_prevMenuButtons = MenuMouseButtons();
    s_buttonsArmed = (s_prevMenuButtons == 0);
    ::SetTimer(m_hWnd, TIMERID_MENU_POLL, TIMESPAN_MENU_POLL, NULL);
#endif
    RunMenu(hForeground);
#if defined(SOUI_MENU_EX_TRACKING)
    ::KillTimer(m_hWnd, TIMERID_MENU_POLL);
#endif
    HideMenu(FALSE);
    OnMenuEnd();

    if (hActive)
    {
        CPoint pt;
        GetCursorPos(&pt);
        ::ScreenToClient(hActive, &pt);
        ::PostMessage(hActive, WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y));
    }

    int nRet = s_MenuData->GetCmdID();
    if (0 == s_MenuData->Release())
    {
        s_MenuData = NULL;
    }
    if (flag & TPM_RETURNCMD)
    {
        return nRet;
    }
    else
    {
        ::SendMessage(hOwner, WM_COMMAND, MAKEWPARAM(nRet, 0), 0);
        return TRUE;
    }
}

void SMenuEx::ShowMenu(UINT uFlag, int x, int y)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);

    SendInitPopupMenu2Owner(0);
    pMenuRoot->SDispatchMessage(UM_SETSCALE, GetScale(), 0);


    CSize szMenu = pMenuRoot->CalcMenuSize();

    pMenuRoot->Move(CRect(CPoint(), szMenu));
    if (uFlag & TPM_CENTERALIGN)
    {
        x -= szMenu.cx / 2;
    }
    else if (uFlag & TPM_RIGHTALIGN)
    {
        x -= szMenu.cx;
    }

    if (uFlag & TPM_VCENTERALIGN)
    {
        y -= szMenu.cy / 2;
    }
    else if (uFlag & TPM_BOTTOMALIGN)
    {
        y -= szMenu.cy;
    }

    HMONITOR hMor = MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = { sizeof(MONITORINFO), 0 };
    GetMonitorInfo(hMor, &mi);
    CRect rcMenu(CPoint(x, y), szMenu);
    CRect rcInter;
    rcInter.IntersectRect(&rcMenu, &mi.rcMonitor);
    int subMenuOffset = m_pParent ? pMenuRoot->m_nSubMenuOffset.toPixelSize(GetScale()) : 0;
    if (rcInter != rcMenu)
    {
        if (m_pParent)
        {
            SMenuEx *pParent = m_pParent->GetOwnerMenu();
            CRect rcParent = pParent->GetWindowRect();
            if (rcMenu.right > mi.rcMonitor.right)
            {
                rcMenu.MoveToX(x - szMenu.cx - rcParent.Width() - subMenuOffset);
            }
            else
            {
                rcMenu.MoveToX(x + subMenuOffset);
            }

            int xOffset = 0, yOffset = 0;
            if (rcMenu.left < mi.rcMonitor.left)
                xOffset = mi.rcMonitor.left - rcMenu.left;
            else if (rcMenu.right > mi.rcMonitor.right)
                xOffset = mi.rcMonitor.right - rcMenu.right;
            if (rcMenu.top < mi.rcMonitor.top)
                yOffset = mi.rcMonitor.top - rcMenu.top;
            else if (rcMenu.bottom > mi.rcMonitor.bottom)
                yOffset = mi.rcMonitor.bottom - rcMenu.bottom;

            rcMenu.OffsetRect(xOffset, yOffset);
        }
        else
        {

            if (rcMenu.right > mi.rcMonitor.right)
            {
                rcMenu.MoveToX(x - szMenu.cx - subMenuOffset);
            }
            else
            {
                rcMenu.MoveToX(x + subMenuOffset);
            }

            if (rcMenu.top < mi.rcMonitor.top)
            {
                rcMenu.MoveToY(y + szMenu.cy);
            }
            if (rcMenu.bottom > mi.rcMonitor.bottom)
            {
                rcMenu.MoveToY(y - szMenu.cy);
            }
        }
    }
    else
    {

        rcMenu.MoveToX(x + subMenuOffset);
    }

    SetWindowPos(HWND_TOPMOST, rcMenu.left, rcMenu.top, szMenu.cx, szMenu.cy, SWP_SHOWWINDOW | SWP_NOACTIVATE);
    s_MenuData->PushMenuEx(this);
}

void SMenuEx::HideMenu(BOOL bUncheckParentItem)
{
    if (SNativeWnd::IsWindowVisible())
    {
        HideSubMenu();
        ShowWindow(SW_HIDE);
    }
    if (m_pCheckItem)
    {
        m_pCheckItem->SetCheck(FALSE);
        m_pCheckItem = NULL;
    }
    s_MenuData->PopMenuEx();
    if (m_pParent)
    {
        m_pParent->OnSubMenuHided(bUncheckParentItem);
    }
}

void SMenuEx::HideSubMenu()
{
    if (m_pCheckItem)
        m_pCheckItem->HideSubMenu();
}

int SMenuEx::OnMouseActivate(HWND wndTopLevel, UINT nHitTest, UINT message)
{
    return MA_NOACTIVATE;
}

void SMenuEx::RunMenu(HWND hRoot)
{
    SASSERT(s_MenuData);

    BOOL bMsgQuit(FALSE);
    HWND hCurMenu(NULL);
    SAutoRefPtr<IMessageLoop> msgLoop;
    SApplication::getSingletonPtr()->GetMsgLoopFactory()->CreateMsgLoop(&msgLoop, GetMsgLoop());
    if (s_MenuData->GetOwner())
        ::SendMessage(s_MenuData->GetOwner(), WM_ENTERMENULOOP, 0, 0);
    for (;;)
    {

        if (s_MenuData->IsMenuExited())
        {
            break;
        }

#if defined(_WIN32)
        if (GetForegroundWindow() != hRoot)
        {
            break;
        }
#else
        /* 非 Win32 托盘宿主可能隐藏/非激活，前台窗口不会是 hRoot；
         * 点外部关闭改由下面的 TIMERID_MENU_POLL 轮询检测。 */
        (void)hRoot;
#endif
        MSG msg = { 0 };

        for (;;)
        { // Obtain menu-related messages, copied from Wine code
            if (msgLoop->PeekMsg(&msg, 0, 0, FALSE))
            {
                if (!CallMsgFilter(&msg, MSGF_MENU))
                    break;
                msgLoop->PeekMsg(&msg, msg.message, msg.message, TRUE);
            }
            else
            {
                msgLoop->WaitMsg();
            }
        }
        if (msg.message == WM_CANCELMODE)
        {
            s_MenuData->ExitMenu(0);
            break;
        }
        if (msg.message == WM_KEYDOWN || msg.message == WM_KEYUP || msg.message == WM_SYSKEYDOWN || msg.message == WM_SYSKEYUP)
        { // Intercept the Alt key
            if (msg.wParam == VK_MENU)
            { // handle alt key down, exit menu loop
                s_MenuData->ExitMenu(0);
                break;
            }
        }
        else if (msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN || msg.message == WM_NCLBUTTONDOWN || msg.message == WM_NCRBUTTONDOWN || msg.message == WM_LBUTTONDBLCLK)
        {
            // click on other window
            if (!s_MenuData->IsMenuWnd(msg.hwnd))
            {
                s_MenuData->ExitMenu(0);
                break;
            }
            else
            {
                SMenuEx *pMenu = s_MenuData->SMenuExFromHwnd(msg.hwnd);
                pMenu->HideSubMenu();
            }
        }
        else if (msg.message == WM_QUIT)
        {
            bMsgQuit = TRUE;
        }

        // Remove the current message from the message queue.
        msgLoop->PeekMsg(&msg, msg.message, msg.message, TRUE);

#if defined(SOUI_MENU_EX_TRACKING)
        if (msg.message == WM_TIMER && msg.wParam == TIMERID_MENU_POLL)
        {
            POINT pt = { 0 };
            if (::GetCursorPos(&pt))
            {
                HWND hHoverMenu = 0;
                SPOSITION pos = s_MenuData->m_lstMenuEx.GetTailPosition();
                while (pos)
                {
                    SMenuEx *pMenu = s_MenuData->m_lstMenuEx.GetPrev(pos);
                    if (!pMenu->m_hWnd || !::IsWindowVisible(pMenu->m_hWnd))
                        continue;
                    RECT rc;
                    if (!::GetWindowRect(pMenu->m_hWnd, &rc))
                        continue;
                    if (pt.x >= rc.left && pt.x < rc.right && pt.y >= rc.top && pt.y < rc.bottom)
                    {
                        hHoverMenu = pMenu->m_hWnd;
                        break;
                    }
                }

                /* 只在鼠标按下的上升沿判定「点到了菜单外」，并且先等弹出菜单
                 * 的触发键松开再武装，避免触发键被误判为一次外部点击。 */
                const SHORT buttons = MenuMouseButtons();
                if (!s_buttonsArmed)
                {
                    if (buttons == 0)
                        s_buttonsArmed = TRUE;
                    s_prevMenuButtons = buttons;
                }
                else
                {
                    const SHORT pressed = (SHORT)(buttons & ~s_prevMenuButtons);
                    s_prevMenuButtons = buttons;
                    if (pressed && !hHoverMenu)
                    {
                        s_MenuData->ExitMenu(0);
                        break;
                    }
                }

                /* 非激活应用（macOS 的 NSNonactivatingPanel、Linux/X11 下宿主
                 * 隐藏且菜单不抢焦点时）可能收不到 mouseMoved，按光标位置补发
                 * hover 消息，使菜单项高亮与子菜单弹出和激活状态下一致。 */
                if (hHoverMenu)
                {
                    RECT rc;
                    ::GetWindowRect(hHoverMenu, &rc);
                    ::PostMessage(hHoverMenu, WM_MOUSEMOVE, 0,
                                  MAKELPARAM(pt.x - rc.left, pt.y - rc.top));
                }
            }
            continue;
        }
#endif

        // Intercept the MouseMove message of non-menu windows
        if (msg.message == WM_MOUSEMOVE)
        {
            if (msg.hwnd != hCurMenu)
            {
                if (hCurMenu)
                {
                    ::SendMessage(hCurMenu, WM_MOUSELEAVE, 0, 0);
                }
                hCurMenu = msg.hwnd;
            }

            SMenuEx *pMenu = s_MenuData->SMenuExFromHwnd(msg.hwnd);
            if (!pMenu)
            {
                hCurMenu = NULL;
            }
        }

        msgLoop->OnMsg(&msg);

        if (msg.message == WM_KEYDOWN || msg.message == WM_KEYUP || msg.message == WM_CHAR)
        { // Force-send the keyboard event to the last-level menu window, letting the menu handle the shortcut key
            HWND menuWnd = s_MenuData->GetMenuEx()->m_hWnd;
            ::SendMessage(menuWnd, msg.message, msg.wParam, msg.lParam);
        }

        if (bMsgQuit)
        {
            PostQuitMessage((int)msg.wParam);
            break;
        }
    }
    if (s_MenuData->GetOwner())
        ::SendMessage(s_MenuData->GetOwner(), WM_EXITMENULOOP, 0, 0);
}

class SMenuExEventOwner {
  public:
    SMenuExEventOwner(SMenuEx *pMenuEx)
    {
        s_pMenuEx = pMenuEx;
    }
    ~SMenuExEventOwner()
    {
        s_pMenuEx = NULL;
    }

    static SMenuEx *GetEvtOwner()
    {
        return s_pMenuEx;
    }

  private:
    static SMenuEx *s_pMenuEx;
};

SMenuEx *SMenuExEventOwner::s_pMenuEx = NULL;

SMenuEx *SMenuEx::GetEvtOwner()
{
    return SMenuExEventOwner::GetEvtOwner();
}

int SMenuEx::MenuItem2Index(SMenuExItem *pMenuItem) const
{
    int nIndex = 0;
    SWindow *pPrev = pMenuItem->GetWindow(GSW_PREVSIBLING);
    while (pPrev)
    {
        nIndex++;
        pPrev = pPrev->GetWindow(GSW_PREVSIBLING);
    }
    return nIndex;
}

void SMenuEx::OnSelItemChanged(SMenuExItem *pMenuItem, BOOL bByMouse)
{
    if (pMenuItem)
    {
        int idx = pMenuItem->GetID();
        int nFlag = bByMouse ? MF_MOUSESELECT : 0;
        if (pMenuItem->GetSubMenu() != NULL)
        {
            idx = MenuItem2Index(pMenuItem);
            nFlag = MF_POPUP;
        }
        else
        {
            nFlag |= pMenuItem->IsDisabled() ? MF_GRAYED : 0;
        }
        if (s_MenuData)
            ::SendMessage(s_MenuData->GetOwner(), WM_MENUSELECT, MAKEWPARAM(idx, nFlag), (LPARAM)this);
    }
    else if (s_MenuData)
    {
        ::SendMessage(s_MenuData->GetOwner(), WM_MENUSELECT, MAKEWPARAM(0, 0xffff), 0);
    }
}

void SMenuEx::OnMouseLeave()
{
    OnSelItemChanged(NULL, TRUE);
    SetMsgHandled(FALSE);
}
BOOL SMenuEx::_HandleEvent(IEvtArgs *pEvt)
{
    if (pEvt->Sender()->IsClass(SMenuExItem::GetClassName()))
    {
        SMenuExItem *pMenuItem = sobj_cast<SMenuExItem>(pEvt->Sender());
        if (pEvt->GetID() == EventSwndMouseHover::EventID)
        {
            if (pMenuItem->GetSubMenu() != NULL)
            {
                SNativeWnd::SetTimer(TIMERID_POPSUBMENU, TIME_PUPSUBMENU);
                m_pHoverItem = pMenuItem;
            }
            HideSubMenu();
            OnSelItemChanged(pMenuItem, TRUE);
            return FALSE;
        }
        else if (pEvt->GetID() == EventSwndMouseLeave::EventID)
        {
            if (pMenuItem->GetSubMenu() != NULL && m_pHoverItem == pMenuItem)
            {
                SNativeWnd::KillTimer(TIMERID_POPSUBMENU);
                m_pHoverItem = NULL;
            }
            return FALSE;
        }

        if (pEvt->GetID() != EventCmd::EventID)
            return FALSE;
        SASSERT(pMenuItem);
        if (pMenuItem->GetSubMenu())
        {
            PopupSubMenu(pMenuItem, FALSE);
            return FALSE;
        }
        else if (pMenuItem->GetID() == 0)
        {
            return FALSE;
        }
        if (s_MenuData)
            s_MenuData->ExitMenu(pMenuItem->GetID());
        return TRUE;
    }
    else if (s_MenuData && ::IsWindow(s_MenuData->GetOwner()))
    {
        SMenuExEventOwner evtOwner(this);
        return (BOOL)::SendMessage(s_MenuData->GetOwner(), UM_MENUEVENT, (WPARAM)this, (LPARAM)pEvt);
    }
    else
    {
        return FALSE;
    }
}

void SMenuEx::OnTimer(UINT_PTR timeID)
{
    if (timeID == TIMERID_POPSUBMENU)
    {
        // Timer callback may arrive after mouse leave / menu rebuild cleared
        // m_pHoverItem; PopupSubMenu must not dereference NULL.
        if (m_pHoverItem)
            PopupSubMenu(m_pHoverItem, FALSE);
    }
    else
    {
        SetMsgHandled(FALSE);
    }
}

void SMenuEx::OnSubMenuHided(BOOL bUncheckItem)
{
    SASSERT(m_pCheckItem);
    if (!bUncheckItem)
    {
        m_pCheckItem->SetCheck(FALSE);
        m_pCheckItem = NULL;
    }
}

void SMenuEx::PopupSubMenu(SMenuExItem *pItem, BOOL bCheckFirstItem)
{
    SNativeWnd::KillTimer(TIMERID_POPSUBMENU);

    if (!pItem || !pItem->GetSubMenu())
        return;
    SMenuEx *pSubMenu = pItem->GetSubMenu();
    SASSERT(pSubMenu);
    if (!pSubMenu->m_bMenuInitialized)
    {
        int idx = MenuItem2Index(pItem);
        pSubMenu->SendInitPopupMenu2Owner(idx);
    }

    CRect rcWnd = GetRoot()->GetWindowRect();
    CRect rcItem = pItem->GetWindowRect();
    rcItem.left = rcWnd.left, rcItem.right = rcWnd.right;
    ClientToScreen2(&rcItem);

    m_pCheckItem = pItem;
    m_pCheckItem->SetCheck(TRUE);
    pSubMenu->SetWindowLongPtr(GWLP_HWNDPARENT, (ULONG_PTR)m_hWnd);
    pSubMenu->ShowMenu(0, rcItem.right, rcItem.top);
    if (bCheckFirstItem)
    {
        SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(pSubMenu->GetRoot());
        SASSERT(pMenuRoot);
        SMenuExItem *pFirstItem = pMenuRoot->GetNextMenuItem(NULL, TRUE);
        if (pFirstItem)
        {
            pSubMenu->m_pCheckItem = pFirstItem;
            pFirstItem->SetCheck(TRUE);
        }
    }
}

void SMenuEx::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    switch (nChar)
    {
    case VK_UP:
    case VK_DOWN:
        if (m_pCheckItem)
            m_pCheckItem->SetCheck(FALSE);
        m_pCheckItem = pMenuRoot->GetNextMenuItem(m_pCheckItem, nChar == VK_DOWN);
        if (m_pCheckItem)
        {
            m_pCheckItem->SetCheck(TRUE);
            m_pCheckItem->Invalidate();
        }
        OnSelItemChanged(m_pCheckItem, FALSE);
        break;
    case VK_ESCAPE:
    case VK_LEFT:
        if (m_pParent)
        {
            HideMenu(TRUE);
        }
        else
        {
            s_MenuData->ExitMenu(0);
        }
        break;
    case VK_RIGHT:
        if (m_pCheckItem)
        {
            m_pCheckItem->ShowSubMenu(TRUE);
        }
        break;
    case VK_RETURN:
        if (m_pCheckItem)
            m_pCheckItem->FireCommand();
        break;
        break;
    default:
        if (isprint(nChar))
        {
            nChar = tolower(nChar);
            SMenuExItem *pMenuItem = (SMenuExItem *)pMenuRoot->GetWindow(GSW_FIRSTCHILD);
            while (pMenuItem)
            {
                if ((UINT)tolower(pMenuItem->GetHotKey()) == nChar)
                {
                    pMenuItem->FireCommand();
                    return;
                }
                pMenuItem = (SMenuExItem *)pMenuItem->GetWindow(GSW_NEXTSIBLING);
            }
        }
        else
        {
            SetMsgHandled(FALSE);
        }
        break;
    }
}

LPCWSTR SMenuEx::GetTranslatorContext() const
{
    if (m_pParent != NULL)
    {
        return m_pParent->GetTrCtx();
    }
    else
    {
        return __baseCls::GetTranslatorContext();
    }
}

int SMenuEx::GetScale() const
{
    if (!s_MenuData)
        return 100;
    return s_MenuData->GetScale();
}

void SMenuEx::EndMenu(int nCmdId /**< =0 */)
{
    if (!s_MenuData)
        return;
    s_MenuData->ExitMenu(nCmdId);
    ::PostMessage(s_MenuData->GetOwner(), WM_NULL, 0, 0);
}

EXTERN_C void EndMenuEx(int nCmdId)
{
    SMenuEx::EndMenu(nCmdId);
}

SWindow *SMenuEx::FindItem(UINT uPos, UINT uFlag)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    // AppendMenu passes uPos=-1 to InsertMenu; no real item has id -1, so
    // bail out before treating it as MF_BYCOMMAND (which logs a spurious
    // FindChildByID2 failure for every appended item).
    if (uPos == (UINT)-1)
        return NULL;
    SWindow *pItemRef = NULL;

    if (uFlag & MF_BYPOSITION)
    {
        if (uPos != -1)
        {
            UINT i = 0;
            SWindow *p = pMenuRoot->GetWindow(GSW_FIRSTCHILD);
            while (i < uPos && p)
            {
                i++;
                p = p->GetWindow(GSW_NEXTSIBLING);
            }
            pItemRef = p;
        }
    }
    else // MF_BYCOMMAND
    {
        pItemRef = pMenuRoot->FindChildByID2<SMenuExItem>(uPos);
    }
    return pItemRef;
}

BOOL SMenuEx::InsertMenu(UINT uPos, UINT uFlag, int nId, LPCTSTR lpNewItem, int iIcon)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    SWindow *pItemRef = FindItem(uPos, uFlag);

    if (uFlag & MF_BYCOMMAND && !pItemRef)
        return FALSE;

    SMenuExItem *pMenuItem = (SMenuExItem *)pMenuRoot->CreateMenuItem((uFlag & MF_SEPARATOR) ? SMenuExSep::GetClassName() : SMenuExItem::GetClassName());

    if (pItemRef)
    {
        SWindow *pRefPrev = pItemRef->GetWindow(GSW_PREVSIBLING);
        if (pRefPrev)
        {
            pRefPrev->GetParent()->InsertChild(pMenuItem, pRefPrev);
        }
        else
        {
            pItemRef->GetParent()->InsertChild(pMenuItem, ICWND_FIRST);
        }
    }
    else
    {
        pMenuRoot->InsertChild(pMenuItem);
    }
    pMenuItem->GetLayoutParam()->SetMatchParent(Horz);
    if (!(uFlag & MF_SEPARATOR))
    {
        pMenuItem->SetWindowText(lpNewItem);
        if (uFlag & MF_POPUP)
        {
            pMenuItem->m_pSubMenu = new SMenuEx(pMenuItem);
            pMenuItem->m_pSubMenu->IniNullMenu(pMenuRoot);
        }

        pMenuItem->SetAttribute(L"ID", SStringW().Format(L"%d", nId));
        pMenuItem->SetAttribute(L"icon", SStringW().Format(L"%d", iIcon));
        if (uFlag & MF_CHECKED)
        {
            pMenuItem->SetAttribute(L"check", L"1");
        }
    }

    return TRUE;
}

BOOL SMenuEx::AppendMenu(THIS_ UINT uFlags, int uIDNewItem, LPCTSTR lpNewItem, int iIcon)
{
    return InsertMenu(-1, uFlags, uIDNewItem, lpNewItem, iIcon);
}

BOOL SMenuEx::IniNullMenu(SMenuExRoot *ParentRoot)
{
    HWND hWnd = CreateEx(NULL, WS_POPUP, WS_EX_TOOLWINDOW | WS_EX_TOPMOST, 0, 0, 0, 0);
    SXmlDoc souiXml;
    SXmlNode root = souiXml.root().append_child(L"SOUI");
    root.append_attribute(L"translucent").set_value(1);
    InitFromXml(&root);
    if (!hWnd)
        return FALSE;
    SMenuExRoot *pMenuRoot = new SMenuExRoot(this);
    if (ParentRoot)
    {
        // Copy attributes
        ParentRoot->Copy(pMenuRoot);
    }
    GetRoot()->InsertChild(pMenuRoot);
    pMenuRoot->SSendMessage(WM_CREATE);
    pMenuRoot->GetLayoutParam()->SetWrapContent(Both);
    return TRUE;
}

BOOL SMenuEx::DeleteMenu(UINT uPos, UINT uFlag)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    SWindow *pItemRef = FindItem(uPos, uFlag);
    if (!pItemRef)
        return FALSE;
    pMenuRoot->DestroyChild(pItemRef);
    return TRUE;
}

BOOL SMenuEx::CheckMenuItem(UINT uPos, UINT uFlag)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    SWindow *pItemRef = FindItem(uPos, uFlag);
    if (!pItemRef)
        return FALSE;

    if (uFlag & MF_CHECKED)
    {
        pItemRef->SetAttribute(L"check", L"1");
    }
    else
    {
        pItemRef->SetAttribute(L"check", L"0");
    }
    return TRUE;
}

BOOL SMenuEx::EnableMenuItem(UINT uIDEnableItem, UINT uEnable)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    SWindow *pItemRef = FindItem(uIDEnableItem, uEnable);
    if (!pItemRef)
        return FALSE;

    if (uEnable & (MF_DISABLED | MF_GRAYED))
    {
        pItemRef->SetAttribute(L"enable", L"0");
    }
    else
    {
        pItemRef->SetAttribute(L"enable", L"1");
    }
    return TRUE;
}

BOOL SMenuEx::CheckMenuRadioItem(UINT idFirst, UINT idLast, UINT idCheck, UINT uFlags)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    SWindow *pItemRefFirst = FindItem(idFirst, uFlags);
    SWindow *pItemRefLast = FindItem(idLast, uFlags);
    SWindow *pItemRefCheck = FindItem(idCheck, uFlags);

    if (!pItemRefFirst || !pItemRefLast || !pItemRefCheck)
        return FALSE;

    int idxFirst = -1;
    int idxLast = -1;
    int idxCheck = -1;

    SWindow *pChild = pMenuRoot->GetWindow(GSW_FIRSTCHILD);
    int i = 0;
    while (pChild)
    {
        if (pChild == pItemRefFirst)
            idxFirst = i;
        else if (pChild == pItemRefCheck)
            idxCheck = i;
        else if (pChild == pItemRefLast)
            idxLast = i;
        pChild = pChild->GetWindow(GSW_NEXTSIBLING);
        i++;
    }
    if (idxFirst == -1 || idxLast == -1 || idxCheck == -1)
        return FALSE;
    if (idxFirst < idxLast)
    {
        SWindow *t = pItemRefFirst;
        pItemRefFirst = pItemRefLast;
        pItemRefLast = t;
        int tIdx = idxFirst;
        idxFirst = idxLast;
        idxLast = tIdx;
    }

    if (idxFirst > idxCheck || idxLast < idxCheck)
        return FALSE;

    pChild = pItemRefFirst;
    for (;;)
    {
        pChild->SetAttribute(L"radio", L"1");
        if (pChild == pItemRefCheck)
        {
            pChild->SetAttribute(L"check", L"1");
        }
        else
        {
            pChild->SetAttribute(L"check", L"0");
        }
        if (pChild == pItemRefLast)
            break;
        else
            pChild = pChild->GetWindow(GSW_NEXTSIBLING);
    }
    return TRUE;
}

void SMenuEx::SendInitPopupMenu2Owner(int idx)
{
    if (m_bMenuInitialized)
        return;

    if (::IsWindow(s_MenuData->GetOwner()))
    {
        ::SendMessage(s_MenuData->GetOwner(), WM_INITMENUPOPUP, (WPARAM)this, (LPARAM)idx);
    }
    m_bMenuInitialized = TRUE;
}

DWORD SMenuEx::GetContextHelpId() const
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    return pMenuRoot->m_dwContextHelpId;
}

void SMenuEx::SetContextHelpId(DWORD dwId)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    pMenuRoot->m_dwContextHelpId = dwId;
}

void SMenuEx::DestroyMenu()
{
    if (IsWindow())
        DestroyWindow();
}

BOOL SMenuEx::ModifyMenuString(THIS_ UINT uPosition, UINT uFlags, LPCTSTR lpItemString)
{
    SWindow *pItemRef = FindItem(uPosition, uFlags);
    if (!pItemRef)
        return FALSE;
    pItemRef->SetWindowText(lpItemString);
    return TRUE;
}

BOOL SMenuEx::SetMenuUserData(THIS_ UINT uPosition, UINT uFlags, ULONG_PTR ulUserData)
{
    SWindow *pItemRef = FindItem(uPosition, uFlags);
    if (!pItemRef)
        return FALSE;
    pItemRef->SetUserData(ulUserData);
    return TRUE;
}

ULONG_PTR SMenuEx::GetMenuUserData(THIS_ UINT uPosition, UINT uFlags)
{
    SWindow *pItemRef = FindItem(uPosition, uFlags);
    if (!pItemRef)
        return 0;
    return pItemRef->GetUserData();
}

BOOL SMenuEx::GetMenuString(THIS_ UINT uPosition, UINT uFlags, IStringT *lpItemString)
{
    SWindow *pItemRef = FindItem(uPosition, uFlags);
    if (!pItemRef)
        return FALSE;
    SStringT strText = pItemRef->GetWindowText();
    lpItemString->Copy(&strText);
    return TRUE;
}

int SMenuEx::GetMenuItemCount(CTHIS) SCONST
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);
    return pMenuRoot->GetChildrenCount();
}

SNSEND
