#include <souistd.h>
#include <control/SMenuBar.h>
#include <control/SCmnCtrl.h>
#include <layout/SLinearLayout.h>

#define TIMER_POP 10

SNSBEGIN

STlsId SMenuBar::s_tlsMsgHook = 0;
STlsId SMenuBar::s_tlsMenuBar = 0;

HHOOK SMenuBar::GetMsgHook()
{
    return (HHOOK)STls::Get(&s_tlsMsgHook);
}

void SMenuBar::SetMsgHook(HHOOK hMsgHook)
{
    STls::Set(&s_tlsMsgHook, (void *)hMsgHook, NULL);
}

SMenuBar *SMenuBar::GetMenuBar()
{
    return (SMenuBar *)STls::Get(&s_tlsMenuBar);
}

void SMenuBar::SetMenuBar(SMenuBar *pMenuBar)
{
    STls::Set(&s_tlsMenuBar, (void *)pMenuBar, NULL);
}

const wchar_t XmlBtnStyle[] = L"btnStyle";
const wchar_t XmlMenus[] = L"menus";

class SMenuBarItem : public SButton {
    DEF_SOBJECT(SButton, L"menuItem")
    friend class SMenuBar;

  public:
    SMenuBarItem(SMenuBar *pHostMenu);
    ~SMenuBarItem();

    void SetData(ULONG_PTR data)
    {
        m_data = data;
    }
    ULONG_PTR GetData()
    {
        return m_data;
    }

    bool IsMenuLoaded() const;

    SMenu *GetMenu() const
    {
        return m_pMenu;
    }
    SMenuEx *GetMenuEx() const
    {
        return m_pMenuEx;
    }
    BOOL IsUseMenuEx() const
    {
        return m_pHostMenu ? m_pHostMenu->IsUseMenuEx() : FALSE;
    }

  protected:
    UINT PopMenu();

    HRESULT OnAttrSrc(const SStringW &strValue, BOOL bLoading);

    virtual void WINAPI OnFinalRelease()
    {
        delete this;
    }
    STDMETHOD_(void, GetDesiredSize)(THIS_ SIZE *psz, int nParentWid, int nParentHei);
    BOOL OnCmd(IEvtArgs *e);

    void OnTimer(char timerID);

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_TIMER_EX(OnTimer)
    SOUI_MSG_MAP_END()

    SOUI_ATTRS_BEGIN()
        ATTR_CUSTOM(L"src", OnAttrSrc)
    SOUI_ATTRS_END()

    ULONG_PTR m_data;
    SMenuBar *m_pHostMenu;
    BOOL m_bIsRegHotKey;
    int m_iIndex;
    TCHAR m_cAccessKey;
    SMenu *m_pMenu;
    SMenuEx *m_pMenuEx;
};

SMenuBarItem::SMenuBarItem(SMenuBar *pHostMenu)
    : m_data(0)
    , m_pHostMenu(pHostMenu)
    , m_bIsRegHotKey(FALSE)
    , m_iIndex(-1)
    , m_cAccessKey(0)
    , m_pMenu(NULL)
    , m_pMenuEx(NULL)
{
    m_bDrawFocusRect = FALSE;
    GetEventSet()->subscribeEvent(EventCmd::EventID, Subscriber(&SMenuBarItem::OnCmd, this));
}

SMenuBarItem::~SMenuBarItem()
{
    if (m_pMenu)
    {
        delete m_pMenu;
        m_pMenu = NULL;
    }
    if (m_pMenuEx)
    {
        m_pMenuEx->Release();
        m_pMenuEx = NULL;
    }
}

bool SMenuBarItem::IsMenuLoaded() const
{
    if (IsUseMenuEx())
        return m_pMenuEx != NULL;
    else
        return m_pMenu != NULL;
}

