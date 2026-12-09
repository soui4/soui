#include "stdafx.h"     // 换成用户项目自己的预编译头
#include "async_task_center.h"
#include <event/SNotifyCenter.h>
#include <res.mgr/SResProvider.h>

// 进度回调用：libcurl 在 worker 线程高频触发，节流后再异步发事件。
class CAppHttpProgress : public TObjRefImpl<IHttpCallback>
{
public:
    CAppHttpProgress(int taskId, int resourceId)
        : m_nTaskId(taskId)
        , m_nResourceId(resourceId)
        , m_nLastPercent(-1)
        , m_dwLastTick(0)
    {}

    STDMETHOD_(BOOL, OnDownloadCallback)(THIS_ DownloadState state,
                                          uint64_t nTotalSize, uint64_t nLoadSize)
    {
        if (state != DS_Start && state != DS_Loading)
            return TRUE;

        int nPercent = nTotalSize > 0 ? (int)(nLoadSize * 100 / nTotalSize) : 0;
        if (nPercent > 100)
            nPercent = 100;

        DWORD dwNow = GetTickCount();
        if (m_nLastPercent >= 0 && dwNow - m_dwLastTick < 120
            && nPercent - m_nLastPercent < 5)
            return TRUE;
        m_nLastPercent = nPercent;
        m_dwLastTick = dwNow;

        EventAppTaskProgress *evt = new EventAppTaskProgress(NULL);
        evt->taskId = m_nTaskId;
        evt->resourceId = m_nResourceId;
        evt->percent = nPercent;
        SNotifyCenter::getSingletonPtr()->FireEventAsync(evt);
        evt->Release();     // FireEventAsync 内部已 AddRef
        return TRUE;
    }

private:
    int m_nTaskId;
    int m_nResourceId;
    int m_nLastPercent;
    DWORD m_dwLastTick;
};

//////////////////////////////////////////////////////////////////////////
// CAppTaskCenter

CAppTaskCenter::CAppTaskCenter()
    : m_nWorkers(0)
    , m_nextTaskId(0)
{
}

CAppTaskCenter::~CAppTaskCenter()
{
    stop();
}

void CAppTaskCenter::start(int nWorkers)
{
    if (nWorkers < 1)
        nWorkers = 1;
    if (nWorkers > APP_MAX_WORKERS)
        nWorkers = APP_MAX_WORKERS;

    stop();

    for (int i = 0; i < nWorkers; i++)
    {
        IObjRef *pObj = NULL;
        if (m_comMgr.CreateTaskLoop(&pObj))
        {
            m_workers[i].Attach(static_cast<ITaskLoop *>(pObj));
            char szName[32] = {0};
            sprintf(szName, "app-worker-%02d", i + 1);
            m_workers[i]->start(szName, Normal);
            m_nWorkers++;
        }
    }
}

void CAppTaskCenter::stop()
{
    for (int i = 0; i < APP_MAX_WORKERS; i++)
    {
        if (m_workers[i])
        {
            m_workers[i]->stop();
            m_workers[i] = NULL;
        }
    }
    m_nWorkers = 0;
    SAutoLock lock(m_cs);
    m_pending.clear();
    m_failed.clear();
}

std::string CAppTaskCenter::taskKey(int kind, int resourceId, const std::string &url) const
{
    // 用业务请求标识做去重键；这里简单地把三样拼起来。
    char szBuf[32] = {0};
    sprintf(szBuf, "%d:%d:", kind, resourceId);
    return std::string(szBuf) + url;
}

int CAppTaskCenter::pickWorker() const
{
    int nBest = 0;
    int nMin = 1000000;
    for (int i = 0; i < m_nWorkers; i++)
    {
        if (!m_workers[i])
            continue;
        int nQueue = m_workers[i]->getTaskCount();
        if (nQueue < nMin)
        {
            nMin = nQueue;
            nBest = i;
        }
    }
    return nBest;
}

void CAppTaskCenter::submit(int kind, int priority, int resourceId, const std::string &url)
{
    if (url.empty())
        return;
    std::string key = taskKey(kind, resourceId, url);

    SAutoLock lock(m_cs);
    // 去重：排队中或失败过的任务默认不重复提交。
    if (m_pending.find(key) != m_pending.end() || m_failed.find(key) != m_failed.end())
        return;

    int nWorker = pickWorker();
    if (nWorker < 0 || nWorker >= m_nWorkers || !m_workers[nWorker])
        return;

    // 持引用：UI 调整 worker 数量时不会让正在投递的任务悬空。
    SAutoRefPtr<ITaskLoop> loop = m_workers[nWorker];
    int nTaskId = ++m_nextTaskId;

    AppPendingTask pending;
    pending.key = key;
    pending.kind = kind;
    pending.priority = priority;
    pending.resourceId = resourceId;
    pending.worker = nWorker;
    pending.taskId = -1;
    // 先登记再投递：任务可能在 postTask 返回前就被 worker 取走。
    m_pending[key] = pending;

    CAppRunnable task(this, nTaskId, kind, priority, resourceId, url, nWorker);
    long loopTaskId = loop->postTask(&task, FALSE, priority);  // FALSE=异步投递
    if (loopTaskId < 0)
    {
        m_pending.erase(key);
        return;
    }
    m_pending[key].taskId = loopTaskId;
}

