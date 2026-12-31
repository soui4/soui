#pragma once
#include <SApp.h>
#include <core/SHostWnd.h>
#include <core/SWndStyle.h>
#include <res.mgr/SUiDef.h>

namespace SNS
{
namespace FluentDemo
{

// These are shadow gutters, not the 26/20/26/32 nine-slice cut lines.
inline CRect WindowShadowGutter(int scale)
{
    return CRect(MulDiv(18, scale, 100), MulDiv(12, scale, 100), MulDiv(18, scale, 100), MulDiv(24, scale, 100));
}

inline CRect ExpandForWindowShadow(CRect content, const CRect &gutter)
{
    content.left -= gutter.left;
    content.top -= gutter.top;
    content.right += gutter.right;
    content.bottom += gutter.bottom;
    return content;
}

// A non-layered host cannot carry per-pixel alpha through BitBlt. Clip its
// client surface to the same rounded card geometry the SVG skin draws so the
// GDI window corners really show the content behind it instead of black.
inline void ApplyRoundedWindowRegion(SHostWnd &host)
{
#ifdef _WIN32
    if (!host.IsWindow() || !host.GetRoot())
        return;
    const int scale = host.GetRoot()->GetScale() > 0 ? host.GetRoot()->GetScale() : 100;
    // gallery_card draws a 1px stroke just inside a rect with rx=8, so the
    // visible outer diameter is 17 source pixels; the 9-patch corner cell is
    // scaled as a whole.
    int diameter = MulDiv(17, scale, 100);
    if (diameter < 2)
        diameter = 5;
    const CRect client = host.GetClientRect();
    const CRect window = host.GetWindowRect();
    if (client.Width() <= 0 || client.Height() <= 0)
    {
        host.SetWindowRgn(NULL, FALSE);
        return;
    }
    POINT clientOrigin = { 0, 0 };
    host.ClientToScreen(&clientOrigin);
    const int left = clientOrigin.x - window.left;
    const int top = clientOrigin.y - window.top;
    // CreateRoundRectRgn takes exclusive right/bottom edges; match the client
    // extent so the clip does not shift inward and cut the SVG border arc.
    HRGN region = ::CreateRoundRectRgn(left, top, left + client.Width(), top + client.Height(), diameter, diameter);
    if (region && !::SetWindowRgn(host.m_hWnd, region, TRUE))
        ::DeleteObject(region); // The system owns the region after success.
#endif
}

// Non-layered hosts cannot carry a per-pixel-alpha shadow in the same HWND.
// Present the Fluent shadow skin in a click-through layered companion window
// kept directly behind the opaque dialog. The center fill matches gallery_card.
class NonLayeredShadow
{
  public:
    NonLayeredShadow()
        : m_width(0)
        , m_height(0)
        , m_scale(0)
    {
#ifdef _WIN32
        m_hwnd = NULL;
#endif
    }
    ~NonLayeredShadow()
    {
        Destroy();
    }

    bool Initialize()
    {
#ifdef _WIN32
        if (m_hwnd)
            return true;
        WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
        wc.lpfnWndProc = ShadowProc;
        wc.hInstance = ::GetModuleHandleW(NULL);
        wc.lpszClassName = ClassName();
        ::RegisterClassExW(&wc); // A repeated registration returns zero; the class is still usable.
        m_hwnd = ::CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            ClassName(), L"", WS_POPUP, 0, 0, 1, 1, NULL, NULL, wc.hInstance, NULL);
        return m_hwnd != NULL;
#else
        return false;
#endif
    }

    bool Valid() const
    {
#ifdef _WIN32
        return m_hwnd != NULL && ::IsWindow(m_hwnd);
#else
        return false;
#endif
    }

    void Hide()
    {
#ifdef _WIN32
        if (m_hwnd)
            ::ShowWindow(m_hwnd, SW_HIDE);
#endif
    }

    void Destroy()
    {
#ifdef _WIN32
        if (m_hwnd)
        {
            ::DestroyWindow(m_hwnd);
            m_hwnd = NULL;
        }
#endif
        m_target = NULL;
        m_skin = NULL;
        m_width = m_height = m_scale = 0;
    }

