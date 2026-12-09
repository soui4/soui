#pragma once
#ifndef APP_ASYNC_TASK_CENTER_H
#define APP_ASYNC_TASK_CENTER_H

// 异步任务骨架：worker 池 + 任务体 + 结果事件。
// 复制后把 CAppTaskCenter / CAppRunnable / EventAppTaskDone 改成自己的名字。
// C++ 标准不绑定：这里的 std::string / std::map 只是示例，按用户项目习惯替换即可。
// SOUI 侧类型（ITaskLoop / SRunnable / SAutoRefPtr / DEF_EVT_EXT）保持不变。

#include <souistd.h>
#include <com-cfg.h>        // SComMgr（worker 池的组件加载器）
#include <commgr2.h>        // SComMgr2（单个任务内的 HTTP 组件工厂）
#include <interface/STaskLoop-i.h>
#include <interface/SHttpClient-i.h>
#include <helper/SFunctor.hpp>
#include <helper/SSharedPtr.hpp>
#include <helper/SCriticalSection.h>
#include <string>
#include <map>
#include <set>

#define APP_MAX_WORKERS 8

// 事件 ID 用 EVT_EXTERNAL_BEGIN 起算，应用内保持唯一。
enum AppEvents {
    EVT_APP_TASK_DONE = EVT_EXTERNAL_BEGIN + 100,
    EVT_APP_TASK_PROGRESS,
};

// 任务种类由业务定义：数据 / 图片 / 预取 等。
enum AppTaskKind {
    APP_TASK_DATA = 1,
    APP_TASK_IMAGE,
};

// exe 里必须用 DEF_EVT_EXT；DEF_EVT 带 SOUI_EXP 会展开成 dllimport。
DEF_EVT_EXT(EventAppTaskDone, EVT_APP_TASK_DONE, {
    int taskId;
    int kind;
    int resourceId;
    bool success;
    std::string data;              // 跨线程必须用 std::string，不能用 SStringA/W/T
    SAutoRefPtr<IBitmapS> image;   // 在 worker 线程解码，随事件带回 UI 线程
})

DEF_EVT_EXT(EventAppTaskProgress, EVT_APP_TASK_PROGRESS, {
    int taskId;
    int resourceId;
    int percent;
})

// 排队中的任务记录：取消时必须知道 taskId 和它落在哪个 worker。
struct AppPendingTask {
    std::string key;
    int taskId;
    int kind;
    int priority;
    int resourceId;
    int worker;
};

class CAppTaskCenter;

// 任务体：所有状态值拷贝，绝不持有 UI 控件指针。
class CAppRunnable : public SRunnable
{
public:
    CAppRunnable(CAppTaskCenter *owner, int taskId, int kind, int priority,
                 int resourceId, const std::string &url, int worker);

    STDMETHOD_(IRunnable *, clone)(THIS) SCONST;   // 必须完整复制状态
    STDMETHOD_(void, run)(THIS);
    STDMETHOD_(const char *, getClassInfo)(THIS) SCONST;

private:
    CAppTaskCenter *m_pOwner;
    int m_nTaskId;
    int m_nKind;
    int m_nPriority;
    int m_nResourceId;
    int m_nWorker;
    std::string m_strUrl;
    char m_szInfo[96];
};

class CAppTaskCenter
{
public:
    CAppTaskCenter();
    ~CAppTaskCenter();

    void start(int nWorkers);
    void stop();

    // priority 取 SOUI 的 High / Normal / Low。
    void submit(int kind, int priority, int resourceId, const std::string &url);
    // 只取消仍在队列里、尚未开始的任务；已开始的会继续跑完。
    bool cancel(int kind, int resourceId, const std::string &url);
    void retry(int kind, int priority, int resourceId, const std::string &url);

    // 供 CAppRunnable 在 worker 线程调用；内部按同样的规则算出 key。
    void onTaskFinished(bool success, int kind, int resourceId, const std::string &url);

private:
    std::string taskKey(int kind, int resourceId, const std::string &url) const;
    int pickWorker() const;

private:
    // 声明顺序：组件加载器在前，worker 数组在后。
    // SComMgr 析构会 FreeLibrary；比 ITaskLoop 先析构会让虚表悬空。
    SComMgr m_comMgr;
    SAutoRefPtr<ITaskLoop> m_workers[APP_MAX_WORKERS];
    int m_nWorkers;

    SCriticalSection m_cs;
    std::map<std::string, AppPendingTask> m_pending;
    std::set<std::string> m_failed;
    int m_nextTaskId;
};

#endif // APP_ASYNC_TASK_CENTER_H
