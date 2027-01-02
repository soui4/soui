#pragma once

// Cross-platform print support for SGridCtrl, modelled on notepadx's print
// pipeline (PrintCore / PrintRenderer / PrintJob / PrintPreviewDlg):
//   - pure C++03 settings, template expansion, 2D grid pagination and
//     RunLength PDF writer (no platform headers);
//   - WYSIWYG page rendering through SOUI's IRenderTarget (real GDI / Skia /
//     D2D, so fixed rows, merged cells, cell colors and fonts are preserved);
//   - PDF export and printer submission (Win32 GDI DC on Windows, lp on POSIX).
//
// All declarations are C++03 and UTF-8 + BOM.

#include <souistd.h>

#include <ctime>
#include <string>
#include <vector>

#include "SGridCtrl-i.h"

SNSBEGIN

// ---- Paper and settings --------------------------------------------------

enum SGridPrintPaperSize
{
    kGridPaperA4 = 0,
    kGridPaperLetter,
    kGridPaperLegal,
    kGridPaperA5,
    kGridPaperA3,
    kGridPaperTabloid
};

struct SGridPrintPaperInfo
{
    const char *name;
    int widthMm;
    int heightMm;
};

const SGridPrintPaperInfo *gridPrintPaperSizeInfo(int paperSize);
int gridPrintPaperSizeCount();

enum SGridPrintOrientation
{
    kGridPortrait = 0,
    kGridLandscape = 1
};

struct SGridPrintMargins
{
    int leftMm;
    int rightMm;
    int topMm;
    int bottomMm;

    SGridPrintMargins() : leftMm(12), rightMm(12), topMm(15), bottomMm(15) {}
};

struct SGridPrintSettings
{
    int paperSize;
    int orientation;                 // SGridPrintOrientation
    SGridPrintMargins margins;       // millimeters

    std::wstring headerLeft;
    std::wstring headerMiddle;
    std::wstring headerRight;
    std::wstring footerLeft;
    std::wstring footerMiddle;
    std::wstring footerRight;
    std::wstring headerFontName;
    std::wstring footerFontName;
    int headerFontSize;              // points
    int footerFontSize;              // points

    BOOL repeatFixedRows;            // repeat fixed rows on every page
    BOOL repeatFixedCols;            // repeat fixed columns on every page
    BOOL printSelection;             // print selection only
    BOOL hasSelection;
    SCELLRANGE selection;            // valid when printSelection && hasSelection
    BOOL fitToPageWidth;             // shrink column widths to fit one page wide
    int scalePercent;                // 50..200

    int copies;                      // 1..99
    int pageFrom;                    // 1-based, 0 = all pages
    int pageTo;                      // 1-based, 0 = all pages
    std::wstring printerName;        // empty = default printer; PDF token = save PDF
    std::wstring documentTitle;      // used for $(TITLE) and the print job title

    SGridPrintSettings()
        : paperSize(kGridPaperA4)
        , orientation(kGridPortrait)
        , headerFontSize(8)
        , footerFontSize(8)
        , repeatFixedRows(TRUE)
        , repeatFixedCols(TRUE)
        , printSelection(FALSE)
        , hasSelection(FALSE)
        , fitToPageWidth(TRUE)
        , scalePercent(100)
        , copies(1)
        , pageFrom(0)
        , pageTo(0)
    {
        selection.minRow = 0;
        selection.minCol = 0;
        selection.maxRow = -1;
        selection.maxCol = -1;
    }
};

SGridPrintSettings gridPrintSettingsDefaults();
void gridPrintSettingsNormalize(SGridPrintSettings *pSettings);

// ---- Header / footer templates ------------------------------------------

struct SGridPrintTemplateContext
{
    std::wstring title;
    std::wstring shortDate;
    std::wstring longDate;
    std::wstring timeText;
    int page;                        // 1-based
    int pageCount;
    int rowCount;
    int colCount;

    SGridPrintTemplateContext()
        : page(1), pageCount(1), rowCount(0), colCount(0) {}
};

void gridPrintFillDateTime(SGridPrintTemplateContext *pCtx, time_t now);
std::wstring gridPrintExpandTemplate(const std::wstring &tmpl,
                                     const SGridPrintTemplateContext &ctx);

