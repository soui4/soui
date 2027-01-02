#include "SGridPrint.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winspool.h>
#include <commdlg.h>
#else
#include <sys/types.h>
#include <unistd.h>
#ifndef __EMSCRIPTEN__
#include <sys/wait.h>
#endif
#endif

SNSBEGIN

namespace
{
    const SGridPrintPaperInfo kGridPaperSizes[] = {
        { "A4", 210, 297 },
        { "Letter", 216, 279 },
        { "Legal", 216, 356 },
        { "A5", 148, 210 },
        { "A3", 297, 420 },
        { "Tabloid", 279, 432 }
    };
    const int kGridPaperSizeCount =
        (int)(sizeof(kGridPaperSizes) / sizeof(kGridPaperSizes[0]));

    const int kDefaultMarginMm = 12;

    int clampInt(int value, int minValue, int maxValue)
    {
        if (value < minValue)
            return minValue;
        if (value > maxValue)
            return maxValue;
        return value;
    }

    int gridMin(int a, int b) { return a < b ? a : b; }
    int gridMax(int a, int b) { return a > b ? a : b; }

    std::wstring intToWide(int value)
    {
        wchar_t buf[32];
        int pos = 31;
        buf[pos] = 0;
        const bool negative = value < 0;
        unsigned int v = negative ? (unsigned int)(-value) : (unsigned int)value;
        do
        {
            buf[--pos] = (wchar_t)(L'0' + (v % 10));
            v /= 10;
        } while (v != 0);
        if (negative)
            buf[--pos] = L'-';
        return std::wstring(buf + pos);
    }

    bool isEmptyTemplate(const std::wstring &s)
    {
        for (size_t i = 0; i < s.size(); ++i)
        {
            const wchar_t ch = s[i];
            if (ch != L' ' && ch != L'\t' && ch != L'\r' && ch != L'\n')
                return false;
        }
        return true;
    }

    bool hasHeader(const SGridPrintSettings &s)
    {
        return !isEmptyTemplate(s.headerLeft) || !isEmptyTemplate(s.headerMiddle) ||
               !isEmptyTemplate(s.headerRight);
    }

    bool hasFooter(const SGridPrintSettings &s)
    {
        return !isEmptyTemplate(s.footerLeft) || !isEmptyTemplate(s.footerMiddle) ||
               !isEmptyTemplate(s.footerRight);
    }

    int pxToTwips(int px, int dpi)
    {
        if (dpi < 1)
            dpi = 96;
        return (int)(((long long)px * 1440 + dpi / 2) / dpi);
    }

#ifndef _WIN32
    std::string runCapture(const char *command)
    {
#ifdef __EMSCRIPTEN__
        (void)command;
        return std::string();
#else
        FILE *fp = popen(command, "r");
        if (!fp)
            return std::string();
        std::string out;
        char buf[256];
        while (std::fgets(buf, sizeof(buf), fp))
            out += buf;
        pclose(fp);
        return out;
#endif
    }

    bool runProcessArgs(const std::vector<std::string> &args)
    {
#ifdef __EMSCRIPTEN__
        (void)args;
        return false;
#else
        if (args.empty())
            return false;
        std::vector<char *> argv;
        for (size_t i = 0; i < args.size(); ++i)
            argv.push_back(const_cast<char *>(args[i].c_str()));
        argv.push_back(NULL);

        pid_t pid = fork();
        if (pid < 0)
            return false;
        if (pid == 0)
        {
            execvp(argv[0], &argv[0]);
            _exit(127);
        }
        int status = 0;
        if (waitpid(pid, &status, 0) < 0)
            return false;
        return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
    }
#endif
}

// ---- Paper and settings --------------------------------------------------

const SGridPrintPaperInfo *gridPrintPaperSizeInfo(int paperSize)
{
    if (paperSize < 0 || paperSize >= kGridPaperSizeCount)
        return NULL;
    return &kGridPaperSizes[paperSize];
}

int gridPrintPaperSizeCount()
{
    return kGridPaperSizeCount;
}

SGridPrintSettings gridPrintSettingsDefaults()
{
    SGridPrintSettings s;
    s.headerLeft = L"$(TITLE)";
    s.headerMiddle = L"";
    s.headerRight = L"$(LONG_DATE) $(TIME)";
    s.footerLeft = L"";
    s.footerMiddle = L"-$(CURRENT_PRINTING_PAGE) / $(NUMPAGES)-";
    s.footerRight = L"";
    s.headerFontName = L"Arial";
    s.footerFontName = L"Arial";
    return s;
}

void gridPrintSettingsNormalize(SGridPrintSettings *pSettings)
{
    if (!pSettings)
        return;
    SGridPrintSettings &s = *pSettings;
    s.margins.leftMm = clampInt(s.margins.leftMm, 0, 100);
    s.margins.rightMm = clampInt(s.margins.rightMm, 0, 100);
    s.margins.topMm = clampInt(s.margins.topMm, 0, 100);
    s.margins.bottomMm = clampInt(s.margins.bottomMm, 0, 100);
    if (s.headerFontName.empty())
        s.headerFontName = L"Arial";
    if (s.footerFontName.empty())
        s.footerFontName = L"Arial";
    s.headerFontSize = clampInt(s.headerFontSize, 4, 72);
    s.footerFontSize = clampInt(s.footerFontSize, 4, 72);
    if (s.paperSize < 0 || s.paperSize >= kGridPaperSizeCount)
        s.paperSize = kGridPaperA4;
    if (s.orientation != kGridPortrait && s.orientation != kGridLandscape)
        s.orientation = kGridPortrait;
    s.scalePercent = clampInt(s.scalePercent, 50, 200);
    s.copies = clampInt(s.copies, 1, 99);
    if (s.pageFrom < 0)
        s.pageFrom = 0;
    if (s.pageTo < 0)
        s.pageTo = 0;
    if (s.pageFrom > 0 && s.pageTo > 0 && s.pageTo < s.pageFrom)
    {
        const int t = s.pageFrom;
        s.pageFrom = s.pageTo;
        s.pageTo = t;
    }
}

// ---- Header / footer templates ------------------------------------------

void gridPrintFillDateTime(SGridPrintTemplateContext *pCtx, time_t now)
{
    if (!pCtx)
        return;
    struct tm localTime;
    memset(&localTime, 0, sizeof(localTime));
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    localtime_r(&now, &localTime);
#endif
    wchar_t buf[64];
    std::swprintf(buf, L"%04d-%02d-%02d",
                  localTime.tm_year + 1900, localTime.tm_mon + 1,
                  localTime.tm_mday);
    pCtx->shortDate = buf;
    pCtx->longDate = buf;
    std::swprintf(buf, L"%02d:%02d:%02d",
                  localTime.tm_hour, localTime.tm_min, localTime.tm_sec);
    pCtx->timeText = buf;
}

