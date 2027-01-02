#include "SGridPrintDlg.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>

SNSBEGIN

namespace
{
    // Embedded dialog XML: the control ships its own print UI, so host apps
    // do not have to register any extra XML resources.
    const wchar_t *kGridPrintDlgXml =
        L"<SOUI name=\"gridPrintDlg\" title=\"Print Preview - SGridCtrl\" width=\"900\" height=\"660\""
        L" margin=\"4,4,4,4\" resizable=\"1\" wndType=\"normal\" colorBkgnd=\"#F0F0F0\" colorText=\"#202020\">"
        L"<style>"
        L"<class name=\"gp_btn\" skin=\"_skin.sys.btn.normal\" font=\"face:Arial,size:10\" colorText=\"#000000\" textMode=\"0x25\" cursor=\"hand\" margin-x=\"0\"/>"
        L"<class name=\"gp_edit\" colorBkgnd=\"#FFFFFF\" colorBorder=\"#A0A0A0\" font=\"face:Arial,size:10\"/>"
        L"<class name=\"gp_label\" colorText=\"#202020\" font=\"face:Arial,size:10\"/>"
        L"<class name=\"gp_caption\" colorBkgnd=\"#E6EAF0\" colorText=\"#1B2430\" font=\"face:Arial,size:11,bold:1\"/>"
        L"</style>"
        L"<root skin=\"_skin.sys.wnd.bkgnd\" layout=\"vbox\" padding=\"8,8,8,8\" interval=\"6\">"
        L"  <caption name=\"dlg_caption\" class=\"gp_caption\" size=\"-2,32\" layout=\"hbox\" gravity=\"center\" padding=\"10,0,6,0\" interval=\"6\" colorBorder=\"#C4CAD2\">"
        L"    <text name=\"dlg_title\" class=\"gp_caption\" size=\"-1,-1\" text=\"Print Preview - SGridCtrl\" msgTransparent=\"1\"/>"
        L"    <window size=\"0,0\" weight=\"1\" msgTransparent=\"1\"/>"
        L"    <imgbtn name=\"btn_close\" size=\"24,24\" skin=\"_skin.sys.btn.close\" tip=\"Close\" animate=\"1\"/>"
        L"  </caption>"
        L"  <window size=\"-2,-1\" layout=\"hbox\" gravity=\"center\" interval=\"6\">"
        L"    <button class=\"gp_btn\" name=\"btn_prev\" size=\"70,26\" text=\"&lt; Prev\"/>"
        L"    <text name=\"lbl_page\" class=\"gp_label\" size=\"100,-1\" align=\"center\"/>"
        L"    <button class=\"gp_btn\" name=\"btn_next\" size=\"70,26\" text=\"Next &gt;\"/>"
        L"    <window size=\"0,0\" weight=\"1\"/>"
        L"    <text class=\"gp_label\" size=\"-1,-1\" text=\"Copies:\"/>"
        L"    <edit class=\"gp_edit\" name=\"edt_copies\" size=\"48,24\"/>"
        L"    <text class=\"gp_label\" size=\"-1,-1\" text=\"Pages:\"/>"
        L"    <edit class=\"gp_edit\" name=\"edt_from\" size=\"42,24\"/>"
        L"    <text class=\"gp_label\" size=\"-1,-1\" text=\"-\"/>"
        L"    <edit class=\"gp_edit\" name=\"edt_to\" size=\"42,24\"/>"
        L"    <button class=\"gp_btn\" name=\"btn_setup\" size=\"90,26\" text=\"Page Setup\"/>"
        L"  </window>"
        L"  <gridprintpreviewpane name=\"pane_preview\" size=\"-2,0\" weight=\"1\" colorBkgnd=\"#7A7E84\"/>"
        L"  <window name=\"pnl_setup\" show=\"0\" size=\"-2,-1\" layout=\"vbox\" padding=\"8,8,8,8\" interval=\"4\" colorBkgnd=\"#FAFAFA\" colorBorder=\"#CCCCCC\">"
        L"    <window size=\"-2,-1\" layout=\"hbox\" gravity=\"center\" interval=\"6\">"
        L"      <text class=\"gp_label\" size=\"50,-1\" text=\"Paper:\"/>"
        L"      <combobox class=\"gp_edit\" name=\"cbx_paper\" size=\"130,24\" dropDown=\"1\" btnSkin=\"_skin.sys.dropbtn\"/>"
        L"      <text class=\"gp_label\" size=\"75,-1\" text=\"Orientation:\"/>"
        L"      <combobox class=\"gp_edit\" name=\"cbx_orient\" size=\"110,24\" dropDown=\"1\" btnSkin=\"_skin.sys.dropbtn\"/>"
        L"      <text class=\"gp_label\" size=\"50,-1\" text=\"Printer:\"/>"
        L"      <combobox class=\"gp_edit\" name=\"cbx_printer\" size=\"180,24\" dropDown=\"1\" btnSkin=\"_skin.sys.dropbtn\"/>"
        L"      <window size=\"0,0\" weight=\"1\"/>"
        L"      <text class=\"gp_label\" size=\"55,-1\" text=\"Scale %:\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_scale\" size=\"46,24\"/>"
        L"    </window>"
        L"    <window size=\"-2,-1\" layout=\"hbox\" gravity=\"center\" interval=\"6\">"
        L"      <text class=\"gp_label\" size=\"110,-1\" text=\"Margins (mm) L/R/T/B:\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_ml\" size=\"40,24\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_mr\" size=\"40,24\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_mt\" size=\"40,24\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_mb\" size=\"40,24\"/>"
        L"      <window size=\"0,0\" weight=\"1\"/>"
        L"      <check skin=\"_skin.sys.checkbox\" name=\"chk_fit\" size=\"110,24\" text=\"Fit width\"/>"
        L"      <check skin=\"_skin.sys.checkbox\" name=\"chk_rows\" size=\"130,24\" text=\"Repeat fixed rows\"/>"
        L"      <check skin=\"_skin.sys.checkbox\" name=\"chk_cols\" size=\"130,24\" text=\"Repeat fixed cols\"/>"
        L"      <check skin=\"_skin.sys.checkbox\" name=\"chk_sel\" size=\"100,24\" text=\"Selection only\"/>"
        L"    </window>"
        L"    <window size=\"-2,-1\" layout=\"hbox\" gravity=\"center\" interval=\"4\">"
        L"      <text class=\"gp_label\" size=\"45,-1\" text=\"Header:\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_hl\" size=\"0,24\" weight=\"1\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_hm\" size=\"0,24\" weight=\"1\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_hr\" size=\"0,24\" weight=\"1\"/>"
        L"    </window>"
        L"    <window size=\"-2,-1\" layout=\"hbox\" gravity=\"center\" interval=\"4\">"
        L"      <text class=\"gp_label\" size=\"45,-1\" text=\"Footer:\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_fl\" size=\"0,24\" weight=\"1\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_fm\" size=\"0,24\" weight=\"1\"/>"
        L"      <edit class=\"gp_edit\" name=\"edt_fr\" size=\"0,24\" weight=\"1\"/>"
        L"    </window>"
        L"    <window size=\"-2,-1\" layout=\"hbox\" gravity=\"center\" interval=\"6\">"
        L"      <window size=\"0,0\" weight=\"1\"/>"
        L"      <button class=\"gp_btn\" name=\"btn_apply\" size=\"90,26\" text=\"Apply\"/>"
        L"    </window>"
        L"  </window>"
        L"  <text name=\"txt_status\" class=\"gp_label\" size=\"-2,-1\"/>"
        L"  <window size=\"-2,-1\" layout=\"hbox\" gravity=\"center\" interval=\"8\">"
        L"    <window size=\"0,0\" weight=\"1\"/>"
        L"    <button class=\"gp_btn\" name=\"btn_save_pdf\" size=\"110,28\" text=\"Save as PDF\"/>"
        L"    <button class=\"gp_btn\" name=\"btn_cancel\" size=\"80,28\" text=\"Cancel\"/>"
        L"    <button class=\"gp_btn\" name=\"btn_print\" size=\"90,28\" text=\"Print\"/>"
        L"  </window>"
        L"</root>"
        L"</SOUI>";

