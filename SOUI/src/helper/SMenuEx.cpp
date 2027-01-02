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
// 超出屏幕高度时保留的上下边距（像素），避免菜单顶到显示器边缘。
static const int MENU_SCROLL_SCREEN_MARGIN = 20;

class SMenuExRoot;
class SMenuExScrollView;

///////////////////////////////////////////////////////////////////////
/** 菜单滚动视图：当菜单项总高度超过屏幕可用高度时提供单一垂直滚动条/
 *  滚轮/键盘滚动。横向 viewSize 为 matchParent，使菜单项铺满整个菜单宽度，
 *  不会在右侧露出灰色背景；纵向 viewSize 为 wrapContent，内容超高时
 *  由 SScrollView 自动显示垂直滚动条并预留其宽度。 */
class SMenuExScrollView : public SScrollView {
    DEF_SOBJECT(SScrollView, L"menuScrollView")
    friend class SMenuExRoot;

  public:
    SMenuExScrollView(SMenuExRoot *pRoot);
    void EnsureItemVisible(SWindow *pItem);
    int GetMaxScrollY() const;

  protected:
    void UpdateScrollBar() override;

  protected:
    SMenuExRoot *m_pRoot;
};

///////////////////////////////////////////////////////////////////////
class SMenuExRoot : public SRootWindow {
    DEF_SOBJECT(SWindow, L"menuRoot")
    friend class SMenuEx;
    friend class SMenuExItem;
    friend class SMenuExScrollView;

  protected:
    SAutoRefPtr<ISkinObj> m_pItemSkin;
    SAutoRefPtr<ISkinObj> m_pIconSkin;
    SAutoRefPtr<ISkinObj> m_pCheckSkin;
    SAutoRefPtr<ISkinObj> m_pArrowSkin;
    SAutoRefPtr<ISkinObj> m_pSepSkin;

    SMenuEx *m_pMenuEx;
    SMenuExScrollView *m_pScrollView;
    int m_nMaxHei; // 本次弹出允许的最大菜单高度，由 ShowMenu 按弹出点可用空间设定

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
        , m_pScrollView(NULL)
        , m_nMaxHei(0)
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