// ---- 2D pagination -------------------------------------------------------

struct SGridPrintPage
{
    int index;                       // 0-based layout page index
    int rowStart, rowEnd;            // inclusive data row range (fixed rows excluded)
    int colStart, colEnd;            // inclusive data column range (fixed cols excluded)
    BOOL repeatFixedRows;
    BOOL repeatFixedCols;
    std::wstring headerLeft;
    std::wstring headerMiddle;
    std::wstring headerRight;
    std::wstring footerLeft;
    std::wstring footerMiddle;
    std::wstring footerRight;

    SGridPrintPage()
        : index(0), rowStart(0), rowEnd(-1), colStart(0), colEnd(-1),
          repeatFixedRows(TRUE), repeatFixedCols(TRUE) {}
};

struct SGridPrintGeometry
{
    int pageWidthTwips;
    int pageHeightTwips;
    int bodyLeft;                    // twips
    int bodyTop;
    int bodyRight;
    int bodyBottom;
    int headerTopTwips;
    int footerTopTwips;
    int headerLineHeightTwips;
    int footerLineHeightTwips;
    double scaleX;                   // applied to column widths
    double scaleY;                   // applied to row heights

    SGridPrintGeometry()
        : pageWidthTwips(0), pageHeightTwips(0), bodyLeft(0), bodyTop(0),
          bodyRight(0), bodyBottom(0), headerTopTwips(0), footerTopTwips(0),
          headerLineHeightTwips(0), footerLineHeightTwips(0),
          scaleX(1.0), scaleY(1.0) {}
};

struct SGridPrintLayout
{
    SGridPrintSettings settings;
    SGridPrintGeometry geometry;
    int totalRows;
    int totalCols;
    int fixedRows;
    int fixedCols;
    std::vector<SGridPrintPage> pages;

    SGridPrintLayout()
        : totalRows(0), totalCols(0), fixedRows(0), fixedCols(0) {}
};

int gridPrintMmToTwips(int mm);
void gridPrintPageSizeTwips(const SGridPrintSettings &settings,
                            int *pWidthTwips, int *pHeightTwips);
int gridPrintTwipsToPx(int twips, int dpi);

// Builds the complete paged layout from row/column sizes in pixels at `dpi`.
// rowHeightsPx and colWidthsPx must have totalRows / totalCols entries.
bool gridPrintBuildLayout(const std::vector<int> &rowHeightsPx,
                          const std::vector<int> &colWidthsPx,
                          int fixedRows, int fixedCols,
                          const SGridPrintSettings &settings,
                          SGridPrintTemplateContext ctx,
                          int dpi,
                          SGridPrintLayout *pOut);

bool gridPrintPageSelected(const SGridPrintSettings &settings, int pageNumber1Based);
int gridPrintSelectedPageCount(const SGridPrintSettings &settings, int totalPages);
int gridPrintSelectedPageIndex(const SGridPrintSettings &settings, int totalPages,
                               int selectedIndex);

// ---- RunLengthDecode PDF writer -----------------------------------------

void gridPrintRunLengthEncode(const unsigned char *data, size_t size,
                              std::vector<unsigned char> *pOut);
bool gridPrintRunLengthDecode(const unsigned char *data, size_t size,
                              std::vector<unsigned char> *pOut);

class SGridPdfWriter
{
public:
    SGridPdfWriter();

    // rgbData: width*height*3 bytes, top-down, packed RGB.
    bool AddPage(int imageWidth, int imageHeight,
                 const unsigned char *rgbData, size_t rgbSize,
                 int pageWidthTwips, int pageHeightTwips);
    bool Save(const std::string &pathUtf8) const;

    int PageCount() const { return (int)m_pages.size(); }
    const std::vector<unsigned char> &EncodedImage(size_t index) const
    {
        static const std::vector<unsigned char> empty;
        return index < m_pages.size() ? m_pages[index].encoded : empty;
    }
    int ImageWidth(size_t index) const
    {
        return index < m_pages.size() ? m_pages[index].width : 0;
    }
    int ImageHeight(size_t index) const
    {
        return index < m_pages.size() ? m_pages[index].height : 0;
    }
    int PageWidthTwips(size_t index) const
    {
        return index < m_pages.size() ? m_pages[index].pageWidthTwips : 0;
    }
    int PageHeightTwips(size_t index) const
    {
        return index < m_pages.size() ? m_pages[index].pageHeightTwips : 0;
    }

private:
    struct Page
    {
        int width;
        int height;
        int pageWidthTwips;
        int pageHeightTwips;
        std::vector<unsigned char> encoded;

