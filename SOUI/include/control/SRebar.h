#ifndef __SREBAR__H__
#define __SREBAR__H__

#include <core/SWnd.h>
#include <wtl.mini/souimisc.h>

SNSBEGIN

/**
 * @class SRebar
 * @brief Rebar control
 *
 * SRebar is a SOUI control similar to MFC CRebar, used to implement a draggable, resizable toolbar container.
 * It organizes multiple child windows (bands) together and supports the following features:
 *
 * Main features:
 * - Multi-row layout: when singleRow is false, rows are separated by each band's
 *   bNewRow flag. A band starts a new row when its init `row` attribute differs
 *   from the previous band's, and dragging a band to a different vertical position
 *   creates a new row on demand (MFC CRebar style).
 * - Locked single-row: when singleRow is true (default) the rebar is always one
 *   row; dragging only reorders within that row and can NEVER create new rows.
 * - Vertical layout: when vertical is true the bands are stacked top-to-bottom in
 *   one column instead of laid out left-to-right.
 * - Drag reordering: drag bands via the gripper to change order within/between rows
 * - Width (or height, in vertical mode) adjustment: drag the splitter
 * - Collapse function: supports collapsing/expanding bands
 * - Visual feedback: mouse hover highlight and drag state display
 *
 * Usage:
 * 1. Declare the rebar control in the XML layout
 * 2. Add child controls as band content
 * 3. Configure band behavior via attributes (collapse, size limits, etc.)
 *
 * Attributes supported:
 * - singleRow: hard constraint (default true). When true the rebar is locked to a
 *   single row; dragging a band to a new vertical position only reorders within
 *   that row and can NEVER create additional rows. When false, multi-row is
 *   allowed: dragging a band above/below an existing row creates a new row (MFC
 *   CRebar style), and the per-band `row` attribute sets the initial row.
 * - vertical: stack the bands top-to-bottom instead of left-to-right (default false).
 *   In vertical mode the rebar is a single column: bands are full width, the
 *   gripper sits on top of each band and the splitter on its bottom edge
 *   (drag to change band height). singleRow is ignored.
 * - row (per band): 0-based initial row index of the band, only effective when
 *   singleRow is false. A band starts a new row when its row index differs from
 *   the previous band's. Omitted bands default to row 0.
 * - width (per band): initial band width (horizontal mode); when omitted the width
 *   is derived from the band child's desired size.
 * - colorGripper: gripper background color
 * - colorGripperDot: gripper dot color
 */
class SOUI_EXP SRebar : public SWindow {
    DEF_SOBJECT(SWindow, L"rebar")
  public:
    /**
     * @struct BandInfo
     * @brief Rebar band information structure
     *
     * Stores the configuration and state information of each band in the Rebar control
     */
    struct BandInfo
    {
        SStringT title;           /**< Band title text */
        int height;               /**< Band height (pixels) */
        bool bCollapsible;        /**< Whether collapsible */
        bool bCollapsed;          /**< Whether currently in collapsed state */
        SWindow *pChild;          /**< Pointer to the band content child window */
        int minHeight;            /**< Minimum height */
        int maxHeight;            /**< Maximum height */
        int width;                /**< Current width (used for horizontal Rebar) */
        int minWidth;             /**< Minimum width */
        int maxWidth;             /**< Maximum width */
        bool bNewRow;             /**< In multi-row mode, true means starting a new row from this band (set at init from the per-band row attribute, or produced by dragging) */
        bool bHeightUserSet;      /**< Height was dragged by the user (vertical mode), so it is no longer derived from the child */
        bool bChildHiddenByRebar; /**< The band child was hidden by this control (collapse), so expanding has to show it again */
        BandInfo()
            : height(24)
            , bCollapsible(false)
            , bCollapsed(false)
            , pChild(NULL)
            , minHeight(20)
            , maxHeight(200)
            , width(0)
            , minWidth(40)
            , maxWidth(2000)
            , bNewRow(false)
            , bHeightUserSet(false)
            , bChildHiddenByRebar(false)
        {
        }
    };

