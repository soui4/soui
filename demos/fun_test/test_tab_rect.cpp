/**
 * @file  test_tab_rect.cpp
 * @brief STabCtrl 标题条/页面区域无头回归用例
 *
 * 覆盖：padding 之后才是标题条，标题条与页面区紧邻但不重叠；
 * top / bottom / left 三种 tabAlign，以及 AlignMiddle 每个标签各占一条的布局。
 */
#include "test_soui_uitest_common.h"
#include <control/STabCtrl.h>

#include <string>

using namespace SOUI;

namespace
{
    // GetTitleRect / GetChildrenLayoutRect / GetItemRect 都是 protected，
    // 用派生类里的成员指针取出，避免为测试给 STabCtrl 增加公开接口。
    class TabRectProbe : public STabCtrl
    {
      public:
        static CRect Title(STabCtrl *p)
        {
            static CRect (STabCtrl::*fn)() const = &TabRectProbe::GetTitleRect;
            return (p->*fn)();
        }
        static CRect Children(STabCtrl *p)
        {
            static void (WINAPI STabCtrl::*fn)(RECT *) const = &TabRectProbe::GetChildrenLayoutRect;
            RECT rc;
            (p->*fn)(&rc);
            return CRect(rc);
        }
        static CRect Item(STabCtrl *p, int i)
        {
            static BOOL (STabCtrl::*fn)(int, CRect &) const = &TabRectProbe::GetItemRect;
            CRect rc;
            (p->*fn)(i, rc);
            return rc;
        }
    };

    class TabRectTest : public SouiTestFixture
    {
      public:
        STabCtrl *MakeTabs(const wchar_t *attrs)
        {
            std::wstring xml = L"<window layout='vbox'>"
                               L"<tabctrl name='tabs' ";
            xml += attrs;
            xml += L"><page title='P1'/><page title='P2'/></tabctrl></window>";
            SWindow *root = loadUi(xml.c_str(), CRect(0, 0, 800, 600));
            EXPECT_TRUE(root != NULL);
            if (!root)
                return NULL;
            return (STabCtrl *)root->FindChildByName(L"tabs");
        }
    };
} // namespace

// 顶部标签：标题条从 padding 内边缘开始，底边正好是页面区顶边。
TEST_F(TabRectTest, top_align_starts_after_padding)
{
    STabCtrl *tabs = MakeTabs(L"size='300,200' tabHeight='30' padding='10,10,10,10'");
    ASSERT_TRUE(tabs != NULL);

    CRect rcClient = tabs->GetClientRect();
    CRect rcTitle = TabRectProbe::Title(tabs);
    CRect rcPage = TabRectProbe::Children(tabs);
    EXPECT_EQ(rcTitle.left, rcClient.left + 10);
    EXPECT_EQ(rcTitle.top, rcClient.top + 10);
    EXPECT_EQ(rcTitle.Height(), 30);
    EXPECT_EQ(rcTitle.bottom, rcPage.top);
}

// 底部标签：标题条贴 padding 内边缘的下沿，顶边正好是页面区底边。
TEST_F(TabRectTest, bottom_align_starts_after_padding)
{
    STabCtrl *tabs = MakeTabs(L"size='300,200' tabAlign='bottom' tabHeight='30' padding='10,10,10,10'");
    ASSERT_TRUE(tabs != NULL);

    CRect rcClient = tabs->GetClientRect();
    CRect rcTitle = TabRectProbe::Title(tabs);
    CRect rcPage = TabRectProbe::Children(tabs);
    EXPECT_EQ(rcTitle.bottom, rcClient.bottom - 10);
    EXPECT_EQ(rcTitle.Height(), 30);
    EXPECT_EQ(rcTitle.top, rcPage.bottom);
}

// 左侧标签：标题条贴 padding 内边缘的左沿，右边正好是页面区左边界。
TEST_F(TabRectTest, left_align_starts_after_padding)
{
    STabCtrl *tabs = MakeTabs(L"size='300,200' tabAlign='left' tabWidth='40' padding='10,10,10,10'");
    ASSERT_TRUE(tabs != NULL);

    CRect rcClient = tabs->GetClientRect();
    CRect rcTitle = TabRectProbe::Title(tabs);
    CRect rcPage = TabRectProbe::Children(tabs);
    EXPECT_EQ(rcTitle.left, rcClient.left + 10);
    EXPECT_EQ(rcTitle.top, rcClient.top + 10);
    EXPECT_EQ(rcTitle.Width(), 40);
    EXPECT_EQ(rcTitle.right, rcPage.left);
}

// 中间标签：每个标签各占一条，整条堆叠高度就是扣过 padding 的客户区高度。
TEST_F(TabRectTest, middle_align_stacks_within_padding)
{
    STabCtrl *tabs = MakeTabs(L"size='300,200' tabAlign='middle' tabHeight='30' padding='10,10,10,10'");
    ASSERT_TRUE(tabs != NULL);
    ASSERT_EQ(tabs->GetItemCount(), 2);

    CRect rcClient = tabs->GetClientRect();
    CRect rcItem0 = TabRectProbe::Item(tabs, 0);
    CRect rcItem1 = TabRectProbe::Item(tabs, 1);
    CRect rcPage = TabRectProbe::Children(tabs);
    EXPECT_EQ(rcItem0.left, rcClient.left + 10);
    EXPECT_EQ(rcItem0.top, rcClient.top + 10);
    EXPECT_EQ(rcItem0.Width(), rcClient.Width() - 20);
    EXPECT_EQ(rcItem0.Height(), 30);
    EXPECT_EQ(rcItem1.top, rcClient.bottom - 10 - 30);
    EXPECT_EQ(rcPage.top, rcClient.top + 10 + 30);
    EXPECT_EQ(rcPage.bottom, rcClient.bottom - 10 - 30);
}
