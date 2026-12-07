#include "stdafx.h"
#include "WxSessionAdapter.h"

WxSessionAdapter::WxSessionAdapter(WxViewModel *vm, IListener *listener)
    : m_vm(vm), m_listener(listener)
{
}

int WINAPI WxSessionAdapter::getCount()
{
    return m_vm ? m_vm->GetSessionCount() : 0;
}

void WINAPI WxSessionAdapter::getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate)
{
    if (pItem->GetChildrenCount() == 0)
    {
        pItem->InitFromXml(&xmlTemplate);
        pItem->GetEventSet()->subscribeEvent(EventItemPanelClick::EventID,
            Subscriber(&WxSessionAdapter::OnItemClick, this));
    }
    if (!m_vm)
        return;

    const WxSession *session = m_vm->GetSessionAt(position);
    if (!session)
        return;

    SImageWnd *pAvatar = pItem->FindChildByName2<SImageWnd>(L"item_avatar");
    SStatic *pInitial = pItem->FindChildByName2<SStatic>(L"item_avatar_text");
    SStatic *pName = pItem->FindChildByName2<SStatic>(L"item_name");
    SStatic *pPreview = pItem->FindChildByName2<SStatic>(L"item_preview");
    SStatic *pTime = pItem->FindChildByName2<SStatic>(L"item_time");
    SWindow *pBadge = pItem->FindChildByName(L"item_badge");
    SStatic *pBadgeText = pItem->FindChildByName2<SStatic>(L"item_badge_text");
    SWindow *pPin = pItem->FindChildByName(L"item_pin");

    if (pAvatar)
        pAvatar->SetIcon(session->avatarIndex % 8);
    if (pInitial)
        pInitial->SetWindowText(S_CW2T(session->name.Left(1)));
    if (pName)
        pName->SetWindowText(S_CW2T(session->name));
    if (pPreview)
        pPreview->SetWindowText(S_CW2T(session->preview));
    if (pTime)
        pTime->SetWindowText(S_CW2T(session->time));
    if (pBadge)
        pBadge->SetAttribute(L"show", session->unread > 0 ? L"1" : L"0");
    if (pBadgeText && session->unread > 0)
        pBadgeText->SetWindowText(S_CW2T(SStringW().Format(L"%d", session->unread > 99 ? 99 : session->unread)));
    if (pPin)
        pPin->SetAttribute(L"show", session->pinned ? L"1" : L"0");
}

BOOL WxSessionAdapter::OnItemClick(EventArgs *e)
{
    EventItemPanelClick *evt = sobj_cast<EventItemPanelClick>(e);
    if (!evt)
        return FALSE;
    SItemPanel *panel = sobj_cast<SItemPanel>(evt->sender);
    if (!panel || !m_listener)
        return FALSE;
    int pos = static_cast<int>(panel->GetItemIndex());
    m_listener->OnSessionSelected(pos);
    return TRUE;
}