    int parseIntEdit(SEdit *pEdit, int *pOut)
    {
        if (!pEdit || !pOut)
            return 0;
        const SStringT text = pEdit->GetWindowText();
#ifdef _UNICODE
        const SStringW value = text;
#else
        const SStringW value = gridPrintUtf8ToWide(
            SStringA((const char *)text));
#endif
        const int valueLen = value.GetLength();
        int i = 0;
        while (i < valueLen &&
               (value.GetAt(i) == L' ' || value.GetAt(i) == L'\t'))
            ++i;
        if (i >= valueLen || valueLen - i > 8)
            return 0;
        bool negative = false;
        if (value.GetAt(i) == L'-')
        {
            negative = true;
            ++i;
        }
        int result = 0;
        for (; i < valueLen; ++i)
        {
            const wchar_t ch = value.GetAt(i);
            if (ch < L'0' || ch > L'9')
                return 0;
            result = result * 10 + (ch - L'0');
        }
        *pOut = negative ? -result : result;
        return 1;
    }

    SStringW editToWide(SEdit *pEdit)
    {
        if (!pEdit)
            return SStringW();
        const SStringT text = pEdit->GetWindowText();
#ifdef _UNICODE
        return text;
#else
        return gridPrintUtf8ToWide(SStringA((const char *)text));
#endif
    }