        Page() : width(0), height(0), pageWidthTwips(0), pageHeightTwips(0) {}
    };
    std::vector<Page> m_pages;
};

// ---- Printer discovery and job plan --------------------------------------

struct SGridPrintPrinterList
{
    std::string defaultPrinter;
    std::vector<std::string> printers;
};

void gridPrintParseLpstat(const std::string &printerOutput,
                          const std::string &defaultOutput,
                          SGridPrintPrinterList *pOut);
bool gridPrintListPrinters(SGridPrintPrinterList *pOut);
void gridPrintBuildLpArgs(const SGridPrintSettings &settings,
                          const std::string &pdfPathUtf8,
                          const std::string &documentTitleUtf8,
                          std::vector<std::string> *pArgs);
const wchar_t *gridPrintPdfDestinationToken();
bool gridPrintIsPdfDestination(const SGridPrintSettings &settings);
std::wstring gridPrintSuggestedPdfPath(const std::wstring &documentPath,
                                       const std::wstring &documentTitle);
// Shows a native "Save as PDF" dialog initialized with suggestedPath.
// Returns true when a destination was chosen (written to *pOut); returns false
// on cancel. Platforms without a native dialog simply return suggestedPath.
bool gridPrintChoosePdfPath(const std::wstring &suggestedPath,
                            std::wstring *pOut);
std::string gridPrintWideToUtf8(const std::wstring &text);
std::wstring gridPrintUtf8ToWide(const std::string &text);

// ---- Rendering and print jobs --------------------------------------------

struct SGridPrintJobResult
{
    bool ok;
    int totalPages;
    int printedPages;

    SGridPrintJobResult() : ok(false), totalPages(0), printedPages(0) {}
};

bool gridPrintBuildLayoutFromCtrl(IGridCtrl *pGrid,
                                  const SGridPrintSettings &settings,
                                  SGridPrintTemplateContext ctx,
                                  int dpi,
                                  SGridPrintLayout *pOut);

class SGridPrintRenderer
{
public:
    // Renders one layout page into a top-down 32bpp BGRA buffer (alpha 0xFF).
    static bool RenderPageBGRA(IGridCtrl *pGrid,
                               const SGridPrintLayout &layout, int pageIndex,
                               int dpi,
                               std::vector<unsigned char> *pBgra,
                               int *pWidth, int *pHeight);
    // Same page as packed RGB for SGridPdfWriter.
    static bool RenderPageRGB(IGridCtrl *pGrid,
                              const SGridPrintLayout &layout, int pageIndex,
                              int dpi,
                              std::vector<unsigned char> *pRgb,
                              int *pWidth, int *pHeight);
};

bool gridPrintExecuteToPdf(IGridCtrl *pGrid,
                           const SGridPrintSettings &settings,
                           const SGridPrintTemplateContext &ctx,
                           int dpi,
                           const std::string &pdfPathUtf8,
                           SGridPrintJobResult *pResult);

#ifdef _WIN32
// Windows GDI printer output using the same WYSIWYG layout / rasterizer.
// When outputPathUtf8 is non-empty the job is submitted as print-to-file
// (DOCINFO.lpszOutput), which also drives "Microsoft Print to PDF".
bool gridPrintExecuteToPrinter(IGridCtrl *pGrid,
                               const SGridPrintSettings &settings,
                               const SGridPrintTemplateContext &ctx,
                               int dpi,
                               SGridPrintJobResult *pResult,
                               const std::string &outputPathUtf8 = std::string());
#else
// POSIX: builds the PDF and submits it through `lp`.
bool gridPrintExecuteToPrinter(IGridCtrl *pGrid,
                               const SGridPrintSettings &settings,
                               const SGridPrintTemplateContext &ctx,
                               int dpi,
                               SGridPrintJobResult *pResult);
#endif

SNSEND
