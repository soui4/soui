#include "stdafx.h"
#include "WxEmojiMenuAdapter.h"
#include "WxEmoji.h"

WxEmojiMenuAdapter::WxEmojiMenuAdapter(IListener *pListener) : m_pListener(pListener)
{
}

int WINAPI WxEmojiMenuAdapter::getCount()
{
    return kWxEmojiCount;
}

void WINAPI WxEmojiMenuAdapter::getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate)
{
    if (!pItem)
        return;

    // The tile template lives in the menu XML; instantiate it once per item and
    // subscribe to the click here so every tile reports its own position.
    // Pass the <template> node itself (same as the old CEmotionTileViewAdapter):
    // InitFromXml expands the template's children into the item panel, so the
    // caller must not dig into first_child()/child() by hand.
    if (pItem->GetChildrenCount() == 0)
    {
        pItem->InitFromXml(&xmlTemplate);
        pItem->GetEventSet()->subscribeEvent(
            EventItemPanelClick::EventID, Subscriber(&WxEmojiMenuAdapter::OnItemClick, this));
    }

    SImageWnd *pFace = pItem->FindChildByName2<SImageWnd>(L"emotion");
    if (pFace)
        pFace->SetIcon(position < kWxEmojiCount ? position : 0);
}

BOOL WxEmojiMenuAdapter::OnItemClick(EventArgs *e)
{
    EventItemPanelClick *pClick = sobj_cast<EventItemPanelClick>(e);
    if (!pClick)
        return FALSE;

    SItemPanel *pItem = sobj_cast<SItemPanel>(pClick->sender);
    if (!pItem)
        return TRUE;

    int index = static_cast<int>(pItem->GetItemIndex());
    if (m_pListener && index >= 0 && index < kWxEmojiCount)
        m_pListener->OnEmojiMenuPicked(index);
    return TRUE;
}
