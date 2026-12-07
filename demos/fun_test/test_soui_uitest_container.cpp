/**
 * @file  test_soui_uitest_container.cpp
 * @brief SouiTest —— 容器控件（组合框/选项卡/列表视图）无头用例（Tier A）
 *
 * 这些用例与其它无头用例一样直接参与 soui-uitest 门禁：SouiTest 夹具在 SetUp 中调用
 * HeadlessApp::LoadSystemResource() 加载系统资源 soui-sys-resource，因此 SComboBox /
 * STabCtrl 在 OnCreate 阶段所需的内置皮肤 _skin.sys.dropbtn / _skin.sys.tab.page /
 * _skin.sys.tab.header 均已就绪，可在无原生窗口的情况下创建并接收框架级事件注入。
 *
 * 用例验证内容：
 *   - 组合框：程序化 InsertItem + SetCurSel 触发 EventCBSelChange，且 GetCurSel / 项文本同步
 *   - 选项卡：InsertItem 建两页 + SetCurSel 触发 EventTabSelChanged，且 GetCurSel 同步
 *   - 组合视图：下拉内容是一个 listview，绑定适配器后 GetCount / SetCurSel / 项文本同步
 *   - 列表视图：适配器驱动 GetCount，SetSel(bNotify) 发事件，多选集合可增删查询
 * 它们完全复用 SouiTest 的 mouseClick / keyClick / SignalSpy / findByName 机制，
 * 与 button/checkbox/radio 用例同一条事件注入 + 监听路径。
 */
#include "test_soui_uitest_common.h"
#include <SApp.h>
#include <control/SCmnCtrl.h>
#include <control/STabCtrl.h>
#include <helper/SAdapterBase.h>

using namespace SOUI;

// 组合框：程序化插入两项后选择第 2 项，应触发 EVT_CB_SELCHANGE 且状态/文本同步。
//
// 组合框是"状态式"容器控件，下拉项本就由代码构建；其内部下拉列表在
// InitFromXml -> WM_CREATE -> CreateListBox 时才创建，故用工厂创建后先接入容器、
// 再 InitFromXml（建好内部列表），最后挂到根——也正是真实代码的写法。
TEST_F(SouiTestFixture, combobox_selchange_fires_event)
{
    SWindow *root = loadUi(L"<window layout='vbox' width='200' height='80'/>");

    SComboBox *cbx = (SComboBox *)SApplication::getSingleton().CreateWindowByName(L"combobox");
    ASSERT_TRUE(cbx != NULL);
    cbx->SetContainer(container());

    SXmlDoc doc;
    ASSERT_TRUE(doc.load_buffer(L"<combobox name='cbx' width='150' height='24'/>",
                               (size_t)wcslen(L"<combobox name='cbx' width='150' height='24'/>") * sizeof(wchar_t),
                               xml_parse_default, funtest::WCHAR_ENC));
    SXmlNode node = doc.root().first_child();
    ASSERT_TRUE(node);
    ASSERT_TRUE(cbx->InitFromXml(&node));

    root->InsertChild(cbx);

    ASSERT_EQ(cbx->InsertItem(0, _T("Apple"), 0, 0), 0);
    ASSERT_EQ(cbx->InsertItem(1, _T("Banana"), 0, 0), 1);
    ASSERT_EQ(cbx->GetCount(), 2);

    SouiTest::SignalSpy spy(cbx, EventCBSelChange::EventID);
    cbx->SetCurSel(1);

    EXPECT_EQ(spy.count(), 1);
    EXPECT_EQ(cbx->GetCurSel(), 1);
    // 选中文本读自列表数据（不经 richedit 编辑框），跨平台稳定。
    SStringT itemText;
    EXPECT_TRUE(cbx->GetItemText(1, TRUE, &itemText));
    EXPECT_EQ(itemText, _T("Banana"));
}