    void setEditText(SEdit *pEdit, const SStringW &text)
    {
        if (pEdit)
            pEdit->SetWindowText(S_CW2T(text));
    }

    void setEditInt(SEdit *pEdit, int value)
    {
        const SStringW text = SStringW().Format(L"%d", value);
        setEditText(pEdit, text);
    }

    SStringW comboText(SComboBox *pCombo, int index)
    {
        if (!pCombo)
            return SStringW();
        const SStringT text = pCombo->GetLBText(index);
#ifdef _UNICODE
        return text;
#else
        return gridPrintUtf8ToWide(SStringA((const char *)text));
#endif
    }
}

// ---- SGridPrintPreviewPane ----------------------------------------------

SGridPrintPreviewPane::SGridPrintPreviewPane()
    : m_pGrid(NULL)
    , m_hasLayout(false)
    , m_pageIndex(0)
    , m_pBitmap(NULL)
    , m_bmpPage(-1)
    , m_bmpDpi(0)
    , m_bmpWidth(0)
    , m_bmpHeight(0)
    , m_bmpReady(false)
{
}

SGridPrintPreviewPane::~SGridPrintPreviewPane()
{
    if (m_pBitmap)
        m_pBitmap->Release();
    m_pBitmap = NULL;
}

void SGridPrintPreviewPane::SetLayout(IGridCtrl *pGrid,
                                      const SGridPrintLayout &layout,
                                      int pageIndex)
{
    m_pGrid = pGrid;
    m_layout = layout;
    m_hasLayout = true;
    m_pageIndex = pageIndex;
    m_bmpReady = false;
    Invalidate();
}

void SGridPrintPreviewPane::OnSize(UINT nType, CSize size)
{
    (void)nType;
    (void)size;
    Invalidate();
}

bool SGridPrintPreviewPane::EnsureBitmap(int dpi)
{
    if (!m_pGrid || !m_hasLayout || m_layout.pages.empty())
        return false;
    if (m_pageIndex < 0 || m_pageIndex >= (int)m_layout.pages.size())
        return false;
    if (m_bmpReady && m_pBitmap && m_bmpPage == m_pageIndex &&
        m_bmpDpi == dpi)
        return true;
    if (!SGridPrintRenderer::RenderPageBGRA(m_pGrid, m_layout, m_pageIndex, dpi,
                                            &m_bgra, &m_bmpWidth, &m_bmpHeight))
        return false;
    IBitmapS *pNew = NULL;
    if (!GETRENDERFACTORY->CreateBitmap(&pNew) || !pNew)
        return false;
    if (pNew->Init(m_bmpWidth, m_bmpHeight, &m_bgra[0]) != S_OK)
    {
        pNew->Release();
        return false;
    }
    if (m_pBitmap)
        m_pBitmap->Release();
    m_pBitmap = pNew;
    m_bmpPage = m_pageIndex;
    m_bmpDpi = dpi;
    m_bmpReady = true;
    return true;
}

