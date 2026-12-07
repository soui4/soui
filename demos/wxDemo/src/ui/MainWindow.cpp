#include "stdafx.h"
#include "MainWindow.h"
#include "WxEmoji.h"

static SStringW ToW(const SStringT &text)
{
#ifdef UNICODE
    return SStringW(text.c_str());
#else
    return S_CA2W(text);
#endif
}

static SStringT ToT(const SStringW &text)
{
#ifdef UNICODE
    return SStringT(text.c_str());
#else
    return S_CW2T(text);
#endif
}

#if defined(__APPLE__)
static const TCHAR *kPlatformName = _T("macOS");
#elif defined(__linux__)
static const TCHAR *kPlatformName = _T("Linux");
#else
static const TCHAR *kPlatformName = _T("Windows");
#endif

MainWindow::MainWindow()
    : SHostWnd(_T("LAYOUT:LAYOUT_MAIN"))
    , m_pSessionAdapter(NULL)
    , m_pMessageAdapter(NULL)
    , m_pContactAdapter(NULL)
    , m_pFavoriteAdapter(NULL)
    , m_pSessions(NULL)
    , m_pMessages(NULL)
    , m_pContacts(NULL)
    , m_pFavorites(NULL)
    , m_pTabSide(NULL)
    , m_pTabContent(NULL)
    , m_pComposer(NULL)
    , m_pEmojiMenuHost(NULL)
    , m_bNotifyEnabled(true)
    , m_initialEmoji(false)
    , m_emojiSmokeTest(false)
    , m_closeSmokeTest(false)
    , m_msgBoxType(0)
    , m_hoverTest(false)
    , m_initialPage(WxViewModel::PageChat)
{
}

MainWindow::~MainWindow()
{
    m_vm.RemoveListener(this);
}

BOOL MainWindow::OnInitDialog(HWND wndFocus, LPARAM lInitParam)
{
    m_pSessions = FindChildByName2<SListView>(L"lv_sessions");
    m_pMessages = FindChildByName2<SListView>(L"lv_messages");
    m_pContacts = FindChildByName2<SListView>(L"lv_contacts");
    m_pFavorites = FindChildByName2<SListView>(L"lv_favorites");
    m_pTabSide = FindChildByName2<STabCtrl>(L"tab_side");
    m_pTabContent = FindChildByName2<STabCtrl>(L"tab_content");
    m_pComposer = FindChildByName2<SEdit>(L"edit_message");

    m_pSessionAdapter = new WxSessionAdapter(&m_vm, this);
    m_pSessions->SetAdapter(m_pSessionAdapter);
    m_pSessionAdapter->Release();

    m_pMessageAdapter = new WxMessageAdapter(&m_vm);
    m_pMessageAdapter->SetScale(GetRoot() ? GetRoot()->GetScale() : 100);
    m_pMessages->SetAdapter(m_pMessageAdapter);
    m_pMessageAdapter->Release();

    m_pContactAdapter = new WxContactAdapter(&m_vm, this);
    m_pContactAdapter->SetScale(GetRoot() ? GetRoot()->GetScale() : 100);
    m_pContacts->SetAdapter(m_pContactAdapter);
    m_pContactAdapter->Release();

    m_pFavoriteAdapter = new WxFavoriteAdapter(&m_vm, this);
    m_pFavorites->SetAdapter(m_pFavoriteAdapter);
    m_pFavoriteAdapter->Release();

    m_vm.AddListener(this);
    if (m_initialPage >= WxViewModel::PageChat && m_initialPage <= WxViewModel::PageSettings)
        m_vm.SetPage(m_initialPage);
    SyncTabs();
    UpdateNavStates();
    UpdateSessionHeader();
    UpdateContactDetail();
    UpdateFavoriteDetail();
    UpdateSettings();
    UpdateEmptyStates();
    if (m_initialEmoji)
    {
        // The menu is a popup window that needs the main window laid out and
        // visible first, so open it one turn later instead of inside
        // OnInitDialog (where TrackPopupMenu would block window creation).
        SetTimer(1, 350);
    }
    if (m_emojiSmokeTest)
        RunEmojiSmokeTest();
    if (m_closeSmokeTest)
        SetTimer(3, 700);
    if (m_msgBoxType)
    {
        // Same reason as the emoji menu: the message box is its own popup host
        // and SMessageBox runs a nested loop, so open it one turn after the
        // main window is laid out and visible.
        SetTimer(4, 700);
    }
    if (m_hoverTest)
        SetTimer(5, 900);
    return TRUE;
}