std::wstring gridPrintExpandTemplate(const std::wstring &tmpl,
                                     const SGridPrintTemplateContext &ctx)
{
    std::wstring out;
    out.reserve(tmpl.size() + 16);
    size_t i = 0;
    while (i < tmpl.size())
    {
        if (tmpl[i] == L'$' && i + 1 < tmpl.size() && tmpl[i + 1] == L'(')
        {
            const size_t close = tmpl.find(L')', i + 2);
            if (close != std::wstring::npos)
            {
                const std::wstring name = tmpl.substr(i + 2, close - i - 2);
                bool matched = true;
                if (name == L"FULL_CURRENT_PATH" || name == L"FILE_NAME")
                    out += ctx.title;
                else if (name == L"CURRENT_DIRECTORY")
                    ; // grid has no document directory
                else if (name == L"TITLE")
                    out += ctx.title;
                else if (name == L"SHORT_DATE")
                    out += ctx.shortDate;
                else if (name == L"LONG_DATE")
                    out += ctx.longDate;
                else if (name == L"TIME")
                    out += ctx.timeText;
                else if (name == L"CURRENT_PRINTING_PAGE" || name == L"PAGE")
                    out += intToWide(ctx.page);
                else if (name == L"NUMPAGES" || name == L"PAGES")
                    out += intToWide(ctx.pageCount);
                else if (name == L"ROWS" || name == L"LINES")
                    out += intToWide(ctx.rowCount);
                else if (name == L"COLS")
                    out += intToWide(ctx.colCount);
                else
                    matched = false;
                if (matched)
                {
                    i = close + 1;
                    continue;
                }
            }
        }
        out.push_back(tmpl[i]);
        ++i;
    }
    return out;
}

// ---- 2D pagination -------------------------------------------------------

int gridPrintMmToTwips(int mm)
{
    // 1 inch = 25.4 mm = 1440 twips => twips = mm * 5669.2913 / 100.
    return (int)(((long long)mm * 56693 + 500) / 1000);
}

void gridPrintPageSizeTwips(const SGridPrintSettings &settings,
                            int *pWidthTwips, int *pHeightTwips)
{
    const SGridPrintPaperInfo *info = gridPrintPaperSizeInfo(settings.paperSize);
    int w = info ? gridPrintMmToTwips(info->widthMm) : gridPrintMmToTwips(210);
    int h = info ? gridPrintMmToTwips(info->heightMm) : gridPrintMmToTwips(297);
    if (settings.orientation == kGridLandscape)
    {
        const int t = w;
        w = h;
        h = t;
    }
    if (pWidthTwips)
        *pWidthTwips = w;
    if (pHeightTwips)
        *pHeightTwips = h;
}

int gridPrintTwipsToPx(int twips, int dpi)
{
    if (dpi < 1)
        dpi = 96;
    return (int)(((long long)twips * dpi + 720) / 1440);
}

namespace
{
    struct GridSegment
    {
        int start;
        int end;
        GridSegment() : start(0), end(-1) {}
    };

    std::vector<GridSegment> splitAxis(const std::vector<int> &sizesPx,
                                       int first, int last, int fixedCount,
                                       double scale, int dpi, int availTwips,
                                       BOOL repeatFixed)
    {
        std::vector<GridSegment> segments;
        int fixedTwips = 0;
        if (repeatFixed)
        {
            for (int i = 0; i < fixedCount; ++i)
                fixedTwips += gridMax(1,
                    (int)(pxToTwips(sizesPx[(size_t)i], dpi) * scale));
        }
        const int usable = gridMax(1, availTwips - fixedTwips);
        int curTwips = 0;
        GridSegment cur;
        cur.start = first;
        cur.end = first - 1;
        bool started = false;
        for (int i = first; i <= last; ++i)
        {
            const int w = gridMax(1, (int)(pxToTwips(sizesPx[(size_t)i], dpi) * scale));
            if (started && curTwips + w > usable)
            {
                segments.push_back(cur);
                cur.start = i;
                cur.end = i - 1;
                curTwips = 0;
                started = false;
            }
            if (!started)
            {
                cur.start = i;
                cur.end = i;
                curTwips = w;
                started = true;
            }
            else
            {
                cur.end = i;
                curTwips += w;
            }
        }
        if (started)
            segments.push_back(cur);
        if (segments.empty())
        {
            GridSegment empty;
            empty.start = first;
            empty.end = first - 1;
            segments.push_back(empty);
        }
        return segments;
    }
}

