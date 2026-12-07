#pragma once
#include "WxViewModel.h"

// Virtualized message list: three view types (time / incoming / outgoing) and
// variable row heights. Only visible rows are instantiated by SListView.
class WxMessageAdapter : public SAdapterBase
{
public:
    explicit WxMessageAdapter(WxViewModel *vm);

    // The adapter is asked for item geometry before the fresh SItemPanel is
    // attached to the window tree, so pItem->GetScale() is still 100 there.
    // The host pushes the real scale in instead.
    void SetScale(int nScale);

    virtual int WINAPI getCount();
    virtual int WINAPI getViewTypeCount();
    virtual int WINAPI getItemViewType(int position, DWORD dwState);
    virtual void WINAPI getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate);
    virtual void WINAPI getViewDesiredSize(SIZE *ret, int position, SItemPanel *pItem, int wid, int hei);

private:
    static const wchar_t *TemplateName(int type);
    // Text measurement is done in design units (dp) and scaled to pixels with
    // the item's current scale, so the estimate stays correct at 125%-300%.
    static int EstimateLines(const SStringW &text, int availableWidth, int nScale);
    static int ToPx(int nDp, int nScale);
    // Height of a one-row emoji bubble (4 faces max) in dp.
    static int EmojiBubbleHeightDp();

private:
    WxViewModel *m_vm;
    int m_nScale;
};
