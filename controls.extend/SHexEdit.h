#pragma once
#include "SByteArray.h"
#include "core/SPanel.h"

SNSBEGIN

#define EVT_HE_DATACHANGED (EVT_EXTERNAL_BEGIN + 300)
#define EVT_HE_SELCHANGED  (EVT_EXTERNAL_BEGIN + 301)

DEF_EVT_EXT(EventHexEditDataChanged, EVT_HE_DATACHANGED, { int fake; });
DEF_EVT_EXT(EventHexEditSelChanged, EVT_HE_SELCHANGED, {
    UINT m_nSelBegin;
    UINT m_nSelEnd;
});

class SHexEditAction;

class SHexEdit : public SPanel {
    DEF_SOBJECT(SPanel, L"hexedit")

    SHexEdit();
    virtual ~SHexEdit();

    void SetData(const SByteArray &data);
    void SetData(const BYTE *data, UINT len);
    const SByteArray &GetData() const
    {
        return m_xData;
    }

    bool IsSelection() const;
    bool IsInsert() const;
    bool GetSelection(UINT &nBegin, UINT &nEnd) const;
    void SetBytesPerRow(UINT nBytesPerRow, bool bAuto, bool bUpdate = false);
    void SetShowColNumber(bool bShow, bool bUpdate);
    void SetShowAddress(bool bShow, bool bUpdate = false);
    void SetShowAscii(bool bShow, bool bUpdate = false);
    void SetSelection(UINT nBegin, UINT nEnd, bool bMakeVisible, bool bUpdate = false);
    void SetReadonly(bool bReadOnly, bool bUpdate = false);
    void SetAddressSize(BYTE nAdrSize, bool bUpdate = false);
    void SetAdrCol(COLORREF tAdrBkgCol, COLORREF tAdrTxtCol, bool bUpdate = false);
    void SetAsciiCol(COLORREF tAsciiBkgCol, COLORREF tAsciiTxtCol, bool bUpdate = false);
    void SetHexCol(COLORREF tHexBkgCol, COLORREF tHexTxtCol, bool bUpdate = false);
    void SetSelectedNoFocusCol(COLORREF tSelectedNoFocusBkgCol,
                               COLORREF tSelectedNoFocusTxtCol,
                               bool bUpdate = false);
    void ReInitialize();
    UINT GetDataSize() const
    {
        return m_xData.Size();
    }

    /** P323: current byte offset under the caret. */
    UINT GetCurrentAddress() const { return m_nCurrentAddress; }
    /** P324: read one byte without copying the whole buffer. */
    bool GetByteAt(UINT nOffset, BYTE *pValue) const
    {
        if (!pValue || nOffset >= m_xData.Size())
            return false;
        *pValue = *(m_xData.cbegin() + nOffset);
        return true;
    }
    bool IsOverwriteMode() const { return m_overwriteMode; }
    bool IsReadonly() const { return m_bReadOnly; }
    bool IsCaretAscii() const { return m_bCaretAscii; }
    void SetOverwriteMode(bool bOverwrite, bool bUpdate = false);
    /** P323: move the caret to a byte offset and clear the selection. */
    void SetCurrentAddress(UINT nOffset, bool bUpdate = false);
    /** P323: replace nOldLen bytes at nOffset with pData, recording undo. */
    bool ReplaceBytes(UINT nOffset, UINT nOldLen, const BYTE *pData, UINT nLen,
                      bool bUpdate = false);

    /** Byte-level diff highlighting for side-by-side binary comparison.
     *  pDiffMask[i] != 0 marks byte i as differing or missing on this side.
     *  Pass NULL (or call ClearDiffHighlight) to disable highlighting.
     */
    void SetDiffHighlight(const BYTE *pDiffMask, UINT nLen,
                          COLORREF crDiffBkgnd, COLORREF crDiffText,
                          bool bUpdate = false);
    void ClearDiffHighlight(bool bUpdate = false);
    bool HasDiffHighlight() const { return m_bDiffHighlight; }
    /** P324: diff-mask value 2 uses a second (current match) palette. */
    void SetCurrentHighlightColors(COLORREF crCurrentBkgnd,
                                   COLORREF crCurrentText,
                                   bool bUpdate = false);

    /** Public scroll/synchronization helpers for paired hex views. */
    UINT GetTopRow() const { return m_nScrollPostionY; }
    void SetTopRow(UINT nRow, bool bUpdate = false) { SetScrollPositionY(nRow, bUpdate); }
    void EnsureOffsetVisible(UINT nOffset, bool bUpdate = false);

    void Undo();
    void Redo();
    BOOL CanUndo()
    {
        return m_undo != 0;
    }
    BOOL CanRedo()
    {
        return m_redo != 0;
    }

