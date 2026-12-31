/**
 * SScintillaView 性能对比基准：master 分支 HDC 路径 vs 当前 IRenderTarget 原生路径。
 *
 * 两条路径在【同一个进程、同一个 SOUI GDI 渲染目标、同一份文档、同一组脏矩形】
 * 上执行，唯一差异是 SScintillaView::OnPaint 与 Scintilla Surface 后端：
 *
 *   master: pRT->GetDC -> CGdiAlpha::AlphaBackup -> SetViewportOrgEx/SetGraphicsMode
 *           -> Scintilla_PaintHeadless (内置 GDI Surface) -> AlphaRestore -> ReleaseDC
 *   new:    pRT->OffsetViewportOrg -> Scintilla_PaintHeadlessSurface
 *           (SurfaceSOUI -> IRenderTarget) -> SetViewportOrg
 *
 * master 分支的 Scintilla 引擎与当前分支的 Scintilla 引擎在排版/词法分析上一致，
 * 且当前分支的内置 GDI SurfaceFactory 就是 master PlatWin.cxx 中 GDI Surface
 * 的抽离实现，因此该对比能隔离渲染路径本身的开销。
 *
 * 编译示例（MinGW / Release，位于仓库根目录）：
 *   g++ -O2 -DNDEBUG -D_CRT_SECURE_NO_WARNINGS -DSOUI_BUILD_RENDER_GDI \
 *       -I. -Iutilities/include -ISOUI/include -Icomponents -Icontrols.extend \
 *       -Ithird-part/Scintilla/include -Ithird-part/Scintilla/src \
 *       -Ithird-part/Scintilla/lexlib -Ithird-part/Scintilla/win32 \
 *       third-part/Scintilla/test/bench_scintillaview.cpp \
 *       -Lbuild/bin -lScintilla -lsoui4 -lutilities4 -limm32 -lgdi32 -luser32 \
 *       -o build/bin/bench_scintillaview.exe
 */
#include <souistd.h>
#include <commgr2.h>
#include <gdialpha.h>
#include <Scintilla.h>
#include <ScintillaHeadless.h>
#include <SciLexer.h>
#include <Platform.h>
#include <SurfaceFactory.h>
#include <SScintillaSurfaceSOUI.h>
#include "SurfaceFactoryGDI.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <algorithm>

using namespace SOUI;

namespace {

const int kClientW = 800;
const int kClientH = 600;
const int kRTW = 800;
const int kRTH = 600;

#ifdef _WIN32
#define BENCH_WCHAR_ENC enc_utf16
#else
#define BENCH_WCHAR_ENC enc_utf32
#endif

double NowUs()
{
    LARGE_INTEGER freq, cnt;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&cnt);
    return (double)cnt.QuadPart * 1000000.0 / (double)freq.QuadPart;
}

struct Stats {
    double minV, medV, p90V, meanV;
};

Stats Summarize(std::vector<double> &samples)
{
    Stats s;
    std::sort(samples.begin(), samples.end());
    const size_t n = samples.size();
    s.minV = samples[0];
    s.medV = samples[n / 2];
    s.p90V = samples[(n * 9) / 10 < n ? (n * 9) / 10 : n - 1];
    double sum = 0.0;
    for (size_t i = 0; i < n; ++i)
        sum += samples[i];
    s.meanV = sum / (double)n;
    return s;
}

class BenchListener : public ScintillaHeadlessListener
{
public:
    virtual PRectangle GetClientRectangle() const
    {
        return PRectangle(0, 0, kClientW, kClientH);
    }
    virtual void GetIMEWindowOffset(int *px, int *py) const
    {
        if (px) *px = 0;
        if (py) *py = 0;
    }
};

enum RenderBackend {
    kBackendGDI = 0,
    kBackendSkia = 1,
    kBackendD2D = 2
};

const char *BackendName(RenderBackend backend)
{
    switch (backend)
    {
    case kBackendSkia: return "skia";
    case kBackendD2D:  return "d2d";
    default:           return "gdi";
    }
}