    bool Sync(SHostWnd &host, bool show)
    {
#ifdef _WIN32
        if (!m_hwnd || !host.IsWindow() || !host.GetRoot())
            return false;
        const int scale = host.GetRoot()->GetScale() > 0 ? host.GetRoot()->GetScale() : 100;
        const CRect outer = ExpandForWindowShadow(host.GetWindowRect(), WindowShadowGutter(scale));
        if (outer.Width() <= 0 || outer.Height() <= 0)
            return false;
        SAutoRefPtr<ISkinObj> skin = GETSKIN(L"fluent_popup_shadow", scale);
        if (!skin)
            return false;
        const bool rerender = !m_target || m_width != outer.Width() || m_height != outer.Height() || m_scale != scale || m_skin != skin;
        if (rerender)
        {
            SAutoRefPtr<IRenderTarget> target;
            if (!GETRENDERFACTORY || !GETRENDERFACTORY->CreateRenderTarget(&target, outer.Width(), outer.Height()))
                return false;
            CRect rc(0, 0, outer.Width(), outer.Height());
            target->BeginDraw();
            target->ClearRect(&rc, 0);
            skin->DrawByIndex(target, &rc, 0);
            target->EndDraw();
            HDC hdc = target->GetDC(1);
            if (!hdc)
                return false;
            POINT dst = { outer.left, outer.top };
            SIZE size = { outer.Width(), outer.Height() };
            POINT src = { 0, 0 };
            BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
            const BOOL updated = ::UpdateLayeredWindow(m_hwnd, NULL, &dst, &size, hdc, &src, 0, &blend, ULW_ALPHA);
            target->ReleaseDC(hdc, NULL);
            if (!updated)
                return false;
            m_target = target;
            m_skin = skin;
            m_width = outer.Width();
            m_height = outer.Height();
            m_scale = scale;
        }
        UINT flags = SWP_NOACTIVATE;
        if (show)
            flags |= SWP_SHOWWINDOW;
        ::SetWindowPos(m_hwnd, host.m_hWnd, outer.left, outer.top, outer.Width(), outer.Height(), flags);
        return true;
#else
        return false;
#endif
    }

  private:
    NonLayeredShadow(const NonLayeredShadow &);
    NonLayeredShadow &operator=(const NonLayeredShadow &);

#ifdef _WIN32
    static LPCWSTR ClassName()
    {
        return L"SOUIWidgetsGalleryDialogShadow";
    }
    static LRESULT CALLBACK ShadowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        if (uMsg == WM_NCHITTEST)
            return HTTRANSPARENT;
        if (uMsg == WM_MOUSEACTIVATE)
            return MA_NOACTIVATE;
        if (uMsg == WM_ERASEBKGND)
            return 1;
        return ::DefWindowProcW(hWnd, uMsg, wParam, lParam);
    }
    HWND m_hwnd;
#endif
    SAutoRefPtr<IRenderTarget> m_target;
    SAutoRefPtr<ISkinObj> m_skin;
    int m_width, m_height, m_scale;
};

// Pointer-to-member access preserves the actual layout units, including mixed
// px/dp padding. There is no downcast of a base object to a fictitious subclass.
class ChromeStyleAccess : public SwndStyle {
  public:
    static void CopyPadding(const SwndStyle &style, SLayoutSize (&padding)[4])
    {
        SLayoutSize (SwndStyle::*member)[4] = &ChromeStyleAccess::m_rcInset;
        for (int edge = 0; edge < 4; ++edge)
            padding[edge] = (style.*member)[edge];
    }
};

class ChromeHostAccess : public SHostWndAttr {
  public:
    static void CopyMetrics(const SHostWndAttr &attributes, SLayoutSize (&margin)[4], SLayoutSize (&minimum)[2])
    {
        SLayoutSize (SHostWndAttr::*margins)[4] = &ChromeHostAccess::m_rcMargin;
        SLayoutSize (SHostWndAttr::*sizes)[2] = &ChromeHostAccess::m_szMin;
        for (int edge = 0; edge < 4; ++edge)
            margin[edge] = (attributes.*margins)[edge];
        for (int axis = 0; axis < 2; ++axis)
            minimum[axis] = (attributes.*sizes)[axis];
    }
};