UINT SMenuBarItem::PopMenu()
{
    if (m_pHostMenu->m_pNowMenu != NULL)
        return 0;
    m_pHostMenu->m_bIsShow = TRUE;
    m_pHostMenu->m_pNowMenu = this;
    m_pHostMenu->m_iNowMenu = m_iIndex;
    // 菜单会话开始：将当前实例绑定为 hook 回调的操作对象，并确保 hook 已安装
    SMenuBar::SetMenuBar(m_pHostMenu);
    if (SMenuBar::GetMsgHook() == NULL)
        SMenuBar::SetMsgHook(::SetWindowsHookEx(WH_MSGFILTER, SMenuBar::MenuSwitch, NULL, GetCurrentThreadId())); // m_bLoop may become TRUE

    // Send the popup event
    EventPopMenu evt_pop(m_pHostMenu);
    evt_pop.nMenuIndex = m_iIndex;
    evt_pop.pMenu = this;
    FireEvent(evt_pop);

    SetCheck(TRUE);

    CRect rcHost;
    if (::IsWindow(m_pHostMenu->m_hWnd))
        ::GetWindowRect(m_pHostMenu->m_hWnd, rcHost);
    else
        rcHost.SetRectEmpty();
    CRect rcMenu = GetClientRect();

    int iRet = 0;
    if (IsUseMenuEx())
    {
        if (m_pMenuEx)
        {
#if defined(__EMSCRIPTEN__)
            /* A1 协作化（wasm 单线程）：TrackPopupMenu 立即返回 0，菜单跟踪由
             * 主泵 CoopStep 驱动；本函数的收尾（SetCheck(FALSE)、hook 卸载、
             * m_pNowMenu 清理、EventSelectMenu）移入 CoopMenuEnd 回调，
             * 不能在此提前执行——菜单还开着，hook 链与 m_pNowMenu 必须保留。 */
            SMenuEx::SetCoopResultCallback(&SMenuBar::CoopMenuEnd, this);
            m_pMenuEx->TrackPopupMenu(TPM_RETURNCMD, rcHost.left + rcMenu.left, rcHost.top + rcMenu.bottom + 2, m_pHostMenu->m_hWnd, GetScale());
            return 0;
#endif
            iRet = m_pMenuEx->TrackPopupMenu(TPM_RETURNCMD, rcHost.left + rcMenu.left, rcHost.top + rcMenu.bottom + 2, m_pHostMenu->m_hWnd, GetScale());
        }
    }
    else
    {
        if (m_pMenu)
            iRet = m_pMenu->TrackPopupMenu(TPM_RETURNCMD, rcHost.left + rcMenu.left, rcHost.top + rcMenu.bottom + 2, m_pHostMenu->m_hWnd, 0, GetScale());
    }

    SetCheck(FALSE);
    m_pHostMenu->m_bIsShow = FALSE;
    if (m_pHostMenu->m_pNowMenu != this || iRet == 0)
    {
        m_pHostMenu->m_pNowMenu = NULL;
        m_pHostMenu->m_iNowMenu = -1;
        return iRet;
    }
    //SSLOGI() << "###quit menu and kill timer for " << m_pHostMenu->m_iNowMenu;
    m_pHostMenu->m_pNowMenu->KillTimer(TIMER_POP);
    m_pHostMenu->m_iNowMenu = -1;
    m_pHostMenu->m_pNowMenu = NULL;

    // uninstall hook and unbind this instance
    HHOOK hMsgHook = SMenuBar::GetMsgHook();
    if (hMsgHook)
    {
        ::UnhookWindowsHookEx(hMsgHook);
        SMenuBar::SetMsgHook(NULL);
    }
    if (SMenuBar::GetMenuBar() == m_pHostMenu)
        SMenuBar::SetMenuBar(NULL);

    // Send the selection event
    EventSelectMenu evt_sel(m_pHostMenu);
    evt_sel.nMenuId = iRet;
    evt_sel.pMenu = this;
    FireEvent(evt_sel);

    return iRet;
}

#if defined(__EMSCRIPTEN__)
/* A1 协作化（wasm）：SMenuEx 菜单栈退出后的收尾，对应 PopMenu 同步路径中
 * TrackPopupMenu 返回之后的清理段。ctx 为发起弹出的 SMenuBarItem。 */
void SMenuBar::CoopMenuEnd(int nCmdId, void *ctx)
{
    SMenuBarItem *pItem = (SMenuBarItem *)ctx;
    if (!pItem)
        return;
    SMenuBar *pHost = pItem->m_pHostMenu;

    pItem->SetCheck(FALSE);
    pHost->m_bIsShow = FALSE;
    if (pHost->m_pNowMenu != pItem || nCmdId == 0)
    {
        pHost->m_pNowMenu = NULL;
        pHost->m_iNowMenu = -1;
    }
    else
    {
        pHost->m_pNowMenu->KillTimer(TIMER_POP);
        pHost->m_iNowMenu = -1;
        pHost->m_pNowMenu = NULL;
    }

    // uninstall hook and unbind this instance
    HHOOK hMsgHook = SMenuBar::GetMsgHook();
    if (hMsgHook)
    {
        ::UnhookWindowsHookEx(hMsgHook);
        SMenuBar::SetMsgHook(NULL);
    }
    if (SMenuBar::GetMenuBar() == pHost)
        SMenuBar::SetMenuBar(NULL);

    // Send the selection event
    EventSelectMenu evt_sel(pHost);
    evt_sel.nMenuId = nCmdId;
    evt_sel.pMenu = pItem;
    pHost->FireEvent(evt_sel);
}
#endif

