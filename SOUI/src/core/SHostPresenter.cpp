#include <souistd.h>
#include <core/SHostPresenter.h>
#include <core/SHostWnd.h>
SNSBEGIN

/** SUpdateLayeredWindowIndirect 的参数结构，布局与 Win32 UPDATELAYEREDWINDOWINFO 一致 */
struct S_UPDATELAYEREDWINDOWINFO
{
    DWORD cbSize;
    HDC hdcDst;
    POINT *pptDst;
    SIZE *psize;
    HDC hdcSrc;
    POINT *pptSrc;
    COLORREF crKey;
    BLENDFUNCTION *pblend;
    DWORD dwFlags;
    RECT *prcDirty;
};

#if defined(_WIN32) && !defined(FREERTOS_HOST)
// user32 的 UpdateLayeredWindowIndirect 在 Win7 x64 上会让窗口内容不显示，
// 只能退回 UpdateLayeredWindow（见 Init 里的注释），因此这里运行期解析。
typedef BOOL(WINAPI *FunUpdateLayeredWindow)(HWND hwnd, HDC hdcDst, const POINT *pptDst, const SIZE *psize, HDC hdcSrc, const POINT *pptSrc, COLORREF crKey, const BLENDFUNCTION *pblend, DWORD dwflags);
typedef BOOL(WINAPI *FunUpdateLayeredWindowIndirect)(HWND hwnd, const S_UPDATELAYEREDWINDOWINFO *pULWInfo);

static FunUpdateLayeredWindow s_funUpdateLayeredWindow = NULL;
static FunUpdateLayeredWindowIndirect s_funUpdateLayeredWindowIndirect = NULL;

BOOL WINAPI _SUpdateLayeredWindowIndirect(HWND hWnd, const S_UPDATELAYEREDWINDOWINFO *info)
{
    SASSERT(s_funUpdateLayeredWindow);
    return (*s_funUpdateLayeredWindow)(hWnd, info->hdcDst, info->pptDst, info->psize, info->hdcSrc, info->pptSrc, info->crKey, info->pblend, info->dwFlags);
}

BOOL SWndSurface::Init()
{
    HMODULE hUser32 = GetModuleHandle(_T("user32"));
    if (!hUser32)
    {
        SASSERT(FALSE);
        return FALSE;
    }
    s_funUpdateLayeredWindow = (FunUpdateLayeredWindow)GetProcAddress(hUser32, "UpdateLayeredWindow");
    if (!s_funUpdateLayeredWindow)
    {
        SASSERT(FALSE);
        return FALSE;
    }
#ifdef _WIN64 // Using UpdateLayeredWindowIndirect in X64 failed to display content in Win7 tests, can only use UpdateLayeredWindow, fuck
    // MS.
    s_funUpdateLayeredWindowIndirect = _SUpdateLayeredWindowIndirect;
#else
    s_funUpdateLayeredWindowIndirect = (FunUpdateLayeredWindowIndirect)GetProcAddress(hUser32, "UpdateLayeredWindowIndirect");
    if (!s_funUpdateLayeredWindowIndirect)
        s_funUpdateLayeredWindowIndirect = _SUpdateLayeredWindowIndirect;
#endif
    return TRUE;
}

BOOL SWndSurface::SUpdateLayeredWindowIndirect(HWND hWnd, const S_UPDATELAYEREDWINDOWINFO *pULWInfo)
{
    BOOL bRet = s_funUpdateLayeredWindowIndirect(hWnd, pULWInfo);
    return bRet;
}
#else
// 非 Windows 平台的分层窗口合成由 swinx 提供（src/layeredwindow.cpp）。
BOOL SWndSurface::SUpdateLayeredWindowIndirect(HWND hWnd, const S_UPDATELAYEREDWINDOWINFO *pULWInfo)
{
    UPDATELAYEREDWINDOWINFO info;
    info.cbSize = sizeof(info);
    info.hdcDst = pULWInfo->hdcDst;
    info.pptDst = pULWInfo->pptDst;
    info.psize = pULWInfo->psize;
    info.hdcSrc = pULWInfo->hdcSrc;
    info.pptSrc = pULWInfo->pptSrc;
    info.crKey = pULWInfo->crKey;
    info.pblend = pULWInfo->pblend;
    info.dwFlags = pULWInfo->dwFlags;
    info.prcDirty = pULWInfo->prcDirty;
    return ::UpdateLayeredWindowIndirect(hWnd, &info);
}
#endif // defined(_WIN32) && !defined(FREERTOS_HOST)

SHostPresenter::SHostPresenter(SHostWnd *pHostWnd)
    : m_pHostWnd(pHostWnd)
{
}

SHostPresenter::~SHostPresenter(void)
{
}

void SHostPresenter::OnHostCreate(THIS)
{
}

void SHostPresenter::OnHostDestroy(THIS)
{
}

void SHostPresenter::OnHostResize(THIS_ SIZE szHost)
{
}