void MainWindow::SyncTabs()
{
    int page = m_vm.GetPage();
    if (m_pTabSide)
        m_pTabSide->SetCurSel(page);
    if (m_pTabContent)
        m_pTabContent->SetCurSel(page);
}

void MainWindow::UpdateNavStates()
{
    int page = m_vm.GetPage();
    SWindow *pChat = FindChildByName(L"nav_chat");
    SWindow *pContacts = FindChildByName(L"nav_contacts");
    SWindow *pFavorites = FindChildByName(L"nav_favorites");
    SWindow *pSettings = FindChildByName(L"nav_settings");
    if (pChat)
        pChat->SetCheck(page == WxViewModel::PageChat);
    if (pContacts)
        pContacts->SetCheck(page == WxViewModel::PageContacts);
    if (pFavorites)
        pFavorites->SetCheck(page == WxViewModel::PageFavorites);
    if (pSettings)
        pSettings->SetCheck(page == WxViewModel::PageSettings);
}

void MainWindow::UpdateSessionHeader()
{
    SStatic *pTitle = FindChildByName2<SStatic>(L"chat_title");
    SStatic *pSubtitle = FindChildByName2<SStatic>(L"chat_subtitle");
    const WxSession *session = m_vm.GetCurrentSession();
    if (pTitle)
        pTitle->SetWindowText(session ? ToT(session->name) : _T("微信"));
    if (pSubtitle)
        pSubtitle->SetWindowText(session ? _T("SOUI4 · 会话演示") : _T("SOUI4 · 微信界面演示"));
}

void MainWindow::UpdateContactDetail()
{
    SImageWnd *pAvatar = FindChildByName2<SImageWnd>(L"contact_avatar");
    SStatic *pInitial = FindChildByName2<SStatic>(L"contact_avatar_text");
    SStatic *pName = FindChildByName2<SStatic>(L"contact_name");
    SStatic *pWxid = FindChildByName2<SStatic>(L"contact_wxid");
    SStatic *pRegion = FindChildByName2<SStatic>(L"contact_region");
    SStatic *pSign = FindChildByName2<SStatic>(L"contact_signature");
    SWindow *pHint = FindChildByName(L"contact_hint");
    const WxContact *contact = m_vm.GetSelectedContact();

    if (pHint)
        pHint->SetVisible(contact == NULL);

    if (pAvatar)
        pAvatar->SetIcon(contact ? contact->avatarIndex % 8 : 0);
    if (pInitial)
        pInitial->SetWindowText(contact ? ToT(contact->name.Left(1)) : _T("?"));
    if (pName)
        pName->SetWindowText(contact ? ToT(contact->name) : _T("通讯录"));
    if (pWxid)
        pWxid->SetWindowText(contact ? ToT(SStringW(L"微信号：") + contact->wxid) : _T("在左侧选择联系人查看详情"));
    if (pRegion)
        pRegion->SetWindowText(contact ? ToT(contact->region) : _T(""));
    if (pSign)
        pSign->SetWindowText(contact ? ToT(contact->signature) : _T(""));
}