HRESULT SMenuBarItem::OnAttrSrc(const SStringW &strValue, BOOL bLoading)
{
    if (IsUseMenuEx())
    {
        if (!m_pMenuEx)
            m_pMenuEx = new SMenuEx();
        return m_pMenuEx->LoadMenu(S_CW2T(strValue)) ? S_OK : E_INVALIDARG;
    }
    else
    {
        if (!m_pMenu)
            m_pMenu = new SMenu();
        return m_pMenu->LoadMenu(S_CW2T(strValue)) ? S_OK : E_INVALIDARG;
    }
}

void SMenuBarItem::GetDesiredSize(SIZE *psz, int nParentWid, int nParentHei)
{
    SWindow::GetDesiredSize(psz, nParentWid, nParentHei);
    psz->cx += 13;
    psz->cy += 3;
}

BOOL SMenuBarItem::OnCmd(IEvtArgs *e)
{
    if (!::IsWindow(m_pHostMenu->m_hWnd))
        m_pHostMenu->m_hWnd = GetContainer()->GetHostHwnd();

    e->SetBubbleUp(false);
    PopMenu();
    return TRUE;
}

void SMenuBarItem::OnTimer(char timerID)
{
    if (timerID == TIMER_POP)
    {
        if (!m_pHostMenu->m_bIsShow)
        {
            KillTimer(timerID);
            PopMenu();
        }
    }
    else
    {
        SetMsgHandled(FALSE);
    }
}

SMenuBar::SMenuBar()
    : m_bIsShow(FALSE)
    , m_hWnd(NULL)
    , m_pNowMenu(NULL)
    , m_iNowMenu(-1)
    , m_bUseMenuEx(FALSE)
{
    m_bClipClient = TRUE;
    m_evtSet.addEvent(EVENTID(EventSelectMenu));
    // 不在构造时占用 m_pMenuBar：仅在实际弹菜单（PopMenu）时绑定，避免多个实例相互覆盖
    m_pLayout.Attach(new SHBox());
    m_pLayout->SetAttribute(L"gravity", L"center", TRUE);
}

SMenuBar::~SMenuBar()
{
    // 只清理属于本实例的 hook/menubar 绑定，避免误卸载其他实例正在使用的 hook
    if (SMenuBar::GetMenuBar() == this)
    {
        HHOOK hMsgHook = SMenuBar::GetMsgHook();
        if (hMsgHook)
        {
            ::UnhookWindowsHookEx(hMsgHook);
            SMenuBar::SetMsgHook(NULL);
        }
        SMenuBar::SetMenuBar(NULL);
    }
}

BOOL SMenuBar::Insert(LPCTSTR pszTitle, LPCTSTR pszResName, int iPos)
{
    if (!pszResName)
        return FALSE;

    SMenuBarItem *pNewMenu = new SMenuBarItem(this);
    SASSERT(pNewMenu);
    InsertChild(pNewMenu);

    SXmlNode xmlBtnStyle = m_xmlStyle.root().child(XmlBtnStyle);
    if (xmlBtnStyle)
        pNewMenu->InitFromXml(&xmlBtnStyle);

    if (pszTitle)
        pNewMenu->SetWindowText(pszTitle);

    pNewMenu->SetAttribute(L"src", S_CT2W(pszResName));
    pNewMenu->SetWindowText(pszTitle);

    if (!pNewMenu->IsMenuLoaded())
    {
        DestroyChild(pNewMenu);
        return FALSE;
    }

    SStringT strText = pszTitle;
    int nPos = strText.ReverseFind('&');
    if (nPos > -1)
        pNewMenu->SetAttribute(L"accel", SStringW().Format(L"alt+%c", strText[nPos + 1]));

    if (iPos < 0 || iPos > (int)m_lstMenuItem.GetCount())
        iPos = (int)m_lstMenuItem.GetCount();
    m_lstMenuItem.InsertAt(iPos, pNewMenu);

    pNewMenu->m_iIndex = iPos;
    for (size_t i = iPos + 1; i < m_lstMenuItem.GetCount(); i++)
    {
        m_lstMenuItem[i]->m_iIndex++;
    }
    return TRUE;
}

