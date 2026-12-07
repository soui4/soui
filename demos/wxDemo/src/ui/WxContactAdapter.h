#pragma once
#include "WxViewModel.h"

class WxContactAdapter : public SAdapterBase
{
public:
    struct IListener
    {
        virtual void OnContactSelected(int group, int item) = 0;
    };

    WxContactAdapter(WxViewModel *vm, IListener *listener);
    void Rebuild();
    // Row heights are dp values measured by hand, so the host must push the
    // current UI scale in (pItem->GetScale() is still 100 before insertion).
    void SetScale(int nScale) { m_nScale = nScale > 0 ? nScale : 100; }

    virtual int WINAPI getCount();
    virtual int WINAPI getViewTypeCount();
    virtual int WINAPI getItemViewType(int position, DWORD dwState);
    virtual void WINAPI getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate);
    virtual void WINAPI getViewDesiredSize(SIZE *ret, int position, SItemPanel *pItem, int wid, int hei);

private:
    BOOL OnItemClick(EventArgs *e);

private:
    struct Row
    {
        int group;
        int item; // -1 for group header
        Row(int g, int i) : group(g), item(i) {}
    };

    WxViewModel *m_vm;
    IListener *m_listener;
    int m_nScale;
    std::vector<Row> m_rows;
};