class BenchApp
{
public:
    explicit BenchApp(RenderBackend backend) : app_(NULL)
    {
        ::Platform_Initialise(::GetModuleHandle(NULL));
        switch (backend)
        {
        case kBackendSkia:
            comMgr_.CreateRender_Skia((IObjRef **)&renderFactory);
            break;
        case kBackendD2D:
            comMgr_.CreateRender_D2D((IObjRef **)&renderFactory);
            break;
        default:
            comMgr_.CreateRender_GDI((IObjRef **)&renderFactory);
            break;
        }
        app_ = new SApplication(renderFactory, NULL);
        static const wchar_t kSkinXml[] =
            L"<skin><scrollbar name=\"_skin.sys.scrollbar\"/></skin>";
        SXmlDoc skinDoc;
        skinDoc.load_buffer(kSkinXml, sizeof(kSkinXml) - sizeof(wchar_t),
            xml_parse_default, BENCH_WCHAR_ENC);
        SXmlNode skinNode = skinDoc.root().child(L"skin");
        if (skinNode)
            GETUIDEF->GetBuiltinSkinPool()->LoadSkins(&skinNode);
    }
    ~BenchApp()
    {
        delete app_;
        ::Platform_Finalise();
    }

    SComMgr2 comMgr_;
    SAutoRefPtr<IRenderFactory> renderFactory;
    SApplication *app_;
};

class BenchEditor
{
public:
    BenchEditor(bool useHostSurface) : sci_(NULL), host_(NULL)
    {
        host_ = new ScintillaHeadlessHost((HWND)1, 0, &listener_);
        sci_ = useHostSurface
            ? Scintilla_CreateHeadlessSurface(host_)
            : Scintilla_CreateHeadless(host_);
        if (!sci_)
            return;
        Config();
    }
    ~BenchEditor()
    {
        if (sci_)
            Scintilla_DestroyHeadless(sci_);
        delete host_;
    }
    bool ok() const { return sci_ != NULL; }
    void *Sci() const { return sci_; }
    sptr_t Send(unsigned int msg, uptr_t wParam = 0, sptr_t lParam = 0)
    {
        return Scintilla_DirectFunction(sci_, msg, wParam, lParam);
    }

private:
    void Config()
    {
        Send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
        Send(SCI_SETBUFFEREDDRAW, 0, 0);
        Send(SCI_SETCARETSTYLE, CARETSTYLE_INVISIBLE, 0);
        Send(SCI_SETTABWIDTH, 4, 0);
        Send(SCI_SETWRAPMODE, SC_WRAP_NONE, 0);
        Send(SCI_STYLESETFONT, STYLE_DEFAULT, (sptr_t)"Arial");
        Send(SCI_STYLESETSIZE, STYLE_DEFAULT, 12);
        Send(SCI_STYLESETFORE, STYLE_DEFAULT, 0x202020);
        Send(SCI_STYLESETBACK, STYLE_DEFAULT, 0xFFFFFF);
        Send(SCI_STYLECLEARALL, 0, 0);
        Send(SCI_SETMARGINWIDTHN, 0, 36);
        Send(SCI_SETLEXER, SCLEX_CPP, 0);
        Send(SCI_SETKEYWORDS, 0,
            (sptr_t)"int void char const class struct public private return "
                    "if else for while namespace static bool true false new delete "
                    "unsigned long double float virtual override inline");
        Send(SCI_STYLESETFORE, SCE_C_COMMENT, 0x008000);
        Send(SCI_STYLESETFORE, SCE_C_COMMENTLINE, 0x008000);
        Send(SCI_STYLESETFORE, SCE_C_NUMBER, 0x800000);
        Send(SCI_STYLESETFORE, SCE_C_WORD, 0x0000C0);
        Send(SCI_STYLESETFORE, SCE_C_STRING, 0xA0522D);
        Send(SCI_STYLESETFORE, SCE_C_PREPROCESSOR, 0x800080);
        Send(SCI_STYLESETBOLD, SCE_C_WORD, 1);
        Send(SCI_SETTEXT, 0, (sptr_t)BuildDocument());
    }

