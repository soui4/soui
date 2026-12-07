#include <souistd.h>
#include <core/SWnd.h>
#include <core/SPanel.h>
#include <control/SMCListView.h>
#include <control/STileView.h>
#include <control/STreeView.h>
#include <helper/SAdapterBase.h>
#include <gtest/gtest.h>
#include "common.h"
#include "test_container.h"

using namespace SOUI;

namespace
{
    class TestMcAdapter : public SMcAdapterBase
    {
      public:
        STDMETHOD_(int, getCount)(THIS) OVERRIDE { return 30; }
        STDMETHOD_(void, getView)(int position, SItemPanel *pItem, SXmlNode xmlTemplate) OVERRIDE
        {
            if (pItem->GetChildrenCount() == 0)
            {
                SXmlNode xmlItem = xmlTemplate.child(L"itemTemp");
                if (xmlItem)
                    pItem->InitFromXml(&xmlItem);
            }
        }
    };
}

// 模拟 isserver3 设置页：scrollview 内嵌多个 mclistview（每页一个）。
// 回归点：滚动（或空占位页把列表推出视口再滚回来）后，各页列表
// 必须仍持有可见 item，不能出现空白列表。
TEST(soui_scrollview_mvc, scrollview_pages_keep_mvc_items)
{
    HeadlessApp app;
    TestContainer container;
    SWindow root;
    ASSERT_TRUE(CreateRootFromXml(root, &container,
        L"<window width=\"400\" height=\"300\">"
        L"  <scrollview name=\"sv\" size=\"400,200\" viewSize=\"400,900\" layout=\"vbox\">"
        L"    <window name=\"page0\" size=\"-2,400\" layout=\"vbox\">"
        L"      <mclistview name=\"mclv0\" size=\"-2,100\" headerHeight=\"20\">"
        L"        <headerStyle wndclass=\"header\"><items><item width=\"300\">c</item></items></headerStyle>"
        L"        <template itemHeight=\"20\"><itemTemp><text size=\"300,20\"/></itemTemp></template>"
        L"      </mclistview>"
        L"    </window>"
        L"    <window name=\"page1\" size=\"-2,400\" layout=\"vbox\">"
        L"      <mclistview name=\"mclv1\" size=\"-2,100\" headerHeight=\"20\">"
        L"        <headerStyle wndclass=\"header\"><items><item width=\"300\">c</item></items></headerStyle>"
        L"        <template itemHeight=\"20\"><itemTemp><text size=\"300,20\"/></itemTemp></template>"
        L"      </mclistview>"
        L"    </window>"
        L"  </scrollview>"
        L"</window>"));

    SScrollView *sv = sobj_cast<SScrollView>(root.FindChildByName(L"sv"));
    ASSERT_TRUE(sv);
    SMCListView *lv[2];
    TestMcAdapter adapter[2];
    for (int i = 0; i < 2; i++)
    {
        wchar_t name[16];
        swprintf(name, 16, L"mclv%d", i);
        lv[i] = sobj_cast<SMCListView>(root.FindChildByName(name));
        ASSERT_TRUE(lv[i]);
    }

    // CConfigDlg::OnCreate -> InitPages 的时序：布局前绑定 adapter。
    for (int i = 0; i < 2; i++)
        ASSERT_TRUE(lv[i]->SetAdapter(&adapter[i]));
    root.OnRelayout(CRect(0, 0, 400, 300));

    for (int i = 0; i < 2; i++)
        EXPECT_GT(lv[i]->GetVisibleAccChildCount(), 0) << "mclv" << i << " empty after layout";

    // 平移 scrollview：模拟 SetCurSel 切页。
    CRect rcLv0 = lv[0]->GetWindowRect();
    sv->SetViewOrigin(CPoint(0, 50));

    POINT org; sv->GetViewOrigin(&org);
    EXPECT_EQ(50, org.y);
    EXPECT_EQ(rcLv0.top - 50, lv[0]->GetWindowRect().top);
    EXPECT_TRUE(lv[0]->GetItemPanel(0) != NULL) << "item panel lost after scroll";
    for (int i = 0; i < 2; i++)
        EXPECT_GT(lv[i]->GetVisibleAccChildCount(), 0) << "mclv" << i << " empty after scroll";

    root.DestroyAllChildren();
}