bool gridPrintBuildLayout(const std::vector<int> &rowHeightsPx,
                          const std::vector<int> &colWidthsPx,
                          int fixedRows, int fixedCols,
                          const SGridPrintSettings &settingsIn,
                          SGridPrintTemplateContext ctx,
                          int dpi,
                          SGridPrintLayout *pOut)
{
    if (!pOut)
        return false;
    SGridPrintSettings settings = settingsIn;
    gridPrintSettingsNormalize(&settings);
    if (dpi < 36)
        dpi = 96;
    if (dpi > 600)
        dpi = 600;
    fixedRows = clampInt(fixedRows, 0, (int)rowHeightsPx.size());
    fixedCols = clampInt(fixedCols, 0, (int)colWidthsPx.size());

    SGridPrintLayout layout;
    layout.settings = settings;
    layout.totalRows = (int)rowHeightsPx.size();
    layout.totalCols = (int)colWidthsPx.size();
    layout.fixedRows = fixedRows;
    layout.fixedCols = fixedCols;

    SGridPrintGeometry &geo = layout.geometry;
    gridPrintPageSizeTwips(settings, &geo.pageWidthTwips, &geo.pageHeightTwips);
    const int mL = gridPrintMmToTwips(settings.margins.leftMm);
    const int mR = gridPrintMmToTwips(settings.margins.rightMm);
    const int mT = gridPrintMmToTwips(settings.margins.topMm);
    const int mB = gridPrintMmToTwips(settings.margins.bottomMm);
    const bool hPresent = hasHeader(settings);
    const bool fPresent = hasFooter(settings);
    const int gap = gridPrintMmToTwips(2);
    geo.headerLineHeightTwips = hPresent ? (settings.headerFontSize * 20 + 40) : 0;
    geo.footerLineHeightTwips = fPresent ? (settings.footerFontSize * 20 + 40) : 0;
    geo.headerTopTwips = mT;
    geo.footerTopTwips = geo.pageHeightTwips - mB - geo.footerLineHeightTwips;
    geo.bodyLeft = mL;
    geo.bodyRight = gridMax(mL + 1, geo.pageWidthTwips - mR);
    geo.bodyTop = mT + geo.headerLineHeightTwips + (hPresent ? gap : 0);
    geo.bodyBottom = gridMax(geo.bodyTop + 1,
                              geo.pageHeightTwips - mB - geo.footerLineHeightTwips -
                                  (fPresent ? gap : 0));

    int dataRowBegin = fixedRows;
    int dataRowEnd = layout.totalRows - 1;
    int dataColBegin = fixedCols;
    int dataColEnd = layout.totalCols - 1;
    if (settings.printSelection && settings.hasSelection)
    {
        dataRowBegin = gridMax(fixedRows, settings.selection.minRow);
        dataRowEnd = gridMin(dataRowEnd, settings.selection.maxRow);
        dataColBegin = gridMax(fixedCols, settings.selection.minCol);
        dataColEnd = gridMin(dataColEnd, settings.selection.maxCol);
    }

    const int availW = geo.bodyRight - geo.bodyLeft;
    const int availH = geo.bodyBottom - geo.bodyTop;
    double totalColTwips = 0.0;
    for (int c = 0; c < fixedCols; ++c)
        totalColTwips += pxToTwips(colWidthsPx[(size_t)c], dpi);
    for (int c = dataColBegin; c <= dataColEnd; ++c)
        totalColTwips += pxToTwips(colWidthsPx[(size_t)c], dpi);

    const double baseScale = settings.scalePercent / 100.0;
    double scaleX = baseScale;
    if (settings.fitToPageWidth && totalColTwips > 0.0 &&
        totalColTwips * baseScale > (double)availW)
        scaleX = (double)availW / totalColTwips;
    if (scaleX < 0.05)
        scaleX = 0.05;
    geo.scaleX = scaleX;
    geo.scaleY = scaleX;

    const std::vector<GridSegment> rowSegs =
        splitAxis(rowHeightsPx, dataRowBegin, dataRowEnd, fixedRows,
                  geo.scaleY, dpi, availH, settings.repeatFixedRows);
    const std::vector<GridSegment> colSegs =
        splitAxis(colWidthsPx, dataColBegin, dataColEnd, fixedCols,
                  geo.scaleX, dpi, availW, settings.repeatFixedCols);

    for (size_t r = 0; r < rowSegs.size(); ++r)
    {
        for (size_t c = 0; c < colSegs.size(); ++c)
        {
            SGridPrintPage page;
            page.index = (int)layout.pages.size();
            page.rowStart = rowSegs[r].start;
            page.rowEnd = rowSegs[r].end;
            page.colStart = colSegs[c].start;
            page.colEnd = colSegs[c].end;
            page.repeatFixedRows = settings.repeatFixedRows;
            page.repeatFixedCols = settings.repeatFixedCols;
            layout.pages.push_back(page);
        }
    }

    ctx.pageCount = (int)layout.pages.size();
    ctx.rowCount = layout.totalRows;
    ctx.colCount = layout.totalCols;
    for (size_t i = 0; i < layout.pages.size(); ++i)
    {
        SGridPrintPage &page = layout.pages[i];
        ctx.page = (int)i + 1;
        page.headerLeft = gridPrintExpandTemplate(settings.headerLeft, ctx);
        page.headerMiddle = gridPrintExpandTemplate(settings.headerMiddle, ctx);
        page.headerRight = gridPrintExpandTemplate(settings.headerRight, ctx);
        page.footerLeft = gridPrintExpandTemplate(settings.footerLeft, ctx);
        page.footerMiddle = gridPrintExpandTemplate(settings.footerMiddle, ctx);
        page.footerRight = gridPrintExpandTemplate(settings.footerRight, ctx);
    }

    *pOut = layout;
    return true;
}

bool gridPrintPageSelected(const SGridPrintSettings &settings, int pageNumber1Based)
{
    if (pageNumber1Based < 1)
        return false;
    if (settings.pageFrom <= 0 && settings.pageTo <= 0)
        return true;
    if (settings.pageFrom > 0 && pageNumber1Based < settings.pageFrom)
        return false;
    if (settings.pageTo > 0 && pageNumber1Based > settings.pageTo)
        return false;
    return true;
}

int gridPrintSelectedPageCount(const SGridPrintSettings &settings, int totalPages)
{
    int count = 0;
    for (int i = 1; i <= totalPages; ++i)
    {
        if (gridPrintPageSelected(settings, i))
            ++count;
    }
    return count;
}

int gridPrintSelectedPageIndex(const SGridPrintSettings &settings, int totalPages,
                               int selectedIndex)
{
    if (selectedIndex < 0)
        return -1;
    int seen = 0;
    for (int i = 1; i <= totalPages; ++i)
    {
        if (gridPrintPageSelected(settings, i))
        {
            if (seen == selectedIndex)
                return i - 1;
            ++seen;
        }
    }
    return -1;
}

// ---- RunLengthDecode PDF writer ------------------------------------------

void gridPrintRunLengthEncode(const unsigned char *data, size_t size,
                              std::vector<unsigned char> *pOut)
{
    if (!pOut)
        return;
    pOut->clear();
    if (!data || size == 0)
        return;
    pOut->reserve(size + size / 64 + 8);
    size_t i = 0;
    while (i < size)
    {
        size_t run = 1;
        while (i + run < size && run < 128 && data[i + run] == data[i])
            ++run;
        if (run >= 3)
        {
            pOut->push_back((unsigned char)(257 - run));
            pOut->push_back(data[i]);
            i += run;
            continue;
        }
        const size_t start = i;
        size_t literal = 0;
        while (i < size && literal < 128)
        {
            if (i + 2 < size && data[i] == data[i + 1] && data[i] == data[i + 2])
                break;
            ++i;
            ++literal;
        }
        if (literal == 0)
        {
            pOut->push_back(0);
            pOut->push_back(data[i]);
            ++i;
            continue;
        }
        pOut->push_back((unsigned char)(literal - 1));
        pOut->insert(pOut->end(), data + start, data + start + literal);
    }
    pOut->push_back(128); // EOD
}