class ChromeWindowAccess : public SWindow {
  public:
    static ISkinObj *Background(SWindow *window)
    {
        SAutoRefPtr<ISkinObj> SWindow::*member = &ChromeWindowAccess::m_pBgSkin;
        return window->*member;
    }
};

// Demo-only decoration. Existing non-layered/NC/child hosts keep their mode.
// No animation is installed on the main window: authored enter/exit animations
// remain owned by their original demo.
class WindowChrome {
  public:
    WindowChrome()
        : m_host(NULL)
        , m_root(NULL)
        , m_content(NULL)
        , m_maximized(false)
        , m_busy(false)
        , m_bg(CR_INVALID)
        , m_border(CR_INVALID)
    {
        m_previous.fun = NULL;
        m_previous.ctx = NULL;
    }
    ~WindowChrome()
    {
        Detach();
    }

    BOOL Attach(SHostWnd &host)
    {
        if (m_host == &host)
        {
            Refresh();
            return TRUE;
        }
        // Optional decoration: a non-layered host does not need a fake opaque
        // shadow, and no window is converted to a different presenter/mode.
        if (!host.IsTranslucent() || (host.GetStyle() & WS_CHILD) || !GETSKIN(L"fluent_window_shadow", host.GetRoot()->GetScale()))
            return TRUE;
        if (m_host || host.GetMsgHandler()->fun == HandleMessage)
            return FALSE;
        m_host = &host;
        m_root = host.GetRoot();
        // The layout's first child is the caption, and the last child owns the
        // full-bleed body. Clip that body so its opaque backgrounds cannot
        // paint square pixels over the skin's rounded bottom corners.
        m_content = m_root->GetWindow(GSW_LASTCHILD);
        if (m_content)
            m_content->GetEventSet()->subscribeEvent(EventSwndSize::EventID, Subscriber(&WindowChrome::OnContentSize, this));
        m_previous = *host.GetMsgHandler();
        m_skinName.Empty();
        m_bgReference.Empty();
        m_borderReference.Empty();
        ChromeStyleAccess::CopyPadding(m_root->GetStyle(), m_padding);
        ChromeHostAccess::CopyMetrics(host.GetHostAttr(), m_margin, m_minimum);
        if (ISkinObj *skin = ChromeWindowAccess::Background(m_root))
            m_skinName = skin->GetName();
        m_bg = m_root->GetStyle().m_crBg;
        m_border = m_root->GetStyle().m_crBorder;
        m_root->GetAttribute(L"colorBkgnd", &m_bgReference);
        m_root->GetAttribute(L"colorBorder", &m_borderReference);
        m_maximized = ::IsZoomed(host.m_hWnd) != FALSE;
        host.SetMsgHandler(HandleMessage, this);
        host.GetHostAttr().SetAttribute(L"margin", L"18dp,12dp,18dp,24dp", FALSE);
        Refresh();
        ResizeDecoration(true);
        return TRUE;
    }

    SHostWnd *Host() const
    {
        return m_host;
    }