void MainWindow::UpdateFavoriteDetail()
{
    SWindow *pEmpty = FindChildByName(L"favorite_empty");
    SWindow *pDetail = FindChildByName(L"favorite_detail");
    const WxFavorite *fav = m_vm.GetSelectedFavorite();
    if (pEmpty)
        pEmpty->SetAttribute(L"show", fav ? L"0" : L"1");
    if (pDetail)
        pDetail->SetAttribute(L"show", fav ? L"1" : L"0");
    if (!fav)
        return;

    SImageWnd *pIcon = FindChildByName2<SImageWnd>(L"favorite_icon");
    SStatic *pTitle = FindChildByName2<SStatic>(L"favorite_title");
    SStatic *pMeta = FindChildByName2<SStatic>(L"favorite_meta");
    SStatic *pSummary = FindChildByName2<SStatic>(L"favorite_summary");
    if (pIcon)
        pIcon->SetIcon(fav->iconIndex % 6);
    if (pTitle)
        pTitle->SetWindowText(ToT(fav->title));
    if (pMeta)
        pMeta->SetWindowText(ToT(fav->source + L"  |  " + fav->time));
    if (pSummary)
        pSummary->SetWindowText(ToT(fav->summary));
}

void MainWindow::UpdateSettings()
{
    // Scale comes from the system DPI only (SDpiHandler applied it in
    // WM_INITDIALOG / WM_DPICHANGED); the settings page just reports it.
    int nScale = GetRoot() ? GetRoot()->GetScale() : 100;
    HDC hdc = GetDC();
    int nDpi = GetDeviceCaps(hdc, LOGPIXELSX);
    ReleaseDC(hdc);

    SStatic *pValue = FindChildByName2<SStatic>(L"setting_scale_value");
    if (pValue)
    {
        SStringT value;
        value.Format(_T("跟随系统 · %d%%"), nScale);
        pValue->SetWindowText(value);
    }

    SStatic *pNote = FindChildByName2<SStatic>(L"setting_scale_note");
    if (pNote)
    {
        SStringT note;
        note.Format(_T("系统 DPI %d · 布局单位 dp"), nDpi);
        pNote->SetWindowText(note);
    }

    SWindow *pNotify = FindChildByName(L"setting_notify");
    if (pNotify)
        pNotify->SetCheck(m_bNotifyEnabled);

    SStatic *pInfo = FindChildByName2<SStatic>(L"setting_info");
    if (pInfo)
    {
        SStringT info;
        info.Format(_T("wxDemo 1.0（SOUI4 · %s）\n界面缩放 %d%%，DPI %d，布局以 dp 为单位按系统倍率换算像素。\n")
                    _T("当前数据：会话 %d · 消息 %d · 联系人分组 %d · 收藏 %d\n")
                    _T("输入框支持 Enter 发送、Shift+Enter 换行；消息通知%s。"),
                    kPlatformName, nScale, nDpi, m_vm.GetSessionCount(), m_vm.GetMessageCount(),
                    m_vm.GetContactGroupCount(), m_vm.GetFavoriteCount(),
                    m_bNotifyEnabled ? _T("已开启") : _T("已关闭"));
        pInfo->SetWindowText(info);
    }
}

// Empty-state hints: search filters can leave a list with zero rows, which
// otherwise looks like a rendering bug.
void MainWindow::UpdateEmptyStates()
{
    struct EmptyHint
    {
        const wchar_t *listName;
        const wchar_t *hintName;
        int count;
    };
    const EmptyHint hints[] = {
        { L"lv_sessions", L"session_empty", m_vm.GetSessionCount() },
        { L"lv_contacts", L"contact_empty", m_vm.GetContactGroupCount() },
        { L"lv_favorites", L"favorite_list_empty", m_vm.GetFavoriteCount() },
    };
    for (int i = 0; i < ARRAYSIZE(hints); ++i)
    {
        SWindow *pHint = FindChildByName(hints[i].hintName);
        if (pHint)
            pHint->SetVisible(hints[i].count == 0);
    }
}

