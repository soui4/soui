#include <gtest/gtest.h>

#include <cstdio>
#include <cstring>
#include <ctime>
#include <vector>

#include "gridctrl/SGridPrint.h"

using namespace SOUI;

namespace
{
    std::vector<int> makeVector(const int *values, int count)
    {
        return std::vector<int>(values, values + count);
    }

    bool readFileText(const SStringT &path, SStringA *pOut)
    {
        FILE *fp = _tfopen(path.c_str(), _T("rb"));
        if (!fp)
            return false;
        char buf[4096];
        pOut->Empty();
        size_t read = 0;
        while ((read = std::fread(buf, 1, sizeof(buf), fp)) > 0)
            pOut->AppendStr(buf, (int)read);
        std::fclose(fp);
        return true;
    }

    bool removeFile(const SStringT &path)
    {
		return DeleteFile(path);
    }

    bool containsBytes(const SStringA &data, const char *needle)
    {
        const int dataLen = data.GetLength();
        const int needleLen = (int)std::strlen(needle);
        if (needleLen <= 0)
            return true;
        const char *raw = data.c_str();
        for (int i = 0; i + needleLen <= dataLen; ++i)
        {
            if (std::memcmp(raw + i, needle, (size_t)needleLen) == 0)
                return true;
        }
        return false;
    }
}

TEST(GridPrintPaper, MmToTwipsAndOrientation)
{
    EXPECT_EQ(11906, gridPrintMmToTwips(210)); // A4 width
    EXPECT_EQ(16838, gridPrintMmToTwips(297)); // A4 height
    EXPECT_EQ(6, gridPrintPaperSizeCount());
    const SGridPrintPaperInfo *a4 = gridPrintPaperSizeInfo(kGridPaperA4);
    ASSERT_TRUE(a4 != NULL);
    EXPECT_STREQ("A4", a4->name);
    EXPECT_TRUE(gridPrintPaperSizeInfo(-1) == NULL);
    EXPECT_TRUE(gridPrintPaperSizeInfo(999) == NULL);

    SGridPrintSettings s = gridPrintSettingsDefaults();
    s.paperSize = kGridPaperA4;
    s.orientation = kGridPortrait;
    int w = 0, h = 0;
    gridPrintPageSizeTwips(s, &w, &h);
    EXPECT_EQ(11906, w);
    EXPECT_EQ(16838, h);
    s.orientation = kGridLandscape;
    gridPrintPageSizeTwips(s, &w, &h);
    EXPECT_EQ(16838, w);
    EXPECT_EQ(11906, h);
}

TEST(GridPrintSettings, DefaultsAndNormalize)
{
    const SGridPrintSettings defaults = gridPrintSettingsDefaults();
    EXPECT_EQ(kGridPaperA4, defaults.paperSize);
    EXPECT_EQ(kGridPortrait, defaults.orientation);
    EXPECT_TRUE(defaults.repeatFixedRows);
    EXPECT_TRUE(defaults.repeatFixedCols);
    EXPECT_TRUE(defaults.fitToPageWidth);
    EXPECT_EQ(1, defaults.copies);
    EXPECT_EQ(0, defaults.pageFrom);
    EXPECT_EQ(0, defaults.pageTo);

    SGridPrintSettings s = defaults;
    s.paperSize = 99;
    s.orientation = 42;
    s.scalePercent = 1000;
    s.copies = -3;
    s.margins.leftMm = 500;
    s.headerFontSize = 0;
    s.pageFrom = 8;
    s.pageTo = 3;
    s.headerFontName.Empty();
    gridPrintSettingsNormalize(&s);
    EXPECT_EQ(kGridPaperA4, s.paperSize);
    EXPECT_EQ(kGridPortrait, s.orientation);
    EXPECT_EQ(200, s.scalePercent);
    EXPECT_EQ(1, s.copies);
    EXPECT_EQ(100, s.margins.leftMm);
    EXPECT_EQ(4, s.headerFontSize);
    EXPECT_FALSE(s.headerFontName.IsEmpty());
    EXPECT_EQ(3, s.pageFrom);
    EXPECT_EQ(8, s.pageTo);
}

