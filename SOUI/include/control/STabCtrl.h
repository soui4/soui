/**
 * @file       STabCtrl.h
 * @brief      Definition of the STabCtrl and related classes.
 * @version    v1.0
 * @author     soui
 * @date       2014-07-06
 *
 * @copyright  Copyright (C) 2014-2050 SOUI Team
 *             All rights reserved.
 */

#ifndef __STABCTRL__H__
#define __STABCTRL__H__

#include <core/SWnd.h>
#include <core/SGestureDetector.h>
#include <helper/SplitString.h>
#include <proxy/SWindowProxy.h>
#include <interface/SCtrls-i.h>

SNSBEGIN

/**
 * @class STabPage
 * @brief A tab page within a tab control.
 *
 * This class represents a tab page within an STabCtrl, which can have a title and an icon.
 */
class SOUI_EXP STabPage : public TWindowProxy<ITabPage> {
    DEF_SOBJECT(SWindow, L"page")
    friend class STabCtrl;

  public:
    /**
     * @brief Constructor for STabPage.
     */
    STabPage()
        : m_iIcon(-1)
        , m_strTitle(this)
    {
        m_bVisible = FALSE;
        m_bClipClient = TRUE;
    }

    /**
     * @brief Destructor for STabPage.
     */
    virtual ~STabPage()
    {
    }

  public:
    /**
     * @brief Gets the title of the tab page.
     * @return The title of the tab page.
     */
    STDMETHOD_(LPCTSTR, GetTitle)(CTHIS) SCONST OVERRIDE
    {
        return m_strTitle.GetText(FALSE);
    }

    /**
     * @brief Sets the title of the tab page.
     * @param lpszTitle The new title for the tab page.
     */
    STDMETHOD_(void, SetTitle)(THIS_ LPCTSTR lpszTitle) OVERRIDE
    {
        m_strTitle.SetText(lpszTitle, false);
    }

    /**
     * @brief Gets the icon index of the tab page.
     * @return The icon index of the tab page.
     */
    STDMETHOD_(int, GetIconIndex)(CTHIS) SCONST OVERRIDE
    {
        return m_iIcon;
    }

    /**
     * @brief Sets the icon index of the tab page.
     * @param iIcon The new icon index for the tab page.
     */
    STDMETHOD_(void, SetIconIndex)(THIS_ int iIcon) OVERRIDE
    {
        m_iIcon = iIcon;
    }

  protected:
    /**
     * @brief Handles tooltip updates.
     * @param pt The mouse position.
     * @param tipInfo Tooltip information.
     * @return Always returns FALSE to disable tooltips on the page.
     */
    virtual BOOL UpdateToolTip(CPoint pt, SwndToolTipInfo &tipInfo) OVERRIDE
    {
        return FALSE;
    }

    SOUI_ATTRS_BEGIN()
        ATTR_I18NSTRT(L"title", m_strTitle, FALSE) /**< Title of the tab page. */
        ATTR_INT(L"iconIndex", m_iIcon, FALSE)     /**< Icon index of the tab page. */
    SOUI_ATTRS_END()

  protected:
    STrText m_strTitle; /**< Title of the tab page. */
    int m_iIcon;        /**< Icon index of the tab page. */
};

class STabSlider;

/**
 * @class STabCtrl
 * @brief A tab control for managing multiple tab pages.
 *
 * This class represents a tab control that can manage multiple tab pages with various customization options.
 */
