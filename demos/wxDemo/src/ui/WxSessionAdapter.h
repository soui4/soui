#pragma once
#include "WxViewModel.h"

class WxSessionAdapter : public SAdapterBase
{
public:
    struct IListener
    {
        virtual void OnSessionSelected(int pos) = 0;
    };

    WxSessionAdapter(WxViewModel *vm, IListener *listener);

    virtual int WINAPI getCount();
    virtual void WINAPI getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate);

private:
    BOOL OnItemClick(EventArgs *e);

private:
    WxViewModel *m_vm;
    IListener *m_listener;
};
