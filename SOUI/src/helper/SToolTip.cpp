#include "souistd.h"
#include "helper/SToolTip.h"
#include "helper/slog.h"
/** Add support for multiple monitors */
#define COMPILE_MULTIMON_STUBS
#include <multimon.h>

SNSBEGIN

#define TIMERID_DELAY 1
#define TIMERID_SPAN  2

#define MARGIN_TIP 5

STipCtrl::STipCtrl(void)
    : m_nDelay(500)
    , m_nShowSpan(5000)
    , m_font(0)
    , m_tipAlign(TA_AUTO)
    , m_nScale(100)
    , m_bTipShown(FALSE)
{
    m_id.dwHi = m_id.dwLow = 0;
    m_id.bNcTip = FALSE;
}

STipCtrl::~STipCtrl(void)
{
    if (m_font)
        DeleteObject(m_font);
}

BOOL STipCtrl::Create()
{
    HWND hWnd = SNativeWnd::CreateNative(_T("soui tooltip"), WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP, WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, 0, 0, 0, 0, NULL, 0, NULL);
    if (!hWnd)
        return FALSE;
    AddRef();
    LOGFONT lf;
    GetObject(GetStockObject(DEFAULT_GUI_FONT), sizeof(lf), &lf);
    lf.lfHeight = -12;
    m_font = CreateFontIndirect(&lf);
    return TRUE;
}

BOOL STipCtrl::Destroy()
{
    if (!IsWindow())
        return FALSE;
    DestroyWindow();
    return TRUE;
}

void STipCtrl::RelayEvent(const MSG *pMsg)
{
    if (m_tipAlign != TA_AUTO)
        return;
    switch (pMsg->message)
    {
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
    case WM_MBUTTONDOWN:

    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONUP:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONUP:
    case WM_NCMBUTTONUP:
    case WM_NCMBUTTONDOWN:
        OnTimer(TIMERID_SPAN); // hide tip
        break;
    case WM_MOUSEMOVE:
    {
        CPoint pt(GET_X_LPARAM(pMsg->lParam), GET_Y_LPARAM(pMsg->lParam));
        if (m_id.bNcTip || !m_rcTarget.PtInRect(pt))
        {
            OnTimer(TIMERID_SPAN); // hide tip
        }
        else if (!IsWindowVisible() && !m_strTip.IsEmpty())
        {
            KillTimer(TIMERID_DELAY);
            SetTimer(TIMERID_DELAY, m_nDelay);
            ::ClientToScreen(pMsg->hwnd, &pt);
            SetWindowPos(0, pt.x, pt.y + 24, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOSENDCHANGING | SWP_NOACTIVATE);
        }
    }
    break;
    case WM_NCMOUSEMOVE:
    {
        CPoint pt(GET_X_LPARAM(pMsg->lParam), GET_Y_LPARAM(pMsg->lParam));
        CRect rcWnd;
        ::GetWindowRect(pMsg->hwnd, &rcWnd);
        CPoint pt2(pt);
        pt2 -= rcWnd.TopLeft();
        if (!m_id.bNcTip || !m_rcTarget.PtInRect(pt2))
        {
            OnTimer(TIMERID_SPAN); // hide tip
        }
        else if (!IsWindowVisible() && !m_strTip.IsEmpty())
        {
            KillTimer(TIMERID_DELAY);
            SetTimer(TIMERID_DELAY, m_nDelay);
            SetWindowPos(0, pt.x, pt.y + 24, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOSENDCHANGING | SWP_NOACTIVATE);
        }
    }
    break;
        break;
    }
}

void STipCtrl::UpdateFont(int nScale)
{
    if (m_nScale != nScale)
    {
        if (m_font)
            DeleteObject(m_font);
        LOGFONT lf;
        GetObject(GetStockObject(DEFAULT_GUI_FONT), sizeof(lf), &lf);
        lf.lfHeight = -12 * nScale / 100;
        m_font = CreateFontIndirect(&lf);
        m_nScale = nScale;
    }
}