// 选项卡：插入两页后切换选中页应触发 EVT_TAB_SELCHANGED 且 GetCurSel 同步。
TEST_F(SouiTestFixture, tab_switch_fires_event)
{
    SWindow *root = loadUi(L"<window layout='vbox' width='300' height='200'/>");

    STabCtrl *tabs = (STabCtrl *)SApplication::getSingleton().CreateWindowByName(L"tabctrl");
    ASSERT_TRUE(tabs != NULL);
    tabs->SetContainer(container());

    SXmlDoc doc;
    ASSERT_TRUE(doc.load_buffer(L"<tabctrl name='tabs' width='300' height='200'/>",
                               (size_t)wcslen(L"<tabctrl name='tabs' width='300' height='200'/>") * sizeof(wchar_t),
                               xml_parse_default, funtest::WCHAR_ENC));
    SXmlNode node = doc.root().first_child();
    ASSERT_TRUE(node);
    ASSERT_TRUE(tabs->InitFromXml(&node));

    root->InsertChild(tabs);

    // InsertItem(LPCWSTR) 把参数当 XML 解析，需传 <page .../> 节点。
    ASSERT_EQ(tabs->InsertItem(L"<page title='P1'/>"), 0);
    ASSERT_EQ(tabs->InsertItem(L"<page title='P2'/>"), 1);
    ASSERT_GE(tabs->GetItemCount(), 2);

    int oldSel = tabs->GetCurSel();
    int target = (oldSel == 0) ? 1 : 0;

    SouiTest::SignalSpy spy(tabs, EventTabSelChanged::EventID);
    tabs->SetCurSel(target);

    EXPECT_EQ(spy.count(), 1);
    EXPECT_EQ(tabs->GetCurSel(), target);
}

// 分散对齐统一走 SwndStyle 的 align/valign 枚举，两个控件都要能从布局里读到。
TEST_F(SouiTestFixture, distributed_align_enum_parses_on_text_and_tabctrl)
{
    SWindow *root = loadUi(L"<window layout='vbox' size='300,200'>"
                           L"<text name='distText' multiLines='1' align='distribute' valign='distribute' text='ABC'/>"
                           L"<tabctrl name='distTabs' align='distribute' valign='distribute'><page title='P1'/></tabctrl>"
                           L"</window>");
    ASSERT_TRUE(root != NULL);

    SStatic *txt = SouiTest::findByName<SStatic>(root, "distText");
    ASSERT_TRUE(txt != NULL);
    EXPECT_TRUE(txt->GetStyle().IsTextDistributedX());
    EXPECT_TRUE(txt->GetStyle().IsTextDistributedY());
    // distribute 不应退化成 DT_CENTER/DT_RIGHT，渲染后端仍收到既有 DT_ 标志。
    EXPECT_EQ(txt->GetStyle().GetTextAlign() & (DT_CENTER | DT_RIGHT), 0U);

    STabCtrl *tabs = SouiTest::findByName<STabCtrl>(root, "distTabs");
    ASSERT_TRUE(tabs != NULL);
    EXPECT_TRUE(tabs->GetStyle().IsTextDistributedX());
    EXPECT_TRUE(tabs->GetStyle().IsTextDistributedY());
}

namespace
{
// 固定 3 项的只读适配器：comboview 的下拉 listview 与 listview 用例共用。
class CTestFixedAdapter : public SAdapterBase
{
public:
    virtual void WINAPI InitByTemplate(SXmlNode xmlTemplate)
    {
        m_nItemHeight = GETLAYOUTSIZE(xmlTemplate.attribute(L"itemHeight").as_string(L"30dp"));
    }

    virtual int WINAPI getCount()
    {
        return 3;
    }

    virtual void WINAPI getView(int nItem, SItemPanel *pItem, SXmlNode xmlTemplate)
    {
        if (pItem->GetChildrenCount() == 0)
            pItem->InitFromXml(&xmlTemplate);
    }

    virtual void WINAPI getViewDesiredSize(SIZE *retSize, int nItem, SItemPanel *pItem, int nWid, int nHei)
    {
        retSize->cx = 0;
        retSize->cy = m_nItemHeight.toPixelSize(pItem->GetScale());
    }

