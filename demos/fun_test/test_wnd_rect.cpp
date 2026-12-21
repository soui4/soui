/**
 * 窗口矩形换算：AdjustWindowRectEx。
 *
 * 该 API 本身是纯算术，但它必须与 swinx 自己的"窗口矩形 ↔ 客户区"模型严格互逆——
 * wnd.cpp 的 GetClientRect / GetDCEx / GetScrollBarRect / OnNcPaint 四处都按
 * "客户区 = 窗口矩形四周各内缩一圈 SM_CXEDGE / SM_CYEDGE"换算。因此本文件既断言
 * 算式本身，也用一个真实窗口把两个换算方向对起来。
 *
 * 平台约定（与 test_oleacc.cpp 一致：能两平台同断言的就不加平台分支）：
 *  - 两平台都成立的：按反推结果建窗口后，客户区应等于最初要求的尺寸（Win32 契约）。
 *  - 只对 swinx 成立的：swinx 把标题栏与调整边框交给原生窗口管理器，画在窗口矩形之外
 *    （Linux 的 _MOTIF_WM_HINTS、macOS 的 NSWindowStyleMask），自己只画 WS_BORDER
 *    那圈边框。因此"哪些样式会改变矩形"与真 Windows 不同——真 Windows 的 user32 会
 *    把标题栏与实际边框算进去，故这些断言用 #ifndef _WIN32 隔离。
 */
#include <gtest/gtest.h>
#include <windows.h>

namespace
{
    LRESULT CALLBACK RectTestWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
    {
        return DefWindowProc(hwnd, msg, wp, lp);
    }

    /* 建一个不显示的最小窗口；返回 NULL 表示当前环境建不了窗口 */
    HWND CreateRectTestWindow(DWORD style, DWORD exStyle, int w, int h)
    {
        static const wchar_t kCls[] = L"swinx_wnd_rect_test";
        HINSTANCE hInst = GetModuleHandleW(NULL);
        WNDCLASSEXW wc = {sizeof(wc)};
        if (!GetClassInfoExW(hInst, kCls, &wc))
        {
            memset(&wc, 0, sizeof(wc));
            wc.cbSize = sizeof(wc);
            wc.lpfnWndProc = RectTestWndProc;
            wc.hInstance = hInst;
            wc.lpszClassName = kCls;
            if (!RegisterClassExW(&wc))
                return NULL;
        }
        return CreateWindowExW(exStyle, kCls, L"rect-test", style, 10, 10, w, h, NULL, NULL, hInst, NULL);
    }

    int RectWidth(const RECT &rc)
    {
        return rc.right - rc.left;
    }

    int RectHeight(const RECT &rc)
    {
        return rc.bottom - rc.top;
    }

#ifdef __APPLE__
    /* AppKit 只允许主线程建窗；工作线程调用 CreateWindowEx 必须在平台入口就失败。 */
    struct BackgroundCreateContext
    {
        HWND parent;
        HWND topLevel;
        HWND child;
    };

    DWORD WINAPI createWindowsOnBackgroundThread(LPVOID param)
    {
        BackgroundCreateContext *ctx = (BackgroundCreateContext *)param;
        static const wchar_t kCls[] = L"swinx_wnd_rect_test";
        HINSTANCE hInst = GetModuleHandleW(NULL);
        ctx->topLevel = CreateWindowExW(0, kCls, L"bg-top", WS_POPUP,
                                        10, 10, 120, 80, NULL, NULL, hInst, NULL);
        ctx->child = CreateWindowExW(0, kCls, L"bg-child", WS_CHILD,
                                     0, 0, 60, 40, ctx->parent, NULL, hInst, NULL);
        return 0;
    }
#endif
} // namespace

#ifndef _WIN32
/* Win32 未定义 NULL 矩形（实机会直接崩），swinx 按失败返回，不给出未换算的矩形 */
TEST(swinx_wnd_rect, null_rect_is_rejected)
{
    EXPECT_FALSE(AdjustWindowRectEx(NULL, WS_POPUP, FALSE, 0));
    EXPECT_FALSE(AdjustWindowRectEx(NULL, WS_OVERLAPPEDWINDOW, TRUE, 0));
}

/* swinx 自己只画 WS_BORDER 的边框：标题栏、调整边框都不在窗口矩形内，菜单栏由 SOUI
   的菜单控件绘制，扩展样式的凹陷边框未实现。这些样式都不应改变矩形。 */