void STipCtrl::SetToolTip(LPCRECT rc, UINT tipAlign, LPCTSTR pszTip, int nScale)
{
    if (pszTip)
    {
        SSLOGI() << "SetToolTip," << pszTip;
        SASSERT(tipAlign != TA_AUTO);
        m_strTip = pszTip;
        m_strTip.Replace(_T("\\n"), _T("\n"));

        m_tipAlign = tipAlign;
        m_rcTarget = *rc;

        UpdateFont(nScale);
        InvalidateRect(NULL, TRUE);
        ShowTip(TRUE);

        KillTimer(TIMERID_DELAY);
        KillTimer(TIMERID_SPAN);
    }
    else
    {
        m_tipAlign = TA_AUTO;
        ClearTip();
    }
}

void STipCtrl::UpdateTip(const TIPID *id, RECT rc, LPCTSTR pszTip, int nScale)
{
    if (m_tipAlign != TA_AUTO)
        return;
    if (m_id.dwHi == id->dwHi && m_id.dwLow == id->dwLow)
        return;
    m_id = *id;
    m_rcTarget = rc;
    m_strTip = pszTip;
    m_strTip.Replace(_T("\\n"), _T("\n"));

    UpdateFont(nScale);
    // 已经显示着才就地更新（改尺寸/重画）；隐藏状态下只记下文案，等 RelayEvent
    // 把这轮鼠标移动记下来、计时器到点后再显示——TA_AUTO 的显示位置就取自
    // RelayEvent 那次定位，抢在它之前显示会把提示画到 (0,0)。
    if (m_bTipShown)
    {
        ShowTip(TRUE);
    }
}

void STipCtrl::ClearTip()
{
    if (m_tipAlign != TA_AUTO)
        return;
    m_id.dwHi = m_id.dwLow = 0;
    ShowTip(FALSE);
}