    virtual SStringW WINAPI getItemDesc(int nItem)
    {
        static const LPCWSTR kItems[] = {L"Alpha", L"Beta", L"Gamma"};
        return kItems[nItem % ARRAYSIZE(kItems)];
    }

private:
    SLayoutSize m_nItemHeight;
};
} // namespace

// comboview：下拉内容由内部 listview 承载，绑定适配器后可选第 3 项，
// 选择事件、下拉列表选中项与控件显示文本应保持一致。
TEST_F(SouiTestFixture, comboview_listview_selection)
{
    SWindow *root = loadUi(L"<window layout='vbox' width='240' height='80'/>");

    SComboView *cbv = (SComboView *)SApplication::getSingleton().CreateWindowByName(L"comboview");
    ASSERT_TRUE(cbv != NULL);
    cbv->SetContainer(container());

    const wchar_t *kXml =
        L"<comboview name='cbv' width='200' height='26' dropDown='1'>"
        L"<listStyle wndclass='listview' colorBkgnd='#FFFFFF'>"
        L"<template itemHeight='30'><text pos='0,0,-0,-0' name='txt'/></template>"
        L"</listStyle>"
        L"</comboview>";
    SXmlDoc doc;
    ASSERT_TRUE(doc.load_buffer(kXml, (size_t)wcslen(kXml) * sizeof(wchar_t),
                               xml_parse_default, funtest::WCHAR_ENC));
    SXmlNode node = doc.root().first_child();
    ASSERT_TRUE(node);
    ASSERT_TRUE(cbv->InitFromXml(&node));

    root->InsertChild(cbv);

    // listStyle 已在 InitFromXml 时建成 listview，并因 template 的 itemHeight 生成定高定位器。
    SListView *lv = cbv->GetListView();
    ASSERT_TRUE(lv != NULL);

    CTestFixedAdapter *adapter = new CTestFixedAdapter;
    ASSERT_TRUE(lv->SetAdapter(adapter));
    adapter->Release(); // 引用由 listview 持有

    ASSERT_EQ(cbv->GetCount(), 3);
    EXPECT_EQ(cbv->GetCurSel(), -1);

    SouiTest::SignalSpy spy(cbv, EventCBSelChange::EventID);
    EXPECT_TRUE(cbv->SetCurSel(2));

    EXPECT_EQ(spy.count(), 1);
    EXPECT_EQ(cbv->GetCurSel(), 2);
    EXPECT_EQ(lv->GetSel(), 2);

    // 下拉列表数据同时驱动控件显示文本（getItemDesc）。
    SStringT itemText;
    EXPECT_TRUE(cbv->GetItemText(2, TRUE, &itemText));
    EXPECT_EQ(itemText, _T("Gamma"));
}

// listview：适配器提供数据；SetSel(bNotify=TRUE) 发选择事件；
// 多选模式下 AddSelItem / RemoveSelItem 维护选择集合并可查询。
TEST_F(SouiTestFixture, listview_adapter_and_multiselect)
{
    SWindow *root = loadUi(
        L"<window layout='vbox' width='300' height='200'>"
        L"<listview name='lv' width='280' height='180'>"
        L"<template itemHeight='30'><text pos='0,0,-0,-0' name='txt'/></template>"
        L"</listview>"
        L"</window>");
    SListView *lv = SouiTest::findByName<SListView>(root, L"lv");
    ASSERT_TRUE(lv != NULL);

    CTestFixedAdapter *adapter = new CTestFixedAdapter;
    ASSERT_TRUE(lv->SetAdapter(adapter));
    adapter->Release();

    ASSERT_TRUE(lv->GetAdapter() != NULL);
    EXPECT_EQ(lv->GetAdapter()->getCount(), 3);

    // 单选：显式通知才发 EVT_LV_SELCHANGED。
    lv->SetSel(0, FALSE);
    EXPECT_EQ(lv->GetSel(), 0);

    SouiTest::SignalSpy spy(lv, EventLVSelChanged::EventID);
    lv->SetSel(1, TRUE);
    EXPECT_EQ(spy.count(), 1);
    EXPECT_EQ(lv->GetSel(), 1);

    // 多选：选择多个项，计数与命中查询同步；移除后立即反映。
    lv->SetMultiSel(TRUE);
    EXPECT_TRUE(lv->GetMultiSel());
    lv->AddSelItem(1);
    lv->AddSelItem(2);
    EXPECT_EQ(lv->GetSelItemCount(), 2);
    EXPECT_TRUE(lv->IsItemSelected(2));

    lv->RemoveSelItem(1);
    EXPECT_EQ(lv->GetSelItemCount(), 1);
    EXPECT_FALSE(lv->IsItemSelected(1));
    EXPECT_TRUE(lv->IsItemSelected(2));
}