void SGridPrintPreviewPane::OnPaint(IRenderTarget *pRT)
{
    if (!pRT)
        return;
    CRect rcClient;
    GetClientRect(&rcClient);
    if (rcClient.Width() <= 0 || rcClient.Height() <= 0)
        return;

    pRT->FillSolidRect(&rcClient, RGBA(122, 126, 132, 255));
    if (!m_hasLayout || m_layout.pages.empty())
        return;

    const int pageWTwips = m_layout.geometry.pageWidthTwips;
    const int pageHTwips = m_layout.geometry.pageHeightTwips;
    if (pageWTwips <= 0 || pageHTwips <= 0)
        return;

    const int scale = GetScale();
    int margin = MulDiv(16, scale > 0 ? scale : 100, 100);
    if (margin < 6)
        margin = 6;
    const int availW = rcClient.Width() - margin * 2;
    const int availH = rcClient.Height() - margin * 2;
    if (availW < 16 || availH < 16)
        return;

    int destW = availW;
    int destH = MulDiv(destW, pageHTwips, pageWTwips);
    if (destH > availH)
    {
        destH = availH;
        destW = MulDiv(destH, pageWTwips, pageHTwips);
    }
    if (destW < 1 || destH < 1)
        return;

    int dpi = MulDiv(destW, 1440, pageWTwips);
    if (dpi < 72)
        dpi = 72;
    if (dpi > 200)
        dpi = 200;
    if (!EnsureBitmap(dpi))
        return;

    const int left = rcClient.left + (rcClient.Width() - destW) / 2;
    const int top = rcClient.top + (rcClient.Height() - destH) / 2;
    CRect rcShadow(left + 3, top + 3, left + destW + 3, top + destH + 3);
    pRT->FillSolidRect(&rcShadow, RGBA(70, 72, 76, 255));
    CRect rcDest(left, top, left + destW, top + destH);
    pRT->FillSolidRect(&rcDest, RGBA(255, 255, 255, 255));
    if (m_pBitmap)
    {
        CRect rcSrc(0, 0, m_bmpWidth, m_bmpHeight);
        pRT->DrawBitmapEx(&rcDest, m_pBitmap, &rcSrc, EM_STRETCH);
    }
    const COLORREF crBorder = RGBA(90, 93, 98, 255);
    CRect rcLineTop(left, top, left + destW, top + 1);
    CRect rcLineBottom(left, top + destH - 1, left + destW, top + destH);
    CRect rcLineLeft(left, top, left + 1, top + destH);
    CRect rcLineRight(left + destW - 1, top, left + destW, top + destH);
    pRT->FillSolidRect(&rcLineTop, crBorder);
    pRT->FillSolidRect(&rcLineBottom, crBorder);
    pRT->FillSolidRect(&rcLineLeft, crBorder);
    pRT->FillSolidRect(&rcLineRight, crBorder);
}

// ---- SGridPrintDlg -------------------------------------------------------

SGridPrintDlg::SGridPrintDlg(IGridCtrl *pGrid,
                             const SGridPrintSettings &settings,
                             const SStringW &documentTitle)
    : SHostDialog()
    , m_pGrid(pGrid)
    , m_settings(settings)
    , m_pageIndex(0)
    , m_nResultAction(0)
    , m_setupVisible(false)
    , m_pPane(NULL)
    , m_pPaper(NULL)
    , m_pOrientation(NULL)
    , m_pPrinter(NULL)
    , m_pCopies(NULL)
    , m_pFrom(NULL)
    , m_pTo(NULL)
    , m_pScale(NULL)
    , m_pMarginLeft(NULL)
    , m_pMarginRight(NULL)
    , m_pMarginTop(NULL)
    , m_pMarginBottom(NULL)
    , m_pHeaderLeft(NULL)
    , m_pHeaderMiddle(NULL)
    , m_pHeaderRight(NULL)
    , m_pFooterLeft(NULL)
    , m_pFooterMiddle(NULL)
    , m_pFooterRight(NULL)
    , m_pRepeatRows(NULL)
    , m_pRepeatCols(NULL)
    , m_pSelectionOnly(NULL)
    , m_pFitWidth(NULL)
    , m_pPageLabel(NULL)
    , m_pStatus(NULL)
    , m_pSetupPanel(NULL)
    , m_pSetupButton(NULL)
{
    gridPrintSettingsNormalize(&m_settings);
    m_ctx.title = documentTitle.IsEmpty() ? m_settings.documentTitle : documentTitle;
    gridPrintFillDateTime(&m_ctx, time(NULL));
    // Self-register the preview pane class so host apps need no extra setup.
    SApplication::getSingleton().RegisterWindowClass<SGridPrintPreviewPane>();
}

