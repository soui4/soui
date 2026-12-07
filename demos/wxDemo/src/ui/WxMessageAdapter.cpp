#include "stdafx.h"
#include "WxMessageAdapter.h"
#include "WxEmoji.h"

// Emoji bubbles: one row of 28dp faces, 6dp apart, 12dp padding each side.
static const int kEmojiMaxPerRow = 4;
static const int kEmojiFaceDp = 28;
static const int kEmojiGapDp = 6;
static const int kEmojiPadDp = 12;

WxMessageAdapter::WxMessageAdapter(WxViewModel *vm) : m_vm(vm), m_nScale(100)
{
}

void WxMessageAdapter::SetScale(int nScale)
{
    m_nScale = nScale > 0 ? nScale : 100;
}

const wchar_t *WxMessageAdapter::TemplateName(int type)
{
    if (type == WxMsgIn)
        return L"item_in";
    if (type == WxMsgOut)
        return L"item_out";
    return L"item_time";
}

// Design-unit helpers: all geometry below is expressed in dp (the layout unit
// used by the XML) and converted with the item's current scale.
int WxMessageAdapter::ToPx(int nDp, int nScale)
{
    if (nScale <= 0)
        nScale = 100;
    return nDp * nScale / 100;
}

int WxMessageAdapter::EstimateLines(const SStringW &text, int availableWidth, int nScale)
{
    const int kCharWidth = 14; // 与 font size:14 对应的估算字宽（dp）
    int textWidth = availableWidth - ToPx(24, nScale);
    if (textWidth < ToPx(60, nScale))
        textWidth = ToPx(60, nScale);
    int charsPerLine = textWidth / ToPx(kCharWidth, nScale);
    if (charsPerLine < 8)
        charsPerLine = 8;
    int len = text.GetLength();
    int lines = (len + charsPerLine - 1) / charsPerLine;
    if (lines < 1)
        lines = 1;
    if (lines > 5)
        lines = 5;
    return lines;
}

int WxMessageAdapter::EmojiBubbleHeightDp()
{
    return kEmojiFaceDp + 20;
}

int WINAPI WxMessageAdapter::getCount()
{
    return m_vm ? m_vm->GetMessageCount() : 0;
}

int WINAPI WxMessageAdapter::getViewTypeCount()
{
    return 3;
}

int WINAPI WxMessageAdapter::getItemViewType(int position, DWORD dwState)
{
    const WxMessage *msg = m_vm ? m_vm->GetMessageAt(position) : NULL;
    return msg ? static_cast<int>(msg->type) : static_cast<int>(WxMsgTime);
}