bool gridPrintRunLengthDecode(const unsigned char *data, size_t size,
                              std::vector<unsigned char> *pOut)
{
    if (!pOut || !data)
        return false;
    pOut->clear();
    size_t i = 0;
    while (i < size)
    {
        const unsigned char length = data[i++];
        if (length == 128)
            return true;
        if (length <= 127)
        {
            const size_t count = (size_t)length + 1;
            if (i + count > size)
                return false;
            pOut->insert(pOut->end(), data + i, data + i + count);
            i += count;
        }
        else
        {
            if (i >= size)
                return false;
            const size_t count = (size_t)257 - length;
            pOut->insert(pOut->end(), count, data[i++]);
        }
    }
    return false; // missing EOD marker
}

SGridPdfWriter::SGridPdfWriter()
{
}

bool SGridPdfWriter::AddPage(int imageWidth, int imageHeight,
                             const unsigned char *rgbData, size_t rgbSize,
                             int pageWidthTwips, int pageHeightTwips)
{
    if (imageWidth <= 0 || imageHeight <= 0 || !rgbData ||
        pageWidthTwips <= 0 || pageHeightTwips <= 0)
        return false;
    const size_t expected = (size_t)imageWidth * (size_t)imageHeight * 3;
    if (rgbSize < expected)
        return false;
    Page page;
    page.width = imageWidth;
    page.height = imageHeight;
    page.pageWidthTwips = pageWidthTwips;
    page.pageHeightTwips = pageHeightTwips;
    gridPrintRunLengthEncode(rgbData, expected, &page.encoded);
    m_pages.push_back(page);
    return true;
}

namespace
{
    void appendPdfObject(std::string &out, std::vector<size_t> &offsets,
                         int objectId, const std::string &body)
    {
        offsets[(size_t)objectId] = out.size();
        char buf[64];
        std::sprintf(buf, "%d 0 obj\n", objectId);
        out += buf;
        out += body;
        out += "endobj\n";
    }

    std::string pdfNumber(double value)
    {
        char buf[64];
        std::sprintf(buf, "%.4f", value);
        return std::string(buf);
    }
}

bool SGridPdfWriter::Save(const std::string &pathUtf8) const
{
    if (pathUtf8.empty() || m_pages.empty())
        return false;
    const int pageCount = (int)m_pages.size();
    const int objectCount = 2 + pageCount * 3;
    std::vector<size_t> offsets((size_t)objectCount + 1, 0);
    std::string out;
    out.reserve(4096 + (size_t)pageCount * 1024);
    out += "%PDF-1.4\n";
    out += "%\xE2\xE3\xCF\xD3\n";

    appendPdfObject(out, offsets, 1, "<< /Type /Catalog /Pages 2 0 R >>\n");
    {
        std::string kids = "[";
        for (int i = 0; i < pageCount; ++i)
        {
            char buf[32];
            std::sprintf(buf, " %d 0 R", 3 + i * 3);
            kids += buf;
        }
        kids += " ]";
        char buf[64];
        std::sprintf(buf, "<< /Type /Pages /Kids %s /Count %d >>\n",
                     kids.c_str(), pageCount);
        appendPdfObject(out, offsets, 2, std::string(buf));
    }
    for (int i = 0; i < pageCount; ++i)
    {
        const Page &p = m_pages[(size_t)i];
        const int pageId = 3 + i * 3;
        const int contentId = pageId + 1;
        const int imageId = pageId + 2;
        const std::string wStr = pdfNumber((double)p.pageWidthTwips / 20.0);
        const std::string hStr = pdfNumber((double)p.pageHeightTwips / 20.0);
        {
            char buf[256];
            std::sprintf(buf,
                         "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 %s %s] "
                         "/Resources << /XObject << /Im0 %d 0 R >> >> "
                         "/Contents %d 0 R >>\n",
                         wStr.c_str(), hStr.c_str(), imageId, contentId);
            appendPdfObject(out, offsets, pageId, std::string(buf));
        }
        {
            std::string stream = "q\n" + wStr + " 0 0 " + hStr + " 0 0 cm\n/Im0 Do\nQ\n";
            char buf[128];
            std::sprintf(buf, "<< /Length %lu >>\nstream\n",
                         (unsigned long)stream.size());
            appendPdfObject(out, offsets, contentId,
                            std::string(buf) + stream + "endstream\n");
        }
        {
            char buf[256];
            std::sprintf(buf,
                         "<< /Type /XObject /Subtype /Image /Width %d "
                         "/Height %d /ColorSpace /DeviceRGB "
                         "/BitsPerComponent 8 /Filter /RunLengthDecode "
                         "/Length %lu >>\nstream\n",
                         p.width, p.height, (unsigned long)p.encoded.size());
            std::string body(buf);
            body.append((const char *)&p.encoded[0], p.encoded.size());
            body += "\nendstream\n";
            appendPdfObject(out, offsets, imageId, body);
        }
    }

    const size_t xrefPos = out.size();
    {
        char buf[64];
        std::sprintf(buf, "xref\n0 %d\n", objectCount + 1);
        out += buf;
        out += "0000000000 65535 f \n";
        for (int id = 1; id <= objectCount; ++id)
        {
            std::sprintf(buf, "%010lu 00000 n \n",
                         (unsigned long)offsets[(size_t)id]);
            out += buf;
        }
        std::sprintf(buf, "trailer\n<< /Size %d /Root 1 0 R >>\n",
                     objectCount + 1);
        out += buf;
        std::sprintf(buf, "startxref\n%lu\n%%%%EOF\n",
                     (unsigned long)xrefPos);
        out += buf;
    }

#ifdef _WIN32
    const std::wstring widePath = gridPrintUtf8ToWide(pathUtf8);
    FILE *fp = _wfopen(widePath.c_str(), L"wb");
#else
    FILE *fp = std::fopen(pathUtf8.c_str(), "wb");
#endif
    if (!fp)
        return false;
    const size_t written = std::fwrite(out.data(), 1, out.size(), fp);
    const bool closed = std::fclose(fp) == 0;
    return written == out.size() && closed;
}

// ---- Printer discovery and job plan --------------------------------------

void gridPrintParseLpstat(const std::string &printerOutput,
                          const std::string &defaultOutput,
                          SGridPrintPrinterList *pOut)
{
    if (!pOut)
        return;
    pOut->printers.clear();
    pOut->defaultPrinter.clear();

    size_t pos = 0;
    while (pos < printerOutput.size())
    {
        size_t end = printerOutput.find('\n', pos);
        if (end == std::string::npos)
            end = printerOutput.size();
        std::string line = printerOutput.substr(pos, end - pos);
        pos = end + 1;
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        const size_t space = line.find_first_of(" \t");
        if (space == std::string::npos || space == 0)
            continue;
        if (line.find("ready") != std::string::npos ||
            line.find("idle") != std::string::npos ||
            line.find("disabled") != std::string::npos ||
            space == line.size() - 1)
            pOut->printers.push_back(line.substr(0, space));
    }

    const std::string marker = "destination:";
    const size_t dpos = defaultOutput.find(marker);
    if (dpos != std::string::npos)
    {
        size_t start = dpos + marker.size();
        while (start < defaultOutput.size() &&
               (defaultOutput[start] == ' ' || defaultOutput[start] == '\t'))
            ++start;
        size_t end = start;
        while (end < defaultOutput.size() &&
               defaultOutput[end] != '\n' && defaultOutput[end] != '\r')
            ++end;
        pOut->defaultPrinter = defaultOutput.substr(start, end - start);
    }
}