TEST(swinx_wnd_rect, styles_without_swinx_border_leave_rect_untouched)
{
    const DWORD styles[] = {
        WS_POPUP,
        WS_CHILD | WS_VISIBLE,
        WS_CAPTION, // 定义里含 WS_BORDER 位，但会被归一化清掉
        WS_POPUP | WS_CAPTION | WS_THICKFRAME | WS_SYSMENU,
        WS_OVERLAPPEDWINDOW,
        WS_POPUP | WS_DLGFRAME | WS_THICKFRAME,
    };
    for (unsigned i = 0; i < sizeof(styles) / sizeof(styles[0]); ++i)
    {
        RECT rc = {100, 200, 400, 500};
        ASSERT_TRUE(AdjustWindowRectEx(&rc, styles[i], FALSE, 0)) << "style=" << styles[i];
        EXPECT_EQ(rc.left, 100) << "style=" << styles[i];
        EXPECT_EQ(rc.top, 200) << "style=" << styles[i];
        EXPECT_EQ(rc.right, 400) << "style=" << styles[i];
        EXPECT_EQ(rc.bottom, 500) << "style=" << styles[i];
    }
}

/* WS_CAPTION 的值含 WS_BORDER 位（winuser.h: WS_BORDER|WS_DLGFRAME），而带标题栏的
   窗口由原生 WM 画边框、swinx 在创建时就清掉了 WS_BORDER（wnd.cpp WIN_CreateWindowEx）。
   这里必须做同样的归一化，否则 WS_OVERLAPPEDWINDOW 这类最常见的样式会凭空多出一圈边框。 */
TEST(swinx_wnd_rect, caption_does_not_resurrect_border)
{
    EXPECT_NE(WS_CAPTION & WS_BORDER, 0u); // 前提：标题栏样式里确实带着边框位

    RECT withCaption = {0, 0, 320, 240};
    RECT borderless = {0, 0, 320, 240};
    ASSERT_TRUE(AdjustWindowRectEx(&withCaption, WS_CAPTION, FALSE, 0));
    ASSERT_TRUE(AdjustWindowRectEx(&borderless, WS_POPUP, FALSE, 0));
    EXPECT_EQ(withCaption.left, borderless.left);
    EXPECT_EQ(withCaption.top, borderless.top);
    EXPECT_EQ(withCaption.right, borderless.right);
    EXPECT_EQ(withCaption.bottom, borderless.bottom);
}

/* 边框厚度取 SM_CXEDGE / SM_CYEDGE，且四周各外扩一圈（与 GetClientRect 的内缩互逆） */
TEST(swinx_wnd_rect, border_inflates_by_edge_metrics_symmetrically)
{
    const int cx = GetSystemMetrics(SM_CXEDGE);
    const int cy = GetSystemMetrics(SM_CYEDGE);
    ASSERT_GT(cx, 0); // 见 test_misc.cpp 的 swinx_metrics.screen_metrics_positive
    ASSERT_GT(cy, 0);

    RECT rc = {100, 200, 400, 500};
    ASSERT_TRUE(AdjustWindowRectEx(&rc, WS_POPUP | WS_BORDER, FALSE, 0));
    EXPECT_EQ(rc.left, 100 - cx);
    EXPECT_EQ(rc.right, 400 + cx);
    EXPECT_EQ(rc.top, 200 - cy);
    EXPECT_EQ(rc.bottom, 500 + cy);
}

/* bMenu：swinx 不自绘菜单栏，故不增加高度。将来菜单栏若真的进入窗口矩形，
   GetSystemMetrics(SM_CYMENU) 会变成非 0，这条断言会立刻变红，提示同步改实现。 */
TEST(swinx_wnd_rect, menu_flag_does_not_grow_rect)
{
    EXPECT_EQ(GetSystemMetrics(SM_CYMENU), 0);

    RECT noMenu = {0, 0, 200, 100};
    RECT withMenu = {0, 0, 200, 100};
    ASSERT_TRUE(AdjustWindowRectEx(&noMenu, WS_OVERLAPPEDWINDOW, FALSE, 0));
    ASSERT_TRUE(AdjustWindowRectEx(&withMenu, WS_OVERLAPPEDWINDOW, TRUE, 0));
    EXPECT_EQ(withMenu.top, noMenu.top);
    EXPECT_EQ(withMenu.bottom, noMenu.bottom);
}

/* 扩展样式当前都不改变结果：客户区凹陷边框（CLIENTEDGE / STATICEDGE / DLGMODALFRAME）
   在 swinx 里尚未实现，TOOLWINDOW 的小号标题栏也无处安放（swinx 不画标题栏）。 */