TEST(GridPrintTemplate, TokensAndDateTime)
{
    SGridPrintTemplateContext ctx;
    ctx.title = L"Sales";
    ctx.page = 2;
    ctx.pageCount = 7;
    ctx.rowCount = 120;
    ctx.colCount = 9;
    ctx.shortDate = L"2026-01-02";
    ctx.longDate = L"2026-01-02";
    ctx.timeText = L"09:30:00";

    const SStringW expanded = gridPrintExpandTemplate(
        L"$(TITLE)|$(FILE_NAME)|$(FULL_CURRENT_PATH)|$(PAGE)|$(NUMPAGES)|"
        L"$(ROWS)|$(COLS)|$(SHORT_DATE)|$(LONG_DATE)|$(TIME)|$(UNKNOWN)",
        ctx);
    EXPECT_STREQ(L"Sales|Sales|Sales|2|7|120|9|2026-01-02|2026-01-02|09:30:00|$(UNKNOWN)",
                 expanded.c_str());

    gridPrintFillDateTime(&ctx, 0);
    EXPECT_FALSE(ctx.shortDate.IsEmpty());
    EXPECT_FALSE(ctx.timeText.IsEmpty());
}

TEST(GridPrintLayout, SinglePageFitWidthAndHeaderFooter)
{
    const int rows[] = { 25, 25, 25 };
    const int cols[] = { 80, 80, 80, 80, 80, 80, 80, 80, 80, 80,
                         80, 80, 80, 80, 80, 80, 80, 80, 80, 80 };
    SGridPrintSettings s = gridPrintSettingsDefaults();
    s.fitToPageWidth = TRUE;
    s.headerLeft = L"$(TITLE)";
    s.footerMiddle = L"-$(CURRENT_PRINTING_PAGE)/$(NUMPAGES)-";
    s.documentTitle = L"Orders";
    SGridPrintTemplateContext ctx;
    ctx.title = s.documentTitle;

    SGridPrintLayout layout;
    ASSERT_TRUE(gridPrintBuildLayout(makeVector(rows, 3), makeVector(cols, 20),
                                     1, 1, s, ctx, 96, &layout));
    ASSERT_EQ(1, (int)layout.pages.size());
    EXPECT_EQ(3, layout.totalRows);
    EXPECT_EQ(20, layout.totalCols);
    EXPECT_EQ(1, layout.fixedRows);
    EXPECT_EQ(1, layout.fixedCols);
    EXPECT_GT(layout.geometry.pageWidthTwips, 0);
    EXPECT_GT(layout.geometry.bodyBottom, layout.geometry.bodyTop);
    EXPECT_LT(layout.geometry.scaleX, 1.0); // 20*80 px must shrink to A4
    EXPECT_DOUBLE_EQ(layout.geometry.scaleX, layout.geometry.scaleY);
    EXPECT_STREQ(L"Orders", layout.pages[0].headerLeft.c_str());
    EXPECT_STREQ(L"-1/1-", layout.pages[0].footerMiddle.c_str());
    EXPECT_EQ(1, layout.pages[0].rowStart);  // fixed row 0 is repeated separately
    EXPECT_EQ(2, layout.pages[0].rowEnd);
    EXPECT_EQ(1, layout.pages[0].colStart);  // fixed col 0 is repeated separately
    EXPECT_EQ(19, layout.pages[0].colEnd);
}

