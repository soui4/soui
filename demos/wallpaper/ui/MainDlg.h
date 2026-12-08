#pragma once
#ifndef WP_MAINDLG_H
#define WP_MAINDLG_H

#include <event/SNotifyCenter.h>
#include "../core/TaskCenter.h"
#include "GalleryAdapter.h"
#include "WorkerAdapter.h"
#include "ImageViewerDlg.h"

class CMainDlg : public SHostWnd, public TAutoEventMapReg<CMainDlg>, public SDpiHandler<CMainDlg>
{
public:
    CMainDlg();
    ~CMainDlg();

    void OnClose();
    void OnMaximize();
    void OnRestore();
    void OnMinimize();
    void OnSize(UINT nType, CSize size);
    int OnCreate(LPCREATESTRUCT lpCreateStruct);
    BOOL OnInitDialog(HWND wndFocus, LPARAM lInitParam);
    void OnTimer(UINT_PTR nIDEvent);
    BOOL OnGalleryScroll(EventArgs *e);
    BOOL OnGalleryEventOfPanel(EventArgs *e);

protected:
    void OnTaskDone(EventArgs *e);
    void OnTaskProgress(EventArgs *e);

    void OnBtnRefresh();
    void OnBtnPrevPage();
    void OnBtnNextPage();
    void OnBtnWorkerMinus();
    void OnBtnWorkerPlus();
    void OnBtnPriorityHigh();
    void OnBtnPriorityLow();
    void OnBtnClearCache();

    EVENT_MAP_BEGIN()
        EVENT_HANDLER(EventTaskDone::EventID, OnTaskDone)
        EVENT_HANDLER(EventTaskProgress::EventID, OnTaskProgress)
        EVENT_NAME_HANDLER(L"gallery", EventOfPanel::EventID, OnGalleryEventOfPanel)
        EVENT_NAME_COMMAND(L"btn_close", OnClose)
        EVENT_NAME_COMMAND(L"btn_min", OnMinimize)
        EVENT_NAME_COMMAND(L"btn_max", OnMaximize)
        EVENT_NAME_COMMAND(L"btn_restore", OnRestore)
        EVENT_NAME_COMMAND(L"btn_refresh", OnBtnRefresh)
        EVENT_NAME_COMMAND(L"btn_prev", OnBtnPrevPage)
        EVENT_NAME_COMMAND(L"btn_next", OnBtnNextPage)
        EVENT_NAME_COMMAND(L"btn_worker_minus", OnBtnWorkerMinus)
        EVENT_NAME_COMMAND(L"btn_worker_plus", OnBtnWorkerPlus)
        EVENT_NAME_COMMAND(L"btn_priority_high", OnBtnPriorityHigh)
        EVENT_NAME_COMMAND(L"btn_priority_low", OnBtnPriorityLow)
        EVENT_NAME_COMMAND(L"btn_clear_cache", OnBtnClearCache)
    EVENT_MAP_END2(SHostWnd)

    BEGIN_MSG_MAP_EX(CMainDlg)
        CHAIN_MSG_MAP(SDpiHandler<CMainDlg>)
        MSG_WM_CREATE(OnCreate)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        MSG_WM_SIZE(OnSize)
        MSG_WM_TIMER(OnTimer)
        CHAIN_MSG_MAP(SHostWnd)
        REFLECT_NOTIFICATIONS_EX()
    END_MSG_MAP()

private:
    void setStatusU8(const char *pszText);
	void setStatus(const TCHAR *pszText);
    void updatePageText();
    void updateWorkerText();
    void syncVisibleTasks();
    void updateProgress();

private:
    CTaskCenter m_taskCenter;
    SAutoRefPtr<CGalleryAdapter> m_galleryAdapter;
    SAutoRefPtr<CWorkerAdapter> m_workerAdapter;
    int m_page;
    int m_prefetchPage;
    CImageViewerDlg m_viewer;
    STileView *m_pGallery;
};
#endif // WP_MAINDLG_H
