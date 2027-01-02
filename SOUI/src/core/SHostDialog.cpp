#include <souistd.h>
#include <core/SHostDialog.h>
#include <core/SMsgLoop.h>
#if defined(__EMSCRIPTEN__)
#include <emscripten/eventloop.h>
#endif

SNSBEGIN

#define RC_INIT 0xcccccccc

SHostDialog::SHostDialog(LPCWSTR pszXmlName)
    : THostWndProxy<IHostDialog>(pszXmlName)
    , m_nRetCode(RC_INIT)
{
#if defined(__EMSCRIPTEN__)
    m_bCoopModal = FALSE;
    m_hCoopParent = 0;
    m_fnCoopDone = NULL;
    m_pCoopCtx = NULL;
#endif
}

SHostDialog::SHostDialog(LPCSTR pszXmlName)
    : THostWndProxy<IHostDialog>(pszXmlName)
    , m_nRetCode(RC_INIT)
{
#if defined(__EMSCRIPTEN__)
    m_bCoopModal = FALSE;
    m_hCoopParent = 0;
    m_fnCoopDone = NULL;
    m_pCoopCtx = NULL;
#endif
}

SHostDialog::~SHostDialog(void)
{
    m_MsgLoop = NULL;
}

INT_PTR SHostDialog::DoModal(HWND hParent, DWORD dwStyle, DWORD dwExStyle)
{
#if defined(__EMSCRIPTEN__)
    /* A1 分期：完整协作化模态（堆化对话框 + 异步回执）需要调用点逐个改造，
     * 本期先用 gate——不创建窗口、不进入嵌套泵，直接返回 0（调用点的
     * “!= IDOK” 分支走取消路径），保证 wasm 主线程永不被模态循环占死。
     * 消息框已走 SMessageBoxImpl::MessageBox 的堆化非阻塞形态，不受影响。 */
    return 0;
#endif
    SASSERT(!m_MsgLoop);
    SAutoRefPtr<IMessageLoop> parentMsgLoop = SApplication::getSingletonPtr()->GetMsgLoop();
    SApplication::getSingleton().GetMsgLoopFactory()->CreateMsgLoop(&m_MsgLoop, parentMsgLoop);

    if (!hParent)
    {
        hParent = ::GetActiveWindow();
    }

    BOOL bEnableParent = FALSE;
    if (hParent && hParent != ::GetDesktopWindow() && ::IsWindowEnabled(hParent))
    {
        ::EnableWindow(hParent, FALSE);
        bEnableParent = TRUE;
    }

    if (!SHostWnd::CreateEx(hParent, dwStyle, dwExStyle, 0, 0, 0, 0))
    {
        if (bEnableParent)
        {
            ::EnableWindow(hParent, TRUE);
        }
        return 0;
    }
    SNativeWnd::SendMessage(WM_INITDIALOG, (WPARAM)m_hWnd);

    if (m_nRetCode == RC_INIT)
    {
        HWND hWndLastActive = ::SetActiveWindow(m_hWnd);

        if (GetExStyle() & WS_EX_TOOLWINDOW)
            ::ShowWindow(m_hWnd, SW_SHOWNOACTIVATE);
        else
            ::ShowWindow(m_hWnd, SW_SHOWNORMAL);

        int nRet = m_MsgLoop->Run();

        // From MFC
        // hide the window before enabling the parent, etc.
        if (IsWindow())
        {
            ShowHostWnd(SW_HIDE, TRUE);
        }

        if (m_nRetCode == RC_INIT)
        { // Possibly the app actively exits in the program rather than closing the window via its own EndDialog; re-post WM_QUIT back into the message queue.
            parentMsgLoop->Quit(nRet);
        }

        if (bEnableParent)
        {
            ::EnableWindow(hParent, TRUE);
        }

        ::SetActiveWindow(hWndLastActive);
    }

    if (IsWindow())
        SNativeWnd::DestroyWindow();
    m_MsgLoop = NULL;
    return m_nRetCode;
}

void SHostDialog::EndDialog(INT_PTR nResult)
{
#if defined(__EMSCRIPTEN__)
    if (m_bCoopModal)
    { // 非阻塞模态：无嵌套泵可退出，直接收尾（隐藏/恢复父窗/销毁/回执/自删）。
        if (m_nRetCode == RC_INIT)
            m_nRetCode = nResult;
        CoopModalFinish();
        return;
    }
#endif
    if (!m_MsgLoop)
    {
        SSLOGW() << "dialog is not show by DoModal";
        return;
    }
    SASSERT(nResult != RC_INIT);
    if (m_nRetCode == RC_INIT)
    {
        m_nRetCode = nResult;
        m_MsgLoop->Quit((int)m_nRetCode);
    }
}