void MainWindow::ShowEmojiMenu()
{
    SWindow *pBtn = FindChildByName(L"tb_emoji");
    if (!pBtn)
        return;

    // Anchor the popup to the emoji button: GetWindowRect is host-client space,
    // ClientToScreen2 turns it into the screen coordinates TrackPopupMenu wants.
    CRect rcBtn = pBtn->GetWindowRect();
    ClientToScreen2(&rcBtn);

    SMenuEx menu;
    if (!menu.LoadMenuU8("smenuex:emoji"))
    {
        printf("wxDemo emoji menu: load smenuex:emoji FAILED\n");
        return;
    }

    m_pEmojiMenuHost = &menu;
    // ShowMenu dispatches UM_SETSCALE only after WM_INITMENUPOPUP, i.e. after we
    // have already created the tile items -- the panels would then be laid out
    // with the old 100% geometry and get clipped at 200%. Push the scale first,
    // then fill (ShowMenu re-sends it later, which is harmless).
    menu.GetRoot()->SDispatchMessage(UM_SETSCALE, GetScale(), 0);
    FillEmojiMenu(&menu);
    // TPM_BOTTOMALIGN: y is treated as the menu's bottom edge, so the picker
    // opens upwards from the button, like the old demo.
    menu.TrackPopupMenu(TPM_BOTTOMALIGN, rcBtn.left, rcBtn.top, m_hWnd, GetScale());
    m_pEmojiMenuHost = NULL;

    // The menu owned the focus while it was up; hand it back to the composer.
    if (m_pComposer)
        m_pComposer->SetFocus();
}

void MainWindow::FillEmojiMenu(SMenuEx *pMenu)
{
    if (!pMenu)
        return;
    STileView *pTile = pMenu->FindChildByName2<STileView>(L"emoji_tile");
    if (!pTile)
    {
        printf("wxDemo emoji menu: tileview emoji_tile MISSING\n");
        return;
    }
    // ShowMenu re-sends WM_INITMENUPOPUP every time the menu pops up.
    if (pTile->GetAdapter())
        return;

    m_pEmojiAdapter.Attach(new WxEmojiMenuAdapter(this));
    pTile->SetAdapter(m_pEmojiAdapter);
    pTile->SetSel(-1);
    // SetAdapter 时菜单还没显示，列表会把这次数据变更记成 pending；等它真正
    // 显示出来后再刷一次，避免打开菜单时条目为空（旧版也是在 popup 初始化里
    // 才把适配器塞进去的）。
    if (pTile->IsVisible(TRUE))
        m_pEmojiAdapter->notifyDataSetChanged();
}

void MainWindow::OnInitEmojiMenu(HMENU hMenu, UINT nIndex, BOOL bSysMenu)
{
    // SMenuEx sends WM_INITMENUPOPUP to its owner with the SMenuEx pointer in
    // place of the HMENU. Real system menus still go through the default path.
    if (!hMenu || IsMenu(hMenu))
    {
        SetMsgHandled(FALSE);
        return;
    }
    FillEmojiMenu(reinterpret_cast<SMenuEx *>(hMenu));
}