BOOL SMenuBar::Insert(IXmlNode *pNode, int iPos)
{
    SMenuBarItem *pNewMenu = new SMenuBarItem(this);
    SASSERT(pNewMenu);
    InsertChild(pNewMenu);

    SXmlNode xmlBtnStyle = m_xmlStyle.root().child(XmlBtnStyle);
    if (xmlBtnStyle)
        pNewMenu->InitFromXml(&xmlBtnStyle);

    pNewMenu->InitFromXml(pNode);
    if (!pNewMenu->IsMenuLoaded())
    {
        DestroyChild(pNewMenu);
        return FALSE;
    }

    SXmlNode xmlNode(pNode);
    SStringW strText = xmlNode.first_child().value();
    int nPos = strText.ReverseFind(L'&');
    if (nPos > -1)
        pNewMenu->SetAttribute(L"accel", SStringW().Format(L"alt+%c", strText[nPos + 1]));

    if (iPos < 0 || iPos > (int)m_lstMenuItem.GetCount())
        iPos = (int)m_lstMenuItem.GetCount();
    m_lstMenuItem.InsertAt(iPos, pNewMenu);

    pNewMenu->m_iIndex = iPos;
    for (size_t i = iPos + 1; i < m_lstMenuItem.GetCount(); i++)
    {
        m_lstMenuItem[i]->m_iIndex++;
    }
    return TRUE;
}

SMenu *SMenuBar::GetMenu(DWORD dwPos)
{
    if (dwPos >= m_lstMenuItem.GetCount())
        return NULL;
    return m_lstMenuItem[dwPos]->GetMenu();
}

SMenuEx *SMenuBar::GetMenuEx(DWORD dwPos)
{
    if (dwPos >= m_lstMenuItem.GetCount())
        return NULL;
    return m_lstMenuItem[dwPos]->GetMenuEx();
}
int SMenuBar::HitTest(CPoint pt)
{
    for (size_t i = 0; i < m_lstMenuItem.GetCount(); i++)
    {
        SMenuBarItem *pItem = m_lstMenuItem[i];
        CRect rcItem = pItem->GetClientRect();
        if (rcItem.PtInRect(pt))
            return (int)i;
    }
    return -1;
}
SMenuBarItem *SMenuBar::GetMenuItem(DWORD dwPos)
{
    if (dwPos >= m_lstMenuItem.GetCount())
        return NULL;
    return m_lstMenuItem[dwPos];
}

BOOL SMenuBar::CreateChildren(SXmlNode xmlNode)
{
    SXmlNode xmlBtnStyle = xmlNode.child(XmlBtnStyle);
    if (xmlBtnStyle)
    {
        m_xmlStyle.root().append_copy(xmlBtnStyle);
    }

    SXmlNode xmlTMenus = xmlNode.child(XmlMenus);
    if (xmlTMenus)
    {
        for (SXmlNode xmlChild = xmlTMenus.first_child(); xmlChild; xmlChild = xmlChild.next_sibling())
        {
            if (_wcsicmp(xmlChild.name(), SMenuBarItem::GetClassName()) != 0)
                continue;
            Insert(&xmlChild);
        }
    }

    return TRUE;
}

