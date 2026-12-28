#include <souistd.h>
#include <commgr2.h>
#include <core/SHostWnd.h>
#include <helper/SMenuEx.h>
#include <helper/SMenu.h>
#include <xml/SXml.h>
#include <gtest/gtest.h>

using namespace SOUI;

namespace {
class TestMenuEx : public SMenuEx {
  public:
    BOOL InitEmptyMenu()
    {
        SXmlDoc xmlMenu;
        SXmlNode root = xmlMenu.root().append_child(L"menuRoot");
        return LoadMenu2(&root);
    }
    SWindow *FindByCommand(UINT uPos)
    {
        return FindItem(uPos, MF_BYCOMMAND);
    }
};
} // namespace

// Regression for the "File -> Open Recents -> fast hover into submenu" crash.
//
// A submenu created by SMenuEx::InsertMenu(MF_POPUP) calls IniNullMenu(), which
// inserts an extra SMenuExRoot ("menuRoot") as the first child of the submenu's
// own root; menu items appended afterwards are siblings of that nested root.
// SMenuEx::GetMenuItemCount() counts all root children (including the nested
// menuRoot), but SMenuEx::GetMenuItem(i, FALSE) uses sobj_cast<SMenuExItem>
// (correctly) and returns NULL for the nested menuRoot. SHostWnd::OnMenuSelect
// iterated i < GetMenuItemCount() and dereferenced GetMenuItem(i, FALSE)->GetID()
// without a NULL check, causing EXC_BAD_ACCESS on the first i=0.
//
// Fix belongs in SHostWnd::OnMenuSelect (skip NULL items), not in replacing
// sobj_cast with static_cast: SMenuExSep is a valid SMenuExItem subclass and
// sobj_cast<SMenuExItem> walks the DEF_SOBJECT base class chain, while a nested
// SMenuExRoot is genuinely NOT an SMenuExItem and must not be static_cast.
TEST(SMenuExMenuSelectTest, SubmenuWithNestedRootDoesNotCrashOnMenuSelect)
{
    SComMgr2 comMgr("render-gdi");
    CAutoRefPtr<IRenderFactory> renderFactory;
    ASSERT_TRUE(comMgr.CreateRender_GDI((IObjRef **)&renderFactory));
    ASSERT_TRUE(renderFactory);
    SApplication app(renderFactory, NULL);

    SHostWnd host;
    ASSERT_TRUE(host.CreateEx(NULL, WS_POPUP, 0, 0, 0, 100, 100, NULL));

    TestMenuEx menu;
    ASSERT_TRUE(menu.InitEmptyMenu());
    ASSERT_TRUE(menu.AppendMenu(0, 1001, "Parent"));
    ASSERT_TRUE(menu.AppendMenu(MF_POPUP, 0, "Sub"));

    SMenuEx *pSub = menu.GetSubMenu(1, FALSE);
    ASSERT_TRUE(pSub != NULL);
    ASSERT_TRUE(pSub->AppendMenu(0, 2001, "Open All Recent Files"));
    ASSERT_TRUE(pSub->AppendMenu(MF_SEPARATOR, 0, NULL));
    ASSERT_TRUE(pSub->AppendMenu(0, 2002, "Empty Recent Files List"));

    // The nested SMenuExRoot child is not an SMenuExItem; sobj_cast must return
    // NULL for it, while separators (SMenuExSep) are valid SMenuExItem objects.
    ASSERT_TRUE(pSub->GetMenuItemCount() >= 4);
    EXPECT_TRUE(pSub->GetMenuItem(0, FALSE) == NULL);
    EXPECT_TRUE(pSub->GetMenuItem(1, FALSE) != NULL);
    EXPECT_EQ(2001, pSub->GetMenuItem(1, FALSE)->GetID());
    EXPECT_TRUE(pSub->GetMenuItem(2, FALSE) != NULL);
    EXPECT_TRUE(pSub->GetMenuItem(2, FALSE)->IsClass(L"sep"));
    EXPECT_EQ(2002, pSub->GetMenuItem(3, FALSE)->GetID());

    // This is the exact WM_MENUSELECT sent by SMenuEx::OnSelItemChanged on
    // mouse hover; with the old OnMenuSelect it crashed with EXC_BAD_ACCESS.
    ::SendMessage(host.m_hWnd, WM_MENUSELECT,
                  MAKEWPARAM(2002, MF_MOUSESELECT), (LPARAM)pSub);

    // FindItem(-1, ...) is used by AppendMenu to mean "append"; it must not
    // fall back to FindChildByID2(-1).
    EXPECT_TRUE(menu.FindByCommand((UINT)-1) == NULL);
    host.DestroyWindow();
}