bool CAppTaskCenter::cancel(int kind, int resourceId, const std::string &url)
{
    std::string key = taskKey(kind, resourceId, url);
    AppPendingTask task;
    {
        SAutoLock lock(m_cs);
        std::map<std::string, AppPendingTask>::iterator it = m_pending.find(key);
        if (it == m_pending.end())
            return false;
        task = it->second;
    }
    if (task.worker < 0 || task.worker >= m_nWorkers || !m_workers[task.worker]
        || task.taskId < 0)
        return false;

    // 只删除仍在队列里的任务；已经开始的返回 FALSE，并继续跑完。
    if (!m_workers[task.worker]->cancelTask(task.taskId))
        return false;

    SAutoLock lock(m_cs);
    std::map<std::string, AppPendingTask>::iterator it = m_pending.find(key);
    if (it != m_pending.end() && it->second.taskId == task.taskId)
    {
        m_pending.erase(it);
        return true;
    }
    return false;
}

void CAppTaskCenter::retry(int kind, int priority, int resourceId, const std::string &url)
{
    std::string key = taskKey(kind, resourceId, url);
    {
        SAutoLock lock(m_cs);
        m_failed.erase(key);
    }
    submit(kind, priority, resourceId, url);
}

void CAppTaskCenter::onTaskFinished(bool success, int kind, int resourceId,
                                    const std::string &url)
{
    std::string key = taskKey(kind, resourceId, url);
    SAutoLock lock(m_cs);
    m_pending.erase(key);
    if (!success)
        m_failed.insert(key);
}

//////////////////////////////////////////////////////////////////////////
// CAppRunnable

CAppRunnable::CAppRunnable(CAppTaskCenter *owner, int taskId, int kind, int priority,
                           int resourceId, const std::string &url, int worker)
    : SRunnable(owner)      // getObject() 返回 owner，支持 cancelTasksForObject
    , m_pOwner(owner)
    , m_nTaskId(taskId)
    , m_nKind(kind)
    , m_nPriority(priority)
    , m_nResourceId(resourceId)
    , m_nWorker(worker)
    , m_strUrl(url)
{
    sprintf(m_szInfo, "task #%d r%d", m_nTaskId, m_nResourceId);
}

STDMETHODIMP_(IRunnable *) CAppRunnable::clone(CTHIS) SCONST
{
    return new CAppRunnable(m_pOwner, m_nTaskId, m_nKind, m_nPriority,
                            m_nResourceId, m_strUrl, m_nWorker);
}

STDMETHODIMP_(const char *) CAppRunnable::getClassInfo(CTHIS) SCONST
{
    return m_szInfo;        // ITaskLoop::getRunningTaskInfo() 会显示它
}

STDMETHODIMP_(void) CAppRunnable::run(THIS)
{
    SStringA data;
    bool bSuccess = false;

    // 每个任务独占一个组件管理器，避免多个 worker 共享同一个 COM 工厂。
    // 网络偶发失败时重试一次再判定失败。
    for (int nAttempt = 0; nAttempt < 2 && !bSuccess; nAttempt++)
    {
        SComMgr2 comMgr;
        SAutoRefPtr<IHttpClient> httpClient;
        SAutoRefPtr<IHttpCallback> progress;
        if (comMgr.CreateHttpClient((IObjRef **)&httpClient))
        {
            httpClient->SetTimeOut(8000, 8000, 12000);
            progress.Attach(new CAppHttpProgress(m_nTaskId, m_nResourceId));
            httpClient->SetDownloadCallback(progress);
            bSuccess = httpClient->Request(&data, m_strUrl.c_str(), Hr_Get) ? true : false;
        }
    }

    SAutoRefPtr<IBitmapS> img;
    if (bSuccess && m_nKind == APP_TASK_IMAGE && data.GetLength() > 0)
        img.Attach(SResLoadFromMemory::LoadImage((LPVOID)data.c_str(), data.GetLength()));
    if (m_nKind == APP_TASK_IMAGE && !img)
        bSuccess = false;

    // 结果异步投回 UI 线程：worker 里绝不能碰控件。
    EventAppTaskDone *evt = new EventAppTaskDone(NULL);
    evt->taskId = m_nTaskId;
    evt->kind = m_nKind;
    evt->resourceId = m_nResourceId;
    evt->success = bSuccess;
    evt->data = data.c_str();      // SStringA -> std::string，跨线程边界转换
    evt->image = img;
    // evt->httpCode = nHttpCode;   // 需要的话在事件结构里加字段
    SNotifyCenter::getSingletonPtr()->FireEventAsync(evt);
    evt->Release();

    m_pOwner->onTaskFinished(bSuccess, m_nKind, m_nResourceId, m_strUrl);
}

// 应用入口还需要（本模板不代写）：
//   theApp->EnableNotifyCenter(TRUE);
//   SNotifyCenter::getSingletonPtr()->addEvent(EVENTID(EventAppTaskDone));
//   SNotifyCenter::getSingletonPtr()->addEvent(EVENTID(EventAppTaskProgress));
// 窗口里：
//   OnInitDialog: m_taskCenter.start(8);
//   OnClose:      m_taskCenter.stop(); 再 DestroyWindow();
