#pragma once
#ifndef WP_WORKERADAPTER_H
#define WP_WORKERADAPTER_H

#include "../core/TaskCenter.h"

class CWorkerAdapter : public SAdapterBase
{
public:
    explicit CWorkerAdapter(CTaskCenter *pTaskCenter);

protected:
    STDMETHOD_(int, getCount)();
    STDMETHOD_(void, getView)(int position, SItemPanel *pItem, SXmlNode xmlTemplate);

private:
    CTaskCenter *m_pTaskCenter;
};
#endif // WP_WORKERADAPTER_H