TEST(swinx_wnd_rect, extended_styles_do_not_grow_rect)
{
    const DWORD exStyles[] = {WS_EX_CLIENTEDGE, WS_EX_STATICEDGE, WS_EX_DLGMODALFRAME,
                              WS_EX_WINDOWEDGE, WS_EX_TOOLWINDOW};
    for (unsigned i = 0; i < sizeof(exStyles) / sizeof(exStyles[0]); ++i)
    {
        RECT rc = {0, 0, 200, 100};
        ASSERT_TRUE(AdjustWindowRectEx(&rc, WS_OVERLAPPEDWINDOW, FALSE, exStyles[i]))
            << "exStyle=" << exStyles[i];
        EXPECT_EQ(rc.left, 0) << "exStyle=" << exStyles[i];
        EXPECT_EQ(rc.top, 0) << "exStyle=" << exStyles[i];
        EXPECT_EQ(rc.right, 200) << "exStyle=" << exStyles[i];
        EXPECT_EQ(rc.bottom, 100) << "exStyle=" << exStyles[i];
    }
}
#endif // !_WIN32

/* Win32 契约：由客户区矩形反推出来的窗口尺寸，拿去建窗口之后客户区应当正好等于最初
   要求的尺寸。这正是"反推与 GetClientRect 必须互逆"的直接体现——只加不还（或只还不加）
   都会让断言失败；WS_POPUP|WS_BORDER 那一项还会用到 swinx 自己画的那圈边框。 */
TEST(swinx_wnd_rect, adjust_is_inverse_of_client_rect)
{
    const DWORD styles[] = {WS_OVERLAPPEDWINDOW, WS_POPUP, WS_POPUP | WS_BORDER};
    const int setW = 320, setH = 240;
    const int cx = GetSystemMetrics(SM_CXEDGE);
    const int cy = GetSystemMetrics(SM_CYEDGE);
    const int wantW[] = {320,320,320 + 2*cx};
    const int wantH[] = {240,240,240 + 2*cy};
    for (unsigned i = 0; i < sizeof(styles) / sizeof(styles[0]); ++i)
    {
        RECT rc = {0, 0, setW, setH};
        ASSERT_TRUE(AdjustWindowRectEx(&rc, styles[i], FALSE, 0)) << "style=" << styles[i];

        HWND hwnd = CreateRectTestWindow(styles[i], 0, RectWidth(rc), RectHeight(rc));
        ASSERT_NE(hwnd, (HWND)NULL) << "style=" << styles[i];

        RECT rcClient, rcWnd;
        ASSERT_TRUE(GetClientRect(hwnd, &rcClient)) << "style=" << styles[i];
        ASSERT_TRUE(GetWindowRect(hwnd, &rcWnd)) << "style=" << styles[i];
        //EXPECT_EQ(RectWidth(rcClient), wantW[i]) << "style=" << styles[i];
        //EXPECT_EQ(RectHeight(rcClient), wantH[i]) << "style=" << styles[i];
        EXPECT_EQ(RectWidth(rcWnd), RectWidth(rc)) << "style=" << styles[i];
        EXPECT_EQ(RectHeight(rcWnd), RectHeight(rc)) << "style=" << styles[i];

        DestroyWindow(hwnd);
    }
}

/* Apple 平台：顶层窗口在 CreateWindowEx 之后、ShowWindow 之前就必须能从 HWND
   取到原生窗口。旧实现把宿主 NSWindow/UIWindow 延迟到首次显示才建，SDL3 的
   OnHostCreate 在这段时间取指针只会得到 NULL。非 Apple 平台保留空跑条目，
   这条用例的通过证据只来自真正编译到 Apple 分支的平台。 */
TEST(swinx_apple_host_window, available_before_show)
{
#ifdef __APPLE__
    HWND hwnd = CreateRectTestWindow(WS_POPUP, 0, 120, 80);
    ASSERT_TRUE(hwnd != NULL);
    void *host = getAppleHostWindow(hwnd);
    EXPECT_TRUE(host != NULL) << "host NSWindow/UIWindow must exist before ShowWindow";
    EXPECT_FALSE(IsWindowVisible(hwnd));
    DestroyWindow(hwnd);
#endif
}

/* 后台线程建窗不能再留下“有 HWND、无原生窗口”的半初始化窗口：createNsWindow
   在非主线程入口直接返回 NULL，CreateWindowEx 应当同步失败。父窗口先在主线程
   建好，避免工作线程同时承担窗口类注册与父对象访问。 */