    SRebar();
    virtual ~SRebar();

    /** Band management methods */

    /**
     * @brief Add a new band to the Rebar control
     * @param pChild Pointer to the child window, used as the band content
     * @param title Band title text
     * @param height Band height, default is 24 pixels
     * @param bCollapsible Whether collapsible, default is false
     * @return Returns the index of the newly added band, or -1 if failed
     */
    int AddBand(SWindow *pChild, const SStringT &title, int height = 24, bool bCollapsible = false);

    /**
     * @brief Remove the band at the specified index
     * @param nIndex Index of the band to remove (starting from 0)
     * @return Returns true on success, false on failure (when index is invalid)
     */
    bool RemoveBand(int nIndex);

    /**
     * @brief Set the height of the specified band
     * @param nIndex Band index (starting from 0)
     * @param height New height value (pixels)
     * @return Returns true on success, false on failure (index invalid or height out of range)
     */
    bool SetBandHeight(int nIndex, int height);

    /**
     * @brief Set the title of the specified band
     * @param nIndex Band index (starting from 0)
     * @param title New title text
     * @return Returns true on success, false on failure (when index is invalid)
     */
    bool SetBandTitle(int nIndex, const SStringT &title);

    /**
     * @brief Set whether the specified band is collapsible
     * @param nIndex Band index (starting from 0)
     * @param bCollapsible true means collapsible, false means not collapsible
     * @return Returns true on success, false on failure (when index is invalid)
     */
    bool SetBandCollapsible(int nIndex, bool bCollapsible);

    /**
     * @brief Collapse or expand the specified band
     * @param nIndex Band index (starting from 0)
     * @param bCollapse true means collapse, false means expand
     * @return Returns true on success, false on failure (index invalid or band not collapsible)
     */
    bool CollapseBand(int nIndex, bool bCollapse);

    /**
     * @brief Check whether the specified band is collapsed
     * @param nIndex Band index (starting from 0)
     * @return Returns true if collapsed, false if not collapsed or index invalid
     */
    bool IsBandCollapsed(int nIndex) const;

    /**
     * @brief Get the total number of bands in the Rebar control
     * @return Band count
     */
    int GetBandCount() const;

    /**
     * @brief Get the detailed information of the specified band
     * @param nIndex Band index (starting from 0)
     * @return Pointer to the BandInfo structure, returns NULL when index is invalid
     */
    BandInfo *GetBandInfo(int nIndex);

    /**
     * @brief Whether the bands are stacked top-to-bottom (vertical) or laid out left-to-right
     */
    bool IsVertical() const
    {
        return m_bVertical;
    }

    /**
     * @brief Switch between the horizontal and the vertical layout and relayout
     */
    void SetVertical(bool bVertical);

    /**
     * @brief Read the current band order as a list of band titles
     *
     * Used by hosts that want to persist the arrangement the user dragged the
     * bands into. Titles are the only stable identifier a band has.
     */
    void GetBandOrder(SArray<SStringT> *titles) const;

    /**
     * @brief Re-apply a band order saved earlier
     *
     * Titles that are not found are ignored; bands missing from the list keep
     * their relative order at the end. Returns true when the order changed.
     */
    bool SetBandOrder(const SArray<SStringT> &titles);

    /** Keep cached band rectangles aligned when a scroll view pans this subtree. */
    STDMETHOD_(void, OffsetWindow)(THIS_ int dx, int dy) OVERRIDE;

