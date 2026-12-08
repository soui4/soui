#include "stdafx.h"
#include "TaskCenter.h"
#include "WallpaperTask.h"
#include "../network/MD5.h"
#include <commgr2.h>
#include <interface/SHttpClient-i.h>

static void wpImageUrl(int resourceId, int kind, SStringA &url)
{
    if (kind == WPT_DETAIL)
        url.Format("https://picsum.photos/id/%d/1280/800", resourceId);
    else
        url.Format("https://picsum.photos/id/%d/360/240", resourceId);
}

CTaskCenter::CTaskCenter()
    : m_nWorkers(0)
    , m_submitted(0)
    , m_finished(0)
    , m_failedCount(0)
    , m_cacheHits(0)
    , m_bytes(0)
    , m_totalMs(0)
    , m_maxMs(0)
    , m_nextTaskId(0)
{
    memset(m_workerDone, 0, sizeof(m_workerDone));
    memset(m_workerFailed, 0, sizeof(m_workerFailed));

    TCHAR szCurDir[MAX_PATH] = {0};
    GetCurrentDirectory(MAX_PATH, szCurDir);
    m_strCacheDirA = S_CT2A(szCurDir, CP_UTF8);
    m_strCacheDirA += "/wallpaper_cache";
    m_strCacheDirW = S_CA2W(m_strCacheDirA.c_str(), CP_UTF8);
    CreateDirectoryW(m_strCacheDirW.c_str(), NULL);
}

CTaskCenter::~CTaskCenter()
{
    stop();
}

void CTaskCenter::start(int nWorkers)
{
    if (nWorkers < 1)
        nWorkers = 1;
    if (nWorkers > WP_MAX_WORKERS)
        nWorkers = WP_MAX_WORKERS;

    stop();

    for (int i = 0; i < nWorkers; i++)
    {
        IObjRef *pObj = NULL;
        if (m_comMgr.CreateTaskLoop(&pObj))
        {
            m_workers[i].Attach(static_cast<ITaskLoop *>(pObj));
            char szName[32] = {0};
            sprintf(szName, "wp-worker-%02d", i + 1);
            m_workers[i]->start(szName, Normal);
            m_nWorkers++;
        }
    }
}

void CTaskCenter::stop()
{
    for (int i = 0; i < WP_MAX_WORKERS; i++)
    {
        if (m_workers[i])
        {
            m_workers[i]->stop();
            m_workers[i] = NULL;
        }
    }
    m_nWorkers = 0;
    {
        SAutoLock lock(m_cs);
        m_pending.clear();
        m_failed.clear();
    }
}

bool CTaskCenter::setWorkerCount(int nWorkers)
{
    if (nWorkers < 1 || nWorkers > WP_MAX_WORKERS || nWorkers == m_nWorkers)
        return false;

    if (nWorkers > m_nWorkers)
    {
        int nCreated = m_nWorkers;
        for (int i = m_nWorkers; i < nWorkers; i++)
        {
            IObjRef *pObj = NULL;
            if (m_comMgr.CreateTaskLoop(&pObj))
            {
                m_workers[i].Attach(static_cast<ITaskLoop *>(pObj));
                char szName[32] = {0};
                sprintf(szName, "wp-worker-%02d", i + 1);
                m_workers[i]->start(szName, Normal);
                nCreated++;
            }
        }
        m_nWorkers = nCreated;
        return true;
    }

    // 缩容只停掉尾部 worker，并把它们尚未开始的任务重新投递到保留的 worker。
    std::vector<PendingTask> retry;
    SAutoRefPtr<ITaskLoop> stopped[WP_MAX_WORKERS];
    {
        SAutoLock lock(m_cs);
        std::map<std::string, PendingTask>::iterator it = m_pending.begin();
        while (it != m_pending.end())
        {
            if (it->second.worker >= nWorkers)
            {
                retry.push_back(it->second);
                m_pending.erase(it++);
            }
            else
                ++it;
        }
        for (int i = nWorkers; i < m_nWorkers; i++)
        {
            stopped[i] = m_workers[i];
            m_workers[i] = NULL;
        }
        m_nWorkers = nWorkers;
    }
    for (int i = nWorkers; i < WP_MAX_WORKERS; i++)
    {
        if (stopped[i])
            stopped[i]->stop();
    }
    for (size_t i = 0; i < retry.size(); i++)
    {
        submit(retry[i].url.c_str(), retry[i].kind, retry[i].priority,
               retry[i].page, retry[i].resourceId);
    }
    return true;
}

