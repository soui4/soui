#pragma once

// Adapter for the emoji picker that lives inside an SMenuEx popup menu
// (resource "smenuex:emoji"). It is the port of the old demo's
// CEmotionTileViewAdapter: the menu XML owns the tileview and its template,
// this class only maps a tile position onto one frame of the emoji sprite and
// forwards clicks back to the window.
class WxEmojiMenuAdapter : public SAdapterBase
{
public:
    struct IListener
    {
        virtual void OnEmojiMenuPicked(int index) = 0;
    };

    explicit WxEmojiMenuAdapter(IListener *pListener);

    virtual int WINAPI getCount();
    virtual void WINAPI getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate);

private:
    BOOL OnItemClick(EventArgs *e);

private:
    IListener *m_pListener;
};