// Regression for SMenu::DeleteMenu(uPos, MF_BYPOSITION) on swinx/macOS:
// swinx BOOL is signed char, so passing uFlags & MF_BYPOSITION (0x400) directly
// as fByPosition truncated to 0 and fell back to FindItem(id) recursion over
// nested submenus (hang / stack overflow when rebuilding dynamic menus).
TEST(SMenuPositionTest, DeleteMenuByPositionWithPopupSubMenu)
{
    SComMgr2 comMgr("render-gdi");
    CAutoRefPtr<IRenderFactory> renderFactory;
    ASSERT_TRUE(comMgr.CreateRender_GDI((IObjRef **)&renderFactory));
    ASSERT_TRUE(renderFactory);
    SApplication app(renderFactory, NULL);

    SXmlDoc skinDoc;
    SXmlNode skinRoot = skinDoc.root().append_child(L"skin");
    SXmlNode cr = skinRoot.append_child(L"colorrect");
    cr.append_attribute(L"name").set_value(L"test.menu.skin");
    cr.append_attribute(L"normal").set_value(L"#FFFFFF");
    SAutoRefPtr<ISkinPool> skinPool(GETUIDEF->CreateSkinPool(TRUE), FALSE);
    ASSERT_TRUE(skinPool->LoadSkins(&skinRoot));
    GETUIDEF->PushSkinPool(skinPool);

    SXmlDoc xmlMenu;
    SXmlNode root = xmlMenu.root().append_child(L"menu");
    root.append_attribute(L"itemSkin").set_value(L"test.menu.skin");
    root.append_attribute(L"itemHeight").set_value(L"28");
    SXmlNode item1 = root.append_child(L"item");
    item1.append_attribute(L"id").set_value(L"1001");
    item1.append_attribute(L"text").set_value(L"Static");
    SXmlNode item2 = root.append_child(L"item");
    item2.append_attribute(L"text").set_value(L"Open Recent");
    SXmlNode recent = item2.append_child(L"item");
    recent.append_attribute(L"id").set_value(L"2001");
    recent.append_attribute(L"text").set_value(L"file.txt");
    root.append_child(L"sep");

    SMenu menu;
    ASSERT_TRUE(menu.LoadMenu2(&root));
    EXPECT_EQ(3, menu.GetMenuItemCount());
    EXPECT_TRUE(menu.DeleteMenu(2, MF_BYPOSITION));
    EXPECT_EQ(2, menu.GetMenuItemCount());
    EXPECT_TRUE(menu.DeleteMenu(1, MF_BYPOSITION));
    EXPECT_EQ(1, menu.GetMenuItemCount());
}

// Regression for SHostWnd::OnInitMenuPopup receiving a null/stale wParam during
// rapid menu switches: it must not be cast to SMenuEx* and dereferenced.
TEST(SMenuPositionTest, OnInitMenuPopupIgnoresNullMenu)
{
    SComMgr2 comMgr("render-gdi");
    CAutoRefPtr<IRenderFactory> renderFactory;
    ASSERT_TRUE(comMgr.CreateRender_GDI((IObjRef **)&renderFactory));
    ASSERT_TRUE(renderFactory);
    SApplication app(renderFactory, NULL);

    SHostWnd host;
    ASSERT_TRUE(host.CreateEx(NULL, WS_POPUP, 0, 0, 0, 100, 100, NULL));
    ::SendMessage(host.m_hWnd, WM_INITMENUPOPUP, (WPARAM)0, 0);
    host.DestroyWindow();
}