namespace
{
// WM_CREATE 计数探针：把消息计数后交回基类处理（SetMsgHandled(FALSE)），
// 因此不改变控件行为，只用来观测"列表被创建了几次"。
// 通过 SApplication::RegisterWindowClass<T>() 注册后，可由 listStyle 的 wndclass 指定。
class SCreateCountingListBox : public SListBox
{
  public:
    DEF_SOBJECT(SListBox, L"listbox_create_counter")

    static int s_nCreateCount;

  protected:
    int OnWmCreateProbe(LPVOID)
    {
        ++s_nCreateCount;
        SetMsgHandled(FALSE); // 继续走 SWindow 默认的 WM_CREATE 处理
        return 0;
    }

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_CREATE(OnWmCreateProbe)
    SOUI_MSG_MAP_END()
};

int SCreateCountingListBox::s_nCreateCount = 0;

class SCreateCountingListView : public SListView
{
  public:
    DEF_SOBJECT(SListView, L"listview_create_counter")

    static int s_nCreateCount;

  protected:
    int OnWmCreateProbe(LPVOID)
    {
        ++s_nCreateCount;
        SetMsgHandled(FALSE);
        return 0;
    }

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_CREATE(OnWmCreateProbe)
    SOUI_MSG_MAP_END()
};

int SCreateCountingListView::s_nCreateCount = 0;
} // namespace

// SComboBox：声明 <listStyle> 时，内部下拉列表只能收到一次 WM_CREATE。
//
// 回归背景：listStyle 分支会先调用 m_pListBox->InitFromXml(&listStyle)，而
// SWindow::InitFromXml 内部已经派发过 WM_CREATE；若之后再无条件下发一次，
// 列表的 OnCreate 就会跑两遍（重复的 EVT_CREATE 与无障碍 EVENT_OBJECT_CREATE，
// listStyle 里若用自定义 wndclass，其 OnCreate 里的资源初始化也会重复）。
TEST_F(SouiTestFixture, combobox_liststyle_creates_list_once)
{
    ASSERT_TRUE(SApplication::getSingleton().RegisterWindowClass<SCreateCountingListBox>());

    SWindow *root = loadUi(L"<window layout='vbox' width='200' height='80'/>");

    SComboBox *cbx = (SComboBox *)SApplication::getSingleton().CreateWindowByName(L"combobox");
    ASSERT_TRUE(cbx != NULL);
    cbx->SetContainer(container());

    // 必须在 InitFromXml（内部建列表）之前清零。
    SCreateCountingListBox::s_nCreateCount = 0;

    const wchar_t *kXml =
        L"<combobox name='cbx' width='150' height='24'>"
        L"<listStyle wndclass='listbox_create_counter' colorBkgnd='#FFFFFF'/>"
        L"</combobox>";
    SXmlDoc doc;
    ASSERT_TRUE(doc.load_buffer(kXml, (size_t)wcslen(kXml) * sizeof(wchar_t), xml_parse_default, funtest::WCHAR_ENC));
    SXmlNode node = doc.root().first_child();
    ASSERT_TRUE(node);
    ASSERT_TRUE(cbx->InitFromXml(&node));

    root->InsertChild(cbx);

    EXPECT_EQ(SCreateCountingListBox::s_nCreateCount, 1);

    // 单次创建不能以功能缺失为代价：列表仍可正常使用。
    ASSERT_TRUE(cbx->GetIListBox() != NULL);
    ASSERT_EQ(cbx->InsertItem(0, _T("Apple"), 0, 0), 0);
    EXPECT_EQ(cbx->GetCount(), 1);
}