#if defined(__EMSCRIPTEN__)
INT_PTR SHostDialog::DoModalEx(HWND hParent, void (*fnDone)(INT_PTR nResult, void *ctx), void *ctx)
{
    SASSERT(!m_MsgLoop);
    m_nRetCode = RC_INIT;
    m_bCoopModal = TRUE;
    m_fnCoopDone = fnDone;
    m_pCoopCtx = ctx;
    m_hCoopParent = 0;

    if (!hParent)
    {
        hParent = ::GetActiveWindow();
    }

    BOOL bEnableParent = FALSE;
    if (hParent && hParent != ::GetDesktopWindow() && ::IsWindowEnabled(hParent))
    {
        ::EnableWindow(hParent, FALSE);
        m_hCoopParent = hParent;
        bEnableParent = TRUE;
    }

    if (!SHostWnd::CreateEx(hParent, WS_POPUP | WS_CLIPCHILDREN, 0, 0, 0, 0, 0))
    {
        if (bEnableParent)
        {
            ::EnableWindow(hParent, TRUE);
        }
        m_bCoopModal = FALSE;
        delete this;
        return 0;
    }
    SNativeWnd::SendMessage(WM_INITDIALOG, (WPARAM)m_hWnd);

    if (m_nRetCode == RC_INIT)
    {
        ::SetActiveWindow(m_hWnd);
        if (GetExStyle() & WS_EX_TOOLWINDOW)
            ::ShowWindow(m_hWnd, SW_SHOWNOACTIVATE);
        else
            ::ShowWindow(m_hWnd, SW_SHOWNORMAL);
    }
    else
    { // INITDIALOG 期间已请求关闭：直接收尾
        CoopModalFinish();
    }
    return 0;
}

#if defined(__EMSCRIPTEN__)
/* EndDialog 常在 WindowProc 栈内被调用（如 MSG_WM_CLOSE→OnClose→EndDialog），
 * 若此时立即 delete this，WindowProc 返回后继续访问 pThis 会踩已释放对象并触发
 * wasm 间接调用签名错误。延迟到当前 JS 调用栈退出后的下一轮事件再析构。 */
static void CoopDeleteDialog(void *p)
{
    delete static_cast<SHostDialog *>(p);
}
#endif

void SHostDialog::CoopModalFinish()
{
    if (IsWindow())
    {
        ShowHostWnd(SW_HIDE, TRUE);
    }
    if (m_hCoopParent && ::IsWindow(m_hCoopParent))
    {
        ::EnableWindow(m_hCoopParent, TRUE);
    }
    INT_PTR nRet = m_nRetCode == RC_INIT ? 0 : m_nRetCode;
    void (*fnDone)(INT_PTR, void *) = m_fnCoopDone;
    void *ctx = m_pCoopCtx;
    m_fnCoopDone = NULL;
    m_pCoopCtx = NULL;
    m_bCoopModal = FALSE;
    if (IsWindow())
        SNativeWnd::DestroyWindow();
    if (fnDone)
        fnDone(nRet, ctx);
    emscripten_set_timeout(CoopDeleteDialog, 0, this);
}
#endif

IMessageLoop *SHostDialog::GetMsgLoop(THIS)
{
    if (m_MsgLoop)
        return m_MsgLoop;
    else
        return SHostWnd::GetMsgLoop();
}

void SHostDialog::OnOK()
{
    EndDialog(IDOK);
}

void SHostDialog::OnCancel()
{
    EndDialog(IDCANCEL);
}

void SHostDialog::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    SHostWnd::OnKeyEvent(WM_KEYDOWN, (WPARAM)nChar, MAKELPARAM(nRepCnt, nFlags));
    if (SHostWnd::IsMsgHandled())
        return;
    if (nChar == VK_ESCAPE || nChar == VK_RETURN)
    {
        SWindow *pBtnExit = FindChildByID(nChar == VK_ESCAPE ? IDCANCEL : IDOK);
        if (pBtnExit)
        {
            pBtnExit->FireCommand();
        }
    }
}

SNSEND