SGridPrintDlg::~SGridPrintDlg()
{
}

BOOL SGridPrintDlg::OnLoadLayoutFromResourceID(SXmlDoc &xmlDoc)
{
    return xmlDoc.LoadString(kGridPrintDlgXml, 0);
}

BOOL SGridPrintDlg::OnInitDialog(HWND hWnd, LPARAM lParam)
{
    (void)hWnd;
    (void)lParam;

    m_pPane = FindChildByName2<SGridPrintPreviewPane>(L"pane_preview");
    m_pPaper = FindChildByName2<SComboBox>(L"cbx_paper");
    m_pOrientation = FindChildByName2<SComboBox>(L"cbx_orient");
    m_pPrinter = FindChildByName2<SComboBox>(L"cbx_printer");
    m_pCopies = FindChildByName2<SEdit>(L"edt_copies");
    m_pFrom = FindChildByName2<SEdit>(L"edt_from");
    m_pTo = FindChildByName2<SEdit>(L"edt_to");
    m_pScale = FindChildByName2<SEdit>(L"edt_scale");
    m_pMarginLeft = FindChildByName2<SEdit>(L"edt_ml");
    m_pMarginRight = FindChildByName2<SEdit>(L"edt_mr");
    m_pMarginTop = FindChildByName2<SEdit>(L"edt_mt");
    m_pMarginBottom = FindChildByName2<SEdit>(L"edt_mb");
    m_pHeaderLeft = FindChildByName2<SEdit>(L"edt_hl");
    m_pHeaderMiddle = FindChildByName2<SEdit>(L"edt_hm");
    m_pHeaderRight = FindChildByName2<SEdit>(L"edt_hr");
    m_pFooterLeft = FindChildByName2<SEdit>(L"edt_fl");
    m_pFooterMiddle = FindChildByName2<SEdit>(L"edt_fm");
    m_pFooterRight = FindChildByName2<SEdit>(L"edt_fr");
    m_pRepeatRows = FindChildByName2<SCheckBox>(L"chk_rows");
    m_pRepeatCols = FindChildByName2<SCheckBox>(L"chk_cols");
    m_pSelectionOnly = FindChildByName2<SCheckBox>(L"chk_sel");
    m_pFitWidth = FindChildByName2<SCheckBox>(L"chk_fit");
    m_pPageLabel = FindChildByName2<SWindow>(L"lbl_page");
    m_pStatus = FindChildByName2<SWindow>(L"txt_status");
    m_pSetupPanel = FindChildByName2<SWindow>(L"pnl_setup");
    m_pSetupButton = FindChildByName2<SWindow>(L"btn_setup");

    if (m_pPaper)
    {
        for (int i = 0; i < gridPrintPaperSizeCount(); ++i)
        {
            const SStringW name =
                gridPrintUtf8ToWide(SStringA(gridPrintPaperSizeInfo(i)->name));
            m_pPaper->InsertItem(i, S_CW2T(name), 0, 0);
        }
    }
    if (m_pOrientation)
    {
        m_pOrientation->InsertItem(0, S_CW2T(L"Portrait"), 0, 0);
        m_pOrientation->InsertItem(1, S_CW2T(L"Landscape"), 0, 0);
    }
    if (m_pPrinter)
    {
        m_pPrinter->InsertItem(0, S_CW2T(L"Print to file (PDF)"), 0, 0);
        SGridPrintPrinterList printers;
        if (gridPrintListPrinters(&printers))
        {
            for (size_t i = 0; i < printers.printers.size(); ++i)
            {
                const SStringW name =
                    gridPrintUtf8ToWide(printers.printers[i]);
                m_pPrinter->InsertItem((int)(i + 1),
                                       S_CW2T(name), 0, 0);
            }
        }
    }

    ApplySettingsToControls();
    RebuildLayout();
    return TRUE;
}

