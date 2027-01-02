#pragma once

// Self-contained print preview / page setup dialog for SGridCtrl.
// Modelled on notepadx's CPrintPreviewDlg + CPrintSetupDlg: the preview pane
// renders the same SGridPrintLayout that the PDF / printer jobs use, so what
// the user sees is what gets printed. The XML layout is embedded in the .cpp,
// so host applications do not need to add any extra XML resources.

#include <souistd.h>
#include <core/SHostDialog.h>
#include <control/SCmnCtrl.h>
#include <control/SEdit.h>
#include <control/SComboBox.h>
#include <string>
#include <vector>

#include "SGridPrint.h"

SNSBEGIN

class SGridPrintPreviewPane : public SWindow
{
    DEF_SOBJECT(SWindow, L"gridprintpreviewpane")

public:
    SGridPrintPreviewPane();
    virtual ~SGridPrintPreviewPane();

    void SetLayout(IGridCtrl *pGrid, const SGridPrintLayout &layout, int pageIndex);
    int PageIndex() const { return m_pageIndex; }
    bool HasRenderedBitmap() const { return m_bmpReady; }
    int BitmapWidth() const { return m_bmpWidth; }
    int BitmapHeight() const { return m_bmpHeight; }

protected:
    void OnPaint(IRenderTarget *pRT);
    void OnSize(UINT nType, CSize size);

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
        MSG_WM_SIZE(OnSize)
    SOUI_MSG_MAP_END()

private:
    bool EnsureBitmap(int dpi);

    IGridCtrl *m_pGrid;
    SGridPrintLayout m_layout;
    bool m_hasLayout;
    int m_pageIndex;
    IBitmapS *m_pBitmap;
    std::vector<unsigned char> m_bgra;
    int m_bmpPage;
    int m_bmpDpi;
    int m_bmpWidth;
    int m_bmpHeight;
    bool m_bmpReady;
};

class SGridPrintDlg : public SHostDialog
{
public:
    SGridPrintDlg(IGridCtrl *pGrid,
                  const SGridPrintSettings &settings,
                  const std::wstring &documentTitle);
    virtual ~SGridPrintDlg();

    const SGridPrintSettings &GetSettings() const { return m_settings; }
    // "Save as PDF" now prompts for a destination and exports inside the
    // dialog; these two accessors are kept for host compatibility.
    std::wstring GetPdfPath() const { return m_pdfPath; }
    bool PrintRequested() const { return m_nResultAction == 1; }
    bool SavePdfRequested() const { return m_nResultAction == 2; }

protected:
    BOOL OnLoadLayoutFromResourceID(SXmlDoc &xmlDoc) OVERRIDE;
    BOOL OnInitDialog(HWND hWnd, LPARAM lParam);
    void OnClose();
    void OnBtnCancel();
    void OnBtnPrint();
    void OnBtnSavePdf();
    void OnBtnSetup();
    void OnBtnApply();
    void OnBtnPrev();
    void OnBtnNext();

    void RebuildLayout();
    void ApplySettingsToControls();
    void ReadSettingsFromControls();
    void UpdateControls();
    void ShowStatus(const std::wstring &text);

    EVENT_MAP_BEGIN()
        EVENT_NAME_COMMAND(L"btn_cancel", OnBtnCancel)
        EVENT_NAME_COMMAND(L"btn_close", OnBtnCancel)
        EVENT_NAME_COMMAND(L"btn_print", OnBtnPrint)
        EVENT_NAME_COMMAND(L"btn_save_pdf", OnBtnSavePdf)
        EVENT_NAME_COMMAND(L"btn_setup", OnBtnSetup)
        EVENT_NAME_COMMAND(L"btn_apply", OnBtnApply)
        EVENT_NAME_COMMAND(L"btn_prev", OnBtnPrev)
        EVENT_NAME_COMMAND(L"btn_next", OnBtnNext)
    EVENT_MAP_END2(SHostDialog)

    BEGIN_MSG_MAP_EX(SGridPrintDlg)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        CHAIN_MSG_MAP(SHostDialog)
    END_MSG_MAP()

private:
    IGridCtrl *m_pGrid;
    SGridPrintSettings m_settings;
    SGridPrintTemplateContext m_ctx;
    SGridPrintLayout m_layout;
    std::wstring m_pdfPath;
    int m_pageIndex;
    int m_nResultAction;
    bool m_setupVisible;

    SGridPrintPreviewPane *m_pPane;
    SComboBox *m_pPaper;
    SComboBox *m_pOrientation;
    SComboBox *m_pPrinter;
    SEdit *m_pCopies;
    SEdit *m_pFrom;
    SEdit *m_pTo;
    SEdit *m_pScale;
    SEdit *m_pMarginLeft;
    SEdit *m_pMarginRight;
    SEdit *m_pMarginTop;
    SEdit *m_pMarginBottom;
    SEdit *m_pHeaderLeft;
    SEdit *m_pHeaderMiddle;
    SEdit *m_pHeaderRight;
    SEdit *m_pFooterLeft;
    SEdit *m_pFooterMiddle;
    SEdit *m_pFooterRight;
    SCheckBox *m_pRepeatRows;
    SCheckBox *m_pRepeatCols;
    SCheckBox *m_pSelectionOnly;
    SCheckBox *m_pFitWidth;
    SWindow *m_pPageLabel;
    SWindow *m_pStatus;
    SWindow *m_pSetupPanel;
    SWindow *m_pSetupButton;
};

SNSEND