    static const char *BuildDocument()
    {
        // 约 360 行、多语法分段（关键字/字符串/注释/数字/预处理）与中文注释。
        static const char *snippet =
            "// SOUI4 ScintillaView 性能基准样本 — 中文注释与语法分段\n"
            "#include <souistd.h>\n"
            "#include <commgr2.h>\n"
            "#define BENCH_MAGIC 0x1f2e3d4c\n"
            "class BenchDocument {\n"
            "public:\n"
            "    explicit BenchDocument(int capacity) : m_size(0), m_data(NULL) {\n"
            "        if (capacity > 0) m_data = new int[capacity];\n"
            "    }\n"
            "    virtual ~BenchDocument() { delete[] m_data; }\n"
            "    bool append(const char *text, int length) {\n"
            "        if (!text || length < 0) return false;\n"
            "        const char *label = \"append::ok\";\n"
            "        for (int i = 0; i < length; ++i) {\n"
            "            int value = (int)text[i] * 37 + BENCH_MAGIC;\n"
            "            if (value < 0) continue;\n"
            "            m_size += 1;\n"
            "        }\n"
            "        return m_size > 0;\n"
            "    }\n"
            "private:\n"
            "    int m_size;\n"
            "    int *m_data;\n"
            "};\n"
            "static void paint_row(int row, const char *style_name) {\n"
            "    /* 多行注释：测量长注释与代码的混排 */\n"
            "    double ratio = 1.25 + row * 0.5;\n"
            "    if (ratio > 10.0) ratio = 10.0;\n"
            "}\n";
        static std::string doc;
        if (doc.empty())
        {
            for (int i = 0; i < 16; ++i)
            {
                char buf[32];
                sprintf(buf, "// ---- block %02d ----\n", i);
                doc += buf;
                doc += snippet;
            }
        }
        return doc.c_str();
    }

    BenchListener listener_;
    ScintillaHeadlessHost *host_;
    void *sci_;
};

struct Case {
    const char *name;
    RECT rc;
    BYTE alpha;
    int iterations;
};

// 逐行复刻 master 分支 SScintillaView::OnPaint。
void PaintMaster(IRenderTarget *pRT, void *sci, const RECT &rcDirty,
                 double *tBackup, double *tEngine, double *tRestore)
{
    CRect rcClient(0, 0, kClientW, kClientH);
    pRT->PushClipRect(&rcClient, RGN_AND);
    pRT->PushClipRect(&rcDirty, RGN_AND);

    SAutoRefPtr<IRenderObj> pFont = pRT->GetCurrentObject(OT_FONT);
    COLORREF crText = pRT->GetTextColor();

    HDC hdc = pRT->GetDC(0);
    CRect rcPaint(rcClient);
    CRect rcClip;
    if (pRT->GetClipBox(&rcClip) == S_OK)
        rcPaint.IntersectRect(&rcClient, &rcClip);

    ALPHAINFO ai;
    const double t0 = NowUs();
    CGdiAlpha::AlphaBackup(hdc, &rcPaint, ai);
    const double t1 = NowUs();

    POINT ptOld;
    POINT ptOrg;
    GetViewportOrgEx(hdc, &ptOrg);
    SetViewportOrgEx(hdc, ptOrg.x + rcClient.left, ptOrg.y + rcClient.top, &ptOld);
    CRect rc = rcPaint;
    rc.MoveToXY(rcPaint.left - rcClient.left, rcPaint.top - rcClient.top);
    const int nOldMode = ::SetGraphicsMode(hdc, GM_COMPATIBLE);
    Scintilla_PaintHeadless(sci, hdc, &rc);
    ::SetGraphicsMode(hdc, nOldMode);
    SetViewportOrgEx(hdc, ptOld.x, ptOld.y, NULL);
    const double t2 = NowUs();

    CGdiAlpha::AlphaRestore(ai);
    const double t3 = NowUs();

    pRT->ReleaseDC(hdc, &rcClient);
    pRT->SelectObject(pFont);
    pRT->SetTextColor(crText);
    pRT->PopClip();
    pRT->PopClip();

    *tBackup = t1 - t0;
    *tEngine = t2 - t1;
    *tRestore = t3 - t2;
}

// 逐行复刻当前分支 SScintillaView::OnPaint。
void PaintNew(IRenderTarget *pRT, void *sci, const RECT &rcDirty, double *tEngine)
{
    CRect rcClient(0, 0, kClientW, kClientH);
    pRT->PushClipRect(&rcClient, RGN_AND);
    pRT->PushClipRect(&rcDirty, RGN_AND);

    CRect rcPaint(rcClient);
    POINT ptOrg;
    pRT->GetViewportOrg(&ptOrg);
    CRect rcClip;
    if (pRT->GetClipBox(&rcClip) == S_OK)
    {
        rcClip.OffsetRect(-ptOrg.x, -ptOrg.y);
        if (!rcPaint.IntersectRect(&rcClient, &rcClip))
            rcPaint.SetRect(0, 0, 0, 0);
    }

    const double t0 = NowUs();
    if (!rcPaint.IsRectEmpty())
    {
        POINT ptOldOrg;
        pRT->OffsetViewportOrg(rcClient.left, rcClient.top, &ptOldOrg);
        CRect rcLocal = rcPaint;
        rcLocal.MoveToXY(rcPaint.left - rcClient.left, rcPaint.top - rcClient.top);
        Scintilla_PaintHeadlessSurface(sci, pRT, &rcLocal);
        pRT->SetViewportOrg(ptOldOrg);
    }
    const double t1 = NowUs();

    pRT->PopClip();
    pRT->PopClip();
    *tEngine = t1 - t0;
}