void SGridPrintDlg::ApplySettingsToControls()
{
    if (m_pPaper)
        m_pPaper->SetCurSel(m_settings.paperSize);
    if (m_pOrientation)
        m_pOrientation->SetCurSel(m_settings.orientation);
    if (m_pPrinter)
    {
        int sel = 0;
        if (!gridPrintIsPdfDestination(m_settings) &&
            !m_settings.printerName.IsEmpty())
        {
            for (int i = 1; i < m_pPrinter->GetCount(); ++i)
            {
                if (comboText(m_pPrinter, i) == m_settings.printerName)
                {
                    sel = i;
                    break;
                }
            }
        }
        m_pPrinter->SetCurSel(sel);
    }
    setEditInt(m_pCopies, m_settings.copies);
    setEditInt(m_pFrom, m_settings.pageFrom);
    setEditInt(m_pTo, m_settings.pageTo);
    setEditInt(m_pScale, m_settings.scalePercent);
    setEditInt(m_pMarginLeft, m_settings.margins.leftMm);
    setEditInt(m_pMarginRight, m_settings.margins.rightMm);
    setEditInt(m_pMarginTop, m_settings.margins.topMm);
    setEditInt(m_pMarginBottom, m_settings.margins.bottomMm);
    setEditText(m_pHeaderLeft, m_settings.headerLeft);
    setEditText(m_pHeaderMiddle, m_settings.headerMiddle);
    setEditText(m_pHeaderRight, m_settings.headerRight);
    setEditText(m_pFooterLeft, m_settings.footerLeft);
    setEditText(m_pFooterMiddle, m_settings.footerMiddle);
    setEditText(m_pFooterRight, m_settings.footerRight);
    if (m_pRepeatRows) m_pRepeatRows->SetCheck(m_settings.repeatFixedRows);
    if (m_pRepeatCols) m_pRepeatCols->SetCheck(m_settings.repeatFixedCols);
    if (m_pSelectionOnly) m_pSelectionOnly->SetCheck(m_settings.printSelection);
    if (m_pFitWidth) m_pFitWidth->SetCheck(m_settings.fitToPageWidth);
}

void SGridPrintDlg::ReadSettingsFromControls()
{
    if (m_pPaper && m_pPaper->GetCurSel() >= 0)
        m_settings.paperSize = m_pPaper->GetCurSel();
    if (m_pOrientation && m_pOrientation->GetCurSel() >= 0)
        m_settings.orientation = m_pOrientation->GetCurSel();
    if (m_pPrinter)
    {
        const int sel = m_pPrinter->GetCurSel();
        m_settings.printerName = (sel == 0)
                                     ? SStringW(gridPrintPdfDestinationToken())
                                     : comboText(m_pPrinter, sel);
    }
    int v = 0;
    if (parseIntEdit(m_pCopies, &v)) m_settings.copies = v;
    if (parseIntEdit(m_pFrom, &v)) m_settings.pageFrom = v;
    else m_settings.pageFrom = 0;
    if (parseIntEdit(m_pTo, &v)) m_settings.pageTo = v;
    else m_settings.pageTo = 0;
    if (parseIntEdit(m_pScale, &v)) m_settings.scalePercent = v;
    if (parseIntEdit(m_pMarginLeft, &v)) m_settings.margins.leftMm = v;
    if (parseIntEdit(m_pMarginRight, &v)) m_settings.margins.rightMm = v;
    if (parseIntEdit(m_pMarginTop, &v)) m_settings.margins.topMm = v;
    if (parseIntEdit(m_pMarginBottom, &v)) m_settings.margins.bottomMm = v;
    m_settings.headerLeft = editToWide(m_pHeaderLeft);
    m_settings.headerMiddle = editToWide(m_pHeaderMiddle);
    m_settings.headerRight = editToWide(m_pHeaderRight);
    m_settings.footerLeft = editToWide(m_pFooterLeft);
    m_settings.footerMiddle = editToWide(m_pFooterMiddle);
    m_settings.footerRight = editToWide(m_pFooterRight);
    if (m_pRepeatRows) m_settings.repeatFixedRows = m_pRepeatRows->IsChecked();
    if (m_pRepeatCols) m_settings.repeatFixedCols = m_pRepeatCols->IsChecked();
    if (m_pSelectionOnly) m_settings.printSelection = m_pSelectionOnly->IsChecked();
    if (m_pFitWidth) m_settings.fitToPageWidth = m_pFitWidth->IsChecked();
    gridPrintSettingsNormalize(&m_settings);
}