void STipCtrl::ShowTip(BOOL bShow)
{
    if (!bShow)
    {
        ShowWindow(SW_HIDE);
        m_bTipShown = FALSE;
        m_rcTarget.SetRect(0, 0, 0, 0);
        m_strTip = _T("");
    }
    else if (!m_strTip.IsEmpty())
    {
        // Measure with the tooltip's own DC: the desktop DC (GetDC(NULL)) has
        // no meaningful font/surface on macOS, so DT_CALCRECT can silently keep
        // the previous extent and the window is resized to a stale size.
        HDC hdc = ::GetDC(m_hWnd);
        CRect rcText(0, 0, 500, 1000);
        HFONT oldFont = (HFONT)SelectObject(hdc, m_font);
        if (!DrawText(hdc, m_strTip, -1, &rcText, DT_CALCRECT | DT_LEFT | DT_WORDBREAK) || rcText.IsRectEmpty())
        {
            SIZE szText = { 0 };
            ::GetTextExtentPoint32(hdc, m_strTip, m_strTip.GetLength(), &szText);
            rcText.SetRect(0, 0, szText.cx, szText.cy);
        }
        SelectObject(hdc, oldFont);
        ::ReleaseDC(m_hWnd, hdc);

        CRect rcWnd;
        GetWindowRect(&rcWnd);
        if (m_tipAlign == TA_AUTO)
        {
            // TA_AUTO 的位置来自 RelayEvent 在窗口隐藏时做的那次定位（GetWindowRect）。
            // 若此刻还没定过位（矩形全 0），窗口会被画到屏幕左上角，这里退回到光标位置。
            if (rcWnd.IsRectNull())
            {
                CPoint ptCursor;
                ::GetCursorPos(&ptCursor);
                rcWnd.SetRect(ptCursor.x, ptCursor.y + 24, ptCursor.x, ptCursor.y + 24);
            }
            // Add support for multiple monitors
            HMONITOR hMonitor;
            MONITORINFO mi;
            hMonitor = MonitorFromRect(&rcWnd, MONITOR_DEFAULTTONEAREST);
            mi.cbSize = sizeof(mi);
            GetMonitorInfo(hMonitor, &mi);
            int cx = mi.rcMonitor.right;
            int cy = mi.rcMonitor.bottom;
            // Addition section ends

            rcWnd.right = rcWnd.left + rcText.right + 2 * MARGIN_TIP;
            rcWnd.bottom = rcWnd.top + rcText.bottom + 2 * MARGIN_TIP;
            // Remove the following two lines
            if (rcWnd.right > cx)
                rcWnd.OffsetRect(cx - rcWnd.right, 0);
            if (rcWnd.bottom > cy)
                rcWnd.OffsetRect(0, cy - rcWnd.bottom);
        }
        else
        {
            rcWnd = rcText;
            rcWnd.InflateRect(MARGIN_TIP, MARGIN_TIP);

            CPoint pt = m_rcTarget.CenterPoint();
            switch (m_tipAlign & TA_X_MASK)
            {
            case TA_X_LEFT:
                pt.x = m_rcTarget.left - rcWnd.Width();
                break;
            case TA_X_RIGHT:
                pt.x = m_rcTarget.right;
                break;
            case TA_X_CENTER:
                pt.x -= rcWnd.Width() / 2;
                break;
            }
            switch (m_tipAlign & TA_Y_MASK)
            {
            case TA_Y_TOP:
                pt.y = m_rcTarget.top - rcWnd.Height();
                break;
            case TA_Y_BOTTOM:
                pt.y = m_rcTarget.bottom;
                break;
            case TA_Y_CENTER:
                pt.y -= rcWnd.Height() / 2;
                break;
            }
            rcWnd.MoveToXY(pt);
        }
        // 提示窗口已可见时直接 SetWindowPos 改尺寸：macOS 侧原先会丢掉这个 resize
        // （swinx 的 setFrame:display: 误把 m_bSizing 当成"拒绝外部改矩形"），
        // 现在 swinx 已修正，这里按内容尺寸 + 是否显示一次设置到位。
        SetWindowPos(HWND_TOPMOST, rcWnd.left, rcWnd.top, rcWnd.Width(), rcWnd.Height(), SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        m_bTipShown = TRUE;
        if (IsWindowVisible())
            InvalidateRect(NULL, FALSE);
    }
}

void STipCtrl::OnTimer(UINT_PTR idEvent)
{
    switch (idEvent)
    {
    case TIMERID_DELAY:
        KillTimer(TIMERID_DELAY);
        ShowTip(TRUE);
        SetTimer(TIMERID_SPAN, m_nShowSpan);
        break;
    case TIMERID_SPAN:
        ShowTip(FALSE);
        KillTimer(TIMERID_SPAN);
        break;
    }
}

void STipCtrl::OnPaint(HDC dc)
{
    PAINTSTRUCT ps;
    dc = ::BeginPaint(m_hWnd, &ps);

    CRect rc;
    GetClientRect(&rc);
    HBRUSH br = CreateSolidBrush(GetSysColor(COLOR_INFOBK));
    HGDIOBJ hOld = SelectObject(dc, br);
    Rectangle(dc, rc.left, rc.top, rc.right, rc.bottom);
    SelectObject(dc, hOld);
    DeleteObject(br);

    rc.DeflateRect(MARGIN_TIP, MARGIN_TIP);
    SetBkMode(dc, TRANSPARENT);
    HGDIOBJ hOldFont = SelectObject(dc, m_font);
    ::DrawText(dc, m_strTip, -1, &rc, DT_WORDBREAK);
    SelectObject(dc, hOldFont);

    ::EndPaint(m_hWnd, &ps);
}

BOOL STipCtrl::PreTranslateMessage(MSG *pMsg)
{
    if (m_tipAlign != TA_AUTO)
        return FALSE;
    if (IsWindow())
        RelayEvent(pMsg);
    return FALSE;
}

void STipCtrl::OnFinalMessage(HWND hWnd)
{
    SNativeWnd::OnFinalMessage(hWnd);
    Release();
}
SNSEND