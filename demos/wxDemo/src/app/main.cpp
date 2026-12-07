#include "stdafx.h"
#include "WxApp.h"
#include "MainWindow.h"
#include "WxViewModel.h"
#include "WxEmoji.h"
#include <string.h>
#include <stdlib.h>
#include <wchar.h>

// Demo shortcut: --settings opens the settings tab directly (useful for UI
// checks without clicking the rail). The UI scale always follows the system
// DPI, so there is no scale switch here.
static int g_initialPage = WxViewModel::PageChat;
// Demo shortcut: --emoji pops the SMenuEx emoji menu right after startup.
static bool g_openEmoji = false;
// UI check hook: --emoji-test builds the emoji menu, reports its item count and
// sends two emoji through the same listener a tile click uses.
static bool g_emojiSmokeTest = false;
// UI check hook: --close-test clicks the close button after startup.
static bool g_closeSmokeTest = false;
// Demo shortcut: --msgbox pops a 3-button box right after startup, so the
// custom template (uires/xml/msgbox.xml) can be checked without clicking.
// 0 = off, 1/2/3 = MB_OK / MB_YESNO / ABORTRETRYIGNORE (template pages 0/1/2)
static int g_msgBoxType = 0;
// UI check hook: --hover-test forces btn_add / btn_add_contact into hover and
// pushdown so the 3-state skins can be screenshotted without mouse events.
static bool g_hoverTest = false;

// Headless smoke check for the model/view-model layer. Run with --self-test.
static int RunSelfTest()
{
    WxViewModel vm;
    if (vm.GetSessionCount() != 8)
        return 1;
    if (!vm.GetCurrentSession() || vm.GetCurrentSession()->name != L"张伟")
        return 2;

    const WxSession *second = vm.GetSessionAt(1);
    int unreadBefore = second ? second->unread : 0;
    vm.SelectSession(1);
    if (unreadBefore == 0 || !vm.GetCurrentSession() || vm.GetCurrentSession()->unread != 0)
        return 3;

    int messagesBefore = vm.GetMessageCount();
    vm.SendMessage(L"自动化测试消息");
    if (vm.GetMessageCount() != messagesBefore + 1)
        return 4;

    vm.SetSessionSearch(L"李娜");
    if (vm.GetSessionCount() != 1 || !vm.GetSessionAt(0) || vm.GetSessionAt(0)->name != L"李娜")
        return 5;
    vm.SetSessionSearch(L"");

    if (vm.GetContactGroupCount() != 3)
        return 6;
    vm.SelectContact(2, 0);
    if (!vm.GetSelectedContact() || vm.GetSelectedContact()->name != L"张伟")
        return 7;

    if (vm.GetFavoriteCount() != 6)
        return 8;
    vm.SelectFavorite(2);
    if (!vm.GetSelectedFavorite() || vm.GetSelectedFavorite()->title != L"设计与实现协作规范")
        return 9;

    vm.SetPage(WxViewModel::PageSettings);
    if (vm.GetPage() != WxViewModel::PageSettings)
        return 10;

    // Emoji plumbing: codes must round-trip through the view model, and the
    // adapter only treats a pure-emoji message as sprite frames.
    int indices[4] = {-1, -1, -1, -1};
    const wchar_t *two = L"[微笑][太阳]";
    if (WxParseEmojiOnly(two, (int)wcslen(two), indices, 4) != 2 || indices[1] != 22)
        return 11;
    const wchar_t *mixed = L"[微笑] 你好";
    if (WxParseEmojiOnly(mixed, (int)wcslen(mixed), indices, 4) != 0)
        return 12;
    vm.SetPage(WxViewModel::PageChat);
    vm.SendMessage(WxEmojiCode(0));
    if (vm.GetMessageCount() == 0 || vm.GetMessageAt(vm.GetMessageCount() - 1)->text != L"[微笑]")
        return 13;

    printf("wxDemo self-test: OK (sessions=%d, messages=%d, contacts=%d, favorites=%d)\n",
           vm.GetSessionCount(), vm.GetMessageCount(), vm.GetContactGroupCount(), vm.GetFavoriteCount());
    return 0;
}