BOOL SHostPresenter::UpdateLayerFromRenderTarget(IRenderTarget *pRT, BYTE byAlpha, LPCRECT prcDirty)
{
    RECT rc;
    ((SNativeWnd *)m_pHostWnd)->GetWindowRect(&rc);
    RECT rcDirty = { 0 };
    if (prcDirty)
    {
        rcDirty = *prcDirty;
    }
    else
    {
        rcDirty.right = rc.right - rc.left;
        rcDirty.bottom = rc.bottom - rc.top;
    }
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, byAlpha, AC_SRC_ALPHA };

    POINT ptDst = { rc.left, rc.top };
    SIZE szDst = { rc.right - rc.left, rc.bottom - rc.top };
    POINT ptSrc = { 0 };

    HDC hdc = pRT->GetDC(1);
    S_UPDATELAYEREDWINDOWINFO info = { sizeof(info), NULL, &ptDst, &szDst, hdc, &ptSrc, 0, &bf, ULW_ALPHA, &rcDirty };
    BOOL bRet = SWndSurface::SUpdateLayeredWindowIndirect(m_pHostWnd->GetNative()->GetHwnd(), &info);
    pRT->ReleaseDC(hdc, NULL);
    return bRet;
}

#if defined(_WIN32) && !defined(FREERTOS_HOST)
void SHostPresenter::OnHostPresent(THIS_ HDC hdc, IRenderTarget *pMemRT, LPCRECT rcInvalid, BYTE byAlpha)
{
    if (m_pHostWnd->IsTranslucent())
    {
        UpdateLayerFromRenderTarget(pMemRT, byAlpha, rcInvalid);
    }
    else
    {
        BOOL bGetDC = hdc == 0;
        if (bGetDC)
            hdc = m_pHostWnd->GetDC();
        HDC memdc = pMemRT->GetDC(1);
        ::BitBlt(hdc, rcInvalid->left, rcInvalid->top, rcInvalid->right - rcInvalid->left, rcInvalid->bottom - rcInvalid->top, memdc, rcInvalid->left, rcInvalid->top, SRCCOPY);
        pMemRT->ReleaseDC(memdc, NULL);
        if (bGetDC)
            m_pHostWnd->ReleaseDC(hdc);
    }
}
#else
void SHostPresenter::OnHostPresent(THIS_ HDC hdc, IRenderTarget *pMemRT, LPCRECT rcInvalid, BYTE byAlpha)
{
    BOOL bGetDC = hdc == 0;
    if (bGetDC)
        hdc = m_pHostWnd->GetDC();
    HDC memdc = pMemRT->GetDC(1);
    // A window-attached render target (CreateRenderTarget2 -> IsOffscreen() ==
    // FALSE) already draws into this very HDC.  UpdatePresenter() only reaches
    // us with uFlag != 0 in that case, and BitBlt(hdc, ..., hdc, ...) makes
    // gdi.cpp snapshot the whole surface for a self-copy.  Skip the copy but
    // keep the GetDC/ReleaseDC pair balanced.
    if (hdc != memdc)
    {
        BOOL bPresented = FALSE;
        if (m_pHostWnd->IsTranslucent())
        {
            // 分层窗口的逐像素 alpha 交给 swinx 的 UpdateLayeredWindow 合成；
            // 平台没有该能力时返回 FALSE，退回下面的位图混合路径。
            bPresented = UpdateLayerFromRenderTarget(pMemRT, byAlpha, rcInvalid);
        }
        if (!bPresented)
        {
            if (byAlpha != 0xFF)
            {
                // 平台不支持分层窗口时的降级：先在内存 DC（image surface）里
                // 把 byAlpha 乘进整张位图，再把结果原样 BitBlt 到窗口表面。
                int nW = rcInvalid->right - rcInvalid->left;
                int nH = rcInvalid->bottom - rcInvalid->top;
                // 空更新区域没有可贴的像素；零尺寸位图在 GDI 后端创建失败，
                // SelectObject(NULL) 会直接断言。
                if (nW > 0 && nH > 0)
                {
                    HDC hdcTmp = ::CreateCompatibleDC(hdc);
                    HBITMAP hBmpTmp = ::CreateCompatibleBitmap(hdc, nW, nH);
                    HGDIOBJ hOldBmp = ::SelectObject(hdcTmp, hBmpTmp);
                    int nOldRop = ::SetROP2(hdcTmp, R2_COPYPEN);
                    BLENDFUNCTION bf = { AC_SRC_OVER, 0, byAlpha, AC_SRC_ALPHA };
                    ::AlphaBlend(hdcTmp, 0, 0, nW, nH, memdc, rcInvalid->left, rcInvalid->top, nW, nH, bf);
                    ::SetROP2(hdcTmp, nOldRop);
                    ::BitBlt(hdc, rcInvalid->left, rcInvalid->top, nW, nH, hdcTmp, 0, 0, SRCCOPY);
                    ::SelectObject(hdcTmp, hOldBmp);
                    ::DeleteObject(hBmpTmp);
                    ::DeleteDC(hdcTmp);
                }
            }
            else
            {
                ::BitBlt(hdc, rcInvalid->left, rcInvalid->top, rcInvalid->right - rcInvalid->left, rcInvalid->bottom - rcInvalid->top, memdc, rcInvalid->left, rcInvalid->top, SRCCOPY);
            }
        }
        if (m_pHostWnd->GetHostAttr().m_bTranslucent && m_pHostWnd->GetHostAttr().m_bAutoShape)
        {
            HBITMAP hBmp = (HBITMAP)GetCurrentObject(memdc, OBJ_BITMAP);
            HRGN hRgn = CreateRegionFromBitmap(hBmp, 0, 0xFF000000);
            SetWindowRgn(m_pHostWnd->m_hWnd, hRgn, FALSE);
            if (hRgn)
                DeleteObject(hRgn);
        }
    }
    pMemRT->ReleaseDC(memdc, NULL);
    if (bGetDC)
        m_pHostWnd->ReleaseDC(hdc);
}
#endif /**< _WIN32 */
SNSEND