void SGridPrintDlg::RebuildLayout()
{
    m_layout.pages.clear();
    if (m_pGrid)
        gridPrintBuildLayoutFromCtrl(m_pGrid, m_settings, m_ctx, 96, &m_layout);
    if (m_pageIndex >= (int)m_layout.pages.size())
        m_pageIndex = (int)m_layout.pages.size() - 1;
    if (m_pageIndex < 0)
        m_pageIndex = 0;
    if (m_pPane)
        m_pPane->SetLayout(m_pGrid, m_layout, m_pageIndex);
    UpdateControls();
}

void SGridPrintDlg::UpdateControls()
{
    const int total = (int)m_layout.pages.size();
    if (m_pPageLabel)
    {
        SStringW pageText;
        if (total > 0)
            pageText = SStringW().Format(L"Page %d / %d",
                                         m_pageIndex + 1, total);
        else
            pageText = L"Page 0 / 0";
        m_pPageLabel->SetWindowText(S_CW2T(pageText));
    }
    if (m_pStatus)
    {
        const int selected =
            gridPrintSelectedPageCount(m_settings, total);
        const SStringW statusText = SStringW().Format(
            L"%d page(s) selected to print, %d copy/copies",
            selected, m_settings.copies);
        m_pStatus->SetWindowText(S_CW2T(statusText));
    }
}

void SGridPrintDlg::ShowStatus(const SStringW &text)
{
    if (m_pStatus)
        m_pStatus->SetWindowText(S_CW2T(text));
}

void SGridPrintDlg::OnClose()
{
    EndDialog(IDCANCEL);
}

void SGridPrintDlg::OnBtnCancel()
{
    EndDialog(IDCANCEL);
}

void SGridPrintDlg::OnBtnPrint()
{
    ReadSettingsFromControls();
    UpdateControls();
    m_nResultAction = 1;
    EndDialog(IDOK);
}

void SGridPrintDlg::OnBtnSavePdf()
{
    ReadSettingsFromControls();
    UpdateControls();
    const SStringT suggestedPath =
        gridPrintSuggestedPdfPath(_T(""), m_ctx.title);
    SStringT path;
    if (!gridPrintChoosePdfPath(suggestedPath, &path))
        return; // cancelled: keep the preview dialog open

    m_pdfPath = path;
    SGridPrintJobResult result;
    const bool ok = gridPrintExecuteToPdf(
        m_pGrid, m_settings, m_ctx, 96, path, &result);
    if (ok)
    {
        const SStringW pathW = S_CT2W(path);
        const SStringW statusText = SStringW().Format(
            L"PDF saved (%d page(s)): %s", result.printedPages,
            pathW.c_str());
        ShowStatus(statusText);
    }
    else
    {
        ShowStatus(SStringW(L"Failed to save PDF: ") + S_CT2W(path));
    }
    // Export is handled here, so the host must not run the job a second time.
    m_nResultAction = 0;
}

void SGridPrintDlg::OnBtnSetup()
{
    ReadSettingsFromControls();
    m_setupVisible = !m_setupVisible;
    if (m_pSetupPanel)
        m_pSetupPanel->SetVisible(m_setupVisible);
    if (m_pSetupButton)
        m_pSetupButton->SetWindowText(
            S_CW2T(m_setupVisible ? L"Hide Setup" : L"Page Setup"));
}

void SGridPrintDlg::OnBtnApply()
{
    ReadSettingsFromControls();
    RebuildLayout();
}

void SGridPrintDlg::OnBtnPrev()
{
    if (m_pageIndex > 0)
    {
        --m_pageIndex;
        if (m_pPane)
            m_pPane->SetLayout(m_pGrid, m_layout, m_pageIndex);
        UpdateControls();
    }
}

void SGridPrintDlg::OnBtnNext()
{
    if (m_pageIndex + 1 < (int)m_layout.pages.size())
    {
        ++m_pageIndex;
        if (m_pPane)
            m_pPane->SetLayout(m_pGrid, m_layout, m_pageIndex);
        UpdateControls();
    }
}

SNSEND