bool gridPrintListPrinters(SGridPrintPrinterList *pOut)
{
    if (!pOut)
        return false;
    pOut->printers.clear();
    pOut->defaultPrinter.clear();
#ifdef _WIN32
    DWORD needed = 0;
    DWORD count = 0;
    EnumPrintersW(PRINTER_ENUM_LOCAL | PRINTER_ENUM_CONNECTIONS, NULL, 4,
                  NULL, 0, &needed, &count);
    bool ok = false;
    if (needed > 0)
    {
        std::vector<unsigned char> buffer(needed);
        if (EnumPrintersW(PRINTER_ENUM_LOCAL | PRINTER_ENUM_CONNECTIONS, NULL, 4,
                          (LPBYTE)&buffer[0], needed, &needed, &count))
        {
            PRINTER_INFO_4W *info = (PRINTER_INFO_4W *)&buffer[0];
            for (DWORD i = 0; i < count; ++i)
            {
                if (info[i].pPrinterName)
                {
                    const std::string utf8 = gridPrintWideToUtf8(info[i].pPrinterName);
                    if (!utf8.empty())
                    {
                        pOut->printers.push_back(utf8);
                        ok = true;
                    }
                }
            }
        }
    }
    wchar_t defName[512];
    DWORD defSize = 512;
    if (GetDefaultPrinterW(defName, &defSize) && defName[0])
    {
        pOut->defaultPrinter = gridPrintWideToUtf8(defName);
        ok = true;
    }
    return ok;
#else
    const std::string printers = runCapture("lpstat -a 2>/dev/null");
    const std::string def = runCapture("lpstat -d 2>/dev/null");
    gridPrintParseLpstat(printers, def, pOut);
    return !pOut->printers.empty() || !pOut->defaultPrinter.empty();
#endif
}

void gridPrintBuildLpArgs(const SGridPrintSettings &settings,
                          const std::string &pdfPathUtf8,
                          const std::string &documentTitleUtf8,
                          std::vector<std::string> *pArgs)
{
    if (!pArgs)
        return;
    pArgs->clear();
    pArgs->push_back("lp");
    if (!settings.printerName.empty())
    {
        pArgs->push_back("-d");
        pArgs->push_back(gridPrintWideToUtf8(settings.printerName));
    }
    if (settings.copies > 1)
    {
        char buf[32];
        std::sprintf(buf, "%d", settings.copies);
        pArgs->push_back("-n");
        pArgs->push_back(buf);
    }
    if (!documentTitleUtf8.empty())
    {
        pArgs->push_back("-t");
        pArgs->push_back(documentTitleUtf8);
    }
    pArgs->push_back(pdfPathUtf8);
}

const wchar_t *gridPrintPdfDestinationToken()
{
    return L"__soui_grid_print_to_pdf__";
}

bool gridPrintIsPdfDestination(const SGridPrintSettings &settings)
{
    return settings.printerName == gridPrintPdfDestinationToken();
}

std::wstring gridPrintSuggestedPdfPath(const std::wstring &documentPath,
                                       const std::wstring &documentTitle)
{
    std::wstring base = documentPath.empty() ? documentTitle : documentPath;
    if (base.empty())
        base = L"grid_print";
    const size_t slash = base.find_last_of(L"/\\");
    const size_t dot = base.find_last_of(L'.');
    std::wstring ext;
    if (dot != std::wstring::npos &&
        (slash == std::wstring::npos || dot > slash + 1))
    {
        ext = base.substr(dot);
        base = base.substr(0, dot);
    }
    bool isPdf = false;
    if (ext.size() == 4 && ext[0] == L'.')
    {
        wchar_t c1 = ext[1], c2 = ext[2], c3 = ext[3];
        if (c1 >= L'A' && c1 <= L'Z') c1 = (wchar_t)(c1 - L'A' + L'a');
        if (c2 >= L'A' && c2 <= L'Z') c2 = (wchar_t)(c2 - L'A' + L'a');
        if (c3 >= L'A' && c3 <= L'Z') c3 = (wchar_t)(c3 - L'A' + L'a');
        isPdf = (c1 == L'p' && c2 == L'd' && c3 == L'f');
    }
    return isPdf ? base + L"-print.pdf" : base + L".pdf";
}

bool gridPrintChoosePdfPath(const std::wstring &suggestedPath,
                            std::wstring *pOut)
{
    if (!pOut)
        return false;
#ifdef _WIN32
    wchar_t szFile[MAX_PATH];
    size_t copyLen = suggestedPath.size();
    if (copyLen >= MAX_PATH)
        copyLen = MAX_PATH - 1;
    for (size_t i = 0; i < copyLen; ++i)
        szFile[i] = suggestedPath[i];
    szFile[copyLen] = L'\0';

    OPENFILENAMEW ofn;
    std::memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFilter = L"PDF Files (*.pdf)\0*.pdf\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"pdf";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
                OFN_HIDEREADONLY;
    if (!GetSaveFileNameW(&ofn))
        return false;
    *pOut = szFile;
    if (pOut->size() < 4 ||
        (*pOut)[pOut->size() - 4] != L'.')
        *pOut += L".pdf";
    return true;
#else
    (void)suggestedPath;
    *pOut = suggestedPath;
    return !suggestedPath.empty();
#endif
}

