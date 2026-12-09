#pragma once
#ifndef APP_ASYNC_WORKER_H
#define APP_ASYNC_WORKER_H

// 常规范式（参考 xmusic）：一个 ITaskLoop + STaskHelper::post 往返 UI 消息循环。
// 只有需要多任务去重/优先级/统计/NotifyCenter 数据中心化时，才用 async_task_center.*。
// C++ 标准不绑定：std::atomic_bool 等按用户项目标准替换即可，SOUI 侧接口不变。

#include <souistd.h>
#include <core/SHostWnd.h>
#include <interface/STaskLoop-i.h>
#include <helper/SFunctor.hpp>
#include <atomic>
#include <string>

class CMyAsyncDlg : public SHostWnd
{
public:
    CMyAsyncDlg();

protected:
    int OnCreate(LPCREATESTRUCT lp);
    void OnClose();
    void OnBtnStart();

    // 后台线程：只读参数与原子标志，不碰控件
    void DoWorkInBackground(const std::string &utf8Param);

    // UI 线程：结果回传后在这里更新控件
    void OnWorkFinished(const std::string &utf8Param, bool success);
    void UpdateProgress(int percent);

    EVENT_MAP_BEGIN()
        EVENT_NAME_COMMAND(L"btn_start", OnBtnStart)
    EVENT_MAP_END2(SHostWnd)

    BEGIN_MSG_MAP_EX(CMyAsyncDlg)
        CHAIN_MSG_MAP(SHostWnd)
        MSG_WM_CREATE(OnCreate)
        MSG_WM_CLOSE(OnClose)
        REFLECT_NOTIFICATIONS_EX()
    END_MSG_MAP()

private:
    SAutoRefPtr<ITaskLoop> m_pTaskLoop;
    std::atomic_bool m_bEnded;    // worker 与进度回调都会检查
};

#endif // APP_ASYNC_WORKER_H
