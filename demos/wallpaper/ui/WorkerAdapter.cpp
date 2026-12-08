#include "stdafx.h"
#include "WorkerAdapter.h"

CWorkerAdapter::CWorkerAdapter(CTaskCenter *pTaskCenter)
    : m_pTaskCenter(pTaskCenter)
{
}

int CWorkerAdapter::getCount()
{
    return m_pTaskCenter ? m_pTaskCenter->getWorkerCount() : 0;
}

void CWorkerAdapter::getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate)
{
    if (pItem->GetChildrenCount() == 0)
        pItem->InitFromXml(&xmlTemplate);

    SWindow *pName = pItem->FindChildByName(L"worker_name");
    SWindow *pState = pItem->FindChildByName(L"worker_state");
    SWindow *pTask = pItem->FindChildByName(L"worker_task");
    SWindow *pStat = pItem->FindChildByName(L"worker_stat");
    if (!pName || !pState || !pTask || !pStat)
        return;

    char szName[48] = {0};
    char szTask[128] = {0};
    int nQueue = 0, nDone = 0, nFailed = 0;
    if (!m_pTaskCenter || !m_pTaskCenter->getWorkerInfo(position, szName, sizeof(szName),
                                                         szTask, sizeof(szTask),
                                                         nQueue, nDone, nFailed))
        return;

    pName->SetWindowTextU8(szName);

    SStringT strState;
    SStringA strTask;
    if (szTask[0])
    {
        strState = _T("BUSY");
        pState->SetAttribute(L"colorText", L"#63e6be");
        strTask = szTask;
    }
    else
    {
        strState = nQueue > 0 ? _T("PENDING") : _T("IDLE");
        pState->SetAttribute(L"colorText", nQueue > 0 ? L"#f0b429" : L"#77849a");
        strTask = nQueue > 0 ? "tasks in queue" : "waiting for tasks";
    }
    pState->SetWindowText(strState);
    pTask->SetWindowTextU8(strTask);

    SStringT strStat;
    strStat.Format(_T("queue %d  ·  done %d  ·  failed %d"), nQueue, nDone, nFailed);
    pStat->SetWindowText(strStat);
}