int CTaskCenter::pickWorker() const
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

std::string CTaskCenter::cachePath(const std::string &url) const
{
    MD5_CTX ctx;
    MD5Init(&ctx);
    MD5Update(&ctx, (unsigned char *)url.c_str(), url.length());
    unsigned char digest[16] = {0};
    MD5Final(&ctx, digest);

    char szMD5[33] = {0};
    for (int i = 0; i < 16; i++)
        sprintf(szMD5 + i * 2, "%02x", digest[i]);

    return m_strCacheDirA.c_str() + std::string("/") + szMD5 + ".cache";
}

bool CTaskCenter::readCache(const std::string &url, SStringA &data) const
{
    std::string strPath = cachePath(url);
    SStringW strPathW = S_CA2W(strPath.c_str(), CP_UTF8);
    FILE *f = _wfopen(strPathW.c_str(), L"rb");
    if (!f)
        return false;

    fseek(f, 0, SEEK_END);
    long nLen = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (nLen <= 0)
    {
        fclose(f);
        return false;
    }

    SStringA buf('\0', (int)nLen);
    size_t nRead = fread((char *)buf.c_str(), 1, (size_t)nLen, f);
    fclose(f);
    if (nRead != (size_t)nLen)
        return false;
    data = buf;
    return true;
}

void CTaskCenter::writeCache(const std::string &url, const SStringA &data)
{
    std::string strPath = cachePath(url);
    SStringW strPathW = S_CA2W(strPath.c_str(), CP_UTF8);
    FILE *f = _wfopen(strPathW.c_str(), L"wb");
    if (!f)
        return;
    fwrite(data.c_str(), 1, data.GetLength(), f);
    fclose(f);
}

void CTaskCenter::submit(const std::string &url, int kind, int priority,
                         int page, int resourceId)
{
    if (url.empty())
        return;

    SAutoLock lock(m_cs);
    if (m_pending.find(url) != m_pending.end() || m_failed.find(url) != m_failed.end())
        return;

    int nWorker = pickWorker();
    if (nWorker < 0 || nWorker >= m_nWorkers || !m_workers[nWorker])
        return;

    // 持有引用：UI 调整 worker 数量时不会让正在投递的任务悬空。
    SAutoRefPtr<ITaskLoop> loop = m_workers[nWorker];
    int nTaskId = ++m_nextTaskId;

    PendingTask pending;
    pending.url = url;
    pending.kind = kind;
    pending.priority = priority;
    pending.page = page;
    pending.resourceId = resourceId;
    pending.worker = nWorker;
    pending.taskId = -1;
    // 先登记再投递：任务可能在 postTask 返回前就被 worker 取走。
    m_pending[url] = pending;
    m_submitted++;

    CWallpaperRunnable task(this, nTaskId, kind, priority, page, resourceId, url, nWorker);
    long loopTaskId = loop->postTask(&task, FALSE, priority);
    m_pending[url].taskId = loopTaskId;
    if (loopTaskId < 0)
    {
        m_pending.erase(url.c_str());
        m_submitted--;
    }
}

void CTaskCenter::loadPage(int page, int priority)
{
    if (page < 1)
        page = 1;
    {   // 刷新同一页时允许重试之前失败的任务
        SAutoLock lock(m_cs);
        m_failed.clear();
    }
    SStringA url;
    url.Format("https://picsum.photos/v2/list?page=%d&limit=%d", page, WP_PAGE_SIZE);
    submit(url.c_str(), WPT_META, priority, page, 0);
}

void CTaskCenter::loadImage(int resourceId, int kind, int priority, int page)
{
    if (resourceId < 0)
        return;
    SStringA url;
    wpImageUrl(resourceId, kind, url);
    submit(url.c_str(), kind, priority, page, resourceId);
}

bool CTaskCenter::cancelImage(int resourceId, int kind, int page)
{
    if (resourceId < 0)
        return false;
    SStringA url;
    wpImageUrl(resourceId, kind, url);

    PendingTask task;
    {
        SAutoLock lock(m_cs);
        std::map<std::string, PendingTask>::iterator it = m_pending.find(url.c_str());
        if (it == m_pending.end())
            return false;
        task = it->second;
    }
    if (task.worker < 0 || task.worker >= m_nWorkers || !m_workers[task.worker] || task.taskId < 0)
        return false;
    // cancelTask 只删除仍在队列里的任务；已经开始的返回 FALSE。
    if (!m_workers[task.worker]->cancelTask(task.taskId))
        return false;

    {
        SAutoLock lock(m_cs);
        std::map<std::string, PendingTask>::iterator it = m_pending.find(url.c_str());
        if (it != m_pending.end() && it->second.taskId == task.taskId)
        {
            m_pending.erase(it);
            return true;
        }
    }
    return false;
}