TEST(GridPrintLayout, MultiPagePaginationAndFixedRepeat)
{
    // 80 rows x 6 cols with a tall/short paper so both axes split.
    std::vector<int> rows(81, 30);
    std::vector<int> cols(6, 200);
    SGridPrintSettings s = gridPrintSettingsDefaults();
    s.paperSize = kGridPaperA5;
    s.orientation = kGridPortrait;
    s.fitToPageWidth = FALSE;
    s.scalePercent = 100;
    s.margins.leftMm = 5;
    s.margins.rightMm = 5;
    s.margins.topMm = 5;
    s.margins.bottomMm = 5;
    s.headerLeft = L"";
    s.headerMiddle = L"";
    s.headerRight = L"";
    s.footerLeft = L"";
    s.footerMiddle = L"$(PAGE)/$(NUMPAGES)";
    s.footerRight = L"";
    SGridPrintTemplateContext ctx;

    SGridPrintLayout layout;
    ASSERT_TRUE(gridPrintBuildLayout(rows, cols, 1, 1, s, ctx, 96, &layout));
    ASSERT_GT(layout.pages.size(), 3u);
    // Row-major order: the column band cycles every `rowStride` pages, while
    // the row band stays constant within one stride.
    size_t rowStride = 1;
    while (rowStride < layout.pages.size() &&
           layout.pages[rowStride].colStart != layout.pages[0].colStart)
        ++rowStride;
    ASSERT_LT(rowStride, layout.pages.size());
    for (size_t i = 0; i < layout.pages.size(); ++i)
    {
        EXPECT_EQ(layout.pages[i % rowStride].colStart, layout.pages[i].colStart);
        EXPECT_EQ(layout.pages[(i / rowStride) * rowStride].rowStart,
                  layout.pages[i].rowStart);
    }
    for (size_t i = 0; i < layout.pages.size(); ++i)
    {
        const SGridPrintPage &p = layout.pages[i];
        EXPECT_TRUE(p.repeatFixedRows);
        EXPECT_TRUE(p.repeatFixedCols);
        EXPECT_GE(p.rowStart, 1);
        EXPECT_GE(p.colStart, 1);
        EXPECT_LE(p.rowEnd, 80);
        EXPECT_LE(p.colEnd, 5);
    }
    EXPECT_EQ(5, layout.pages[layout.pages.size() - 1].colEnd);
    const SStringW expected = SStringW().Format(L"1/%d", (int)layout.pages.size());
    EXPECT_STREQ(expected.c_str(), layout.pages[0].footerMiddle.c_str());
}

TEST(GridPrintLayout, SelectionAndPageRange)
{
    std::vector<int> rows(120, 25);
    std::vector<int> cols(10, 80);
    SGridPrintSettings s = gridPrintSettingsDefaults();
    s.paperSize = kGridPaperA5;
    s.margins.leftMm = 5;
    s.margins.rightMm = 5;
    s.headerLeft = L"";
    s.headerRight = L"";
    s.footerMiddle = L"";
    SGridPrintTemplateContext ctx;

    SGridPrintLayout all;
    ASSERT_TRUE(gridPrintBuildLayout(rows, cols, 1, 1, s, ctx, 96, &all));
    ASSERT_GT(all.pages.size(), 1u);

    s.pageFrom = 2;
    s.pageTo = (int)all.pages.size() - 1;
    EXPECT_FALSE(gridPrintPageSelected(s, 1));
    EXPECT_TRUE(gridPrintPageSelected(s, 2));
    EXPECT_FALSE(gridPrintPageSelected(s, (int)all.pages.size()));
    EXPECT_EQ((int)all.pages.size() - 2,
              gridPrintSelectedPageCount(s, (int)all.pages.size()));
    EXPECT_EQ(1, gridPrintSelectedPageIndex(s, (int)all.pages.size(), 0));

    SGridPrintSettings sel = gridPrintSettingsDefaults();
    sel.paperSize = kGridPaperA5;
    sel.printSelection = TRUE;
    sel.hasSelection = TRUE;
    sel.selection.minRow = 5;
    sel.selection.maxRow = 9;
    sel.selection.minCol = 3;
    sel.selection.maxCol = 4;
    SGridPrintLayout selected;
    ASSERT_TRUE(gridPrintBuildLayout(rows, cols, 1, 1, sel, ctx, 96, &selected));
    ASSERT_EQ(1u, selected.pages.size());
    EXPECT_EQ(5, selected.pages[0].rowStart);
    EXPECT_EQ(9, selected.pages[0].rowEnd);
    EXPECT_EQ(3, selected.pages[0].colStart);
    EXPECT_EQ(4, selected.pages[0].colEnd);
}