    void Refresh()
    {
        if (!m_host || !m_root || m_busy)
            return;
        m_busy = true;
        const int scale = m_root->GetScale();
        const CRect gutter = m_maximized ? CRect(0, 0, 0, 0) : WindowShadowGutter(scale);
        const int extra[4] = { gutter.left, gutter.top, gutter.right, gutter.bottom };
        CRect desired;
        LONG *edges[4] = { &desired.left, &desired.top, &desired.right, &desired.bottom };
        for (int edge = 0; edge < 4; ++edge)
            *edges[edge] = m_padding[edge].toPixelSize(scale) + extra[edge];
        if (m_root->GetStyle().GetPadding() != desired)
        {
            SStringW text;
            text.Format(L"%dpx,%dpx,%dpx,%dpx", desired.left, desired.top, desired.right, desired.bottom);
            m_root->SetAttribute(L"padding", text, FALSE);
            m_root->RequestRelayout();
        }
        const LPCWSTR name = m_maximized ? m_skinName.c_str() : L"fluent_window_shadow";
        ISkinObj *skin = ChromeWindowAccess::Background(m_root);
        if ((skin && SStringW(skin->GetName()) != name) || (!skin && *name))
            m_root->SetAttribute(L"skin", name, FALSE);
        if (m_maximized)
        {
            RestoreColors();
        }
        else
        {
            // Opaque root fill/border would hide the alpha gutter (MC list).
            // The nine-slice supplies the same semantic panel and its border.
            m_root->SetAttribute(L"colorBkgnd", L"#00000000", FALSE);
            m_root->SetAttribute(L"colorBorder", L"#00000000", FALSE);
        }
        const CRect normalGutter = WindowShadowGutter(scale);
        SStringW minimum;
        minimum.Format(L"%dpx,%dpx", m_minimum[0].toPixelSize(scale) + normalGutter.left + normalGutter.right, m_minimum[1].toPixelSize(scale) + normalGutter.top + normalGutter.bottom);
        m_host->GetHostAttr().SetAttribute(L"minsize", minimum, FALSE);
        UpdateContentClip();
        m_root->Invalidate();
        m_busy = false;
    }

    // Clip the body's opaque backgrounds to the skin's bottom corner radius.
    // Without this, the sidebar/canvas overwrite the rounded bottom pixels
    // supplied by fluent_window_shadow (the caption already leaves them bare).
    void UpdateContentClip()
    {
        if (!m_content)
            return;
        CRect rc = m_content->GetWindowRect();
        if (rc.Width() <= 0 || rc.Height() <= 0)
        {
            m_content->SetWindowPath(NULL, FALSE);
            return;
        }
        IRenderFactory *factory = GETRENDERFACTORY;
        SAutoRefPtr<IPathS> path;
        if (!factory || !factory->CreatePath(&path) || !path)
            return;
        int scale = m_content->GetScale();
        if (scale <= 0)
            scale = 100;
        int radius = MulDiv(8, scale, 100);
        int maxRadius = (rc.Width() < rc.Height() ? rc.Width() : rc.Height()) / 2;
        if (radius > maxRadius)
            radius = maxRadius;
        const float w = (float)rc.Width();
        const float h = (float)rc.Height();
        if (radius <= 0)
        {
            path->addRect2(0.0f, 0.0f, w, h);
        }
        else
        {
            const float r = (float)radius;
            const float k = 0.5522847498f * r;
            path->moveTo(0.0f, 0.0f);
            path->lineTo(w, 0.0f);
            path->lineTo(w, h - r);
            path->cubicTo(w, h - r + k, w - r + k, h, w - r, h);
            path->lineTo(r, h);
            path->cubicTo(r - k, h, 0.0f, h - r + k, 0.0f, h - r);
            path->lineTo(0.0f, 0.0f);
            path->close();
        }
        m_content->SetWindowPath(path, TRUE);
    }

    BOOL OnContentSize(IEvtArgs *)
    {
        UpdateContentClip();
        return FALSE;
    }

