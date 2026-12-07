#include "stdafx.h"
#include "WxContactAdapter.h"

WxContactAdapter::WxContactAdapter(WxViewModel *vm, IListener *listener)
    : m_vm(vm), m_listener(listener), m_nScale(100)
{
    Rebuild();
}

void WxContactAdapter::Rebuild()
{
    m_rows.clear();
    if (!m_vm)
        return;
    for (int g = 0; g < m_vm->GetContactGroupCount(); ++g)
    {
        const WxContactGroup *group = m_vm->GetContactGroupAt(g);
        if (!group)
            continue;
        m_rows.push_back(Row(g, -1));
        for (size_t i = 0; i < group->items.size(); ++i)
            m_rows.push_back(Row(g, static_cast<int>(i)));
    }
}

int WINAPI WxContactAdapter::getCount()
{
    return static_cast<int>(m_rows.size());
}

int WINAPI WxContactAdapter::getViewTypeCount()
{
    return 2;
}

int WINAPI WxContactAdapter::getItemViewType(int position, DWORD dwState)
{
    if (position < 0 || position >= static_cast<int>(m_rows.size()))
        return 0;
    return m_rows[position].item < 0 ? 0 : 1;
}

void WINAPI WxContactAdapter::getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate)
{
    if (position < 0 || position >= static_cast<int>(m_rows.size()) || !m_vm)
        return;
    const Row &row = m_rows[position];

    if (pItem->GetChildrenCount() == 0)
    {
        SXmlNode node = xmlTemplate.child(row.item < 0 ? L"item_header" : L"item_contact");
        pItem->InitFromXml(&node);
        if (row.item >= 0)
            pItem->GetEventSet()->subscribeEvent(EventItemPanelClick::EventID,
                Subscriber(&WxContactAdapter::OnItemClick, this));
    }

    const WxContactGroup *group = m_vm->GetContactGroupAt(row.group);
    if (!group)
        return;

    if (row.item < 0)
    {
        SStatic *pTitle = pItem->FindChildByName2<SStatic>(L"group_title");
        if (pTitle)
            pTitle->SetWindowText(S_CW2T(group->title));
    }
    else if (row.item < static_cast<int>(group->items.size()))
    {
        const WxContact &contact = group->items[row.item];
        SImageWnd *pAvatar = pItem->FindChildByName2<SImageWnd>(L"item_avatar");
        SStatic *pInitial = pItem->FindChildByName2<SStatic>(L"item_avatar_text");
        SStatic *pName = pItem->FindChildByName2<SStatic>(L"item_name");
        if (pAvatar)
            pAvatar->SetIcon(contact.avatarIndex % 8);
        if (pInitial)
            pInitial->SetWindowText(S_CW2T(contact.name.Left(1)));
        if (pName)
            pName->SetWindowText(S_CW2T(contact.name));
    }
}

void WINAPI WxContactAdapter::getViewDesiredSize(SIZE *ret, int position, SItemPanel *pItem, int wid, int hei)
{
    ret->cx = 0;
    // 30dp for a group header, 56dp for a contact row (see side_contacts.xml).
    ret->cy = (getItemViewType(position, 0) == 0 ? 30 : 56) * m_nScale / 100;
}

BOOL WxContactAdapter::OnItemClick(EventArgs *e)
{
    EventItemPanelClick *evt = sobj_cast<EventItemPanelClick>(e);
    if (!evt)
        return FALSE;
    SItemPanel *panel = sobj_cast<SItemPanel>(evt->sender);
    if (!panel || !m_listener)
        return FALSE;
    int pos = static_cast<int>(panel->GetItemIndex());
    if (pos < 0 || pos >= static_cast<int>(m_rows.size()))
        return FALSE;
    m_listener->OnContactSelected(m_rows[pos].group, m_rows[pos].item);
    return TRUE;
}