void MainWindow::OnTimer(UINT_PTR id)
{
    if (id == 3)
    {
        KillTimer(3);
        SWindow *pClose = FindChildByName(L"btn_close");
        printf("wxDemo close-test: btn_close=%s\n", pClose ? "found" : "MISSING");
        fflush(stdout);
        if (pClose)
            pClose->FireCommand();
        return;
    }
    if (id == 4)
    {
        KillTimer(4);
        // 3-button page + warning icon: covers the widest case of the custom
        // template (btnSwitch page 2, msgicon frame 1). SMessageBox runs a
        // nested message loop, so it is opened from a timer rather than
        // inside OnInitDialog.
        // 1/2/3 分别对应模板里 btnSwitch 的三页，用来核对每种按钮数都对。
        if (m_msgBoxType == 1)
            SMessageBox(m_hWnd, _T("这是一个只有确定按钮的消息框。"), _T("操作成功"), MB_OK | MB_ICONINFORMATION);
        else if (m_msgBoxType == 2)
            SMessageBox(m_hWnd, _T("演示版本没有接入会话创建接口。\n是否清空左侧的搜索条件，回到完整会话列表？"),
                        _T("新建聊天"), MB_YESNO | MB_ICONQUESTION);
        else
            SMessageBox(m_hWnd,
                        _T("这是一条来自自定义模板的消息框。\n正文会自动换行，按钮区按类型切换 1/2/3 个按钮。"),
                        _T("删除会话"), MB_ABORTRETRYIGNORE | MB_ICONWARNING);
        return;
    }
    if (id == 5)
    {
        KillTimer(5);
        // btn_add -> hover, btn_add_contact -> pushdown: both live in the side
        // panel's search row and share the same 3-state convention.
        SWindow *pAdd = FindChildByName(L"btn_add");
        SWindow *pAddContact = FindChildByName(L"btn_add_contact");
        if (pAdd)
            pAdd->ModifyState(WndState_Hover, 0, TRUE);
        if (pAddContact)
            pAddContact->ModifyState(WndState_PushDown, 0, TRUE);
        // stdout is block-buffered when redirected; the test instance is killed
        // by pkill, so without an explicit flush the line never reaches the log.
        printf("wxDemo hover-test: btn_add=hover btn_add_contact=pushdown\n");
        fflush(stdout);
        // Second stage: switch btn_add to pushdown so all three frames can be
        // captured from one run (hover shot first, pushdown shot 1.5s later).
        SetTimer(6, 1500);
        return;
    }
    if (id == 6)
    {
        KillTimer(6);
        if (SWindow *pAdd = FindChildByName(L"btn_add"))
            pAdd->ModifyState(WndState_PushDown, WndState_Hover, TRUE);
        printf("wxDemo hover-test: btn_add=pushdown\n");
        fflush(stdout);
        return;
    }
    if (id != 1)
    {
        SetMsgHandled(FALSE);
        return;
    }
    KillTimer(1);
    ShowEmojiMenu();
}

void MainWindow::RunEmojiSmokeTest()
{
    // Covers the resource + adapter path of the picker without a real mouse:
    // build the same menu, then feed two indices through the same listener a
    // tile click calls.
    SMenuEx menu;
    if (!menu.LoadMenuU8("smenuex:emoji"))
    {
        printf("wxDemo emoji menu: load FAILED\n");
        return;
    }
    STileView *pTile = menu.FindChildByName2<STileView>(L"emoji_tile");
    if (!pTile)
    {
        printf("wxDemo emoji menu: tileview MISSING\n");
        return;
    }
    FillEmojiMenu(&menu);
    ILvAdapter *pAdapter = pTile->GetAdapter();
    int count = pAdapter ? pAdapter->getCount() : 0;
    printf("wxDemo emoji menu: items=%d\n", count);

    OnEmojiMenuPicked(0);
    OnEmojiMenuPicked(22);
    OnSendClick();
}

void MainWindow::OnEmojiMenuPicked(int index)
{
    InsertEmoji(index);
}

void MainWindow::InsertEmoji(int index)
{
    if (!m_pComposer || index < 0 || index >= kWxEmojiCount)
        return;
	m_pComposer->SetSel(-1, -1, TRUE);
    LPCWSTR pEmoj =  WxEmojiCode(index);
    m_pComposer->ReplaceSel(S_CW2T(pEmoj));
    m_pComposer->SetSel(-1, -1, FALSE);
}

// --------------------------- window commands --------------------------------

void MainWindow::OnClose()
{
    // Both the caption's close button and a WM_CLOSE from the system end up
    // here. DestroyWindow posts the quit message through the host's WM_DESTROY,
    // which is what actually ends the app run loop; sending WM_CLOSE from this
    // handler would only re-enter itself.
    DestroyWindow();
}

void MainWindow::OnMinimize()
{
    SendMessage(WM_SYSCOMMAND, SC_MINIMIZE);
}

void MainWindow::OnMaximize()
{
    SendMessage(WM_SYSCOMMAND, SC_MAXIMIZE);
}

void MainWindow::OnRestore()
{
    SendMessage(WM_SYSCOMMAND, SC_RESTORE);
}

void MainWindow::OnSize(UINT nType, CSize size)
{
    SetMsgHandled(FALSE);
    SWindow *pMax = FindChildByName(L"btn_max");
    SWindow *pRestore = FindChildByName(L"btn_restore");
    if (!pMax || !pRestore)
        return;
    if (nType == SIZE_MAXIMIZED)
    {
        pRestore->SetVisible(TRUE);
        pMax->SetVisible(FALSE);
    }
    else if (nType == SIZE_RESTORED)
    {
        pRestore->SetVisible(FALSE);
        pMax->SetVisible(TRUE);
    }
}