// 模拟在设置页前面插入一段 800 高度空白页：列表初始位于 scrollview
// 可视区之外，滚过空白区后必须正常显示，且 item panel 跟随宿主列表。
TEST(soui_scrollview_mvc, scrollview_spacer_pages_keep_mvc_items)
{
    HeadlessApp app;
    TestContainer container;
    SWindow root;
    ASSERT_TRUE(CreateRootFromXml(root, &container,
        L"<window width=\"400\" height=\"300\">"
        L"  <scrollview name=\"sv\" size=\"400,200\" viewSize=\"-2,-1\" layout=\"vbox\">"
        L"    <window size=\"-2,800\"/>"
        L"    <window name=\"page0\" size=\"-2,400\" layout=\"vbox\">"
        L"      <mclistview name=\"mclv0\" size=\"-2,100\" headerHeight=\"20\">"
        L"        <headerStyle wndclass=\"header\"><items><item width=\"300\">c</item></items></headerStyle>"
        L"        <template itemHeight=\"20\"><itemTemp><text size=\"300,20\"/></itemTemp></template>"
        L"      </mclistview>"
        L"    </window>"
        L"    <window name=\"page1\" size=\"-2,400\" layout=\"vbox\">"
        L"      <mclistview name=\"mclv1\" size=\"-2,100\" headerHeight=\"20\">"
        L"        <headerStyle wndclass=\"header\"><items><item width=\"300\">c</item></items></headerStyle>"
        L"        <template itemHeight=\"20\"><itemTemp><text size=\"300,20\"/></itemTemp></template>"
        L"      </mclistview>"
        L"    </window>"
        L"  </scrollview>"
        L"</window>"));

    SScrollView *sv = sobj_cast<SScrollView>(root.FindChildByName(L"sv"));
    ASSERT_TRUE(sv);
    SMCListView *lv[2];
    TestMcAdapter adapter[2];
    for (int i = 0; i < 2; i++)
    {
        wchar_t name[16];
        swprintf(name, 16, L"mclv%d", i);
        lv[i] = sobj_cast<SMCListView>(root.FindChildByName(name));
        ASSERT_TRUE(lv[i]);
        ASSERT_TRUE(lv[i]->SetAdapter(&adapter[i]));
    }
    root.OnRelayout(CRect(0, 0, 400, 300));

    CRect rcLv0 = lv[0]->GetWindowRect();
    sv->SetViewOrigin(CPoint(0, 800));
    POINT org; sv->GetViewOrigin(&org);
    EXPECT_EQ(800, org.y);
    EXPECT_EQ(rcLv0.top - 800, lv[0]->GetWindowRect().top);
    EXPECT_TRUE(lv[0]->GetItemPanel(0) != NULL) << "item panel lost after spacer scroll";
    for (int i = 0; i < 2; i++)
        EXPECT_GT(lv[i]->GetVisibleAccChildCount(), 0) << "mclv" << i << " empty after spacer scroll";

    root.DestroyAllChildren();
}

// 滚动平移必须让 SPanel 的缓存客户区（m_rcClient）一起走。
// 这是"MVC 列表整片空白"的真正成因：SMCListView::OnPaint 用 GetClientRect()
// 当条目裁剪框，缓存不跟着滚就会拿旧矩形把条目全裁掉；滚动条命中同样错位。
TEST(soui_scrollview_mvc, scrollview_translate_keeps_client_rect_in_sync)
{
    HeadlessApp app;
    TestContainer container;
    SWindow root;
    ASSERT_TRUE(CreateRootFromXml(root, &container,
        L"<window width=\"400\" height=\"300\">"
        L"  <scrollview name=\"sv\" size=\"400,200\" viewSize=\"-2,-1\" layout=\"vbox\">"
        L"    <window name=\"page0\" size=\"-2,400\" layout=\"vbox\">"
        L"      <mclistview name=\"mclv0\" size=\"-2,100\" headerHeight=\"20\">"
        L"        <headerStyle wndclass=\"header\"><items><item width=\"300\">c</item></items></headerStyle>"
        L"        <template itemHeight=\"20\"><itemTemp><text size=\"300,20\"/></itemTemp></template>"
        L"      </mclistview>"
        L"    </window>"
        L"  </scrollview>"
        L"</window>"));

    SScrollView *sv = sobj_cast<SScrollView>(root.FindChildByName(L"sv"));
    ASSERT_TRUE(sv);
    SMCListView *lv = sobj_cast<SMCListView>(root.FindChildByName(L"mclv0"));
    ASSERT_TRUE(lv);
    TestMcAdapter adapter;
    ASSERT_TRUE(lv->SetAdapter(&adapter));
    root.OnRelayout(CRect(0, 0, 400, 300));

    CRect rcClientBefore;
    lv->GetClientRect(&rcClientBefore); // 走 SPanel 的缓存版本（框架内部用的就是它）
    CRect rcWndBefore = lv->GetWindowRect();
    EXPECT_EQ(rcWndBefore.top, rcClientBefore.top);

    sv->SetViewOrigin(CPoint(0, 60));

    CRect rcWndAfter = lv->GetWindowRect();
    CRect rcClientAfter;
    lv->GetClientRect(&rcClientAfter);
    EXPECT_EQ(rcWndBefore.top - 60, rcWndAfter.top) << "list view itself did not follow the scroll";
    EXPECT_EQ(rcWndAfter.top, rcClientAfter.top) << "cached client rect is stale by the scroll delta";
    EXPECT_EQ(rcClientBefore.Height(), rcClientAfter.Height()) << "client rect must keep its size";

    root.DestroyAllChildren();
}

