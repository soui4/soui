#include "stdafx.h"
#include "WxFavoriteAdapter.h"

WxFavoriteAdapter::WxFavoriteAdapter(WxViewModel *vm, IListener *listener)
    : m_vm(vm), m_listener(listener)
{
}

int WINAPI WxFavoriteAdapter::getCount()
{
    return m_vm ? m_vm->GetFavoriteCount() : 0;
}

void WINAPI WxFavoriteAdapter::getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate)
{
    if (pItem->GetChildrenCount() == 0)
    {
        pItem->InitFromXml(&xmlTemplate);
        pItem->GetEventSet()->subscribeEvent(EventItemPanelClick::EventID,
            Subscriber(&WxFavoriteAdapter::OnItemClick, this));
    }
    if (!m_vm)
        return;
    const WxFavorite *fav = m_vm->GetFavoriteAt(position);
    if (!fav)
        return;

    SImageWnd *pIcon = pItem->FindChildByName2<SImageWnd>(L"item_icon");
    SStatic *pTitle = pItem->FindChildByName2<SStatic>(L"item_title");
    SStatic *pSource = pItem->FindChildByName2<SStatic>(L"item_source");
    if (pIcon)
        pIcon->SetIcon(fav->iconIndex % 6);
    if (pTitle)
        pTitle->SetWindowText(S_CW2T(fav->title));
    if (pSource)
        pSource->SetWindowText(S_CW2T(fav->source + L"  |  " + fav->time));
}

BOOL WxFavoriteAdapter::OnItemClick(EventArgs *e)
{
    EventItemPanelClick *evt = sobj_cast<EventItemPanelClick>(e);
    if (!evt)
        return FALSE;
    SItemPanel *panel = sobj_cast<SItemPanel>(evt->sender);
    if (!panel || !m_listener)
        return FALSE;
    m_listener->OnFavoriteSelected(static_cast<int>(panel->GetItemIndex()));
    return TRUE;
}
