#pragma once

#include <control/SCmnCtrl.h>
#include <control/STabCtrl.h>
#include <control/SRebar.h>
#include <core/SFocusManager.h>
#include <res.mgr/SUiDef.h>

// Keep native SButton keyboard/command semantics; replace only its legacy
// dotted focus rectangle with a WinUI-style outer focus ring shown for
// keyboard focus, not for pointer clicks.
class GalleryButton : public SNS::SButton {
    DEF_SOBJECT(SNS::SButton, L"gallerybutton")

  public:
    GalleryButton()
        : m_bKeyboardFocus(FALSE)
    {
    }

  protected:
    void OnSetFocus(SWND wndOld, SNS::SFocusManager::FocusChangeReason reason)
    {
        m_bKeyboardFocus = reason == SNS::SFocusManager::kReasonFocusTraversal;
        InvalidateFocusRing();
        SNS::SWindow::OnSetFocus(wndOld);
    }

    void OnKillFocus(SWND wndFocus)
    {
        m_bKeyboardFocus = FALSE;
        InvalidateFocusRing();
        SNS::SWindow::OnKillFocus(wndFocus);
    }

    void OnLButtonDown(UINT nFlags, CPoint pt)
    {
        // Pointer clicks (including on an already keyboard-focused button)
        // do not present the keyboard focus ring.
        if (m_bKeyboardFocus)
        {
            m_bKeyboardFocus = FALSE;
            InvalidateFocusRing();
        }
        SNS::SWindow::OnLButtonDown(nFlags, pt);
    }

    void DrawFocus(SNS::IRenderTarget *target)
    {
        if (!IsFocusable() || !m_bDrawFocusRect || !m_bKeyboardFocus)
            return;
        const int scale = GetScale();
        CRect bounds;
        GetClientRect(&bounds);
        const int pad = MulDiv(3, scale, 100);
        CRect ring = bounds;
        ring.InflateRect(pad, pad);
        if (CanDrawOuterRing(ring))
        {
            if (SNS::ISkinObj *focus = GETSKIN(L"gallery_focus_ring", scale))
            {
                focus->DrawByIndex(target, ring, 0);
                return;
            }
        }
        // Edge-to-edge rows (such as the sidebar navigation) cannot fit the
        // outer ring; keep the original inset ring for them.
        if (SNS::ISkinObj *focus = GETSKIN(L"gallery_focus", scale))
        {
            const int inset = MulDiv(2, scale, 100);
            bounds.DeflateRect(inset, inset);
            focus->DrawByIndex(target, bounds, 0);
        }
    }

    BOOL CanDrawOuterRing(const CRect &ring) const
    {
        SWindow *root = GetRoot();
        if (root)
        {
            CRect rcRoot = root->GetClientRect();
            if ((ring & rcRoot) != ring)
                return FALSE;
        }
        for (SWindow *parent = GetParent(); parent; parent = parent->GetParent())
        {
            if (!parent->IsClipClient())
                continue;
            CRect rcClip = parent->GetClientRect();
            if ((ring & rcClip) != ring)
                return FALSE;
        }
        return TRUE;
    }

    void InvalidateFocusRing()
    {
        SWindow *root = GetRoot();
        if (!root || !root->GetContainer())
            return;
        CRect ring = GetClientRect();
        const int pad = MulDiv(3, GetScale(), 100);
        ring.InflateRect(pad, pad);
        root->GetContainer()->OnRedraw(&ring, FALSE);
    }

    BOOL m_bKeyboardFocus;

  protected:
    SOUI_MSG_MAP_BEGIN()
        MSG_WM_LBUTTONDOWN(OnLButtonDown)
        MSG_WM_LBUTTONDBLCLK(OnLButtonDown)
        MSG_WM_SETFOCUS_EX2(OnSetFocus)
        MSG_WM_KILLFOCUS_EX(OnKillFocus)
    SOUI_MSG_MAP_END()
};

// Tabs communicate selection with the accent underline; an extra focus
// rectangle around the selected tab looks out of place, so suppress it.
class GalleryTabCtrl : public SNS::STabCtrl {
    DEF_SOBJECT(SNS::STabCtrl, L"gallerytabs")

  public:
    GalleryTabCtrl()
    {
        m_bDrawFocusRect = FALSE;
    }

  protected:
    int GetItemTextState(int iItem, DWORD dwState) const
    {
        if (iItem == m_nPressedTabItem)
            return 2; // click_down tone; auto-derived when colorTextPush is unset
        if (iItem == m_nCurrentPage)
            return 0; // selected tab keeps the primary text tone
        return SNS::STabCtrl::GetItemTextState(iItem, dwState);
    }
};

// Core SRebar hard-codes light band grips/splitters. Retain its complete
// layout, child lifetime and drag implementation; override painting only.
class GalleryRebar : public SNS::SRebar {
    DEF_SOBJECT(SNS::SRebar, L"galleryrebar")

  protected:
    void OnPaint(SNS::IRenderTarget *target)
    {
        m_rcClient = GetClientRect();
        target->FillSolidRect(m_rcClient, GetStyle().m_crBg);
        for (size_t i = 0; i < m_bands.GetCount() && i < m_bandRects.GetCount(); ++i)
        {
            const CRect bounds = m_bandRects[i];
            if (!m_bands[i].bCollapsed)
            {
                // Match SRebar::HitTest's existing 8px/4px grip geometry.
                const CRect grip(bounds.left, bounds.top, bounds.left + 8, bounds.bottom);
                target->FillSolidRect(grip, m_crGripper);
                for (int y = grip.top + 4; y < grip.bottom - 4; y += 4)
                    target->FillSolidRect(CRect(grip.CenterPoint().x - 1, y, grip.CenterPoint().x + 1, y + 2), m_crGripperDot);
                if (bounds.Width() > 12)
                    target->FillSolidRect(CRect(bounds.right - 4, bounds.top, bounds.right, bounds.bottom), GetStyle().m_crBorder);
            }
            if (m_bDragging && !m_bResizing && static_cast<int>(i) == m_nDragBand)
            {
                const COLORREF accent = GETCOLOR(L"@color/fluent_accent");
                target->FillSolidRect(CRect(bounds.left, bounds.top, bounds.right, bounds.top + 1), accent);
                target->FillSolidRect(CRect(bounds.left, bounds.bottom - 1, bounds.right, bounds.bottom), accent);
                target->FillSolidRect(CRect(bounds.left, bounds.top, bounds.left + 1, bounds.bottom), accent);
                target->FillSolidRect(CRect(bounds.right - 1, bounds.top, bounds.right, bounds.bottom), accent);
            }
        }
    }
    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
    SOUI_MSG_MAP_END()
};