void PrintStats(const char *label, const Stats &s)
{
    printf("%-14s min=%7.3f  med=%7.3f  p90=%7.3f  mean=%7.3f (ms)\n",
        label, s.minV / 1000.0, s.medV / 1000.0, s.p90V / 1000.0, s.meanV / 1000.0);
}

void RunCase(BenchApp &app, IRenderTarget *pRT, const Case &c)
{
    printf("\n=== %s (dirty=%dx%d, bgAlpha=0x%02X, n=%d) ===\n",
        c.name, (int)(c.rc.right - c.rc.left), (int)(c.rc.bottom - c.rc.top),
        (int)c.alpha, c.iterations);

    const COLORREF bg = RGBA(10, 20, 30, c.alpha);
    CRect rcAll(0, 0, kRTW, kRTH);
    const int warmup = 5;

    // ---- master 路径：内置 GDI Surface ----
    ::SurfaceFactory *pGDI = ::Scintilla_CreateBuiltinGDIFactory();
    if (!pGDI) { printf("ERROR: cannot create GDI factory\n"); return; }
    ::Scintilla_RegisterSurfaceFactory(pGDI);
    pGDI->Release();
    BenchEditor oldEditor(false);
    if (!oldEditor.ok()) { printf("ERROR: cannot create master editor\n"); return; }

    // ClearRect 直接写 DIB 像素（含 alpha 字节），FillSolidRect 走 AlphaBlend
    // 不会把目标 alpha 改为 0x40；这样半透明场景才真实触发 AlphaBackup/Restore。
    pRT->ClearRect(&rcAll, bg);
    const int alphaBeforeMaster = (int)GetAValue(pRT->GetPixel(c.rc.left + 2, c.rc.top + 2));
    for (int i = 0; i < warmup; ++i)
    {
        double b, e, r;
        PaintMaster(pRT, oldEditor.Sci(), c.rc, &b, &e, &r);
    }
    std::vector<double> mTotal, mBackup, mEngine, mRestore;
    for (int i = 0; i < c.iterations; ++i)
    {
        double b, e, r;
        const double t0 = NowUs();
        PaintMaster(pRT, oldEditor.Sci(), c.rc, &b, &e, &r);
        const double t1 = NowUs();
        mTotal.push_back(t1 - t0);
        mBackup.push_back(b);
        mEngine.push_back(e);
        mRestore.push_back(r);
    }
    const int alphaAfterMaster = (int)GetAValue(pRT->GetPixel(c.rc.left + 2, c.rc.top + 2));
    Stats sMaster = Summarize(mTotal);
    Stats sBackup = Summarize(mBackup);
    Stats sMEngine = Summarize(mEngine);
    Stats sRestore = Summarize(mRestore);

    // ---- 新路径：SOUI IRenderTarget Surface ----
    SScintillaSurfaceSOUI_RegisterFactory();
    BenchEditor newEditor(true);
    if (!newEditor.ok()) { printf("ERROR: cannot create new editor\n"); return; }

    pRT->ClearRect(&rcAll, bg);
    const int alphaBeforeNew = (int)GetAValue(pRT->GetPixel(c.rc.left + 2, c.rc.top + 2));
    for (int i = 0; i < warmup; ++i)
    {
        double e;
        PaintNew(pRT, newEditor.Sci(), c.rc, &e);
    }
    std::vector<double> nTotal;
    for (int i = 0; i < c.iterations; ++i)
    {
        double e;
        const double t0 = NowUs();
        PaintNew(pRT, newEditor.Sci(), c.rc, &e);
        const double t1 = NowUs();
        nTotal.push_back(t1 - t0);
    }
    const int alphaAfterNew = (int)GetAValue(pRT->GetPixel(c.rc.left + 2, c.rc.top + 2));
    Stats sNew = Summarize(nTotal);

    printf("master total : "); PrintStats("total", sMaster);
    printf("  |- backup  : "); PrintStats("alpha", sBackup);
    printf("  |- engine  : "); PrintStats("GDI", sMEngine);
    printf("  |- restore : "); PrintStats("alpha", sRestore);
    printf("new    total : "); PrintStats("total", sNew);
    printf("alpha@(%d,%d): before=0x%02X master=0x%02X new=0x%02X (bg=0x%02X)\n",
        (int)c.rc.left + 2, (int)c.rc.top + 2,
        alphaBeforeMaster, alphaAfterMaster, alphaAfterNew, (int)c.alpha);
    printf("SPEEDUP median=%.2fx  mean=%.2fx  (master/new)\n",
        sMaster.medV / sNew.medV, sMaster.meanV / sNew.meanV);
    printf("ALPHA_OVERHEAD median=%.3f ms (%.1f%% of master)\n",
        (sBackup.medV + sRestore.medV) / 1000.0,
        (sBackup.medV + sRestore.medV) * 100.0 / sMaster.medV);
}