LRESULT SMenuBar::MenuSwitch(int code, WPARAM wParam, LPARAM lParam)
{
    if (code == MSGF_MENU)
    {
        SMenuBar *pMenuBar = SMenuBar::GetMenuBar();
        // 防御：hook 存活期可能超过 menubar 实例（跨实例/销毁场景），无有效实例时直接放行
        if (!pMenuBar || !::IsWindow(pMenuBar->m_hWnd))
            return CallNextHookEx(SMenuBar::GetMsgHook(), code, wParam, lParam);
        MSG msg = *(MSG *)lParam;
        int nMsg = msg.message;
        switch (nMsg)
        {
        case WM_MOUSEMOVE:
        {
            CPoint pt(GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam));
            if (pMenuBar->m_ptMouse != pt && pMenuBar->m_iNowMenu != -1)
            {
                pMenuBar->m_ptMouse = pt;
                ::MapWindowPoints(msg.hwnd, pMenuBar->m_hWnd, &pt, 1);
                int nIndex = pMenuBar->HitTest(pt);
                if (nIndex != -1)
                {
                    SMenuBarItem *menuItem = pMenuBar->GetMenuItem(nIndex);
                    if (menuItem && pMenuBar->m_iNowMenu != nIndex)
                    {
                        pMenuBar->m_pNowMenu = menuItem;
                        pMenuBar->m_iNowMenu = nIndex;
                        ::PostMessage(msg.hwnd, WM_CANCELMODE, 0, 0); // quit current popup menu.
                        // kill all timer now.
                        for (size_t i = 0; i < pMenuBar->m_lstMenuItem.GetCount(); i++)
                        {
                            pMenuBar->m_lstMenuItem[i]->KillTimer(TIMER_POP);
                        }
                        menuItem->SetTimer(TIMER_POP, 10); // delay popup new menu.
                        return TRUE;
                    }
                }
            }
            break;
        }
        case WM_KEYDOWN:
        {
            TCHAR vKey = (TCHAR)msg.wParam;
            if (pMenuBar->m_iNowMenu == -1)
                break;
            if (vKey != VK_LEFT && vKey != VK_RIGHT)
                break;
            SMenuBarItem *pNowMenu = pMenuBar->m_pNowMenu;
            if (!pNowMenu)
                break;
            int selItem = -1;
            HWND hSubMenuWnd = 0;
            if (!pNowMenu->IsUseMenuEx())
            {
                SMenu *pMenu = pNowMenu->GetMenu();
                if (pMenu && pMenu->GetHMenu())
                {
                    HMENU hMenu = pMenu->GetHMenu();
                    int nMenuItemCount = GetMenuItemCount(hMenu);
                    for (int i = 0; i < nMenuItemCount; i++)
                    {
                        MENUITEMINFO mii = { 0 };
                        mii.cbSize = sizeof(MENUITEMINFO);
                        mii.fMask = MIIM_STATE | MIIM_SUBMENU;
                        GetMenuItemInfo(hMenu, i, TRUE, &mii);
                        if (mii.fState & MF_HILITE)
                        {
                            selItem = i;
                            hSubMenuWnd = (HWND)mii.hSubMenu;
                            break;
                        }
                    }
                }
            }
            else
            {
                SMenuEx *pMenuEx = pNowMenu->GetMenuEx();
                if (pMenuEx)
                {
                    for (int i = 0; i < pMenuEx->GetMenuItemCount(); i++)
                    {
                        SMenuExItem *pItem = pMenuEx->GetMenuItem(i, FALSE);
                        if (pItem && (pItem->GetState() & WndState_Hover))
                        {
                            selItem = i;
                            if (pItem->GetSubMenu())
                            {
                                IHostWnd *pSubMenuHost = pItem->GetSubMenu()->GetHostWnd();
                                hSubMenuWnd = pSubMenuHost ? pSubMenuHost->GetHwnd() : NULL;
                            }
                            else
                                hSubMenuWnd = NULL;
                            break;
                        }
                    }
                }
            }
            if (selItem != -1 && hSubMenuWnd)
            {
                BOOL isMenuExpended = IsWindowVisible(hSubMenuWnd);
                if (isMenuExpended && vKey == VK_LEFT)
                {
                    return FALSE;
                }
                if (!isMenuExpended && vKey == VK_RIGHT)
                {
                    return FALSE;
                }
            }
            if (vKey == VK_LEFT)
            {
                int nRevIndex = pMenuBar->m_iNowMenu - 1;
                if (nRevIndex < 0)
                    nRevIndex = (int)pMenuBar->m_lstMenuItem.GetCount() - 1;
                SMenuBarItem *menuItem = pMenuBar->m_lstMenuItem[nRevIndex];
                if (menuItem)
                {
                    pMenuBar->m_pNowMenu = menuItem;
                    pMenuBar->m_iNowMenu = nRevIndex;
                    ::PostMessage(pMenuBar->m_hWnd, WM_KEYDOWN, VK_ESCAPE, 0);
                    ::PostMessage(msg.hwnd, WM_CANCELMODE, 0, 0);
                    menuItem->SetTimer(TIMER_POP, 10);
                    return TRUE;
                }
            }
            else if (vKey == VK_RIGHT)
            {
                int nNextIndex = pMenuBar->m_iNowMenu + 1;
                if (nNextIndex >= (int)pMenuBar->m_lstMenuItem.GetCount())
                    nNextIndex = 0;
                SMenuBarItem *menuItem = pMenuBar->GetMenuItem(nNextIndex);
                if (menuItem)
                {
                    pMenuBar->m_pNowMenu = menuItem;
                    pMenuBar->m_iNowMenu = nNextIndex;
                    ::PostMessage(pMenuBar->m_hWnd, WM_KEYDOWN, VK_ESCAPE, 0);
                    ::PostMessage(msg.hwnd, WM_CANCELMODE, 0, 0);
                    menuItem->SetTimer(TIMER_POP, 10);
                    return TRUE;
                }
            }
        }
        }
    }
    return CallNextHookEx(SMenuBar::GetMsgHook(), code, wParam, lParam);
}

SNSEND