TEST(GridPrintPdf, RleRoundTripAndPdfStructure)
{
    unsigned char data[300];
    for (int i = 0; i < 300; ++i)
        data[i] = (unsigned char)(i < 100 ? 0x20 : (i < 200 ? i : 0xFF));
    std::vector<unsigned char> encoded, decoded;
    gridPrintRunLengthEncode(data, sizeof(data), &encoded);
    ASSERT_FALSE(encoded.empty());
    EXPECT_EQ((unsigned char)128, encoded[encoded.size() - 1]); // EOD
    ASSERT_TRUE(gridPrintRunLengthDecode(&encoded[0], encoded.size(), &decoded));
    ASSERT_EQ(sizeof(data), decoded.size());
    EXPECT_EQ(0, std::memcmp(data, &decoded[0], sizeof(data)));

    SGridPdfWriter writer;
    std::vector<unsigned char> rgb(4 * 2 * 3, 0xCC);
    ASSERT_TRUE(writer.AddPage(4, 2, &rgb[0], rgb.size(), 11906, 16838));
    ASSERT_TRUE(writer.AddPage(4, 2, &rgb[0], rgb.size(), 11906, 16838));
    EXPECT_EQ(2, writer.PageCount());
    EXPECT_EQ(11906, writer.PageWidthTwips(0));
    EXPECT_EQ(16838, writer.PageHeightTwips(1));

    const SStringT path = _T("grid_print_test_writer.pdf");
    ASSERT_TRUE(writer.Save(path));
    SStringA pdf;
    ASSERT_TRUE(readFileText(path, &pdf));
    removeFile(path);
    EXPECT_EQ(0, pdf.Find("%PDF-1.4"));
    EXPECT_TRUE(containsBytes(pdf, "/Filter /RunLengthDecode"));
    EXPECT_TRUE(containsBytes(pdf, "/Count 2"));
    EXPECT_TRUE(containsBytes(pdf, "xref"));
    EXPECT_TRUE(containsBytes(pdf, "%%EOF"));
}

TEST(GridPrintLp, ParseLpstatBuildArgsAndPaths)
{
    SGridPrintPrinterList printers;
    gridPrintParseLpstat("HP_Laser ready now\nBrother idle\nOld one disabled\n",
                         "system default destination: HP_Laser\n", &printers);
    ASSERT_EQ(3u, printers.printers.size());
    EXPECT_STREQ("HP_Laser", printers.printers[0].c_str());
    EXPECT_STREQ("Brother", printers.printers[1].c_str());
    EXPECT_STREQ("HP_Laser", printers.defaultPrinter.c_str());

    SGridPrintSettings s = gridPrintSettingsDefaults();
    s.printerName = L"HP_Laser";
    s.copies = 2;
    std::vector<SStringA> args;
    gridPrintBuildLpArgs(s, _T("/tmp/grid.pdf"), "Sales", &args);
    ASSERT_EQ(8u, args.size());
    EXPECT_STREQ("lp", args[0].c_str());
    EXPECT_STREQ("-d", args[1].c_str());
    EXPECT_STREQ("HP_Laser", args[2].c_str());
    EXPECT_STREQ("-n", args[3].c_str());
    EXPECT_STREQ("2", args[4].c_str());
    EXPECT_STREQ("-t", args[5].c_str());
    EXPECT_STREQ("Sales", args[6].c_str());
    EXPECT_STREQ("/tmp/grid.pdf", args[7].c_str());

    s.printerName = gridPrintPdfDestinationToken();
    EXPECT_TRUE(gridPrintIsPdfDestination(s));
    EXPECT_STREQ(_T("Sales.pdf"),
                 gridPrintSuggestedPdfPath(_T(""), L"Sales").c_str());
    EXPECT_STREQ(_T("D:\\docs\\report-print.pdf"),
                 gridPrintSuggestedPdfPath(_T("D:\\docs\\report.pdf"), L"").c_str());
    EXPECT_STREQ(_T("grid_print.pdf"),
                 gridPrintSuggestedPdfPath(_T(""), L"").c_str());
}