// 针对 SurfaceSOUI 两个主要热点的微基准：
//   1) MeasureWidths 逐字符 MeasureText + 前缀字符串累加，vs 一次性字形宽度；
//   2) DrawTextCommon 的 ETO_CLIPPED 每次 PushClipRect/PopClip 导致 GDI 后端
//      RestoreDC，使 pen/brush/font 缓存全部失效。
void RunMicroBenchmarks(BenchApp &app, IRenderTarget *pRT, RenderBackend backend)
{
    printf("\n=== Micro benchmarks (80-char line, 200 repetitions) ===\n");
    LOGFONT lf;
    memset(&lf, 0, sizeof(lf));
    lf.lfHeight = -16;
    lf.lfCharSet = DEFAULT_CHARSET;
    wcscpy(lf.lfFaceName, L"Arial");
    SAutoRefPtr<IFontS> pFont;
    if (!app.renderFactory->CreateFont(&pFont, &lf))
    {
        printf("ERROR: CreateFont failed\n");
        return;
    }
    pRT->SelectObject(pFont);

    static const char *line =
        "    const int value = compute_hash(name, length) * 37 + 0x1f2e3d4c; // note";
    const int len = (int)strlen(line);
    const int reps = 200;

    pRT->SetTextColor(RGBA(0, 0, 0, 0xFF));
    SStringT strT = S_CA2T(SStringA(line, len), CP_UTF8);
    // 原生 GDI 参考项只在 GDI 后端有意义；D2D/Skia 的 GetDC 走的是位图互操作，
    // 所选字体与 RT 不一致，不能作为同字体参考。
    HDC hdcBench = (backend == kBackendGDI) ? pRT->GetDC(0) : NULL;

    std::vector<double> perChar, wholeString, exPointEx, gdiExPoint, clipPushPop, objRebuild, rtTextOut, gdiTextOut;
    for (int i = 0; i < reps; ++i)
    {
        SStringT prefix;
        double t0 = NowUs();
        for (int k = 0; k < len; ++k)
        {
            prefix += (TCHAR)line[k];
            SIZE sz = { 0, 0 };
            pRT->MeasureText(prefix, prefix.GetLength(), &sz);
        }
        perChar.push_back(NowUs() - t0);

        t0 = NowUs();
        {
            SIZE sz = { 0, 0 };
            pRT->MeasureText(strT, strT.GetLength(), &sz);
        }
        wholeString.push_back(NowUs() - t0);

        t0 = NowUs();
        {
            int dx[128];
            SIZE sz = { 0, 0 };
            pRT->MeasureTextEx(strT, strT.GetLength(), dx, &sz, NULL);
        }
        exPointEx.push_back(NowUs() - t0);

        if (hdcBench)
        {
            t0 = NowUs();
            {
                int lpDx[128];
                SIZE sz = { 0, 0 };
                ::GetTextExtentExPointA(hdcBench, line, len, 0, NULL, lpDx, &sz);
            }
            gdiExPoint.push_back(NowUs() - t0);
        }

        CRect rc(0, 0, 100, 20);
        t0 = NowUs();
        pRT->PushClipRect(&rc, RGN_AND);
        pRT->PopClip();
        clipPushPop.push_back(NowUs() - t0);

        t0 = NowUs();
        SAutoRefPtr<IPenS> pPen;
        SAutoRefPtr<IBrushS> pBrush;
        pRT->CreatePen(PS_SOLID, RGB(0, 0, 0), 1, &pPen);
        pRT->CreateSolidColorBrush(RGB(255, 255, 255), &pBrush);
        pRT->SelectObject(pPen);
        pRT->SelectObject(pBrush);
        pRT->SelectObject(pFont);
        objRebuild.push_back(NowUs() - t0);

        t0 = NowUs();
        pRT->TextOut(0, 0, strT, strT.GetLength());
        rtTextOut.push_back(NowUs() - t0);

        if (hdcBench)
        {
            t0 = NowUs();
            ::TextOutA(hdcBench, 0, 0, line, len);
            gdiTextOut.push_back(NowUs() - t0);
        }
    }
    if (hdcBench)
        pRT->ReleaseDC(hdcBench, NULL);
    Stats s1 = Summarize(perChar);
    Stats s2 = Summarize(wholeString);
    Stats s2b = Summarize(exPointEx);
    Stats s4 = Summarize(clipPushPop);
    Stats s5 = Summarize(objRebuild);
    Stats s6 = Summarize(rtTextOut);
    printf("MeasureWidths-like (per-char MeasureText): "); PrintStats("perChar", s1);
    printf("Single MeasureText (whole line)         : "); PrintStats("whole", s2);
    printf("IRenderTarget::MeasureTextEx (whole line): "); PrintStats("exPointEx", s2b);
    printf("PushClipRect + PopClip                  : "); PrintStats("clip", s4);
    printf("Recreate pen/brush/font after RestoreDC : "); PrintStats("objects", s5);
    printf("IRenderTarget::TextOut (whole line)     : "); PrintStats("rtText", s6);
    if (!gdiExPoint.empty() && !gdiTextOut.empty())
    {
        Stats s3 = Summarize(gdiExPoint);
        Stats s7 = Summarize(gdiTextOut);
        printf("GDI GetTextExtentExPoint (whole line)   : "); PrintStats("exPoint", s3);
        printf("GDI ::TextOut (whole line)              : "); PrintStats("gdiText", s7);
        printf("perChar / exPoint = %.1fx, rtText / gdiText = %.1fx\n",
            s1.medV / s3.medV, s6.medV / s7.medV);
    }
    printf("perChar / single = %.1fx, perChar / MeasureTextEx = %.1fx\n",
        s1.medV / s2.medV, s1.medV / s2b.medV);
}

} // namespace