  protected:
    /** Message handling methods */
    void OnPaint(IRenderTarget *pRT);
    void OnSize(UINT nType, CSize size);
    BOOL OnMouseHover(UINT nFlags, CPoint point);
    BOOL OnMouseLeave();
    BOOL OnLButtonDown(UINT nFlags, CPoint point);
    BOOL OnLButtonUp(UINT nFlags, CPoint point);
    BOOL OnMouseMove(UINT nFlags, CPoint point);
    int GetTotalHeight() const;
    int GetTotalHeightForWidth(int cx) const;
    virtual BOOL OnSetCursor(const CPoint &pt) OVERRIDE;
    /** Override methods */
    virtual BOOL CreateChildren(SXmlNode xmlNode) OVERRIDE;
    virtual void OnScaleChanged(int scale) OVERRIDE;
    STDMETHOD_(void, GetDesiredSize)(THIS_ SIZE *pSize, int nParentWid, int nParentHei) OVERRIDE;

    virtual BOOL CancelCaptureMode(int reason) override;

    /** Override to take full ownership of band children positioning,
     *  otherwise the default SouiLayout would reposition them by their own
     *  XML layout params and undo the manual Move() done in UpdateBandLayout. */
    STDMETHOD_(void, UpdateChildrenPosition)(THIS) OVERRIDE;

    /** Whether a band should occupy space and be drawn.
     *  A band is hidden when collapsed, when it has no child, or when its
     *  child is explicitly hidden (e.g. toggled off via menu). */
    bool IsBandShown(int i) const;

    /** Message map */
    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
        MSG_WM_SIZE(OnSize)
        MSG_WM_MOUSEHOVER(OnMouseHover)
        MSG_WM_MOUSELEAVE(OnMouseLeave)
        MSG_WM_LBUTTONDOWN(OnLButtonDown)
        MSG_WM_LBUTTONUP(OnLButtonUp)
        MSG_WM_MOUSEMOVE(OnMouseMove)
    SOUI_MSG_MAP_END()

    /** Internal methods */
    void CalculateBandLayout();
    void UpdateBandLayout();
    int HitTest(CPoint point, int &nHitTest) const;
    void DrawBand(IRenderTarget *pRT, int nIndex, const CRect &rcBand);
    void DrawGripper(IRenderTarget *pRT, const CRect &rcGripper);

    /** Rectangle of the drag handle inside a band, depends on the orientation */
    CRect GetGripperRect(const CRect &rcBand) const;
    /** Rectangle of the width/height splitter inside a band, depends on the orientation */
    CRect GetSplitterRect(const CRect &rcBand) const;

  protected:
    /** Color attributes */
    COLORREF m_crGripper;    /**< gripper color */
    COLORREF m_crGripperDot; /**< gripper dot color */

  protected:
    SArray<BandInfo> m_bands;
    /** Record the current rectangle position of each band, shared by drawing and hit testing, */
    /** Supports "horizontal layout + auto wrap" (VS Rebar style) */
    SArray<CRect> m_bandRects;
    int m_nDragBand;
    int m_nDragPos;        /**< X at press (not used for reorder; used to compute delta when resizing) */
    int m_nDragStartWidth; /**< Band width at press (only used for resize) */
    int m_nHoverBand;
    int m_nHoverPart;
    bool m_bDragging; /**< Dragging in progress (gripper reorder or splitter resize) */
    bool m_bResizing; /**< true=drag splitter to resize, false=drag gripper to reorder */
    CRect m_rcClient;
    bool m_bSingleRow; /**< true=single row (default), false=multi-row (bNewRow from dragging determines wrapping) */
    bool m_bVertical;  /**< true=bands stack top-to-bottom in a single column, false=left-to-right rows */

    /** Attribute map */
    SOUI_ATTRS_BEGIN()
        ATTR_BOOL(L"singleRow", m_bSingleRow, FALSE)
        ATTR_BOOL(L"vertical", m_bVertical, FALSE)
        ATTR_COLOR(L"colorGripper", m_crGripper, TRUE)
        ATTR_COLOR(L"colorGripperDot", m_crGripperDot, TRUE)
    SOUI_ATTRS_END()
};

SNSEND

#endif