  protected:
    /**
     * SHexEdit::OnGetDlgCode
     * @brief    获取窗口消息码
     *
     * Describe  消息响应函数
     */
    virtual UINT WINAPI OnGetDlgCode() const override
    {
        return (SC_WANTALLKEYS | SC_WANTTAB);
    }

    /**
     * SHexEdit::OnPaint
     * @brief    绘制
     * @param    IRenderTarget *pRT -- 绘制设备
     *
     * Describe  消息响应函数
     */
    void OnPaint(IRenderTarget *pRT);
    void SetSelectedFocusCol(COLORREF tSelectedFousTxtCol,
                             COLORREF tSelectedFousBkgCol,
                             bool bUpdate);
    /**
     * SHexEdit::OnSetFocus
     * @brief    设置焦点
     *
     * Describe  此函数是消息响应函数
     */
    void OnSetFocus(SWND wndOld);

    /**
     * SHexEdit::OnKillFocus
     * @brief    失去焦点
     *
     * Describe  此函数是消息响应函数
     */
    void OnKillFocus(SWND wndFocus);

    void OnDestroy();
    void OnSize(UINT nType, CSize size);

    void SetScrollbarRanges();
    void CalculatePaintingDetails(IRenderTarget *pRT);
    void PaintColNumber(IRenderTarget *pRT);
    void PaintAddresses(IRenderTarget *pRT);
    void PaintHexData(IRenderTarget *pRT);
    void PaintAsciiData(IRenderTarget *pRT);
    void SetEditCaretPos(UINT nOffset, bool bHighBits);
    void CreateEditCaret(UINT nCaretHeight, UINT nCaretWidth);
    void DestoyEditCaret();
    void OnTimer(char nTimerID);
    void StartMouseRepeat(const CPoint &cPoint, int iDelta, WORD nSpeed);
    void StopMouseRepeat();
    void SetScrollPositionY(UINT nPosition, bool bUpdate = false);
    void SetScrollPositionX(UINT nPosition, bool bUpdate = false);
    void MoveScrollPostionY(int iDelta, bool bUpdate = false);
    void MoveScrollPostionX(int iDelta, bool bUpdate = false);
    void MakeVisible(UINT nBegin, UINT nEnd, bool bUpdate = false);
    void MoveCurrentAddress(int iDeltaAdr, bool bHighBits, bool bIgnoreShift = false);
    void GetAddressFromPoint(const CPoint &cPt, UINT &nAddress, bool &bHighBits);
    BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);

    void OnMouseMove(UINT nFlags, CPoint pt);
    void OnLButtonUp(UINT nFlags, CPoint pt);
    void OnLButtonDown(UINT nFlags, CPoint pt);
    void OnLButtonDbClick(UINT nFlags, CPoint pt);
    std::string GetClipboardText();
    int SetClipboard(LPCSTR lpszBuffer);
    void OnEditCopy();
    void OnEditPaste();
    void OnEditCut();
    bool PrepareReplace(UINT pos, const SByteArray &oldData, const SByteArray &newData);
    bool PrepareReplace(UINT pos, UINT oldlen, UINT newlen);
    void OnEditClear();
    void OnEditSelectAll();
    void OnDelete(WPARAM wParam);
    bool OnEditInput(WORD nInput);
    BOOL PressKeyDown(UINT nChar);
    void OnChar(UINT nChar, UINT nRepCnt, UINT nFlags);
    void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    void OnSysKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    virtual BOOL OnScroll(BOOL bVertical, UINT uCode, int nPos);
    void OnVScroll(UINT nSBCode, UINT nPos, HWND);
    void OnHScroll(UINT nSBCode, UINT nPos, HWND);

    BOOL SaveUndoAction(UINT type,
                        UINT position,
                        const SByteArray &replaceData,
                        const SByteArray &insertData);

  protected:
    SByteArray m_xData;

    struct PAINTINGDETAILS
    {
        UINT nFullVisibleLines;
        UINT nLastLineHeight;
        UINT nVisibleLines;
        UINT nLineHeight;
        UINT nCharacterWidth;
        UINT nBytesPerRow;
        UINT nHexPos;
        UINT nHexLen;
        UINT nAsciiPos;
        UINT nAsciiLen;
        UINT nAddressPos;
        UINT nAddressLen;
        UINT nColNumberPos;
        /* ADR_DATA_SPACE / DATA_ASCII_SPACE 按 GetScale() 缩放后的物理像素值。
         * 原先直接用 15px 常量与 MeasureText 的物理字宽混算，scale>100 时
         * 每行字节数与各列位置全部漂移（150% 下多排一列、文字顶进滚动条）。 */
        UINT nAdrSpace;
        UINT nAsciiSpace;
        CRect cPaintingRect;
    };

    PAINTINGDETAILS m_tPaintDetails;

    COLORREF m_tAdrBkgCol;
    COLORREF m_tAdrTxtCol;
    COLORREF m_tAsciiBkgCol;
    COLORREF m_tAsciiTxtCol;
    COLORREF m_tHexBkgCol;
    COLORREF m_tHexTxtCol;
    COLORREF m_tSelectedNoFocusTxtCol;
    COLORREF m_tSelectedNoFocusBkgCol;
    COLORREF m_tSelectedFousTxtCol;
    COLORREF m_tSelectedFousBkgCol;

    UINT m_nBytesPerRow;
    UINT m_nAdrSize;
    UINT m_nColNumberSize;
    bool m_bAutoBytesPerRow;
    DWORD m_dwZeroAddr;
    UINT m_nHighlightedEnd;
    UINT m_nHighlightedBegin;
    UINT m_nSelectionBegin;
    UINT m_nSelectionEnd;
    UINT m_nCurrentAddress;
    CRect m_cDragRect;
    UINT m_nCurCaretHeight;
    UINT m_nCurCaretWidth;
    int m_CaretX, m_CaretY; // graphics position of the cursor

    bool m_bHasCaret;
    bool m_bRecalc;
    bool m_bHighBits;       // caret on high nibble
    bool m_bCaretAscii;     // true: caret in ASCII area; false: caret in hex area
    bool m_bCaretAtLineEnd; // 光标在行尾

    CPoint m_cMouseRepPoint;
    int m_iMouseRepDelta;
    WORD m_nMouseRepSpeed;
    WORD m_nMouseRepCounter;
    bool m_bIsMouseRepActive;

    std::vector<BYTE> m_diffMask;
    bool m_bDiffHighlight;
    COLORREF m_crDiffBkgnd;
    COLORREF m_crDiffText;
    COLORREF m_crCurrentBkgnd;
    COLORREF m_crCurrentText;

    bool m_overwriteMode;
    bool m_bShowAddress;
    bool m_bShowColNumber;
    bool m_bShowAscii;
    bool m_bReadOnly;

    UINT m_nScrollPostionY;
    UINT m_nScrollRangeY;
    UINT m_nScrollPostionX;
    UINT m_nScrollRangeX;
    UINT m_nSelectingBeg;
    UINT m_nSelectingEnd;

    SHexEditAction *m_undo;
    SHexEditAction *m_redo;

  protected:
    SOUI_MSG_MAP_BEGIN()
    MSG_WM_PAINT_EX(OnPaint)
    MSG_WM_DESTROY(OnDestroy)
    MSG_WM_SIZE(OnSize)
    MSG_WM_SETFOCUS_EX(OnSetFocus)
    MSG_WM_KILLFOCUS_EX(OnKillFocus)
    MSG_WM_MOUSEWHEEL(OnMouseWheel)
    MSG_WM_MOUSEMOVE(OnMouseMove)
    MSG_WM_LBUTTONDOWN(OnLButtonDown)
    MSG_WM_LBUTTONUP(OnLButtonUp)
    MSG_WM_LBUTTONDBLCLK(OnLButtonDbClick)
    MSG_WM_CHAR(OnChar)
	MSG_WM_TIMER_EX(OnTimer)
    MSG_WM_KEYDOWN(OnKeyDown)
    MSG_WM_SYSKEYDOWN(OnSysKeyDown)
    SOUI_MSG_MAP_END()

  protected:
    HRESULT OnAttrAddrBkColor(const SStringW &strValue, BOOL bLoading);
    HRESULT OnAttrHexBkColor(const SStringW &strValue, BOOL bLoading);
    HRESULT OnAttrAsciiBkColor(const SStringW &strValue, BOOL bLoading);

  public:
    SOUI_ATTRS_BEGIN()
    ATTR_INT(L"AddrSize", m_nAdrSize, FALSE)
    ATTR_INT(L"BytesPerRow", m_nBytesPerRow, TRUE)
    ATTR_BOOL(L"AutoBytesPerRow", m_bAutoBytesPerRow, FALSE)
    ATTR_BOOL(L"readOnly", m_bReadOnly, TRUE)
    ATTR_CUSTOM(L"AddrBkColor", OnAttrAddrBkColor)
    ATTR_CUSTOM(L"HexBkColor", OnAttrHexBkColor)
    ATTR_CUSTOM(L"AsciiBkColor", OnAttrAsciiBkColor)
    SOUI_ATTRS_END()
};

SNSEND