void MainWindow::OnScaleChanged(int nScale)
{
    if (m_pMessageAdapter)
        m_pMessageAdapter->SetScale(nScale);
    if (m_pContactAdapter)
        m_pContactAdapter->SetScale(nScale);

    // Row heights were measured with the old scale, so rebuild the lists.
    if (m_pMessageAdapter && m_pMessages)
    {
        m_pMessageAdapter->notifyDataSetChanged();
        m_pMessages->RequestRelayout();
    }
    if (m_pContactAdapter && m_pContacts)
        m_pContactAdapter->notifyDataSetChanged();
    UpdateSettings();
}

void MainWindow::OnNavChat()
{
    m_vm.SetPage(WxViewModel::PageChat);
}

void MainWindow::OnNavContacts()
{
    m_vm.SetPage(WxViewModel::PageContacts);
}

void MainWindow::OnNavFavorites()
{
    m_vm.SetPage(WxViewModel::PageFavorites);
}

void MainWindow::OnNavSettings()
{
    m_vm.SetPage(WxViewModel::PageSettings);
}

void MainWindow::OnAddClick()
{
    // 2-button page + question icon: the second template case. The action is
    // real but harmless -- it clears the session filter so the full list shows.
    INT_PTR id = SMessageBox(m_hWnd,
                             _T("演示版本没有接入会话创建接口。\n是否清空左侧的搜索条件，回到完整会话列表？"),
                             _T("新建聊天"), MB_YESNO | MB_ICONQUESTION);
    if (id != IDYES)
        return;
    // Clear the search box itself and the model filter; SetWindowText may or
    // may not emit EN_CHANGE depending on the platform backend, so drive the
    // view model explicitly instead of relying on the notification.
    if (SWindow *pEdit = FindChildByName(L"edit_session_search"))
    {
        pEdit->SetWindowText(_T(""));
        pEdit->SetFocus();
    }
    m_vm.SetSessionSearch(L"");
}

void MainWindow::OnAddContactClick()
{
    SMessageBox(m_hWnd, _T("添加朋友为演示入口；可在 WxRepository::LoadContacts 中扩展数据。"), _T("提示"), MB_OK);
}

void MainWindow::OnChatMoreClick()
{
    SMessageBox(m_hWnd, _T("聊天信息面板为后续扩展点。"), _T("提示"), MB_OK);
}

void MainWindow::OnContactChatClick()
{
    const WxContact *contact = m_vm.GetSelectedContact();
    if (!contact)
        return;
    // Map a few demo contacts back to their conversations when possible.
    for (int i = 0; i < m_vm.GetSessionCount(); ++i)
    {
        const WxSession *session = m_vm.GetSessionAt(i);
        if (session && session->name == contact->name)
        {
            m_vm.SetPage(WxViewModel::PageChat);
            m_vm.SelectSession(i);
            return;
        }
    }
    SMessageBox(m_hWnd, _T("该联系人暂无演示会话。"), _T("提示"), MB_OK);
}

void MainWindow::OnSendClick()
{
    if (!m_pComposer)
        return;
    SStringW text = ToW(m_pComposer->GetWindowText(FALSE));
    if (text.IsEmpty())
        return;
    m_vm.SendMessage(text);
    m_pComposer->SetWindowText(_T(""));
    m_pComposer->SetFocus();
}

bool MainWindow::OnSessionSearchChanged(EventArgs *e)
{
    SEdit *pEdit = sobj_cast<SEdit>(e->Sender());
    if (!pEdit)
        return false;
    m_vm.SetSessionSearch(ToW(pEdit->GetWindowText(FALSE)));
    return true;
}

