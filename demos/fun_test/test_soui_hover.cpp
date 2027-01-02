/**
 * @file  test_soui_hover.cpp
 * @brief 鼠标 hover 状态在按钮/滚轮重定向后不与旧窗口残留的无头回归用例
 *
 * 覆盖：WM_MOUSEMOVE 进入 A 后，点击/滚轮到 B 时 A 必须收到 WM_MOUSELEAVE，
 * B 进入 hover；旧命中窗口不会被静默覆盖而永久保持 hover 状态。
 */
#include "test_soui_uitest_common.h"

using namespace SOUI;

TEST_F(SouiTestFixture, hover_retarget_clears_previous_window)
{
    SWindow *root = loadUi(
        L"<window layout='hbox' width='400' height='200'>"
        L"<window name='a' width='100' height='100'/>"
        L"<window name='b' width='100' height='100'/>"
        L"</window>");
    SWindow *a = SouiTest::findByName<SWindow>(root, L"a");
    SWindow *b = SouiTest::findByName<SWindow>(root, L"b");
    ASSERT_TRUE(a != NULL);
    ASSERT_TRUE(b != NULL);

    container()->DoFrameEvent(WM_MOUSEMOVE, 0, MAKELPARAM(50, 50));
    EXPECT_TRUE((a->GetState() & WndState_Hover) != 0);
    EXPECT_TRUE((b->GetState() & WndState_Hover) == 0);

    // A mouse button event hit-tests B: A must lose hover and B must gain it.
    container()->DoFrameEvent(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(150, 50));
    container()->DoFrameEvent(WM_LBUTTONUP, 0, MAKELPARAM(150, 50));
    EXPECT_TRUE((a->GetState() & WndState_Hover) == 0);
    EXPECT_TRUE((b->GetState() & WndState_Hover) != 0);

    container()->DoFrameEvent(WM_MOUSEMOVE, 0, MAKELPARAM(50, 50));
    EXPECT_TRUE((a->GetState() & WndState_Hover) != 0);
    EXPECT_TRUE((b->GetState() & WndState_Hover) == 0);

    // sendWheel2Hover resolves its own target; it must not abandon A's hover state.
    container()->m_bSendWheel2Hover = TRUE;
    container()->DoFrameEvent(WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), MAKELPARAM(150, 50));
    EXPECT_TRUE((a->GetState() & WndState_Hover) == 0);
    EXPECT_TRUE((b->GetState() & WndState_Hover) != 0);

    container()->DoFrameEvent(WM_MOUSEMOVE, 0, MAKELPARAM(350, 50));
    EXPECT_TRUE((a->GetState() & WndState_Hover) == 0);
    EXPECT_TRUE((b->GetState() & WndState_Hover) == 0);
}