int main(int argc, char **argv)
{
    RenderBackend backend = kBackendSkia;
    for (int a = 1; a < argc; ++a)
    {
        if (strcmp(argv[a], "--render=gdi") == 0)
            backend = kBackendGDI;
        else if (strcmp(argv[a], "--render=skia") == 0)
            backend = kBackendSkia;
        else if (strcmp(argv[a], "--render=d2d") == 0)
            backend = kBackendD2D;
    }
    printf("RENDER_BACKEND = %s\n", BackendName(backend));
    BenchApp app(backend);
    if (!app.renderFactory)
    {
        printf("ERROR: CreateRenderFactory failed\n");
        return 1;
    }
    SAutoRefPtr<IRenderTarget> pRT;
    if (!app.renderFactory->CreateRenderTarget(&pRT, kRTW, kRTH))
    {
        printf("ERROR: CreateRenderTarget failed\n");
        return 1;
    }
    if (!::Scintilla_GetSurfaceFactory())
    {
        printf("ERROR: Platform_Initialise did not create a factory\n");
        return 1;
    }

    Case cases[] = {
        { "Full opaque",       { 0,   0,   800, 600 }, 0xFF, 40 },
        { "Full translucent",  { 0,   0,   800, 600 }, 0x40, 40 },
        { "Line opaque",       { 0, 120,   800, 138 }, 0xFF, 150 },
        { "Line translucent",  { 0, 120,   800, 138 }, 0x40, 150 },
        { "Caret opaque",      { 80, 120,   96, 138 }, 0xFF, 300 },
        { "Caret translucent", { 80, 120,   96, 138 }, 0x40, 300 }
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        RunCase(app, pRT, cases[i]);
    RunMicroBenchmarks(app, pRT, backend);
    return 0;
}
