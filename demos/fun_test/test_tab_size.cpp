/**
 * @file  test_tab_size.cpp
 * @brief STabCtrl 期望尺寸（GetDesiredSize）无头回归用例
 *
 * 覆盖：wrapContent 时按"所有 page 的最大值 + 标题条"取尺寸，而不是只看当前可见页；
 * 当前选中页不是最大页时结论不变；切换选中页不影响结论；tabAlign=left 时标题条占宽度；
 * tabAlign=middle 时每个 page 各占一条标题条；标题条只加在按内容测量的轴上
 * （显式尺寸 / 父已给定值的轴不动）；显式指定尺寸时不受 page 影响。
 */
#include "test_soui_uitest_common.h"
#include <control/STabCtrl.h>

#include <string>

using namespace SOUI;

namespace
{
    class TabSizeTest : public SouiTestFixture
    {
      public:
        // 两页内容尺寸不同：P1 = 100x80，P2 = 160x40。
        // 默认选中 P1（较小的页），用来证明测量结果与可见页无关。
        STabCtrl *MakeTabs(const wchar_t *attrs)
        {
            std::wstring xml = L"<window layout='vbox'>"
                               L"<tabctrl name='tabs' ";
            xml += attrs;
            xml += L"><page title='P1'><window size='100,80'/></page>"
                   L"<page title='P2'><window size='160,40'/></page></tabctrl></window>";
            SWindow *root = loadUi(xml.c_str(), CRect(0, 0, 800, 600));
            EXPECT_TRUE(root != NULL);
            if (!root)
                return NULL;
            return (STabCtrl *)root->FindChildByName(L"tabs");
        }

        static SIZE Measure(STabCtrl *tabs)
        {
            SIZE sz = { 0, 0 };
            tabs->GetDesiredSize(&sz, SIZE_WRAP_CONTENT, SIZE_WRAP_CONTENT);
            return sz;
        }
    };
} // namespace

// 顶部标签：宽取最大页宽，高取最大页高 + 标签条高度。
TEST_F(TabSizeTest, wrap_content_uses_largest_page)
{
    STabCtrl *tabs = MakeTabs(L"size='-1,-1' tabHeight='30'");
    ASSERT_TRUE(tabs != NULL);
    ASSERT_EQ(tabs->GetCurSel(), 0);

    SIZE sz = Measure(tabs);
    EXPECT_EQ(sz.cx, 160);
    EXPECT_EQ(sz.cy, 80 + 30);
}

// 切换到另一页后结论不变：测量扫的是全部 page，不是当前页。
TEST_F(TabSizeTest, switching_page_keeps_size)
{
    STabCtrl *tabs = MakeTabs(L"size='-1,-1' tabHeight='30'");
    ASSERT_TRUE(tabs != NULL);
    ASSERT_TRUE(tabs->SetCurSel(1));

    SIZE sz = Measure(tabs);
    EXPECT_EQ(sz.cx, 160);
    EXPECT_EQ(sz.cy, 80 + 30);
}

// 左侧标签：标签条占宽度，页面按剩余宽度测量。
TEST_F(TabSizeTest, left_align_adds_strip_width)
{
    STabCtrl *tabs = MakeTabs(L"size='-1,-1' tabAlign='left' tabWidth='40'");
    ASSERT_TRUE(tabs != NULL);

    SIZE sz = Measure(tabs);
    EXPECT_EQ(sz.cx, 160 + 40);
    EXPECT_EQ(sz.cy, 80);
}

// 显式指定尺寸时不参与 page 测量。
TEST_F(TabSizeTest, specified_size_wins)
{
    STabCtrl *tabs = MakeTabs(L"size='300,200' tabHeight='30'");
    ASSERT_TRUE(tabs != NULL);

    SIZE sz = Measure(tabs);
    EXPECT_EQ(sz.cx, 300);
    EXPECT_EQ(sz.cy, 200);
}

