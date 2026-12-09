#include "stdafx.h"     // 换成用户项目自己的预编译头
#include "async_worker.h"
#include <commgr2.h>     // SComMgr2::CreateTaskLoop

CMyAsyncDlg::CMyAsyncDlg()
    : SHostWnd(_T("LAYOUT:XML_MAINWND"))
    , m_bEnded(false)
{
}

int CMyAsyncDlg::OnCreate(LPCREATESTRUCT lp)
{
    SetMsgHandled(FALSE);

    // static 保证组件管理器比 ITaskLoop 后析构；
    // 否则 SComMgr2 析构时 FreeLibrary，worker 虚表悬空。
    static SComMgr2 comMgr;
    comMgr.CreateTaskLoop((IObjRef **)&m_pTaskLoop);
    if (m_pTaskLoop)
        m_pTaskLoop->start("app worker", Low);
    return 0;
}

void CMyAsyncDlg::OnClose()
{
    m_bEnded = true;                 // 先置标志，worker 和进度回调都会检查
    ShowWindow(SW_HIDE);             // stop() 可能阻塞，先隐藏窗口
    if (m_pTaskLoop)
    {
        m_pTaskLoop->stop();
        m_pTaskLoop = NULL;
    }
    SNativeWnd::DestroyWindow();
}

void CMyAsyncDlg::OnBtnStart()
{
    SWindow *pEdit = FindChildByName(L"edit_path");
    if (!pEdit)
        return;

    // 跨线程边界：SStringT -> std::string，绝不把 SString 传进 worker
    SStringT path = pEdit->GetWindowText();
    std::string utf8Param = S_CT2A(path, CP_UTF8).c_str();

    // 末尾 false = waitUntilDone；UI 线程必须传 false，否则卡死
    STaskHelper::post(m_pTaskLoop, this, &CMyAsyncDlg::DoWorkInBackground,
                      utf8Param, false);
}

void CMyAsyncDlg::DoWorkInBackground(const std::string &utf8Param)
{
    if (m_bEnded)
        return;

    // TODO: 在 worker 线程做耗时工作，例如扫描目录、解码、转码、HTTP 请求。
    bool success = !utf8Param.empty();

    // 第三方库的进度回调也在 worker 线程，按同样方式投回 UI：
    // STaskHelper::post(GetMsgLoop(), this, &CMyAsyncDlg::UpdateProgress, percent);
    STaskHelper::post(GetMsgLoop(), this, &CMyAsyncDlg::OnWorkFinished,
                      utf8Param, success);
}

void CMyAsyncDlg::OnWorkFinished(const std::string &utf8Param, bool success)
{
    // 任务可能在窗口销毁过程中才回传
    if (!m_hWnd || m_bEnded)
        return;

    // 回到 UI 线程再转回 SString，这里才能操作控件
    SStringT path = S_CA2T(utf8Param.c_str(), CP_UTF8);
    SWindow *pStatus = FindChildByName(L"txt_status");
    if (pStatus)
        pStatus->SetWindowText(success ? _T("done") : _T("failed"));
}

void CMyAsyncDlg::UpdateProgress(int percent)
{
    if (!m_hWnd || m_bEnded)
        return;
    SWindow *pProgress = FindChildByName(L"txt_progress");
    if (pProgress)
    {
        SStringT text;
        text.Format(_T("%d%%"), percent);
        pProgress->SetWindowText(text);
    }
}