// SComboView：同上，listStyle 分支的下拉 listview 也只能收到一次 WM_CREATE。
TEST_F(SouiTestFixture, comboview_liststyle_creates_list_once)
{
    ASSERT_TRUE(SApplication::getSingleton().RegisterWindowClass<SCreateCountingListView>());

    SWindow *root = loadUi(L"<window layout='vbox' width='240' height='80'/>");

    SComboView *cbv = (SComboView *)SApplication::getSingleton().CreateWindowByName(L"comboview");
    ASSERT_TRUE(cbv != NULL);
    cbv->SetContainer(container());

    SCreateCountingListView::s_nCreateCount = 0;

    const wchar_t *kXml =
        L"<comboview name='cbv' width='200' height='26' dropDown='1'>"
        L"<listStyle wndclass='listview_create_counter' colorBkgnd='#FFFFFF'>"
        L"<template itemHeight='30'><text pos='0,0,-0,-0' name='txt'/></template>"
        L"</listStyle>"
        L"</comboview>";
    SXmlDoc doc;
    ASSERT_TRUE(doc.load_buffer(kXml, (size_t)wcslen(kXml) * sizeof(wchar_t), xml_parse_default, funtest::WCHAR_ENC));
    SXmlNode node = doc.root().first_child();
    ASSERT_TRUE(node);
    ASSERT_TRUE(cbv->InitFromXml(&node));

    root->InsertChild(cbv);

    EXPECT_EQ(SCreateCountingListView::s_nCreateCount, 1);
    ASSERT_TRUE(cbv->GetListView() != NULL);
    EXPECT_EQ(cbv->GetCount(), 0);
}

// 没有 <listStyle> 的路径不走 InitFromXml，必须保留那一次显式 WM_CREATE：
// 用默认 listbox 时无从计数，这里验证列表仍能正常工作（插入 / 选中 / 回读文本），
// 防止"删掉显式发送"式的修复把这条路径的创建消息一起弄丢。
TEST_F(SouiTestFixture, combobox_without_liststyle_still_usable)
{
    SWindow *root = loadUi(L"<window layout='vbox' width='200' height='80'/>");

    SComboBox *cbx = (SComboBox *)SApplication::getSingleton().CreateWindowByName(L"combobox");
    ASSERT_TRUE(cbx != NULL);
    cbx->SetContainer(container());

    const wchar_t *kXml = L"<combobox name='cbx_plain' width='150' height='24'/>";
    SXmlDoc doc;
    ASSERT_TRUE(doc.load_buffer(kXml, (size_t)wcslen(kXml) * sizeof(wchar_t), xml_parse_default, funtest::WCHAR_ENC));
    SXmlNode node = doc.root().first_child();
    ASSERT_TRUE(node);
    ASSERT_TRUE(cbx->InitFromXml(&node));

    root->InsertChild(cbx);

    ASSERT_TRUE(cbx->GetIListBox() != NULL);
    ASSERT_EQ(cbx->InsertItem(0, _T("Apple"), 0, 0), 0);
    ASSERT_EQ(cbx->InsertItem(1, _T("Banana"), 0, 0), 1);

    SouiTest::SignalSpy spy(cbx, EventCBSelChange::EventID);
    cbx->SetCurSel(1);
    EXPECT_EQ(spy.count(), 1);
    EXPECT_EQ(cbx->GetCurSel(), 1);

    SStringT itemText;
    EXPECT_TRUE(cbx->GetItemText(1, TRUE, &itemText));
    EXPECT_EQ(itemText, _T("Banana"));
}