    int GetScreenMaxHeight() const
    {
        HMONITOR hMonitor = MonitorFromWindow(m_pMenuEx->m_hWnd, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO monitorInfo = { sizeof(MONITORINFO), 0 };
        GetMonitorInfo(hMonitor, &monitorInfo);
        int nScreenHei = monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top;
        return smax(nScreenHei - 2 * MENU_SCROLL_SCREEN_MARGIN, m_nItemHei.toPixelSize(GetScale()));
    }

    CSize CalcMenuSize()
    {
        CSize szRet;
        GetDesiredSize(&szRet, -1, GetScreenMaxHeight());
        return szRet;
    }

    STDMETHOD_(void, GetDesiredSize)(THIS_ SIZE *psz, int wid, int hei) OVERRIDE
    {
        // 先按无高度限制测量菜单项的自然总尺寸，再与可用高度比较决定是否滚动。
        CSize szFull;
        __baseCls::GetDesiredSize(&szFull, wid, SIZE_WRAP_CONTENT);
        if (szFull.cx > m_nMaxWidth.toPixelSize(GetScale()) && !m_nMaxWidth.isWrapContent())
            szFull.cx = m_nMaxWidth.toPixelSize(GetScale());
        if (szFull.cx < m_nMinWidth.toPixelSize(GetScale()))
            szFull.cx = m_nMinWidth.toPixelSize(GetScale());

        // 菜单高度上限取「本次弹出点可用高度」与「显示器可用高度」的较小值。
        // SRootWindow::UpdateLayout 会以 wrap-content 方式再次调用本函数并经
        // SHostWnd::onRootResize 回写宿主窗口尺寸；若此处不设上限，宿主窗口会被
        // 重设回菜单项自然总高度，覆盖 ShowMenu 的限高结果。
        int nLimitHei = GetScreenMaxHeight();
        if (m_nMaxHei > 0)
            nLimitHei = smin(nLimitHei, m_nMaxHei);
        if (hei > 0)
            nLimitHei = smin(nLimitHei, hei);
        BOOL bNeedScroll = m_pScrollView && szFull.cy > nLimitHei;
        // 仅为真正需要滚动的菜单预留一条垂直滚动条的宽度；短菜单不预留，
        // 避免右侧出现灰色空白带。水平滚动条在菜单里始终关闭。
        psz->cx = szFull.cx + (bNeedScroll ? m_pScrollView->GetSbWidth() : 0);
        psz->cy = bNeedScroll ? nLimitHei : szFull.cy;
    }

    STDMETHOD_(void, UpdateChildrenPosition)(THIS) OVERRIDE
    {
        GetLayout()->LayoutChildren(this);
    }

    SWindow *GetItemsContainer() const
    {
        return m_pScrollView ? (SWindow *)m_pScrollView : (SWindow *)this;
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
        // LoadMenu2 先用空的 <SOUI> 节点创建宿主窗口，再用 menuRoot XML 对同一
        // 个根窗口二次 InitFromXml；若不清掉上一轮子节点，残留的旧滚动视图会
        // 留在子链中，在命中测试和 GetWindow(GSW_FIRSTCHILD) 时抢占当前菜单项。
        SWindow *pOldChild = GetWindow(GSW_FIRSTCHILD);
        while (pOldChild)
        {
            SWindow *pNext = pOldChild->GetWindow(GSW_NEXTSIBLING);
            DestroyChild(pOldChild);
            pOldChild = pNext;
        }
        m_pScrollView = NULL;

        m_pScrollView = new SMenuExScrollView(this);
        SApplication::getSingleton().SetSwndDefAttr(m_pScrollView);
        InsertChild(m_pScrollView);
        // InsertChild 会按父布局类型重置不匹配的 layoutParam，因此必须在插入后再设置。
        m_pScrollView->GetLayoutParam()->SetMatchParent(Both);

        SXmlNode xmlItem = xmlNode.first_child();
        while (xmlItem)
        {
            SWindow *pMenuItem = CreateMenuItem(xmlItem.name());
            if (pMenuItem)
            {
                m_pScrollView->InsertChild(pMenuItem);
                pMenuItem->InitFromXml(&xmlItem);
                pMenuItem->GetLayoutParam()->SetMatchParent(Horz);
            }
            xmlItem = xmlItem.next_sibling();
        }
        return TRUE;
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
    SWindow *pContainer = GetItemsContainer();
    if ((UINT)nCount == pContainer->GetChildrenCount())
        return NULL;

    SMenuExItem *pRet = NULL;
    if (pItem)
    {
        SASSERT(pItem->GetParent() == pContainer);
        pRet = (SMenuExItem *)pItem->GetWindow(bForword ? GSW_NEXTSIBLING : GSW_PREVSIBLING);
    }
    if (!pRet)
    {
        pRet = (SMenuExItem *)pContainer->GetWindow(bForword ? GSW_FIRSTCHILD : GSW_LASTCHILD);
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
    // 键盘导航（如 End/Home）可能把 m_pCheckItem 设到一个尚未展开的子菜单项；
    // 随后的 hover 事件会调用 HideSubMenu()。若子菜单从未显示（未 PushMenuEx），
    // 直接 HideMenu 会误弹顶层菜单，破坏菜单栈。
    if (!::IsWindowVisible(m_pSubMenu->m_hWnd))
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
SMenuExScrollView::SMenuExScrollView(SMenuExRoot *pRoot)
    : m_pRoot(pRoot)
{
    OnAttrLayout(SVBox::GetClassName(), TRUE);
    GetLayoutParam()->SetMatchParent(Both);
    // 横向 matchParent：GetChildrenLayoutRect 会以客户区宽度（而非内容自然宽度）
    // 布局菜单项，使菜单项铺满整个菜单宽度，右侧不再露出灰色空白带；
    // 当纵向内容超高时，UpdateViewSize 会自动扣减滚动条宽度。
    m_viewSize[0].setMatchParent();
    m_viewSize[1].setWrapContent();
    m_wBarEnable = SSB_VERT; // 菜单只需要一条纵向滚动条
}

void SMenuExScrollView::UpdateScrollBar()
{
    if (!m_pSkinSb)
    {
        // Standalone hosts (e.g. unit tests) may not load the built-in
        // scrollbar skin; without a skin there is no scrollbar to draw.
        m_wBarVisible = SSB_NULL;
        return;
    }
    __baseCls::UpdateScrollBar();
    m_wBarVisible &= ~SSB_HORZ;
}

int SMenuExScrollView::GetMaxScrollY() const
{
    return smax(0, (int)(m_siVer.nMax - m_siVer.nPage));
}

void SMenuExScrollView::EnsureItemVisible(SWindow *pItem)
{
    if (!pItem)
        return;
    CRect rcItem = pItem->GetWindowRect();
    CRect rcClient;
    SWindow::GetClientRect(&rcClient);
    if (rcItem.Height() <= 0)
        return;
    CPoint ptOrigin;
    GetViewOrigin(&ptOrigin);
    int nDelta = 0;
    if (rcItem.top < 0)
        nDelta = rcItem.top;
    else if (rcItem.bottom > rcClient.Height())
        nDelta = rcItem.bottom - rcClient.Height();
    if (nDelta != 0)
    {
        ptOrigin.y += nDelta;
        SetViewOrigin(ptOrigin);
    }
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
        , m_pTracker(NULL)
        , m_hCurMenu(NULL)
        , m_bMsgQuit(FALSE)
        , m_nQuitCode(0)
        , m_hActive(NULL)
        , m_uTrackFlag(0)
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

  public:
    /* A1 协作化模态（wasm）跟踪状态：RunMenu 的循环体被提取为 MenuStepOnce，
     * 这些字段承载原 RunMenu 局部变量，使桌面与 wasm 共用同一处理逻辑。 */
    SMenuEx *m_pTracker;               /**< 发起 TrackPopupMenu 的实例（收尾时调 HideMenu/OnMenuEnd） */
    SAutoRefPtr<IMessageLoop> m_pMsgLoop;
    HWND m_hCurMenu;
    BOOL m_bMsgQuit;
    int m_nQuitCode;
    HWND m_hActive;                    /**< TrackPopupMenu 的 hActive（收尾补发 WM_MOUSEMOVE） */
    UINT m_uTrackFlag;                 /**< TPM_RETURNCMD 等标志（收尾时决定结果形态） */
};

static SMenuExRunData *s_MenuData = NULL;

/* 菜单跟踪循环体（A1 协作化改造）：处理一条消息，从 RunMenu 提取而来，
 * 桌面与 wasm 共用。返回值：
 *   MENU_STEP_EXIT     菜单已结束（退出跟踪循环）
 *   MENU_STEP_IDLE     队列无消息（仅协作模式返回；桌面模式内部 WaitMsg 阻塞）
 *   MENU_STEP_CONTINUE 已处理一条消息，继续循环
 */
enum
{
    MENU_STEP_EXIT = 0,
    MENU_STEP_IDLE = 1,
    MENU_STEP_CONTINUE = 2
};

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
        SWindow *pItem = pMenuRoot->GetItemsContainer()->GetWindow(GSW_FIRSTCHILD);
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
    SMenuExItem *pItem = sobj_cast<SMenuExItem>(pMenuRoot->GetItemsContainer()->GetWindow(GSW_FIRSTCHILD));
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
#if defined(__EMSCRIPTEN__)
    /* A1 协作化模态（wasm 单线程）：不进入 RunMenu 嵌套泵。跟踪由宿主主泵
     * 每帧调用 CoopStep() 驱动，选择结果经 SetCoopResultCallback 异步回执，
     * 本函数立即返回 0（同步结果不可用）。 */
    s_MenuData->m_pTracker = this;
    s_MenuData->m_hActive = hActive;
    s_MenuData->m_uTrackFlag = flag;
    SApplication::getSingletonPtr()->GetMsgLoopFactory()->CreateMsgLoop(&s_MenuData->m_pMsgLoop, GetMsgLoop());
    if (s_MenuData->GetOwner())
        ::SendMessage(s_MenuData->GetOwner(), WM_ENTERMENULOOP, 0, 0);
    return 0;
#endif
    s_MenuData->m_pTracker = this;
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

#if defined(__EMSCRIPTEN__)
/* 协作化跟踪结果回调（单槽：同一时刻至多一个菜单栈在跟踪）。 */
static void (*s_fnCoopResultCb)(int nCmdId, void *ctx) = NULL;
static void *s_pCoopResultCtx = NULL;

BOOL SMenuEx::IsMenuTracking()
{
    return s_MenuData != NULL;
}

void SMenuEx::SetCoopResultCallback(void (*fn)(int nCmdId, void *ctx), void *ctx)
{
    s_fnCoopResultCb = fn;
    s_pCoopResultCtx = ctx;
}

void SMenuEx::CoopStep()
{
    SMenuExRunData *d = s_MenuData;
    if (!d || !d->m_pTracker || !d->m_pMsgLoop)
        return;
    while (MenuStepOnce(0) == MENU_STEP_CONTINUE)
    {
    }
    if (d->IsMenuExited())
        CoopFinishTracking();
}

/* 协作跟踪收尾：对应桌面 TrackPopupMenu 中 RunMenu 返回之后的全部清理，
 * 最后触发结果回调。执行后 s_MenuData 引用已释放。 */
void SMenuEx::CoopFinishTracking()
{
    SMenuExRunData *d = s_MenuData;
    SASSERT(d && d->IsMenuExited());
    if (!d)
        return;
    SMenuEx *pTracker = d->m_pTracker;
    HWND hOwner = d->GetOwner();
    UINT flag = d->m_uTrackFlag;
    HWND hActive = d->m_hActive;
#if defined(SOUI_MENU_EX_TRACKING)
    if (pTracker)
        ::KillTimer(pTracker->m_hWnd, TIMERID_MENU_POLL);
#endif
    if (pTracker)
        pTracker->HideMenu(FALSE);
    if (pTracker)
        pTracker->OnMenuEnd();

    if (hActive)
    {
        CPoint pt;
        ::GetCursorPos(&pt);
        ::ScreenToClient(hActive, &pt);
        ::PostMessage(hActive, WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y));
    }

    if (hOwner)
        ::SendMessage(hOwner, WM_EXITMENULOOP, 0, 0);

    int nRet = d->GetCmdID();
    void (*fn)(int, void *) = s_fnCoopResultCb;
    void *ctx = s_pCoopResultCtx;
    s_fnCoopResultCb = NULL;
    s_pCoopResultCtx = NULL;
    if (0 == d->Release())
    {
        s_MenuData = NULL;
    }
    if (fn)
        fn(nRet, ctx);
    if (!(flag & TPM_RETURNCMD) && hOwner)
        ::SendMessage(hOwner, WM_COMMAND, MAKEWPARAM(nRet, 0), 0);
}
#endif // __EMSCRIPTEN__

void SMenuEx::ShowMenu(UINT uFlag, int x, int y)
{
    SMenuExRoot *pMenuRoot = sobj_cast<SMenuExRoot>(GetRoot());
    SASSERT(pMenuRoot);

    SendInitPopupMenu2Owner(0);
    pMenuRoot->SDispatchMessage(UM_SETSCALE, GetScale(), 0);

    HMONITOR hMor = MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = { sizeof(MONITORINFO), 0 };
    GetMonitorInfo(hMor, &mi);

    // 按弹出点在显示器上的可用空间限制菜单高度，使超长菜单在屏幕内以滚动条
    // 展示，而不是被整体翻出屏幕（旧逻辑在 rcMenu.bottom 超界时执行
    // MoveToY(y - szMenu.cy)，会把 1160px 高的菜单推到 y=-859，顶部被裁切）。
    // 优先向下展开；下方不足且上方更宽敞时改为向上展开。
    int nItemHei = pMenuRoot->m_nItemHei.toPixelSize(GetScale());
    int nMinNeed = smax(3 * nItemHei, 80);
    int nBelow = mi.rcMonitor.bottom - MENU_SCROLL_SCREEN_MARGIN - y;
    int nAbove = y - MENU_SCROLL_SCREEN_MARGIN - mi.rcMonitor.top;
    BOOL bUp = (nBelow < nMinNeed && nAbove > nBelow);
    int nAvailHei = bUp ? nAbove : nBelow;
    if (nAvailHei < nItemHei)
        nAvailHei = nItemHei;
    pMenuRoot->m_nMaxHei = nAvailHei;

    CSize szMenu = pMenuRoot->CalcMenuSize();

    pMenuRoot->Move(CRect(CPoint(), szMenu));
    pMenuRoot->UpdateChildrenPosition();
    if (uFlag & TPM_CENTERALIGN)
    {
        x -= szMenu.cx / 2;
    }
    else if (uFlag & TPM_RIGHTALIGN)
    {
        x -= szMenu.cx;
    }

    int subMenuOffset = m_pParent ? pMenuRoot->m_nSubMenuOffset.toPixelSize(GetScale()) : 0;
    int nLeft = x + subMenuOffset;
    // 水平方向：子菜单贴父菜单右侧，超出显示器右边界时翻到父菜单左侧；
    // 一级菜单同理在超出时翻到弹出点左侧，最后钳制在显示器内。
    if (nLeft + szMenu.cx > mi.rcMonitor.right - MENU_SCROLL_SCREEN_MARGIN)
    {
        if (m_pParent)
        {
            SMenuEx *pParent = m_pParent->GetOwnerMenu();
            CRect rcParent = pParent->GetWindowRect();
            nLeft = rcParent.left - szMenu.cx - subMenuOffset;
        }
        else
        {
            nLeft = x - szMenu.cx - subMenuOffset;
        }
    }
    if (nLeft < mi.rcMonitor.left + MENU_SCROLL_SCREEN_MARGIN)
        nLeft = mi.rcMonitor.left + MENU_SCROLL_SCREEN_MARGIN;
    if (nLeft + szMenu.cx > mi.rcMonitor.right - MENU_SCROLL_SCREEN_MARGIN)
        nLeft = mi.rcMonitor.right - MENU_SCROLL_SCREEN_MARGIN - szMenu.cx;

    int nTop = y;
    if (bUp)
    {
        // 子菜单向上展开时底部对齐父菜单项底部，一级菜单底部对齐弹出点
        nTop = y + (m_pParent ? nItemHei : 0) - szMenu.cy;
    }
    if (uFlag & TPM_VCENTERALIGN)
        nTop -= szMenu.cy / 2;
    else if (uFlag & TPM_BOTTOMALIGN)
        nTop -= szMenu.cy;
    if (nTop < mi.rcMonitor.top + MENU_SCROLL_SCREEN_MARGIN)
        nTop = mi.rcMonitor.top + MENU_SCROLL_SCREEN_MARGIN;
    if (nTop + szMenu.cy > mi.rcMonitor.bottom - MENU_SCROLL_SCREEN_MARGIN)
        nTop = mi.rcMonitor.bottom - MENU_SCROLL_SCREEN_MARGIN - szMenu.cy;

    SetWindowPos(HWND_TOPMOST, nLeft, nTop, szMenu.cx, szMenu.cy, SWP_SHOWWINDOW | SWP_NOACTIVATE);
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
    if (s_MenuData && s_MenuData->GetMenuEx() == this)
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

int SMenuEx::MenuStepOnce(HWND hRoot)
{
    SMenuExRunData *d = s_MenuData;
    SASSERT(d);
    if (!d || d->IsMenuExited())
        return MENU_STEP_EXIT;

#if defined(_WIN32)
    if (GetForegroundWindow() != hRoot)
        return MENU_STEP_EXIT;
#else
    /* 非 Win32 托盘宿主可能隐藏/非激活，前台窗口不会是 hRoot；
     * 点外部关闭改由下面的 TIMERID_MENU_POLL 轮询检测。 */
    (void)hRoot;
#endif
    MSG msg = { 0 };

    for (;;)
    { // Obtain menu-related messages, copied from Wine code
        if (d->m_pMsgLoop->PeekMsg(&msg, 0, 0, FALSE))
        {
            if (!CallMsgFilter(&msg, MSGF_MENU))
                break;
            d->m_pMsgLoop->PeekMsg(&msg, msg.message, msg.message, TRUE);
        }
        else
        {
#if defined(__EMSCRIPTEN__)
            /* wasm 协作模式：无消息立即让出，等待主泵下一帧再来。 */
            return MENU_STEP_IDLE;
#else
            d->m_pMsgLoop->WaitMsg();
#endif
        }
    }
    if (msg.message == WM_CANCELMODE)
    {
        d->ExitMenu(0);
        return MENU_STEP_EXIT;
    }
    if (msg.message == WM_KEYDOWN || msg.message == WM_KEYUP || msg.message == WM_SYSKEYDOWN || msg.message == WM_SYSKEYUP)
    { // Intercept the Alt key
        if (msg.wParam == VK_MENU)
        { // handle alt key down, exit menu loop
            d->ExitMenu(0);
            return MENU_STEP_EXIT;
        }
    }
    else if (msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN || msg.message == WM_NCLBUTTONDOWN || msg.message == WM_NCRBUTTONDOWN || msg.message == WM_LBUTTONDBLCLK)
    {
        // click on other window
        if (!d->IsMenuWnd(msg.hwnd))
        {
            d->ExitMenu(0);
            return MENU_STEP_EXIT;
        }
        else
        {
            SMenuEx *pMenu = d->SMenuExFromHwnd(msg.hwnd);
            pMenu->HideSubMenu();
        }
    }
    else if (msg.message == WM_QUIT)
    {
        d->m_bMsgQuit = TRUE;
        d->m_nQuitCode = (int)msg.wParam;
    }

    // Remove the current message from the message queue.
    d->m_pMsgLoop->PeekMsg(&msg, msg.message, msg.message, TRUE);

#if defined(SOUI_MENU_EX_TRACKING)
    if (msg.message == WM_TIMER && msg.wParam == TIMERID_MENU_POLL)
    {
        POINT pt = { 0 };
        if (::GetCursorPos(&pt))
        {
            HWND hHoverMenu = 0;
            SPOSITION pos = d->m_lstMenuEx.GetTailPosition();
            while (pos)
            {
                SMenuEx *pMenu = d->m_lstMenuEx.GetPrev(pos);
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
                    d->ExitMenu(0);
                    return MENU_STEP_EXIT;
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
        return MENU_STEP_CONTINUE;
    }
#endif

    // Intercept the MouseMove message of non-menu windows
    if (msg.message == WM_MOUSEMOVE)
    {
        if (msg.hwnd != d->m_hCurMenu)
        {
            if (d->m_hCurMenu)
            {
                ::SendMessage(d->m_hCurMenu, WM_MOUSELEAVE, 0, 0);
            }
            d->m_hCurMenu = msg.hwnd;
        }

        SMenuEx *pMenu = d->SMenuExFromHwnd(msg.hwnd);
        if (!pMenu)
        {
            d->m_hCurMenu = NULL;
        }
    }

    d->m_pMsgLoop->OnMsg(&msg);

    if (msg.message == WM_KEYDOWN || msg.message == WM_KEYUP || msg.message == WM_CHAR)
    { // Force-send the keyboard event to the last-level menu window, letting the menu handle the shortcut key
        SMenuEx *pLastMenu = d->GetMenuEx();
        if (pLastMenu && pLastMenu->m_hWnd)
        {
            HWND menuWnd = pLastMenu->m_hWnd;
            ::SendMessage(menuWnd, msg.message, msg.wParam, msg.lParam);
        }
    }

    if (d->m_bMsgQuit)
    {
        PostQuitMessage(d->m_nQuitCode);
        return MENU_STEP_EXIT;
    }
    return MENU_STEP_CONTINUE;
}

void SMenuEx::RunMenu(HWND hRoot)
{
    SASSERT(s_MenuData);
    SMenuExRunData *d = s_MenuData;

    SApplication::getSingletonPtr()->GetMsgLoopFactory()->CreateMsgLoop(&d->m_pMsgLoop, GetMsgLoop());
    if (d->GetOwner())
        ::SendMessage(d->GetOwner(), WM_ENTERMENULOOP, 0, 0);
    while (MenuStepOnce(hRoot) == MENU_STEP_CONTINUE)
    {
    }
    if (d->GetOwner())
        ::SendMessage(d->GetOwner(), WM_EXITMENULOOP, 0, 0);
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
            if (pMenuRoot->m_pScrollView)
                pMenuRoot->m_pScrollView->EnsureItemVisible(pFirstItem);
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
    case VK_PRIOR:
    case VK_NEXT:
    case VK_HOME:
    case VK_END:
    {
        if (m_pCheckItem)
            m_pCheckItem->SetCheck(FALSE);
        int nStep = 1;
        if ((nChar == VK_PRIOR || nChar == VK_NEXT) && pMenuRoot->m_pScrollView)
        {
            CRect rcClient;
            pMenuRoot->m_pScrollView->SWindow::GetClientRect(&rcClient);
            int nItemHei = pMenuRoot->m_nItemHei.toPixelSize(GetScale());
            nStep = smax(1, rcClient.Height() / smax(nItemHei, 1) - 1);
        }
        BOOL bForward = (nChar == VK_DOWN || nChar == VK_NEXT || nChar == VK_END);
        if (nChar == VK_HOME || nChar == VK_END)
        {
            m_pCheckItem = NULL;
            SWindow *pContainer = pMenuRoot->GetItemsContainer();
            SWindow *pMenuItem = pContainer->GetWindow(bForward ? GSW_LASTCHILD : GSW_FIRSTCHILD);
            while (pMenuItem)
            {
                SMenuExItem *pItem = sobj_cast<SMenuExItem>(pMenuItem);
                if (pItem && !pItem->IsDisabled(TRUE))
                {
                    m_pCheckItem = pItem;
                    break;
                }
                pMenuItem = pMenuItem->GetWindow(bForward ? GSW_PREVSIBLING : GSW_NEXTSIBLING);
            }
        }
        else
        {
            for (int i = 0; i < nStep; ++i)
                m_pCheckItem = pMenuRoot->GetNextMenuItem(m_pCheckItem, bForward);
        }
        if (m_pCheckItem)
        {
            m_pCheckItem->SetCheck(TRUE);
            m_pCheckItem->Invalidate();
            if (pMenuRoot->m_pScrollView)
                pMenuRoot->m_pScrollView->EnsureItemVisible(m_pCheckItem);
        }
        OnSelItemChanged(m_pCheckItem, FALSE);
        break;
    }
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
            SMenuExItem *pMenuItem = (SMenuExItem *)pMenuRoot->GetItemsContainer()->GetWindow(GSW_FIRSTCHILD);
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
            SWindow *p = pMenuRoot->GetItemsContainer()->GetWindow(GSW_FIRSTCHILD);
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
        pItemRef = pMenuRoot->GetItemsContainer()->FindChildByID2<SMenuExItem>(uPos);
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
        pMenuRoot->GetItemsContainer()->InsertChild(pMenuItem);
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
    // Insert into the items container so the nested root stays a sibling of
    // appended menu items (matching the pre-scrollView layout and the
    // GetMenuItemCount/GetMenuItem contract).
    SMenuExRoot *pOwnRoot = sobj_cast<SMenuExRoot>(GetRoot());
    if (pOwnRoot)
        pOwnRoot->GetItemsContainer()->InsertChild(pMenuRoot);
    else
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
    pItemRef->GetParent()->DestroyChild(pItemRef);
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

    SWindow *pChild = pMenuRoot->GetItemsContainer()->GetWindow(GSW_FIRSTCHILD);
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
    return pMenuRoot->GetItemsContainer()->GetChildrenCount();
}

SNSEND