std::string gridPrintWideToUtf8(const std::wstring &text)
{
    std::string out;
    out.reserve(text.size() * 3);
    for (size_t i = 0; i < text.size(); ++i)
    {
        unsigned int cp = (unsigned int)text[i];
        if (sizeof(wchar_t) == 2 && cp >= 0xD800 && cp <= 0xDBFF &&
            i + 1 < text.size())
        {
            const unsigned int lo = (unsigned int)text[i + 1];
            if (lo >= 0xDC00 && lo <= 0xDFFF)
            {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                ++i;
            }
        }
        if (cp < 0x80)
            out.push_back((char)cp);
        else if (cp < 0x800)
        {
            out.push_back((char)(0xC0 | (cp >> 6)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        }
        else if (cp < 0x10000)
        {
            out.push_back((char)(0xE0 | (cp >> 12)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        }
        else
        {
            out.push_back((char)(0xF0 | (cp >> 18)));
            out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

std::wstring gridPrintUtf8ToWide(const std::string &text)
{
    std::wstring out;
    out.reserve(text.size());
    size_t i = 0;
    while (i < text.size())
    {
        const unsigned char c = (unsigned char)text[i];
        unsigned int cp = 0;
        int extra = 0;
        if (c < 0x80)
        {
            cp = c;
        }
        else if ((c & 0xE0) == 0xC0)
        {
            cp = c & 0x1F;
            extra = 1;
        }
        else if ((c & 0xF0) == 0xE0)
        {
            cp = c & 0x0F;
            extra = 2;
        }
        else if ((c & 0xF8) == 0xF0)
        {
            cp = c & 0x07;
            extra = 3;
        }
        else
        {
            ++i;
            continue;
        }
        if (i + (size_t)extra >= text.size())
            break;
        for (int k = 0; k < extra; ++k)
            cp = (cp << 6) | ((unsigned char)text[++i] & 0x3F);
        ++i;
        if (cp <= 0xFFFF)
        {
            out.push_back((wchar_t)cp);
        }
        else if (sizeof(wchar_t) == 2 && cp <= 0x10FFFF)
        {
            cp -= 0x10000;
            out.push_back((wchar_t)(0xD800 + (cp >> 10)));
            out.push_back((wchar_t)(0xDC00 + (cp & 0x3FF)));
        }
    }
    return out;
}

// ---- Rendering and print jobs --------------------------------------------

namespace
{
    void copyFontFaceName(LOGFONT *pLf, const std::wstring &face)
    {
        memset(pLf->lfFaceName, 0, sizeof(pLf->lfFaceName));
        if (face.empty())
            return;
#ifdef _UNICODE
        std::wcsncpy(pLf->lfFaceName, face.c_str(),
                     sizeof(pLf->lfFaceName) / sizeof(pLf->lfFaceName[0]) - 1);
#else
        const std::string ansi = gridPrintWideToUtf8(face);
        std::strncpy(pLf->lfFaceName, ansi.c_str(),
                     sizeof(pLf->lfFaceName) - 1);
#endif
    }

    void drawHeaderFooterField(IRenderTarget *pRT, const std::wstring &text,
                               int left, int top, int right, int height,
                               UINT format)
    {
        if (text.empty() || right <= left || height <= 0)
            return;
        CRect rc(left, top, right, top + height);
#ifdef _UNICODE
        pRT->DrawTextW(text.c_str(), (int)text.size(), &rc,
                       format | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
#else
        const std::string ansi = gridPrintWideToUtf8(text);
        pRT->DrawTextA(ansi.c_str(), (int)ansi.size(), &rc,
                       format | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
#endif
    }
}

bool gridPrintBuildLayoutFromCtrl(IGridCtrl *pGrid,
                                  const SGridPrintSettings &settings,
                                  SGridPrintTemplateContext ctx,
                                  int dpi,
                                  SGridPrintLayout *pOut)
{
    if (!pGrid || !pOut)
        return false;
    const int rowCount = pGrid->GetRowCount();
    const int colCount = pGrid->GetColumnCount();
    if (rowCount <= 0 || colCount <= 0)
        return false;
    std::vector<int> rowHeights((size_t)rowCount);
    std::vector<int> colWidths((size_t)colCount);
    for (int r = 0; r < rowCount; ++r)
    {
        int h = pGrid->GetRowHeight(r);
        rowHeights[(size_t)r] = h > 0 ? h : pGrid->GetDefCellHeight();
    }
    for (int c = 0; c < colCount; ++c)
    {
        int w = pGrid->GetColumnWidth(c);
        colWidths[(size_t)c] = w > 0 ? w : pGrid->GetDefCellWidth();
    }
    return gridPrintBuildLayout(rowHeights, colWidths,
                                pGrid->GetFixedRowCount(),
                                pGrid->GetFixedColumnCount(),
                                settings, ctx, dpi, pOut);
}

bool SGridPrintRenderer::RenderPageBGRA(IGridCtrl *pGrid,
                                        const SGridPrintLayout &layout, int pageIndex,
                                        int dpi,
                                        std::vector<unsigned char> *pBgra,
                                        int *pWidth, int *pHeight)
{
    if (!pGrid || !pBgra || !pWidth || !pHeight)
        return false;
    if (pageIndex < 0 || pageIndex >= (int)layout.pages.size())
        return false;
    if (dpi < 36)
        dpi = 36;
    if (dpi > 600)
        dpi = 600;

    const SGridPrintGeometry &geo = layout.geometry;
    const int width = gridPrintTwipsToPx(geo.pageWidthTwips, dpi);
    const int height = gridPrintTwipsToPx(geo.pageHeightTwips, dpi);
    if (width < 1 || height < 1 || width > 20000 || height > 20000)
        return false;

    CAutoRefPtr<IRenderTarget> pRT;
    if (!GETRENDERFACTORY->CreateRenderTarget(&pRT, width, height) || !pRT)
        return false;

    CRect rcPage(0, 0, width, height);
    pRT->FillSolidRect(&rcPage, RGBA(255, 255, 255, 255));

    IBitmapS *pBmp = (IBitmapS *)pRT->GetCurrentObject(OT_BITMAP);
    if (!pBmp || !pBmp->GetPixelBits())
        return false;

    const SGridPrintPage &page = layout.pages[(size_t)pageIndex];
    const SGridPrintSettings &settings = layout.settings;
    const int bodyLeft = gridPrintTwipsToPx(geo.bodyLeft, dpi);
    const int bodyRight = gridPrintTwipsToPx(geo.bodyRight, dpi);
    const int bodyTop = gridPrintTwipsToPx(geo.bodyTop, dpi);
    const int bodyBottom = gridPrintTwipsToPx(geo.bodyBottom, dpi);

    IFontS *pFont = NULL;
    IRenderObj *pOldFont = NULL;
    const bool needText = !page.headerLeft.empty() || !page.headerMiddle.empty() ||
                          !page.headerRight.empty() || !page.footerLeft.empty() ||
                          !page.footerMiddle.empty() || !page.footerRight.empty();
    if (needText)
    {
        LOGFONT lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfHeight = -MulDiv(settings.headerFontSize > 0 ? settings.headerFontSize : 8,
                              dpi, 72);
        lf.lfCharSet = DEFAULT_CHARSET;
        copyFontFaceName(&lf, settings.headerFontName);
        GETRENDERFACTORY->CreateFont(&pFont, &lf);
        if (pFont)
            pRT->SelectObject((IRenderObj *)pFont, &pOldFont);
        pRT->SetTextColor(RGBA(0, 0, 0, 255));
    }

    const int headerH = gridPrintTwipsToPx(geo.headerLineHeightTwips, dpi);
    const int headerY = gridPrintTwipsToPx(geo.headerTopTwips, dpi);
    drawHeaderFooterField(pRT, page.headerLeft, bodyLeft, headerY, bodyRight,
                          headerH, DT_LEFT);
    drawHeaderFooterField(pRT, page.headerMiddle, bodyLeft, headerY, bodyRight,
                          headerH, DT_CENTER);
    drawHeaderFooterField(pRT, page.headerRight, bodyLeft, headerY, bodyRight,
                          headerH, DT_RIGHT);

    const int footerH = gridPrintTwipsToPx(geo.footerLineHeightTwips, dpi);
    const int footerY = gridPrintTwipsToPx(geo.footerTopTwips, dpi);
    drawHeaderFooterField(pRT, page.footerLeft, bodyLeft, footerY, bodyRight,
                          footerH, DT_LEFT);
    drawHeaderFooterField(pRT, page.footerMiddle, bodyLeft, footerY, bodyRight,
                          footerH, DT_CENTER);
    drawHeaderFooterField(pRT, page.footerRight, bodyLeft, footerY, bodyRight,
                          footerH, DT_RIGHT);

    CRect rcTable(bodyLeft, bodyTop, bodyRight, bodyBottom);
    pRT->PushClipRect(&rcTable, RGN_AND);
    pGrid->PrintPage(pRT, &page, rcTable, geo.scaleX, geo.scaleY);
    pRT->PopClip();

    if (pFont)
    {
        if (pOldFont)
        {
            pRT->SelectObject(pOldFont, NULL);
            pOldFont->Release();
        }
        pFont->Release();
    }

    const size_t bytes = (size_t)width * (size_t)height * 4;
    const unsigned char *pBits = (const unsigned char *)pBmp->GetPixelBits();
    pBgra->assign(pBits, pBits + bytes);
    *pWidth = width;
    *pHeight = height;
    return true;
}

bool SGridPrintRenderer::RenderPageRGB(IGridCtrl *pGrid,
                                       const SGridPrintLayout &layout, int pageIndex,
                                       int dpi,
                                       std::vector<unsigned char> *pRgb,
                                       int *pWidth, int *pHeight)
{
    if (!pRgb)
        return false;
    std::vector<unsigned char> bgra;
    int width = 0, height = 0;
    if (!RenderPageBGRA(pGrid, layout, pageIndex, dpi, &bgra, &width, &height))
        return false;
    const size_t pixels = (size_t)width * (size_t)height;
    pRgb->resize(pixels * 3);
    for (size_t i = 0; i < pixels; ++i)
    {
        (*pRgb)[i * 3 + 0] = bgra[i * 4 + 2]; // R
        (*pRgb)[i * 3 + 1] = bgra[i * 4 + 1]; // G
        (*pRgb)[i * 3 + 2] = bgra[i * 4 + 0]; // B
    }
    *pWidth = width;
    *pHeight = height;
    return true;
}

bool gridPrintExecuteToPdf(IGridCtrl *pGrid,
                           const SGridPrintSettings &settingsIn,
                           const SGridPrintTemplateContext &ctx,
                           int dpi,
                           const std::string &pdfPathUtf8,
                           SGridPrintJobResult *pResult)
{
    if (pResult)
        *pResult = SGridPrintJobResult();
    if (!pGrid || pdfPathUtf8.empty())
        return false;
    // `dpi` is the density of the grid's pixel row/column sizes (normally 96);
    // rasterize at >=144 dpi so the PDF stays sharp without changing physical size.
    if (dpi < 36)
        dpi = 96;
    const int renderDpi = dpi < 144 ? 144 : dpi;

    SGridPrintSettings settings = settingsIn;
    gridPrintSettingsNormalize(&settings);
    SGridPrintLayout layout;
    if (!gridPrintBuildLayoutFromCtrl(pGrid, settings, ctx, dpi, &layout) ||
        layout.pages.empty())
        return false;

    const int totalPages = (int)layout.pages.size();
    const int selectedPages = gridPrintSelectedPageCount(settings, totalPages);
    if (selectedPages <= 0)
        return false;

    SGridPdfWriter writer;
    for (int i = 0; i < selectedPages; ++i)
    {
        const int pageIndex = gridPrintSelectedPageIndex(settings, totalPages, i);
        if (pageIndex < 0)
            return false;
        std::vector<unsigned char> rgb;
        int width = 0, height = 0;
        if (!SGridPrintRenderer::RenderPageRGB(pGrid, layout, pageIndex, renderDpi,
                                               &rgb, &width, &height) ||
            rgb.empty())
            return false;
        if (!writer.AddPage(width, height, &rgb[0], rgb.size(),
                            layout.geometry.pageWidthTwips,
                            layout.geometry.pageHeightTwips))
            return false;
    }
    if (!writer.Save(pdfPathUtf8))
        return false;
    if (pResult)
    {
        pResult->ok = true;
        pResult->totalPages = totalPages;
        pResult->printedPages = selectedPages;
    }
    return true;
}

#ifdef _WIN32
namespace
{
    WORD gridPaperToDmPaper(int paperSize)
    {
        switch (paperSize)
        {
        case kGridPaperLetter: return (WORD)DMPAPER_LETTER;
        case kGridPaperLegal:  return (WORD)DMPAPER_LEGAL;
        case kGridPaperA5:     return (WORD)DMPAPER_A5;
        case kGridPaperA3:     return (WORD)DMPAPER_A3;
        case kGridPaperTabloid:return (WORD)DMPAPER_TABLOID;
        case kGridPaperA4:
        default:               return (WORD)DMPAPER_A4;
        }
    }

    std::wstring resolvePrinterName(const std::wstring &configured)
    {
        if (!configured.empty())
            return configured;
        wchar_t name[512];
        DWORD size = (DWORD)(sizeof(name) / sizeof(name[0]));
        name[0] = 0;
        if (GetDefaultPrinterW(name, &size) && name[0])
            return std::wstring(name);
        return std::wstring();
    }
}

bool gridPrintExecuteToPrinter(IGridCtrl *pGrid,
                               const SGridPrintSettings &settingsIn,
                               const SGridPrintTemplateContext &ctx,
                               int dpi,
                               SGridPrintJobResult *pResult,
                               const std::string &outputPathUtf8)
{
    if (pResult)
        *pResult = SGridPrintJobResult();
    if (!pGrid)
        return false;
    if (dpi < 36)
        dpi = 96;

    SGridPrintSettings settings = settingsIn;
    gridPrintSettingsNormalize(&settings);
    const std::wstring printerName = resolvePrinterName(settings.printerName);
    if (printerName.empty())
        return false;

    SGridPrintLayout layout;
    if (!gridPrintBuildLayoutFromCtrl(pGrid, settings, ctx, dpi, &layout) ||
        layout.pages.empty())
        return false;

    const int totalPages = (int)layout.pages.size();
    const int selectedPages = gridPrintSelectedPageCount(settings, totalPages);
    if (selectedPages <= 0)
        return false;

    LPWSTR pPrinterName = const_cast<LPWSTR>(printerName.c_str());
    HANDLE hPrinter = NULL;
    if (!OpenPrinterW(pPrinterName, &hPrinter, NULL))
        return false;

    HDC dc = NULL;
    {
        LONG devSize = DocumentPropertiesW(NULL, hPrinter, pPrinterName, NULL,
                                           NULL, 0);
        std::vector<BYTE> devBuf;
        DEVMODEW *pDm = NULL;
        if (devSize > 0)
        {
            devBuf.resize((size_t)devSize);
            pDm = (DEVMODEW *)&devBuf[0];
            if (DocumentPropertiesW(NULL, hPrinter, pPrinterName, pDm, NULL,
                                    DM_OUT_BUFFER) == IDOK)
            {
                pDm->dmFields |= DM_PAPERSIZE | DM_ORIENTATION;
                pDm->dmPaperSize = gridPaperToDmPaper(settings.paperSize);
                pDm->dmOrientation = (settings.orientation == kGridLandscape)
                                         ? DMORIENT_LANDSCAPE
                                         : DMORIENT_PORTRAIT;
                if (settings.copies > 1)
                {
                    pDm->dmFields |= DM_COPIES;
                    pDm->dmCopies = (short)settings.copies;
                }
            }
            else
            {
                pDm = NULL;
            }
        }
        dc = CreateDCW(L"WINSPOOL", pPrinterName, NULL, pDm);
        if (!dc)
            dc = CreateDCW(L"WINSPOOL", pPrinterName, NULL, NULL);
    }
    if (!dc)
    {
        ClosePrinter(hPrinter);
        return false;
    }

    const int physOffX = GetDeviceCaps(dc, PHYSICALOFFSETX);
    const int physOffY = GetDeviceCaps(dc, PHYSICALOFFSETY);
    const int printableW = GetDeviceCaps(dc, HORZRES);
    const int printableH = GetDeviceCaps(dc, VERTRES);
    if (printableW <= 0 || printableH <= 0)
    {
        DeleteDC(dc);
        ClosePrinter(hPrinter);
        return false;
    }

    int renderDpi = GetDeviceCaps(dc, LOGPIXELSX);
    if (renderDpi <= 0)
        renderDpi = dpi;
    if (renderDpi > 300)
        renderDpi = 300;
    if (renderDpi < 72)
        renderDpi = 72;

    SetMapMode(dc, MM_TEXT);
    std::wstring outputPath;
    if (!outputPathUtf8.empty())
        outputPath = gridPrintUtf8ToWide(outputPathUtf8);
    DOCINFOW docInfo;
    memset(&docInfo, 0, sizeof(docInfo));
    docInfo.cbSize = sizeof(docInfo);
    docInfo.lpszDocName = L"SGridCtrl print";
    docInfo.lpszOutput = outputPath.empty() ? NULL : outputPath.c_str();
    if (StartDocW(dc, &docInfo) <= 0)
    {
        DeleteDC(dc);
        ClosePrinter(hPrinter);
        return false;
    }

    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, NULL);

    bool ok = true;
    int printed = 0;
    for (int i = 0; i < selectedPages; ++i)
    {
        const int pageIndex = gridPrintSelectedPageIndex(settings, totalPages, i);
        if (pageIndex < 0)
        {
            ok = false;
            break;
        }
        std::vector<unsigned char> bgra;
        int width = 0, height = 0;
        if (!SGridPrintRenderer::RenderPageBGRA(pGrid, layout, pageIndex,
                                                renderDpi, &bgra, &width, &height) ||
            bgra.empty())
        {
            ok = false;
            break;
        }
        if (StartPage(dc) <= 0)
        {
            ok = false;
            break;
        }
        BITMAPINFO bmi;
        memset(&bmi, 0, sizeof(bmi));
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = width;
        bmi.bmiHeader.biHeight = -height; // top-down
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        const int copied = StretchDIBits(dc, physOffX, physOffY, printableW,
                                         printableH, 0, 0, width, height,
                                         &bgra[0], &bmi, DIB_RGB_COLORS, SRCCOPY);
        if (copied <= 0 || EndPage(dc) <= 0)
        {
            ok = false;
            break;
        }
        ++printed;
    }
    if (ok)
    {
        if (EndDoc(dc) <= 0)
            ok = false;
    }
    else
    {
        AbortDoc(dc);
    }
    DeleteDC(dc);
    ClosePrinter(hPrinter);

    if (ok && pResult)
    {
        pResult->ok = true;
        pResult->totalPages = totalPages;
        pResult->printedPages = printed;
    }
    return ok;
}
#else
bool gridPrintExecuteToPrinter(IGridCtrl *pGrid,
                               const SGridPrintSettings &settings,
                               const SGridPrintTemplateContext &ctx,
                               int dpi,
                               SGridPrintJobResult *pResult)
{
    if (pResult)
        *pResult = SGridPrintJobResult();
    if (!pGrid)
        return false;
    char pathBuf[128];
    std::sprintf(pathBuf, "/tmp/soui_grid_print_%ld.pdf", (long)getpid());
    const std::string pdfPath(pathBuf);
    SGridPrintJobResult pdfResult;
    if (!gridPrintExecuteToPdf(pGrid, settings, ctx, dpi, pdfPath, &pdfResult))
        return false;

    std::vector<std::string> argv;
    gridPrintBuildLpArgs(settings, pdfPath,
                         gridPrintWideToUtf8(ctx.title), &argv);
    const bool ok = runProcessArgs(argv);
    std::remove(pdfPath.c_str());
    if (ok && pResult)
        *pResult = pdfResult;
    return ok;
}
#endif

SNSEND