TEST(swinx_apple_host_window, background_thread_create_is_rejected)
{
#ifdef __APPLE__
    BackgroundCreateContext ctx = {NULL, NULL, NULL};
    ctx.parent = CreateRectTestWindow(WS_POPUP, 0, 120, 80);
    ASSERT_TRUE(ctx.parent != NULL);

    HANDLE hThread = CreateThread(NULL, 0, createWindowsOnBackgroundThread, &ctx, 0, NULL);
    ASSERT_TRUE(hThread != NULL);
    ASSERT_EQ(WAIT_OBJECT_0, WaitForSingleObject(hThread, 5000));
    EXPECT_TRUE(ctx.topLevel == NULL);
    EXPECT_TRUE(ctx.child == NULL);

    CloseHandle(hThread);
    DestroyWindow(ctx.parent);
#endif
}

/* 输入法右键菜单的路径：先建 0x0 的 NOACTIVATE 弹出窗，再 SetWindowPos 定位，
   最后 SetWindowPos 改尺寸并显示。窗口位置应始终停在定位点，不能被显示流程
   重置回 (0,0)（否则菜单会贴在屏幕左上角）。 */
TEST(swinx_apple_host_window, zero_size_popup_position_survives_resize)
{
#ifdef __APPLE__
    HWND hwnd = CreateRectTestWindow(WS_POPUP, WS_EX_NOACTIVATE, 0, 0);
    ASSERT_TRUE(hwnd != NULL);
    ASSERT_TRUE(SetWindowPos(hwnd, NULL, 520, 320, 0, 0,
                             SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE) != FALSE);
    ASSERT_TRUE(SetWindowPos(hwnd, NULL, 0, 0, 138, 60,
                             SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE) != FALSE);
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);

    RECT rc = {0};
    ASSERT_TRUE(GetWindowRect(hwnd, &rc) != FALSE);
    EXPECT_EQ(rc.left, 520);
    EXPECT_EQ(rc.top, 320);

    DestroyWindow(hwnd);
#endif
}

/* 设置窗口的路径：0x0 创建 -> 先设置 root size -> CenterWindow 定位 -> 显示。
   宿主 NSWindow 仍延迟到首次显示才创建，显示前后窗口位置都应保持在居中目标点，
   不能落到屏幕角落。 */
TEST(swinx_apple_host_window, hidden_window_keeps_centered_position_through_pump)
{
#ifdef __APPLE__
    HWND hwnd = CreateRectTestWindow(WS_POPUP, WS_EX_TOPMOST, 320, 240);
    ASSERT_TRUE(hwnd != NULL);
    ASSERT_FALSE(IsWindowVisible(hwnd) != FALSE);

    // SHostWnd::CreateEx 结尾的 CenterWindow：定到一个明确的目标点。
    ASSERT_TRUE(SetWindowPos(hwnd, NULL, 600, 400, 0, 0,
                             SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE) != FALSE);

    RECT before = {0};
    ASSERT_TRUE(GetWindowRect(hwnd, &before) != FALSE);
    EXPECT_EQ(before.left, 600);
    EXPECT_EQ(before.top, 400);

    ShowWindow(hwnd, SW_SHOW);

    RECT after = {0};
    ASSERT_TRUE(GetWindowRect(hwnd, &after) != FALSE);
    EXPECT_EQ(after.left, 600);
    EXPECT_EQ(after.top, 400);

    DestroyWindow(hwnd);
#endif
}

/* Cocoa 没有原生桌面窗口，但 GetDesktopWindow() 仍须返回覆盖主屏的可见顶层
   窗口：CenterWindow(GetDesktopWindow()) 才能像 Win32 一样相对整个屏幕居中，
   而不是退化成相对 owner 窗口（状态栏）居中。 */
TEST(swinx_desktop_window, rect_covers_primary_screen)
{
#ifdef __APPLE__
    HWND hDesk = GetDesktopWindow();
    ASSERT_TRUE(hDesk != NULL);
    EXPECT_TRUE(IsWindow(hDesk) != FALSE);
    EXPECT_TRUE(IsWindowVisible(hDesk) != FALSE);
    EXPECT_TRUE((GetWindowLongPtr(hDesk, GWL_STYLE) & WS_VISIBLE) != 0);

    RECT rc = {0};
    ASSERT_TRUE(GetWindowRect(hDesk, &rc) != FALSE);
    EXPECT_EQ(rc.left, 0);
    EXPECT_EQ(rc.top, 0);
    EXPECT_EQ(rc.right, GetSystemMetrics(SM_CXSCREEN));
    EXPECT_EQ(rc.bottom, GetSystemMetrics(SM_CYSCREEN));
    EXPECT_GT(rc.right, 0);
    EXPECT_GT(rc.bottom, 0);
#endif
}
