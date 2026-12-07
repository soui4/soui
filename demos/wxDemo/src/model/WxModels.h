#pragma once

// Plain data objects. No UI types leak into this layer.

enum WxMessageType
{
    WxMsgTime = 0,
    WxMsgIn,
    WxMsgOut,
};

struct WxMessage
{
    WxMessageType type;
    SStringW text;

    WxMessage() : type(WxMsgTime) {}
    WxMessage(WxMessageType t, const SStringW &s) : type(t), text(s) {}
};

struct WxSession
{
    SStringW id;
    SStringW name;
    SStringW preview;
    SStringW time;
    int unread;
    BOOL pinned;
    int avatarIndex;
    std::vector<WxMessage> messages;

    WxSession()
        : unread(0), pinned(FALSE), avatarIndex(0)
    {
    }
};

struct WxContact
{
    SStringW name;
    SStringW wxid;
    SStringW region;
    SStringW signature;
    int avatarIndex;

    WxContact() : avatarIndex(0) {}
};

struct WxContactGroup
{
    SStringW title;
    std::vector<WxContact> items;
};

struct WxFavorite
{
    SStringW title;
    SStringW source;
    SStringW time;
    SStringW summary;
    int iconIndex;

    WxFavorite() : iconIndex(0) {}
};