void CTaskCenter::cancelPage(int page)
{
    std::vector<PendingTask> canceled;
    {
        SAutoLock lock(m_cs);
        std::map<std::string, PendingTask>::iterator it = m_pending.begin();
        while (it != m_pending.end())
        {
            if (it->second.page == page)
            {
                canceled.push_back(it->second);
                m_pending.erase(it++);
            }
            else
                ++it;
        }
    }
    for (size_t i = 0; i < canceled.size(); i++)
    {
        const PendingTask &task = canceled[i];
        if (task.worker >= 0 && task.worker < m_nWorkers && m_workers[task.worker] && task.taskId >= 0)
            m_workers[task.worker]->cancelTask(task.taskId);
    }
}

void CTaskCenter::retryImage(int resourceId, int kind, int priority, int page)
{
    if (resourceId < 0)
        return;
    SStringA url;
    wpImageUrl(resourceId, kind, url);
    {
        SAutoLock lock(m_cs);
        m_failed.erase(url.c_str());
    }
    loadImage(resourceId, kind, priority, page);
}

void CTaskCenter::clearCache()
{
    WIN32_FIND_DATAW fd;
    memset(&fd, 0, sizeof(fd));
    SStringW pattern = m_strCacheDirW + L"/*.cache";
    HANDLE hFind = FindFirstFileW(pattern.c_str(), &fd);
    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                SStringW path = m_strCacheDirW + L"/" + fd.cFileName;
                DeleteFileW(path.c_str());
            }
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }

    SAutoLock lock(m_cs);
    m_failed.clear();
}

void CTaskCenter::onTaskFinished(int worker, bool success, bool cacheHit,
                                 int elapsedMs, int bytes, const std::string &url)
{
    SAutoLock lock(m_cs);
    m_pending.erase(url.c_str());
    if (!success)
        m_failed.insert(url);
    m_finished++;
    if (!success)
        m_failedCount++;
    if (cacheHit)
        m_cacheHits++;
    m_bytes += bytes;
    m_totalMs += elapsedMs;
    if (elapsedMs > m_maxMs)
        m_maxMs = elapsedMs;
    if (worker >= 0 && worker < WP_MAX_WORKERS)
    {
        if (success)
            m_workerDone[worker]++;
        else
            m_workerFailed[worker]++;
    }
}

void CTaskCenter::snapshot(TaskSnapshot &snap) const
{
    memset(&snap, 0, sizeof(snap));
    snap.workerCount = m_nWorkers;

    for (int i = 0; i < m_nWorkers; i++)
    {
        if (!m_workers[i])
            continue;
        snap.queueTotal += m_workers[i]->getTaskCount();
        char szTask[128] = {0};
        if (m_workers[i]->getRunningTaskInfo(szTask, sizeof(szTask)))
            snap.runningCount++;
    }

    SAutoLock lock(m_cs);
    snap.submitted = m_submitted;
    snap.finished = m_finished;
    snap.failed = m_failedCount;
    snap.cacheHits = m_cacheHits;
    snap.bytes = m_bytes;
    snap.maxMs = m_maxMs;
    if (m_finished > 0)
        snap.avgMs = m_totalMs / m_finished;
}

bool CTaskCenter::getWorkerInfo(int index, char *name, int nameLen,
                                char *task, int taskLen, int &queue,
                                int &done, int &failed) const
{
    if (index < 0 || index >= m_nWorkers || !m_workers[index])
        return false;

    if (name && nameLen > 0)
    {
        memset(name, 0, nameLen);
        m_workers[index]->getName(name, nameLen);
    }
    if (task && taskLen > 0)
    {
        memset(task, 0, taskLen);
        m_workers[index]->getRunningTaskInfo(task, taskLen);
    }
    queue = m_workers[index]->getTaskCount();

    SAutoLock lock(m_cs);
    done = m_workerDone[index];
    failed = m_workerFailed[index];
    return true;
}
