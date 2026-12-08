#pragma once
#ifndef WP_TASKCENTER_H
#define WP_TASKCENTER_H

#include <interface/STaskLoop-i.h>
#include <helper/SSharedPtr.hpp>
#include <helper/SCriticalSection.h>
#include <string>
#include <vector>
#include <set>
#include <map>

#define WP_MAX_WORKERS      16
#define WP_DEFAULT_WORKERS  8
#define WP_PAGE_SIZE        30

class CTaskCenter;

// 取消排队任务时需要知道它落在哪个 worker 的队列里。
struct PendingTask
{
    std::string url;
    int kind;
    int priority;
    int page;
    int resourceId;
    int worker;
    long taskId;
};

// 一条 Picsum 记录。字段直接对应 https://picsum.photos/v2/list 的 JSON。
struct WallpaperInfo
{
    int id;
    SStringA author;   // UTF-8
    int width;
    int height;
    std::string originalUrl;
    std::string thumbUrl;
    std::string fullUrl;
};

// UI 定时刷新的汇总视图，所有字段在 UI 线程读取。
struct TaskSnapshot
{
    int workerCount;
    int queueTotal;
    int runningCount;
    int submitted;
    int finished;
    int failed;
    int cacheHits;
    int bytes;
    int avgMs;
    int maxMs;
};

class CTaskCenter
{
public:
    CTaskCenter();
    ~CTaskCenter();

    void start(int nWorkers);
    void stop();

    int getWorkerCount() const { return m_nWorkers; }
    bool setWorkerCount(int nWorkers);

    // 加载元数据页；priority 取 High / Normal / Low。
    void loadPage(int page, int priority);
    // 加载缩略图/大图；WPT_THUMB / WPT_DETAIL / WPT_PREFETCH。
    void loadImage(int resourceId, int kind, int priority, int page);
    // 只在任务仍处于队列、尚未开始时取消；已经开始的任务继续跑完。
    bool cancelImage(int resourceId, int kind, int page);
    void cancelPage(int page);
    // 失败任务默认不再重试，显式调用可以重新入队。
    void retryImage(int resourceId, int kind, int priority, int page);
    void clearCache();

    void snapshot(TaskSnapshot &snap) const;
    bool getWorkerInfo(int index, char *name, int nameLen,
                       char *task, int taskLen, int &queue,
                       int &done, int &failed) const;
    SStringW getCacheDir() const { return m_strCacheDirW; }

    // 由 CWallpaperRunnable 在 worker 线程调用。
    bool readCache(const std::string &url, SStringA &data) const;
    void writeCache(const std::string &url, const SStringA &data);
    void onTaskFinished(int worker, bool success, bool cacheHit,
                        int elapsedMs, int bytes, const std::string &url);

private:
    void submit(const std::string &url, int kind, int priority,
                int page, int resourceId);
    std::string cachePath(const std::string &url) const;
    int pickWorker() const;

private:
    // 组件加载器必须与 worker 对象同生命周期：析构时会 FreeLibrary，
    // 过早释放会让仍在运行的 ITaskLoop 虚表变成悬空地址。
    SComMgr m_comMgr;
    SAutoRefPtr<ITaskLoop> m_workers[WP_MAX_WORKERS];
    int m_nWorkers;

    mutable SCriticalSection m_cs;
    std::map<std::string, PendingTask> m_pending;
    std::set<std::string> m_failed;

    int m_submitted;
    int m_finished;
    int m_failedCount;
    int m_cacheHits;
    int m_bytes;
    int m_totalMs;
    int m_maxMs;
    int m_workerDone[WP_MAX_WORKERS];
    int m_workerFailed[WP_MAX_WORKERS];

    SStringA m_strCacheDirA;
    SStringW m_strCacheDirW;
    int m_nextTaskId;
};
#endif // WP_TASKCENTER_H