namespace
{
    // 记录 getView 次数：滚动只应绑定新进入视口的条目，数据变化通知才应
    // 绑定全部可见条目。两个断言一起防止"快速复用退化成全量重建"。
    class TestTileAdapter : public SAdapterBase
    {
      public:
        TestTileAdapter() : m_nGetViewCalls(0) {}

        STDMETHOD_(int, getCount)(THIS) OVERRIDE { return 30; }

        STDMETHOD_(void, getView)(int position, SItemPanel *pItem, SXmlNode xmlTemplate) OVERRIDE
        {
            m_nGetViewCalls++;
            if (pItem->GetChildrenCount() == 0)
                pItem->InitFromXml(&xmlTemplate);
            SWindow *pText = pItem->FindChildByName(L"txt_name");
            if (pText)
                pText->SetWindowText(SStringT().Format(_T("item %d"), position));
        }

        int m_nGetViewCalls;
    };

    class TestTreeAdapter : public STreeAdapterBase<int>
    {
      public:
        TestTreeAdapter() : m_nGetViewCalls(0) {}

        STDMETHOD_(void, getView)(THIS_ HSTREEITEM hItem, SItemPanel *pItem, SXmlNode xmlTemplate) OVERRIDE
        {
            m_nGetViewCalls++;
            if (pItem->GetChildrenCount() == 0)
                pItem->InitFromXml(&xmlTemplate);
            SWindow *pText = pItem->FindChildByName(L"txt_name");
            if (pText)
                pText->SetWindowText(SStringT().Format(_T("node %d"), GetItemData(hItem)));
        }

        STDMETHOD_(void, getViewDesiredSize)(SIZE *ret, HSTREEITEM hItem, SItemPanel *pItem, int wid, int hei) OVERRIDE
        {
            ret->cx = 200;
            ret->cy = 50; // 与 locator 默认行高一致，避免滚动触发总高度重算
        }

        int m_nGetViewCalls;
    };

    template <typename TView>
    int CountStaleBindings(TView *pView, const TCHAR *pszPrefix)
    {
        int nStale = 0;
        int nCount = pView->GetVisibleAccChildCount();
        for (int i = 1; i <= nCount; i++)
        {
            SItemPanel *pItem = static_cast<SItemPanel *>(pView->GetVisibleAccChild(i));
            if (!pItem)
                continue;
            SWindow *pText = pItem->FindChildByName(L"txt_name");
            if (!pText)
                continue;
            int nIndex = (int)pItem->GetItemIndex();
            SStringT strExpected = SStringT().Format(_T("%s%d"), pszPrefix, nIndex);
            if (pText->GetWindowText() != strExpected)
                nStale++;
        }
        return nStale;
    }

    int CountStaleTreeBindings(STreeView *pView, TestTreeAdapter &adapter)
    {
        int nStale = 0;
        int nCount = pView->GetVisibleAccChildCount();
        for (int i = 1; i <= nCount; i++)
        {
            SItemPanel *pItem = static_cast<SItemPanel *>(pView->GetVisibleAccChild(i));
            if (!pItem)
                continue;
            SWindow *pText = pItem->FindChildByName(L"txt_name");
            if (!pText)
                continue;
            HSTREEITEM hItem = (HSTREEITEM)pItem->GetItemIndex();
            SStringT strExpected = SStringT().Format(_T("node %d"), adapter.GetItemData(hItem));
            if (pText->GetWindowText() != strExpected)
                nStale++;
        }
        return nStale;
    }
}