void WINAPI WxMessageAdapter::getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate)
{
    const WxMessage *msg = m_vm ? m_vm->GetMessageAt(position) : NULL;
    if (!msg)
        return;

    if (pItem->GetChildrenCount() == 0)
    {
        SXmlNode node = xmlTemplate.child(TemplateName(msg->type));
        pItem->InitFromXml(&node);
    }

    if (msg->type == WxMsgTime)
    {
        SStatic *pTime = pItem->FindChildByName2<SStatic>(L"time_text");
        if (pTime)
            pTime->SetWindowText(S_CW2T(msg->text));
        return;
    }

    SWindow *pBubble = pItem->FindChildByName(L"item_bubble");
    SWindow *pText = pItem->FindChildByName(L"item_text");
    SWindow *pAvatar = pItem->FindChildByName(L"item_avatar");
    SWindow *pAvatarText = pItem->FindChildByName(L"item_avatar_text");
    const WxSession *session = m_vm->GetCurrentSession();

    if (pAvatarText && session)
        static_cast<SStatic *>(pAvatarText)->SetWindowText(S_CW2T(session->name.Left(1)));

    if (!pBubble)
        return;

    int nScale = m_nScale;
    int itemWidth = pItem->GetClientRect().Width();
    int maxBubble = itemWidth - ToPx(130, nScale);
    int nCap = ToPx(420, nScale);
    if (maxBubble > nCap)
        maxBubble = nCap;
    if (maxBubble < ToPx(140, nScale))
        maxBubble = ToPx(140, nScale);

    // A message made of nothing but emoji codes is painted as sprite frames,
    // so its bubble is sized from the frame count instead of the text.
    int emojiIdx[kEmojiMaxPerRow];
    int nEmoji = WxParseEmojiOnly(msg->text.c_str(), (int)msg->text.GetLength(), emojiIdx, kEmojiMaxPerRow);

    int lines = 1;
    int bubbleHeight = 0;
    int bubbleWidth = 0;
    if (nEmoji > 0)
    {
        bubbleWidth = ToPx(kEmojiPadDp * 2 + kEmojiFaceDp * nEmoji + kEmojiGapDp * (nEmoji - 1), nScale);
        bubbleHeight = ToPx(EmojiBubbleHeightDp(), nScale);
    }
    else
    {
        lines = EstimateLines(msg->text, maxBubble, nScale);
        bubbleHeight = ToPx(18, nScale) + lines * ToPx(20, nScale);
        bubbleWidth = (msg->text.GetLength() + 2) * ToPx(14, nScale) + ToPx(24, nScale);
        if (bubbleWidth > maxBubble)
            bubbleWidth = maxBubble;
        if (bubbleWidth < ToPx(70, nScale))
            bubbleWidth = ToPx(70, nScale);
    }

    CRect rcBubble;
    CRect rcText;
    CRect rcAvatar;
    if (msg->type == WxMsgIn)
    {
        rcBubble.left = ToPx(56, nScale);
        rcBubble.top = ToPx(10, nScale);
        rcBubble.right = rcBubble.left + bubbleWidth;
        rcBubble.bottom = rcBubble.top + bubbleHeight;
        rcAvatar.left = ToPx(12, nScale);
        rcAvatar.right = ToPx(48, nScale);
    }
    else
    {
        rcBubble.right = itemWidth - ToPx(56, nScale);
        rcBubble.left = rcBubble.right - bubbleWidth;
        rcBubble.top = ToPx(10, nScale);
        rcBubble.bottom = rcBubble.top + bubbleHeight;
        rcAvatar.right = itemWidth - ToPx(12, nScale);
        rcAvatar.left = rcAvatar.right - ToPx(36, nScale);
    }
    rcAvatar.top = ToPx(10, nScale);
    rcAvatar.bottom = ToPx(46, nScale);

    rcText.left = rcBubble.left + ToPx(12, nScale);
    rcText.top = rcBubble.top + ToPx(9, nScale);
    rcText.right = rcBubble.right - ToPx(12, nScale);
    rcText.bottom = rcBubble.bottom - ToPx(9, nScale);

    pBubble->Move(&rcBubble);
    if (pText)
    {
        pText->SetVisible(nEmoji == 0);
        if (nEmoji == 0)
        {
            pText->Move(&rcText);
            static_cast<SStatic *>(pText)->SetWindowText(S_CW2T(msg->text));
        }
    }

    static const wchar_t *kEmojiSlots[kEmojiMaxPerRow] = {
        L"item_emoji0", L"item_emoji1", L"item_emoji2", L"item_emoji3"};
    for (int i = 0; i < kEmojiMaxPerRow; ++i)
    {
        SImageWnd *pFace = pItem->FindChildByName2<SImageWnd>(kEmojiSlots[i]);
        if (!pFace)
            continue;
        if (i >= nEmoji)
        {
            pFace->SetVisible(FALSE);
            continue;
        }
        pFace->SetVisible(TRUE);
        pFace->SetIcon(emojiIdx[i]);
        CRect rcFace(0, 0, 0, 0);
        rcFace.left = rcBubble.left + ToPx(kEmojiPadDp + i * (kEmojiFaceDp + kEmojiGapDp), nScale);
        rcFace.top = rcBubble.top + ToPx(10, nScale);
        rcFace.right = rcFace.left + ToPx(kEmojiFaceDp, nScale);
        rcFace.bottom = rcFace.top + ToPx(kEmojiFaceDp, nScale);
        pFace->Move(&rcFace);
    }
    if (pAvatar)
        pAvatar->Move(&rcAvatar);
    if (pAvatarText)
        pAvatarText->Move(&rcAvatar);
}

void WINAPI WxMessageAdapter::getViewDesiredSize(SIZE *ret, int position, SItemPanel *pItem, int wid, int hei)
{
    const WxMessage *msg = m_vm ? m_vm->GetMessageAt(position) : NULL;
    if (!msg || msg->type == WxMsgTime)
    {
        ret->cx = 0;
        ret->cy = ToPx(32, m_nScale);
        return;
    }
    int nScale = m_nScale;
    int emojiIdx[kEmojiMaxPerRow];
    int nEmoji = WxParseEmojiOnly(msg->text.c_str(), (int)msg->text.GetLength(), emojiIdx, kEmojiMaxPerRow);
    if (nEmoji > 0)
    {
        ret->cx = 0;
        ret->cy = ToPx(10 + EmojiBubbleHeightDp() + 8, nScale);
        return;
    }
    int maxBubble = wid - ToPx(130, nScale);
    int nCap = ToPx(420, nScale);
    if (maxBubble > nCap)
        maxBubble = nCap;
    if (maxBubble < ToPx(140, nScale))
        maxBubble = ToPx(140, nScale);
    int lines = EstimateLines(msg->text, maxBubble, nScale);
    ret->cx = 0;
    ret->cy = ToPx(28, nScale) + lines * ToPx(20, nScale);
}