bool MainWindow::OnContactSearchChanged(EventArgs *e)
{
    SEdit *pEdit = sobj_cast<SEdit>(e->Sender());
    if (!pEdit)
        return false;
    m_vm.SetContactSearch(ToW(pEdit->GetWindowText(FALSE)));
    return true;
}

bool MainWindow::OnFavoriteSearchChanged(EventArgs *e)
{
    SEdit *pEdit = sobj_cast<SEdit>(e->Sender());
    if (!pEdit)
        return false;
    m_vm.SetFavoriteSearch(ToW(pEdit->GetWindowText(FALSE)));
    return true;
}

bool MainWindow::OnToolbarCmd(EventArgs *e)
{
    SWindow *pWnd = sobj_cast<SWindow>(e->Sender());
    if (!pWnd)
        return false;
    SStringW name(pWnd->GetName());
    if (name == L"tb_emoji")
    {
        ShowEmojiMenu();
        return true;
    }

    SStringW demo;
    if (name == L"tb_image")
        demo = L"[图片] 图片资源已全部使用 SVG";
    else if (name == L"tb_file")
        demo = L"[文件] 设计方案.pdf";
    else if (name == L"tb_capture")
        demo = L"[截图] 屏幕截图演示";
    else if (name == L"tb_history")
        demo = L"[聊天记录] 历史消息演示";
    else if (name == L"tb_voice")
        demo = L"[语音] 12秒";
    else if (name == L"tb_video")
        demo = L"[视频通话] 演示";
    if (!demo.IsEmpty())
        m_vm.AppendDemoMessage(demo);
    return true;
}

// Enter sends the current composer text; Shift+Enter keeps the default rich
// edit behaviour (insert a line break) by letting the event bubble on.
bool MainWindow::OnComposerKeyDown(EventArgs *e)
{
    EventKeyDown *pKey = sobj_cast<EventKeyDown>(e);
    if (!pKey || pKey->nChar != VK_RETURN)
        return false;

    if (::GetKeyState(VK_SHIFT) & 0x8000)
    {
        e->SetBubbleUp(TRUE);
        return false;
    }

    OnSendClick();
    return true;
}

bool MainWindow::OnNotifyChanged(EventArgs *e)
{
    SWindow *pWnd = sobj_cast<SWindow>(e->Sender());
    if (!pWnd)
        return false;
    m_bNotifyEnabled = !!pWnd->IsChecked();
    UpdateSettings();
    return true;
}

// --------------------------- view model callbacks ----------------------------

void MainWindow::OnSessionListChanged()
{
    if (m_pSessionAdapter)
        m_pSessionAdapter->notifyDataSetChanged();
    UpdateEmptyStates();
}

void MainWindow::OnCurrentSessionChanged()
{
    UpdateSessionHeader();
}

void MainWindow::OnMessageListChanged()
{
    if (!m_pMessageAdapter)
        return;
    m_pMessageAdapter->notifyDataSetChanged();
    int last = m_vm.GetMessageCount() - 1;
    if (m_pMessages && last >= 0)
        m_pMessages->EnsureVisible(last);
}

void MainWindow::OnContactListChanged()
{
    if (!m_pContactAdapter)
        return;
    m_pContactAdapter->Rebuild();
    m_pContactAdapter->notifyDataSetChanged();
    UpdateEmptyStates();
}

void MainWindow::OnContactSelectionChanged()
{
    UpdateContactDetail();
}

void MainWindow::OnFavoriteListChanged()
{
    if (m_pFavoriteAdapter)
        m_pFavoriteAdapter->notifyDataSetChanged();
    UpdateEmptyStates();
}

void MainWindow::OnFavoriteSelectionChanged()
{
    UpdateFavoriteDetail();
}

void MainWindow::OnPageChanged(int page)
{
    SyncTabs();
    UpdateNavStates();
    UpdateSettings();
}

void MainWindow::OnSessionSelected(int pos)
{
    m_vm.SelectSession(pos);
}

void MainWindow::OnContactSelected(int group, int item)
{
    m_vm.SelectContact(group, item);
}

void MainWindow::OnFavoriteSelected(int pos)
{
    m_vm.SelectFavorite(pos);
}