class SOUI_EXP STabCtrl
    : public TWindowProxy<ITabCtrl>
    , public IGestureListener {
    friend class STabSlider;
#ifdef SOUI_ENABLE_ACC
    /** Access the protected GetItemRect (tab header item rectangle) to build ACC virtual children. */
    friend class SAccProxyTabCtrl;
#endif
    DEF_SOBJECT(SWindow, L"tabctrl")

  protected:
    int m_nHoverTabItem;                   /**< Index of the tab item under the hover state. */
    int m_nPressedTabItem;                 /**< Index of the tab item held down by the left mouse button, or -1. */
    int m_nCurrentPage;                    /**< Index of the currently selected page. */
    SLayoutSize m_nTabInterSize;           /**< Spacing between tab pages. */
    SLayoutSize m_szTab[2];                /**< Size of the tab pages. */
    SLayoutSize m_nTabPos;                 /**< Position of the tabs. */
    SLayoutSize m_nTabMargin;              /**< Horizontal margin on both sides of the tab header strip. */
    SAutoRefPtr<ISkinObj> m_pSkinTab;      /**< Skin object for the tabs. */
    SAutoRefPtr<ISkinObj> m_pSkinIcon;     /**< Skin object for the icons. */
    SAutoRefPtr<ISkinObj> m_pSkinTabInter; /**< Skin object for the tab spacing. */
    SAutoRefPtr<ISkinObj> m_pSkinFrame;    /**< Skin object for the frame. */
    SLayoutSize m_ptIcon[2];               /**< Position of the icons. */
    SLayoutSize m_ptText[2];               /**< Position of the text. */
    int m_nTabAlign;                       /**< Alignment of the tabs. */

    SLayoutSize m_ptTextPad[2]; /**< Padding (x,y) around the title text, applied when tabWidth/tabHeight is wrapContent. */

    SArray<STabPage *> m_lstPages; /**< List of tab pages. */
    STabSlider *m_tabSlider;
    enum
    {
        AlignTop,
        AlignLeft,
        AlignBottom,
        AlignRight,
        AlignMiddle,
    };

    enum TEXTDIR
    {
        Text_Horz,
        Text_Vert,
    } m_txtDir;
    SAutoRefPtr<SFloatAnimator> m_aniSlider;

    /** === Android ViewPager-style drag-to-switch page ===
     * Enabled by enableGesture (drag + fling). The container's touch interception chain
     * (SWindow::OnInterceptTouchEvent / OnTouchEvent) decides gesture ownership;
     * SGestureDetector supplies touch slop, axis arbitration and velocity.
     * STabSlider is driven by the finger instead of an animator while dragging.
     */
    BOOL m_bDragSwitchEnable;     /**< enableGesture: drag + fling master switch, default FALSE */
    SLayoutSize m_nDragThreshold; /**< dragThreshold, default 8dp */
    int m_nDragSwitchRatio;       /**< dragSwitchRatio in percent, default 35 */
    int m_nDragCommitDuration;    /**< dragCommitDuration in ms, 0 = finish immediately */

    SGestureDetector m_gesture; /**< GestureDetector + VelocityTracker equivalent */
    BOOL m_bDragArmed;          /**< DOWN landed in the page area and drag is enabled */
    BOOL m_bDragSwitching;      /**< drag gesture in progress */
    BOOL m_bDragCommitting;     /**< commit animation started, restore animator duration on finish */
    BOOL m_bDragFling;          /**< GestureDetector reported an onFling for this gesture */
    int m_nDragFrom;            /**< source page of the current drag */
    int m_nDragTo;              /**< target page of the current drag (-1 = boundary) */
    long m_nDragSavedDuration;  /**< animator duration before a drag commit */

  public:
    /**
     * @brief Constructor for STabCtrl.
     */
    STabCtrl();

    /**
     * @brief Destructor for STabCtrl.
     */
    virtual ~STabCtrl()
    {
    }

  public:
    /**
     * @brief Gets the index of the currently selected tab page.
     * @return Index of the currently selected tab page.
     */
    STDMETHOD_(int, GetCurSel)(THIS) SCONST OVERRIDE;

    /**
     * @brief Sets the currently selected tab page.
     * @param nIndex Index of the tab page to select.
     * @return TRUE if successful, otherwise FALSE.
     */
    STDMETHOD_(BOOL, SetCurSel)(THIS_ int nIndex) OVERRIDE;

    /**
     * @brief Sets the title of a tab page.
     * @param nIndex Index of the tab page.
     * @param lpszTitle New title for the tab page.
     * @return TRUE if successful, otherwise FALSE.
     */
    STDMETHOD_(BOOL, SetItemTitle)(THIS_ int nIndex, LPCTSTR lpszTitle) OVERRIDE;

    /**
     * @brief Inserts a new tab page.
     * @param lpContent XML description of the page.
     * @param iInsert Position to insert the page.
     * @return Index of the inserted page.
     */
    STDMETHOD_(int, InsertItem)(THIS_ LPCWSTR lpContent, int iInsert = -1) OVERRIDE;

    /**
     * @brief Gets the number of tab pages.
     * @return Number of tab pages.
     */
    STDMETHOD_(int, GetItemCount)(THIS) SCONST OVERRIDE;

    /**
     * @brief Gets a tab page by index.
     * @param nIndex Index of the tab page.
     * @return Pointer to the tab page.
     */
    STDMETHOD_(IWindow *, GetPage)(THIS_ int nIndex) OVERRIDE;

    /**
     * @brief Removes a tab page by index.
     * @param nIndex Index of the tab page to remove.
     * @param iSelPage Index of the page to select after removal.
     * @return TRUE if successful, otherwise FALSE.
     */
    STDMETHOD_(BOOL, RemoveItem)(THIS_ int nIndex, int iSelPage = 0) OVERRIDE;

    /**
     * @brief Removes all tab pages.
     */
    STDMETHOD_(void, RemoveAllItems)(THIS) OVERRIDE;

    /**
     * @brief Gets the index of a tab page by name or title.
     * @param pszName Name or title of the page.
     * @param bTitle TRUE if pszName is a title, FALSE if it is a name.
     * @return Index of the found page.
     */
    STDMETHOD_(int, GetPageIndex)(THIS_ LPCTSTR pszName, BOOL bTitle) OVERRIDE;

  public:
    /**
     * @brief Gets a tab page by index.
     * @param iPage Index of the tab page.
     * @return Pointer to the tab page.
     */
    STabPage *GetItem(int iPage);

    /**
     * @brief Gets a tab page by name or title.
     * @param pszName Name or title of the page.
     * @param bTitle TRUE if pszName is a title, FALSE if it is a name.
     * @return Pointer to the tab page.
     */
    STabPage *GetPage(LPCTSTR pszName, BOOL bTitle = TRUE);

    /**
     * @brief Sets the currently selected tab page by name or title.
     * @param pszName Name or title of the page.
     * @param bTitle TRUE if pszName is a title, FALSE if it is a name.
     * @return TRUE if successful, otherwise FALSE.
     */
    BOOL SetCurSel(LPCTSTR pszName, BOOL bTitle = TRUE);

  protected:
    /**
     * @brief Creates tab pages from an XML node.
     * @param xmlNode XML node containing the tab page definitions.
     * @return TRUE if successful, otherwise FALSE.
     */
    BOOL CreateChildren(SXmlNode xmlNode) OVERRIDE;

    /**
     * @brief Inserts a new tab page from an XML node.
     * @param xmlNode XML node containing the tab page definition.
     * @param iInsert Position to insert the page.
     * @param bLoading TRUE if the page is being loaded.
     * @return Index of the inserted page.
     */
    virtual int InsertItem(SXmlNode xmlNode, int iInsert = -1, BOOL bLoading = FALSE);

    /**
     * @brief Handles the insertion of a tab page.
     * @param pItem Pointer to the inserted tab page.
     */
    virtual void OnItemInserted(STabPage *pItem)
    {
    }

    /**
     * @brief Handles the removal of a tab page.
     * @param pItem Pointer to the removed tab page.
     */
    virtual void OnItemRemoved(STabPage *pItem)
    {
    }

    /**
     * @brief Prepares the rendering target for painting the current window.
     * @param pRT Pointer to the rendering target.
     * @param painter Painter object.
     */
    void BeforePaint(IRenderTarget *pRT, SPainter &painter) const override;

    /**
     * @brief Gets the layout rectangle for child windows.
     * @param prc Pointer to the rectangle to receive the layout rectangle.
     */
    STDMETHOD_(void, GetChildrenLayoutRect)(THIS_ RECT *prc) SCONST OVERRIDE;

  public:
    /**
     * @brief Calculates the desired size of the tab control.
     *
     * Implemented after SWindow::GetDesiredSize rather than delegating to it: a tab control
     * also spends space on the title strip, which is not a child window. The page size plus
     * the title strip is used as the content size before max() with the window text, so the
     * padding/margin handling stays identical to SWindow.
     *
     * @param psz Receives the desired size.
     * @param nParentWid Width available from the parent.
     * @param nParentHei Height available from the parent.
     */
    STDMETHOD_(void, GetDesiredSize)(THIS_ SIZE *psz, int nParentWid, int nParentHei) OVERRIDE;

    /**
     * @brief Measures the size occupied by the tab pages (title strip excluded).
     *
     * Called by STabCtrl::GetDesiredSize for the content-measured axes. Each page is forced
     * to MatchParent(Both) when inserted, and the layout measures visible children only, so
     * the default implementation reports the current page (flattened to the parent size).
     * Here every page is measured on its own and the maximum is used; the room taken by the
     * title strip is subtracted from the space handed to the pages.
     *
     * @param nParentWid Width available from the parent (SIZE_WRAP_CONTENT to fit content).
     * @param nParentHei Height available from the parent (SIZE_WRAP_CONTENT to fit content).
     * @return Size of the largest page.
     */
    virtual SIZE MeasureChildren(int nParentWid, int nParentHei) OVERRIDE;

  protected:
    /**
     * @brief Gets the thickness of the title strip along the tab alignment axis.
     *
     * Uses the same source as GetChildrenLayoutRect (GetTitleRect), so the space reserved
     * for the tabs and the space handed to the pages never disagree. The axis the tabs do
     * not sit on is reported as 0. AlignMiddle stacks one strip per page.
     *
     * @param nWidth Receives the width consumed by the title strip.
     * @param nHeight Receives the height consumed by the title strip.
     */
    void GetTitleStripSize(int &nWidth, int &nHeight) const;

    /**
     * @brief Gets the rectangle of the tab header.
     * @return Rectangle of the tab header.
     */
    virtual CRect GetTitleRect() const;

    /**
     * @brief Gets the rectangle of a specified tab item.
     * @param nIndex Index of the tab item.
     * @param rcItem Rectangle to receive the item position.
     * @return TRUE if successful, otherwise FALSE.
     */
    virtual BOOL GetItemRect(int nIndex, CRect &rcItem) const;

    /**
     * @brief Draws a tab item.
     * @param pRT Pointer to the rendering target.
     * @param rcItem Rectangle of the item to draw.
     * @param iItem Index of the item.
     * @param dwState State of the item.
     */
    virtual void DrawItem(IRenderTarget *pRT, const CRect &rcItem, int iItem, DWORD dwState);

    /**
     * @brief Gets the style state used to draw a tab item's text.
     * @param iItem Index of the tab item.
     * @param dwState Item skin state.
     * @return SwndStyle state index (0 normal, 1 hover, 2 push, 3 disabled).
     */
    virtual int GetItemTextState(int iItem, DWORD dwState) const;

    /**
     * @brief Updates the mouse-pressed tab item and repaints the affected items.
     * @param iItem Pressed item index, or -1 to clear.
     */
    void SetPressedTab(int iItem);

    virtual STabPage *CreatePageFromXml(SXmlNode xmlPage);

    /**
     * @brief Gets the dialog code for the window.
     * @return Dialog code.
     */
    virtual UINT WINAPI OnGetDlgCode() const OVERRIDE
    {
        return SC_WANTARROWS;
    }

    virtual BOOL UpdateToolTip(CPoint pt, SwndToolTipInfo &tipInfo) OVERRIDE;

    /**
     * @brief Updates the positions of child windows.
     */
    STDMETHOD_(void, UpdateChildrenPosition)(THIS) OVERRIDE;

    virtual void OnColorize(COLORREF cr) override;
    virtual void OnScaleChanged(int nScale) override;

    virtual HRESULT OnLanguageChanged() override;

    virtual void OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer) override;

  protected:
    /**
     * @brief Performs a hit test on the tab control.
     * @param pt Mouse position.
     * @return Index of the tab item under the mouse, or -1 if none.
     */
    int HitTest(CPoint pt);

    void OnSliderFinish();

    /** SWindow touch hooks: DOWN initializes the detector, MOVE decides whether
     *  this container takes over the gesture, OnTouchEvent owns it afterwards. */
    virtual BOOL OnInterceptTouchEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);
    virtual BOOL OnTouchEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);

    /** The container uses this axis as the CancelCaptureMode() reason, so a
     *  vertical tabctrl never vetoes a horizontal list on the child below. */
    virtual int GetTouchInterceptAxis() const;

    /** IGestureListener: only gesture decisions, no message plumbing. */
    virtual void OnGestureScroll(const CPoint &ptDown, const CPoint &ptCur, int dx, int dy);
    virtual void OnGestureFling(float fVelocityX, float fVelocityY);
    virtual void OnGestureUp(const CPoint &pt, float fVelocityX, float fVelocityY);
    virtual void OnGestureCancel();

    /** Drag-to-switch helpers. */
    BOOL CanDragSwitch() const;
    BOOL IsPointInPage(const CPoint &pt) const;
    void PrepareGesture();
    BOOL IsDragAxisVertical() const;
    int GetDragPageSize() const;
    void StartDragSwitch(const CPoint &ptDown, const CPoint &ptCur);
    void UpdateDragSwitch(const CPoint &ptDown, const CPoint &ptCur);
    void EndDragSwitch(float fAxisVelocity);
    void CancelDragSwitch();

  protected:
    /**
     * @brief Outputs text vertically.
     * @param pRT Pointer to the rendering target.
     * @param x X-coordinate of the text.
     * @param y Y-coordinate of the text.
     * @param strText Text to output.
     */
    void TextOutV(IRenderTarget *pRT, int x, int y, const SStringT &strText);

    /**
     * @brief Draws text vertically.
     * @param pRT Pointer to the rendering target.
     * @param rcText Rectangle for the text.
     * @param strText Text to draw.
     */
    void DrawTextV(IRenderTarget *pRT, CRect rcText, const SStringT &strText);

    /**
     * @brief Measures text vertically.
     * @param pRT Pointer to the rendering target.
     * @param strText Text to measure.
     * @return Size of the text.
     */
    SIZE MeasureTextV(IRenderTarget *pRT, const SStringT &strText) const;

    int MeasureTabWidth(IRenderTarget *pRT, int iPage) const;
    int MeasureTabHeight(IRenderTarget *pRT, int iPage) const;
    BOOL GetItemRect2(int nIndex, CRect &rcItem, IRenderTarget *pRT) const;

  protected:
    /**
     * @brief Handles the paint event.
     * @param pRT Pointer to the rendering target.
     */
    void OnPaint(IRenderTarget *pRT);

    /**
     * @brief Handles the left mouse button down event.
     * @param nFlags Flags associated with the mouse event.
     * @param point Mouse position.
     */
    void OnLButtonDown(UINT nFlags, CPoint point);

    /**
     * @brief Handles the mouse move event.
     * @param nFlags Flags associated with the mouse event.
     * @param point Mouse position.
     */
    void OnMouseMove(UINT nFlags, CPoint point);

    /**
     * @brief Handles the mouse leave event.
     */
    void OnMouseLeave()
    {
        OnMouseMove(0, CPoint(-1, -1));
    }

    /**
     * @brief Handles the left mouse button up event (finishes a drag gesture).
     */
    void OnLButtonUp(UINT nFlags, CPoint point);

    /**
     * @brief Handles the key down event.
     * @param nChar Virtual key code of the key.
     * @param nRepCnt Repeat count for the key.
     * @param nFlags Flags associated with the key event.
     */
    void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);

    /**
     * @brief Handles the destroy event.
     */
    void OnDestroy();

    /**
     * @brief Cancels an in-progress page drag when the capture is lost.
     * @param bCaptured TRUE when this window just got the capture.
     */
    virtual void OnCaptureChanged(BOOL bCaptured);

    /**
     * @brief Cancels an in-progress page drag when the control gets hidden.
     */
    void OnShowWindow(BOOL bShow, UINT nStatus);

    /**
     * @brief Cancels an in-progress page drag when the control gets disabled.
     */
    void OnEnable(BOOL bEnable, UINT nStatus);

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
        MSG_WM_DESTROY(OnDestroy)
        MSG_WM_LBUTTONDOWN(OnLButtonDown)
        MSG_WM_MOUSEMOVE(OnMouseMove)
        MSG_WM_LBUTTONUP(OnLButtonUp)
        MSG_WM_MOUSELEAVE(OnMouseLeave)
        MSG_WM_KEYDOWN(OnKeyDown)
        MSG_WM_SHOWWINDOW(OnShowWindow)
        MSG_WM_ENABLE_EX(OnEnable)
    SOUI_MSG_MAP_END()

    HRESULT OnAttrTabAlign(const SStringW &strValue, BOOL bLoading);
    SOUI_ATTRS_BEGIN()
        ATTR_INT(L"curSel", m_nCurrentPage, FALSE)               /**< Index of the currently selected page. */
        ATTR_LAYOUTSIZE2(L"tabSize", m_szTab, TRUE)              /**< Size of the tab pages. */
        ATTR_LAYOUTSIZE(L"tabWidth", m_szTab[0], FALSE)          /**< Width of the tab pages: -1/wrapContent fits title text, -2/matchParent evenly divides the strip. */
        ATTR_LAYOUTSIZE(L"tabHeight", m_szTab[1], FALSE)         /**< Height of the tab pages: -1/wrapContent fits title text, -2/matchParent evenly divides the strip. */
        ATTR_LAYOUTSIZE(L"tabPos", m_nTabPos, FALSE)             /**< Position of the tabs. */
        ATTR_LAYOUTSIZE(L"tabMargin", m_nTabMargin, FALSE)       /**< Horizontal margin on both sides of the tab header strip. */
        ATTR_LAYOUTSIZE(L"tabInterSize", m_nTabInterSize, FALSE) /**< Spacing between tab pages. */
        ATTR_SKIN(L"tabInterSkin", m_pSkinTabInter, FALSE)       /**< Skin object for the tab spacing. */
        ATTR_SKIN(L"tabSkin", m_pSkinTab, FALSE)                 /**< Skin object for the tabs. */
        ATTR_SKIN(L"iconSkin", m_pSkinIcon, FALSE)               /**< Skin object for the icons. */
        ATTR_SKIN(L"frameSkin", m_pSkinFrame, FALSE)             /**< Skin object for the frame. */
        ATTR_LAYOUTSIZE(L"icon-x", m_ptIcon[0], FALSE)           /**< X-coordinate of the icons. */
        ATTR_LAYOUTSIZE(L"icon-y", m_ptIcon[1], FALSE)           /**< Y-coordinate of the icons. */
        ATTR_LAYOUTSIZE(L"text-x", m_ptText[0], FALSE)           /**< X-coordinate of the text. */
        ATTR_LAYOUTSIZE(L"text-y", m_ptText[1], FALSE)           /**< Y-coordinate of the text. */
        ATTR_LAYOUTSIZE2(L"textPadding", m_ptTextPad, FALSE)     /**< Padding (x,y) around the title text, applied when tabWidth/tabHeight is wrapContent. */
        ATTR_CUSTOM(L"tabAlign", OnAttrTabAlign)                 /**< Alignment of the tabs. */
        ATTR_ENUM_BEGIN(L"textDir", TEXTDIR, TRUE)
            ATTR_ENUM_VALUE(L"hori", Text_Horz)       /**< Horizontal text direction. */
            ATTR_ENUM_VALUE(L"horizontal", Text_Horz) /**< Horizontal text direction. */
            ATTR_ENUM_VALUE(L"vert", Text_Vert)       /**< Vertical text direction. */
            ATTR_ENUM_VALUE(L"vertical", Text_Vert)   /**< Vertical text direction. */
        ATTR_ENUM_END(m_txtDir)
        ATTR_CHAIN_PTR_PREFIX(m_aniSlider, 0, SAttrChainPrefix::SLIDER) /**< Chain attributes to slider animator. */
        ATTR_BOOL(L"enableGesture", m_bDragSwitchEnable, FALSE)         /**< Enable drag + velocity fling to switch page. */
        ATTR_LAYOUTSIZE(L"dragThreshold", m_nDragThreshold, FALSE)      /**< Drag threshold along the active axis. */
        ATTR_INT(L"dragSwitchRatio", m_nDragSwitchRatio, FALSE)         /**< Commit ratio in percent of page size. */
        ATTR_INT(L"dragCommitDuration", m_nDragCommitDuration, FALSE)   /**< Commit/back animation duration in ms, 0 = immediate. */
    SOUI_ATTRS_END()
};

SNSEND

#endif /**< __STABCTRL__H__ */
