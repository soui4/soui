#pragma once
#ifndef WP_WALLPAPERTASK_H
#define WP_WALLPAPERTASK_H

#include <helper/SFunctor.hpp>
#include "TaskCenter.h"

// 自定义 IRunnable：getClassInfo() 返回可读描述，
// ITaskLoop::getRunningTaskInfo() 才能把 worker 正在做什么显示到界面上。
class CWallpaperRunnable : public SRunnable
{
public:
    CWallpaperRunnable(CTaskCenter *owner, int taskId, int kind, int priority,
                       int page, int resourceId, const std::string &url, int worker);

    STDMETHOD_(IRunnable *, clone)(THIS) SCONST;
    STDMETHOD_(void, run)(THIS);
    STDMETHOD_(const char *, getClassInfo)(THIS) SCONST;

private:
    CTaskCenter *m_pOwner;
    int m_nTaskId;
    int m_nKind;
    int m_nPriority;
    int m_nPage;
    int m_nResourceId;
    int m_nWorker;
    std::string m_strUrl;
    char m_szInfo[96];
};
#endif // WP_WALLPAPERTASK_H