    // A root destruction notification calls this with restoreAppearance=false:
    // it removes the handler before the borrowed root/host are deleted.
    void Detach(bool restoreAppearance = true)
    {
        if (!m_host)
            return;
        SHostWnd *host = m_host;
        const MsgHandlerInfo *current = host->GetMsgHandler();
        if (current->fun == HandleMessage && current->ctx == this)
            host->SetMsgHandler(m_previous.fun, m_previous.ctx);
        if (restoreAppearance && m_root && ::IsWindow(host->m_hWnd))
        {
            if (m_content)
                m_content->SetWindowPath(NULL, FALSE);
            RestoreColors();
            m_root->SetAttribute(L"skin", m_skinName, FALSE);
            SStringW padding;
            padding.Format(L"%s,%s,%s,%s", m_padding[0].toString().c_str(), m_padding[1].toString().c_str(), m_padding[2].toString().c_str(), m_padding[3].toString().c_str());
            m_root->SetAttribute(L"padding", padding, FALSE);
            m_root->RequestRelayout();
            SStringW margin;
            margin.Format(L"%s,%s,%s,%s", m_margin[0].toString().c_str(), m_margin[1].toString().c_str(), m_margin[2].toString().c_str(), m_margin[3].toString().c_str());
            host->GetHostAttr().SetAttribute(L"margin", margin, FALSE);
            SStringW minimum;
            minimum.Format(L"%s,%s", m_minimum[0].toString().c_str(), m_minimum[1].toString().c_str());
            host->GetHostAttr().SetAttribute(L"minsize", minimum, FALSE);
            ResizeDecoration(false);
        }
        if (m_content)
        {
            m_content->GetEventSet()->unsubscribeEvent(EventSwndSize::EventID, Subscriber(&WindowChrome::OnContentSize, this));
            m_content = NULL;
        }
        m_host = NULL;
        m_root = NULL;
    }

  private:
    WindowChrome(const WindowChrome &);
    WindowChrome &operator=(const WindowChrome &);

    void RestoreColors()
    {
        if (!m_bgReference.IsEmpty())
            m_root->SetAttribute(L"colorBkgnd", m_bgReference, FALSE);
        else
            m_root->GetStyle().m_crBg = m_bg;
        if (!m_borderReference.IsEmpty())
            m_root->SetAttribute(L"colorBorder", m_borderReference, FALSE);
        else
            m_root->GetStyle().m_crBorder = m_border;
    }

    void ResizeDecoration(bool expand)
    {
        const CRect gutter = WindowShadowGutter(m_root->GetScale());
        WINDOWPLACEMENT placement = {0};
        placement.length = sizeof(placement);
        if (::IsZoomed(m_host->m_hWnd) || ::IsIconic(m_host->m_hWnd))
        {
            if (::GetWindowPlacement(m_host->m_hWnd, &placement))
            {
                CRect rect(placement.rcNormalPosition);
                const CRect signedGutter = expand ? gutter : CRect(-gutter.left, -gutter.top, -gutter.right, -gutter.bottom);
                placement.rcNormalPosition = ExpandForWindowShadow(rect, signedGutter);
                ::SetWindowPlacement(m_host->m_hWnd, &placement);
            }
            return;
        }
        CRect rect = m_host->GetWindowRect();
        const CRect signedGutter = expand ? gutter : CRect(-gutter.left, -gutter.top, -gutter.right, -gutter.bottom);
        rect = ExpandForWindowShadow(rect, signedGutter);
        m_host->SetWindowPos(NULL, rect.left, rect.top, rect.Width(), rect.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
    }

    static BOOL HandleMessage(const LPMSG message, LRESULT *result, void *context)
    {
        WindowChrome *chrome = static_cast<WindowChrome *>(context);
        const MsgHandlerInfo previous = chrome->m_previous;
        if (message->message == WM_SIZE && message->wParam != SIZE_MINIMIZED)
        {
            chrome->m_maximized = message->wParam == SIZE_MAXIMIZED;
            chrome->Refresh();
        }
        else if (message->message == WM_WINDOWPOSCHANGING || message->message == WM_GETMINMAXINFO)
        {
            chrome->Refresh();
        }
        else if (message->message == WM_NCDESTROY)
        {
            chrome->Detach(false);
        }
        return previous.fun ? previous.fun(message, result, previous.ctx) : FALSE;
    }

    SHostWnd *m_host;
    SWindow *m_root;
    SWindow *m_content;
    MsgHandlerInfo m_previous;
    SLayoutSize m_padding[4], m_margin[4], m_minimum[2];
    SStringW m_skinName, m_bgReference, m_borderReference;
    bool m_maximized, m_busy;
    COLORREF m_bg, m_border;
};

} // namespace FluentDemo
} // namespace SNS
