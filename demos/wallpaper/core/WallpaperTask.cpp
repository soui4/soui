#include "stdafx.h"
#include "WallpaperTask.h"
#include <commgr2.h>
#include <interface/SHttpClient-i.h>
#include <res.mgr/SResProvider.h>
#include <event/SNotifyCenter.h>

// 把 libcurl 的下载进度回调异步投递到 UI 线程，避免在工作线程直接碰控件。
class CHttpProgressCallback : public TObjRefImpl<IHttpCallback>
{
public:
    CHttpProgressCallback(int taskId, int kind, int resourceId, int page, int worker)
        : m_nTaskId(taskId)
        , m_nKind(kind)
        , m_nResourceId(resourceId)
        , m_nPage(page)
        , m_nWorker(worker)
        , m_nLastPercent(-1)
        , m_dwLastTick(0)
    {
    }

    STDMETHOD_(BOOL, OnDownloadCallback)(THIS_ DownloadState state,
                                          uint64_t nTotalSize, uint64_t nLoadSize)
    {
        if (state != DS_Start && state != DS_Loading)
            return TRUE;

        int nPercent = 0;
        if (nTotalSize > 0)
            nPercent = (int)(nLoadSize * 100 / nTotalSize);
        if (nPercent > 100)
            nPercent = 100;

        DWORD dwNow = GetTickCount();
        if (m_nLastPercent >= 0 && dwNow - m_dwLastTick < 120
            && nPercent - m_nLastPercent < 5)
            return TRUE;
        m_nLastPercent = nPercent;
        m_dwLastTick = dwNow;

        EventTaskProgress *evt = new EventTaskProgress(NULL);
        evt->taskId = m_nTaskId;
        evt->kind = m_nKind;
        evt->resourceId = m_nResourceId;
        evt->page = m_nPage;
        evt->worker = m_nWorker;
        evt->percent = nPercent;
        evt->bytes = (int)nLoadSize;
        evt->total = (int)nTotalSize;
        SNotifyCenter::getSingletonPtr()->FireEventAsync(evt);
        evt->Release();
        return TRUE;
    }

private:
    int m_nTaskId;
    int m_nKind;
    int m_nResourceId;
    int m_nPage;
    int m_nWorker;
    int m_nLastPercent;
    DWORD m_dwLastTick;
};

CWallpaperRunnable::CWallpaperRunnable(CTaskCenter *owner, int taskId, int kind,
                                       int priority, int page, int resourceId,
                                       const std::string &url, int worker)
    : SRunnable(owner)
    , m_pOwner(owner)
    , m_nTaskId(taskId)
    , m_nKind(kind)
    , m_nPriority(priority)
    , m_nPage(page)
    , m_nResourceId(resourceId)
    , m_nWorker(worker)
    , m_strUrl(url)
{
    const char *pszKind = "META";
    if (m_nKind == WPT_THUMB)
        pszKind = "THUMB";
    else if (m_nKind == WPT_DETAIL)
        pszKind = "DETAIL";
    else if (m_nKind == WPT_PREFETCH)
        pszKind = "PREFETCH";
    sprintf(m_szInfo, "%s #%d p%d", pszKind, m_nTaskId, m_nPage);
}

STDMETHODIMP_(IRunnable *) CWallpaperRunnable::clone(CTHIS) SCONST
{
    return new CWallpaperRunnable(m_pOwner, m_nTaskId, m_nKind, m_nPriority,
                                  m_nPage, m_nResourceId, m_strUrl, m_nWorker);
}

STDMETHODIMP_(const char *) CWallpaperRunnable::getClassInfo(CTHIS) SCONST
{
    return m_szInfo;
}

STDMETHODIMP_(void) CWallpaperRunnable::run(THIS)
{
    DWORD dwStart = GetTickCount();
    SStringA data;
    bool bCacheHit = false;
    bool bSuccess = false;
    int nHttpCode = 0;

    if (m_nKind != WPT_META)
        bCacheHit = m_pOwner->readCache(m_strUrl, data);

    if (!bCacheHit)
    {
        // 每个任务独占一个组件管理器，避免多个 worker 共享同一个 COM 工厂。
        // 图片 CDN 偶发 TLS 握手失败，重试一次再判定失败。
        for (int nAttempt = 0; nAttempt < 2 && !bSuccess; nAttempt++)
        {
            SComMgr2 comMgr;
            SAutoRefPtr<IHttpClient> httpClient;
            SAutoRefPtr<IHttpCallback> progress;
            if (comMgr.CreateHttpClient((IObjRef **)&httpClient))
            {
                httpClient->SetTimeOut(8000, 8000, 12000);
                if (m_nKind != WPT_META)
                {
                    progress.Attach(new CHttpProgressCallback(m_nTaskId, m_nKind,
                                                              m_nResourceId, m_nPage, m_nWorker));
                    httpClient->SetDownloadCallback(progress);
                }
                bSuccess = httpClient->Request(&data, m_strUrl.c_str(), Hr_Get) ? true : false;
                nHttpCode = httpClient->GetHttpCode();
            }
        }
        if (bSuccess && m_nKind != WPT_META && data.GetLength() > 0)
            m_pOwner->writeCache(m_strUrl, data);
    }
    else
    {
        bSuccess = data.GetLength() > 0;
        nHttpCode = 200;
    }

    SAutoRefPtr<IBitmapS> img;
    if (bSuccess && m_nKind != WPT_META && data.GetLength() > 0)
        img.Attach(SResLoadFromMemory::LoadImage((LPVOID)data.c_str(), data.GetLength()));
    if (m_nKind != WPT_META && !img)
        bSuccess = false;

    int nElapsed = (int)(GetTickCount() - dwStart);
    int nBytes = data.GetLength();

    EventTaskDone *evt = new EventTaskDone(NULL);
    evt->taskId = m_nTaskId;
    evt->kind = m_nKind;
    evt->worker = m_nWorker;
    evt->priority = m_nPriority;
    evt->page = m_nPage;
    evt->resourceId = m_nResourceId;
    evt->url = m_strUrl;
    evt->data = data;
    evt->image = img;
    evt->success = bSuccess;
    evt->cacheHit = bCacheHit;
    evt->elapsedMs = nElapsed;
    evt->httpCode = nHttpCode;
    SNotifyCenter::getSingletonPtr()->FireEventAsync(evt);
    evt->Release();

    m_pOwner->onTaskFinished(m_nWorker, bSuccess, bCacheHit,
                             nElapsed, nBytes, m_strUrl);
}