// tileview：滚动一行时只绑定新进入的行，复用行的内容仍与数据位置一致。
TEST(soui_scrollview_mvc, tileview_scroll_reuses_unchanged_items)
{
    HeadlessApp app;
    TestContainer container;
    SWindow root;
    ASSERT_TRUE(CreateRootFromXml(root, &container,
        L"<window width=\"400\" height=\"200\">"
        L"  <tileview name=\"tv\" size=\"200,120\" marginSize=\"0\">"
        L"    <template itemWidth=\"100\" itemHeight=\"30\">"
        L"      <text name=\"txt_name\" size=\"100,30\"/>"
        L"    </template>"
        L"  </tileview>"
        L"</window>"));

    STileView *tv = sobj_cast<STileView>(root.FindChildByName(L"tv"));
    ASSERT_TRUE(tv);
    TestTileAdapter adapter;
    ASSERT_TRUE(tv->SetAdapter(&adapter));
    root.OnRelayout(CRect(0, 0, 400, 200));

    int nVisible = tv->GetVisibleAccChildCount();
    ASSERT_GT(nVisible, 2);
    EXPECT_EQ(0, CountStaleBindings(tv, _T("item ")));

    int nPosBefore = tv->GetScrollPos(TRUE);
    int nCallsBefore = adapter.m_nGetViewCalls;
    ASSERT_TRUE(tv->SetScrollPos(TRUE, nPosBefore + 30, FALSE));
    EXPECT_GT(tv->GetScrollPos(TRUE), nPosBefore);
    int nScrollCalls = adapter.m_nGetViewCalls - nCallsBefore;
    EXPECT_LT(nScrollCalls, nVisible) << "scroll rebound every visible tile";
    EXPECT_EQ(0, CountStaleBindings(tv, _T("item ")));

    nCallsBefore = adapter.m_nGetViewCalls;
    adapter.notifyDataSetChanged();
    EXPECT_GE(adapter.m_nGetViewCalls - nCallsBefore, nVisible) << "data change must rebuild all visible tiles";
    EXPECT_EQ(0, CountStaleBindings(tv, _T("item ")));
    root.DestroyAllChildren();
}

// treeview：同一个 HSTREEITEM 在滚动后仍复用面板，数据变化才全量重绑。
TEST(soui_scrollview_mvc, treeview_scroll_reuses_unchanged_items)
{
    HeadlessApp app;
    TestContainer container;
    SWindow root;
    ASSERT_TRUE(CreateRootFromXml(root, &container,
        L"<window width=\"400\" height=\"200\">"
        L"  <treeview name=\"tv\" size=\"200,120\" hasLines=\"0\" indent=\"0\">"
        L"    <template height=\"50\" defItemHeight=\"50\">"
        L"      <text name=\"txt_name\" size=\"200,50\"/>"
        L"    </template>"
        L"  </treeview>"
        L"</window>"));

    STreeView *tv = sobj_cast<STreeView>(root.FindChildByName(L"tv"));
    ASSERT_TRUE(tv);
    TestTreeAdapter adapter;
    for (int i = 0; i < 30; i++)
        adapter.InsertItem(i);
    ASSERT_TRUE(tv->SetAdapter(&adapter));
    root.OnRelayout(CRect(0, 0, 400, 200));

    int nVisible = tv->GetVisibleAccChildCount();
    ASSERT_GT(nVisible, 2);
    EXPECT_EQ(0, CountStaleTreeBindings(tv, adapter));

    int nPosBefore = tv->GetScrollPos(TRUE);
    int nCallsBefore = adapter.m_nGetViewCalls;
    ASSERT_TRUE(tv->SetScrollPos(TRUE, nPosBefore + 50, FALSE));
    EXPECT_GT(tv->GetScrollPos(TRUE), nPosBefore);
    int nScrollCalls = adapter.m_nGetViewCalls - nCallsBefore;
    EXPECT_LT(nScrollCalls, nVisible) << "scroll rebound every visible tree node";
    EXPECT_EQ(0, CountStaleTreeBindings(tv, adapter));

    nCallsBefore = adapter.m_nGetViewCalls;
    adapter.notifyBranchChanged(STVI_ROOT);
    EXPECT_GE(adapter.m_nGetViewCalls - nCallsBefore, nVisible) << "branch change must rebuild all visible nodes";
    EXPECT_EQ(0, CountStaleTreeBindings(tv, adapter));
    root.DestroyAllChildren();
}