int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE, LPTSTR lpstrCmdLine, int)
{
    if (lpstrCmdLine && _tcsstr(lpstrCmdLine, _T("--self-test")))
        return RunSelfTest();
    if (lpstrCmdLine && _tcsstr(lpstrCmdLine, _T("--settings")))
        g_initialPage = WxViewModel::PageSettings;
    if (lpstrCmdLine && _tcsstr(lpstrCmdLine, _T("--emoji")))
        g_openEmoji = true;
    if (lpstrCmdLine && _tcsstr(lpstrCmdLine, _T("--emoji-test")))
        g_emojiSmokeTest = true;
    if (lpstrCmdLine && _tcsstr(lpstrCmdLine, _T("--close-test")))
        g_closeSmokeTest = true;
    if (lpstrCmdLine && _tcsstr(lpstrCmdLine, _T("--msgbox")))
        g_msgBoxType = 3;
    if (lpstrCmdLine && _tcsstr(lpstrCmdLine, _T("--msgbox-ok")))
        g_msgBoxType = 1;
    if (lpstrCmdLine && _tcsstr(lpstrCmdLine, _T("--msgbox-yesno")))
        g_msgBoxType = 2;
    if (lpstrCmdLine && _tcsstr(lpstrCmdLine, _T("--hover-test")))
        g_hoverTest = true;

    HRESULT hRes = OleInitialize(NULL);
    SASSERT(SUCCEEDED(hRes));
    int nRet = 0;
    {
        WxApp app;
        if (app.Init(hInstance) && app.LoadResources())
        {
            MainWindow wnd;
            wnd.SetInitialPage(g_initialPage);
            wnd.SetInitialEmoji(g_openEmoji);
            wnd.SetEmojiSmokeTest(g_emojiSmokeTest);
            wnd.SetCloseSmokeTest(g_closeSmokeTest);
            wnd.SetOpenMsgBox(g_msgBoxType);
            wnd.SetHoverTest(g_hoverTest);
            // WS_POPUP keeps the window borderless (our <caption> is the title
            // bar); the frame/maximize bits only enable edge resizing and
            // double-click-to-maximize in SCaption.
            wnd.Create(GetActiveWindow(), WS_POPUP | WS_THICKFRAME | WS_MAXIMIZEBOX, 0ul);
            wnd.SendMessage(WM_INITDIALOG);
            wnd.CenterWindow(wnd.m_hWnd);
            wnd.ShowWindow(SW_SHOWNORMAL);
            nRet = app.GetApp()->Run(wnd.m_hWnd);
        }
        else
        {
            SMessageBox(0, _T("SOUI 初始化或资源加载失败"), _T("错误"), MB_OK | MB_ICONERROR);
        }
    }
    OleUninitialize();
    return nRet;
}

#if !defined(_WIN32) || defined(__MINGW32__)
int main(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "--self-test") == 0)
            return RunSelfTest();
        if (strcmp(argv[i], "--settings") == 0)
            g_initialPage = WxViewModel::PageSettings;
        if (strcmp(argv[i], "--emoji") == 0)
            g_openEmoji = true;
        if (strcmp(argv[i], "--emoji-test") == 0)
            g_emojiSmokeTest = true;
        if (strcmp(argv[i], "--close-test") == 0)
            g_closeSmokeTest = true;
        if (strcmp(argv[i], "--msgbox") == 0)
            g_msgBoxType = 3;
        if (strcmp(argv[i], "--msgbox-ok") == 0)
            g_msgBoxType = 1;
        if (strcmp(argv[i], "--msgbox-yesno") == 0)
            g_msgBoxType = 2;
        if (strcmp(argv[i], "--hover-test") == 0)
            g_hoverTest = true;
    }
    HINSTANCE hInst = GetModuleHandle(NULL);
    return _tWinMain(hInst, 0, NULL, SW_SHOWNORMAL);
}
#endif