// 在 wrap 容器里布局后，tabctrl 自身占位等于期望尺寸。
TEST_F(TabSizeTest, layout_uses_desired_size)
{
    STabCtrl *tabs = MakeTabs(L"size='-1,-1' tabHeight='30'");
    ASSERT_TRUE(tabs != NULL);

    CRect rcWnd = tabs->GetWindowRect();
    EXPECT_EQ(rcWnd.Width(), 160);
    EXPECT_EQ(rcWnd.Height(), 80 + 30);
}

// 宽度由父给定（MatchParent）时不再按内容测量：宽度原样返回，只有 wrap 的高度加标题条。
TEST_F(TabSizeTest, parent_fixed_axis_keeps_its_value)
{
    STabCtrl *tabs = MakeTabs(L"width='-2' height='-1' tabHeight='30'");
    ASSERT_TRUE(tabs != NULL);

    SIZE sz = { 0, 0 };
    tabs->GetDesiredSize(&sz, 400, SIZE_WRAP_CONTENT);
    EXPECT_EQ(sz.cx, 400);
    EXPECT_EQ(sz.cy, 80 + 30);
}

// 标题条只落在 tabAlign 所在的轴上：高度显式指定时不加高，宽度按 page + 标签条。
TEST_F(TabSizeTest, strip_only_on_measured_axis)
{
    STabCtrl *tabs = MakeTabs(L"width='-1' height='200' tabAlign='left' tabWidth='40'");
    ASSERT_TRUE(tabs != NULL);

    SIZE sz = Measure(tabs);
    EXPECT_EQ(sz.cx, 160 + 40);
    EXPECT_EQ(sz.cy, 200);
}

// tabAlign=middle：每个 page 各占一条标题条，高度是 page + count * 标签条高。
TEST_F(TabSizeTest, middle_align_stacks_strips)
{
    STabCtrl *tabs = MakeTabs(L"size='-1,-1' tabAlign='middle' tabHeight='30'");
    ASSERT_TRUE(tabs != NULL);
    ASSERT_EQ(tabs->GetItemCount(), 2);

    SIZE sz = Measure(tabs);
    EXPECT_EQ(sz.cx, 160);
    EXPECT_EQ(sz.cy, 80 + 30 * 2);
}

// 标题条与页一起先参与 max，之后才加 padding/margin（与 SWindow 的顺序一致）。
TEST_F(TabSizeTest, padding_applied_after_strip)
{
    STabCtrl *tabs = MakeTabs(L"size='-1,-1' tabHeight='30' padding='5,5,5,5'");
    ASSERT_TRUE(tabs != NULL);

    SIZE sz = Measure(tabs);
    EXPECT_EQ(sz.cx, 160 + 10);
    EXPECT_EQ(sz.cy, 80 + 30 + 10);
}

namespace
{
    // 回调接管时按接口约定 wp=父宽、lp=父高写回尺寸；返回 TRUE 后不再走测量流程。
    BOOL OverrideSizeProc(IWindow *pSwnd, UINT uMsg, WPARAM wp, LPARAM lp, LRESULT *pbHandled)
    {
        if (uMsg != UM_GETDESIREDSIZE)
            return FALSE;
        SIZE sz = { (int)wp, (int)lp };
        *(SIZE *)pbHandled = sz;
        return TRUE;
    }
} // namespace

// UM_GETDESIREDSIZE 回调优先，且参数按接口约定传父宽/父高。
TEST_F(TabSizeTest, swnd_proc_takes_over)
{
    STabCtrl *tabs = MakeTabs(L"size='-1,-1' tabHeight='30'");
    ASSERT_TRUE(tabs != NULL);
    tabs->SetSwndProc(&OverrideSizeProc);

    SIZE sz = { 0, 0 };
    tabs->GetDesiredSize(&sz, 123, 456);
    EXPECT_EQ(sz.cx, 123);
    EXPECT_EQ(sz.cy, 456);
}
