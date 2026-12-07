#pragma once

#include "WxViewModel.h"
#include "WxSessionAdapter.h"
#include "WxMessageAdapter.h"
#include "WxContactAdapter.h"
#include "WxFavoriteAdapter.h"
#include "WxEmojiMenuAdapter.h"
#include <helper/SDpiHelper.hpp>
#include <helper/SMenuEx.h>

// The only window in the demo. It composes reusable adapters and translates
// SOUI events into view-model commands; all UI state comes from the view model.
// SDpiHandler matches uieditor/fundholdings: WM_INITDIALOG scales the host to
// GetWindowScale(), and WM_DPICHANGED keeps it in sync when DPI changes.
class MainWindow
    : public SHostWnd
    , public SDpiHandler<MainWindow>
    , public IWxViewModelListener
    , public WxSessionAdapter::IListener
    , public WxContactAdapter::IListener
    , public WxFavoriteAdapter::IListener
    , public WxEmojiMenuAdapter::IListener
{
public:
    MainWindow();
    ~MainWindow();

    // Test/demo shortcut: start on a specific tab (e.g. --settings) so the UI
    // can be checked without clicking through the rail.
    void SetInitialPage(int page) { m_initialPage = page; }
    // Demo shortcut: pop the emoji menu right after startup.
    void SetInitialEmoji(bool bOpen) { m_initialEmoji = bOpen; }
    // UI check hook: build the emoji menu, pick two emoji through the same
    // listener a real tile click uses, and send them. --emoji-test prints the
    // tile count so the SMenuEx resource path is covered without mouse events.
    void SetEmojiSmokeTest(bool bRun) { m_emojiSmokeTest = bRun; }
    // UI check hook: fire the caption's close button exactly like a click does,
    // so --close-test can verify the window really goes away.
    void SetCloseSmokeTest(bool bRun) { m_closeSmokeTest = bRun; }
    // Demo shortcut: --msgbox pops a 3-button box right after startup so the
    // custom template (uires/xml/msgbox.xml) can be checked page by page.
    // 0 = off, 1 = MB_OK, 2 = MB_YESNO|MB_ICONQUESTION,
    // 3 = MB_ABORTRETRYIGNORE|MB_ICONWARNING (1/2/3-button pages of the template)
    void SetOpenMsgBox(int nType) { m_msgBoxType = nType; }
    // UI check hook: --hover-test forces the search-row buttons into the
    // hover / pushdown state. Synthetic mouse events are blocked by macOS
    // accessibility permissions, so this drives ModifyState directly -- the
    // same entry point SImageButton uses on WM_MOUSEMOVE.
    void SetHoverTest(bool bRun) { m_hoverTest = bRun; }

    BOOL OnInitDialog(HWND wndFocus, LPARAM lInitParam);
    void OnClose();
    void OnMinimize();
    void OnMaximize();
    void OnRestore();
    void OnSize(UINT nType, CSize size);
    // System DPI changed (SDpiHandler already applied the new scale): push it
    // to the adapters that measure rows manually, then rebuild the lists.
    virtual void OnScaleChanged(int nScale);

    void OnNavChat();
    void OnNavContacts();
    void OnNavFavorites();
    void OnNavSettings();
    void OnAddClick();
    void OnAddContactClick();
    void OnChatMoreClick();
    void OnContactChatClick();
    void OnSendClick();

    bool OnSessionSearchChanged(EventArgs *e);
    bool OnContactSearchChanged(EventArgs *e);
    bool OnFavoriteSearchChanged(EventArgs *e);
    bool OnToolbarCmd(EventArgs *e);
    bool OnNotifyChanged(EventArgs *e);
    bool OnComposerKeyDown(EventArgs *e);
    // WM_INITMENUPOPUP is how SMenuEx tells the owner that its popup content is
    // about to be shown; that is where the emoji tileview gets its adapter
    // (same hook the old demo used for CEmotionTileViewAdapter).
    void OnInitEmojiMenu(HMENU hMenu, UINT nIndex, BOOL bSysMenu);
    void OnTimer(UINT_PTR id);

    // IWxViewModelListener
    virtual void OnSessionListChanged();
    virtual void OnCurrentSessionChanged();
    virtual void OnMessageListChanged();
    virtual void OnContactListChanged();
    virtual void OnContactSelectionChanged();
    virtual void OnFavoriteListChanged();
    virtual void OnFavoriteSelectionChanged();
    virtual void OnPageChanged(int page);

    // Adapter listeners
    virtual void OnSessionSelected(int pos);
    virtual void OnContactSelected(int group, int item);
    virtual void OnFavoriteSelected(int pos);

    // WxEmojiMenuAdapter::IListener
    virtual void OnEmojiMenuPicked(int index);

protected:
    EVENT_MAP_BEGIN()
        EVENT_NAME_COMMAND(L"btn_close", OnClose)
        EVENT_NAME_COMMAND(L"btn_min", OnMinimize)
        EVENT_NAME_COMMAND(L"btn_max", OnMaximize)
        EVENT_NAME_COMMAND(L"btn_restore", OnRestore)

        EVENT_NAME_COMMAND(L"nav_chat", OnNavChat)
        EVENT_NAME_COMMAND(L"nav_contacts", OnNavContacts)
        EVENT_NAME_COMMAND(L"nav_favorites", OnNavFavorites)
        EVENT_NAME_COMMAND(L"nav_settings", OnNavSettings)
        EVENT_NAME_COMMAND(L"btn_add", OnAddClick)
        EVENT_NAME_COMMAND(L"btn_add_contact", OnAddContactClick)
        EVENT_NAME_COMMAND(L"btn_chat_more", OnChatMoreClick)
        EVENT_NAME_COMMAND(L"btn_chat_contact", OnContactChatClick)
        EVENT_NAME_COMMAND(L"btn_send", OnSendClick)

        EVENT_NAME_HANDLER(L"edit_session_search", EventRENotify::EventID, OnSessionSearchChanged)
        EVENT_NAME_HANDLER(L"edit_contact_search", EventRENotify::EventID, OnContactSearchChanged)
        EVENT_NAME_HANDLER(L"edit_favorite_search", EventRENotify::EventID, OnFavoriteSearchChanged)

        EVENT_NAME_HANDLER(L"tb_emoji", EventCmd::EventID, OnToolbarCmd)
        EVENT_NAME_HANDLER(L"tb_image", EventCmd::EventID, OnToolbarCmd)
        EVENT_NAME_HANDLER(L"tb_file", EventCmd::EventID, OnToolbarCmd)
        EVENT_NAME_HANDLER(L"tb_capture", EventCmd::EventID, OnToolbarCmd)
        EVENT_NAME_HANDLER(L"tb_history", EventCmd::EventID, OnToolbarCmd)
        EVENT_NAME_HANDLER(L"tb_voice", EventCmd::EventID, OnToolbarCmd)
        EVENT_NAME_HANDLER(L"tb_video", EventCmd::EventID, OnToolbarCmd)

        EVENT_NAME_HANDLER(L"setting_notify", EventCmd::EventID, OnNotifyChanged)
        // Enter sends, Shift+Enter inserts a newline (the rich edit keeps
        // wantReturn so the default handler still owns Shift+Enter).
        EVENT_NAME_HANDLER(L"edit_message", EventKeyDown::EventID, OnComposerKeyDown)
    EVENT_MAP_END2(SHostWnd)

    BEGIN_MSG_MAP_EX(MainWindow)
        // Must run before MSG_WM_INITDIALOG: SDpiHandler scales the host window
        // to the current DPI before our initialization reads control geometry.
        CHAIN_MSG_MAP(SDpiHandler<MainWindow>)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        MSG_WM_SIZE(OnSize)
        MSG_WM_INITMENUPOPUP(OnInitEmojiMenu)
        MSG_WM_TIMER(OnTimer)
        CHAIN_MSG_MAP(SHostWnd)
        REFLECT_NOTIFICATIONS_EX()
    END_MSG_MAP()

private:
    void SyncTabs();
    void UpdateNavStates();
    void UpdateSessionHeader();
    void UpdateContactDetail();
    void UpdateFavoriteDetail();
    void UpdateSettings();
    void UpdateEmptyStates();
    // Pops the SMenuEx emoji menu above the composer's emoji button. The call
    // blocks inside the menu's own message loop until the user picks or clicks
    // outside, exactly like the old demo's TrackPopupMenu usage.
    void ShowEmojiMenu();
    void FillEmojiMenu(SMenuEx *pMenu);
    void RunEmojiSmokeTest();
    void InsertEmoji(int index);

private:
    WxViewModel m_vm;
    WxSessionAdapter *m_pSessionAdapter;
    WxMessageAdapter *m_pMessageAdapter;
    WxContactAdapter *m_pContactAdapter;
    WxFavoriteAdapter *m_pFavoriteAdapter;

    SListView *m_pSessions;
    SListView *m_pMessages;
    SListView *m_pContacts;
    SListView *m_pFavorites;
    STabCtrl *m_pTabSide;
    STabCtrl *m_pTabContent;
    SEdit *m_pComposer;
    // Owns the adapter handed to the popup menu's tileview. The menu itself is
    // a stack object in ShowEmojiMenu, so the adapter is released per popup.
    SAutoRefPtr<WxEmojiMenuAdapter> m_pEmojiAdapter;
    SMenuEx *m_pEmojiMenuHost;
    bool m_bNotifyEnabled;
    bool m_initialEmoji;
    bool m_emojiSmokeTest;
    bool m_closeSmokeTest;
    int m_msgBoxType;
    bool m_hoverTest;
    int m_initialPage;
};
