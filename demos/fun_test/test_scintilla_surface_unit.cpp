/**
 * SScintillaView 的 SOUI SurfaceFactory 文本测量回归用例。
 *
 * Scintilla 文档以 UTF-8 保存，SurfaceSOUI::MeasureWidths 把输入字符转成
 * TCHAR 序列交给 IRenderTarget::MeasureTextEx。Linux/macOS 的非 Unicode 构建里
 * TCHAR 是 char（UTF-8 字节），Windows Unicode 构建里 TCHAR 是 wchar_t
 * （UTF-16 码元）：一个字符可能对应多个 TCHAR。修复前把每个 TCHAR 都当成
 * 独立输入字符并重复累加字节跨度，多字节字符之后的位置全部错位，行尾光标
 * 落在行中间。
 *
 * 同时校验 IRenderTarget::MeasureTextEx 的 pDx 契约：按 Unicode 字符（而非
 * TCHAR）输出累计结束位置，pCharCount 返回字符数，与 Scintilla 输入字符一一
 * 对应，无需在两端来回换算 TCHAR 跨度。
 */

#include <gtest/gtest.h>
#include <souistd.h>
#include <commgr2.h>
#include <Scintilla.h>
#include <ScintillaHeadless.h>
#include <Platform.h>
#include <SurfaceFactory.h>
#include <SScintillaSurfaceSOUI.h>
#include <SScintillaView.h>
#include <string/strcpcvt.h>
#include <vector>

using namespace SOUI;

namespace
{

#ifdef _WIN32
#define SCINTILLA_SURFACE_TEST_WCHAR_ENC enc_utf16
#else
#define SCINTILLA_SURFACE_TEST_WCHAR_ENC enc_utf32
#endif

class ScintillaSurfaceTestApp
{
public:
    explicit ScintillaSurfaceTestApp(int backend) : app_(NULL)
    {
        ::Platform_Initialise(::GetModuleHandle(NULL));
        BOOL created = FALSE;
        if (backend == 2)
            created = comMgr_.CreateRender_D2D((IObjRef **)&renderFactory);
        else if (backend == 1)
            created = comMgr_.CreateRender_Skia((IObjRef **)&renderFactory);
        else
            created = comMgr_.CreateRender_GDI((IObjRef **)&renderFactory);
        if (created && renderFactory)
        {
            app_ = new SApplication(renderFactory, NULL);
            static const wchar_t kSkinXml[] = L"<skin><scrollbar name=\"_skin.sys.scrollbar\"/></skin>";
            SXmlDoc skinDoc;
            skinDoc.load_buffer(kSkinXml, sizeof(kSkinXml) - sizeof(wchar_t),
                xml_parse_default, SCINTILLA_SURFACE_TEST_WCHAR_ENC);
            SXmlNode skinNode = skinDoc.root().child(L"skin");
            if (skinNode)
                GETUIDEF->GetBuiltinSkinPool()->LoadSkins(&skinNode);
        }
    }

    ~ScintillaSurfaceTestApp()
    {
        delete app_;
        ::Platform_Finalise();
    }

    bool ok() const { return app_ != NULL && renderFactory != NULL; }

    SComMgr2 comMgr_;
    SAutoRefPtr<IRenderFactory> renderFactory;
    SApplication *app_;
};

class ScintillaSurfaceTestListener : public ScintillaHeadlessListener
{
public:
    virtual PRectangle GetClientRectangle() const
    {
        return PRectangle(0, 0, 400, 120);
    }

    virtual void GetIMEWindowOffset(int *px, int *py) const
    {
        if (px)
            *px = 0;
        if (py)
            *py = 0;
    }
};

class ScintillaSurfaceTestEditor
{
public:
    ScintillaSurfaceTestEditor() : m_sci(NULL), m_host(NULL)
    {
        m_host = new ScintillaHeadlessHost((HWND)1, 0, &m_listener);
        m_sci = Scintilla_CreateHeadlessSurface(m_host);
        if (m_sci)
        {
            Send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
            Send(SCI_STYLESETFONT, STYLE_DEFAULT, (sptr_t)"Arial");
            Send(SCI_STYLESETSIZE, STYLE_DEFAULT, 16);
            Send(SCI_STYLECLEARALL, 0, 0);
        }
    }

    ~ScintillaSurfaceTestEditor()
    {
        if (m_sci)
            Scintilla_DestroyHeadless(m_sci);
        delete m_host;
    }

    bool ok() const { return m_sci != NULL; }

    sptr_t Send(unsigned int msg, uptr_t wParam = 0, sptr_t lParam = 0)
    {
        return Scintilla_DirectFunction(m_sci, msg, wParam, lParam);
    }

private:
    ScintillaSurfaceTestListener m_listener;
    ScintillaHeadlessHost *m_host;
    void *m_sci;
};

} // namespace

TEST(scintilla_surface, measure_text_ex_returns_dx_for_every_character)
{
    // "“”$left"：两个 3 字节 UTF-8 引号 + 5 个 ASCII 字符。
    const char *utf8 = "\xE2\x80\x9C\xE2\x80\x9D" "$left";
    for (int backend = 0; backend < 3; ++backend)
    {
        ScintillaSurfaceTestApp app(backend);
        if (!app.ok())
            continue;

        SAutoRefPtr<IRenderTarget> pRT;
        ASSERT_TRUE(app.renderFactory->CreateRenderTarget(&pRT, 240, 100));
        SAutoRefPtr<IFontS> pFont;
        LOGFONT lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfHeight = -16;
        _tcscpy(lf.lfFaceName, _T("Arial"));
        ASSERT_TRUE(app.renderFactory->CreateFont(&pFont, &lf));
        pRT->SelectObject(pFont);

        SStringT str = S_CA2T(SStringA(utf8), CP_UTF8);
        const int len = str.GetLength();
        ASSERT_GT(len, 0);
        std::vector<int> dx((size_t)len, 0);
        int nChars = 0;
        SIZE sz = { 0, 0 }, szEx = { 0, 0 };
        EXPECT_EQ(S_OK, pRT->MeasureTextEx(str, len, &dx[0], &szEx, &nChars));
        EXPECT_EQ(S_OK, pRT->MeasureText(str, len, &sz));

        // “”$left 共 7 个字符；dx 按字符下标给出累计结束位置，与 TCHAR 数量无关。
        EXPECT_EQ(7, nChars) << "backend=" << backend;
        for (int i = 0; i < nChars; ++i)
            EXPECT_GT(dx[(size_t)i], 0) << "backend=" << backend << " i=" << i;
        for (int i = 1; i < nChars; ++i)
            EXPECT_GE(dx[(size_t)i], dx[(size_t)i - 1]) << "backend=" << backend << " i=" << i;
        EXPECT_EQ(sz.cx, dx[(size_t)(nChars - 1)]) << "backend=" << backend;
        EXPECT_EQ(sz.cx, szEx.cx) << "backend=" << backend;

        // 第 0 个字符就是左引号，其累计宽度应等于单独测量左引号的宽度。
        const SStringT leftQuote = S_CA2T(SStringA("\xE2\x80\x9C"), CP_UTF8);
        SIZE szQuote = { 0, 0 };
        EXPECT_EQ(S_OK, pRT->MeasureText(leftQuote, leftQuote.GetLength(), &szQuote));
        EXPECT_EQ(szQuote.cx, dx[0]) << "backend=" << backend;
    }
}

TEST(scintilla_surface, measure_text_ex_aw_versions)
{
    // 显式 A/W 接口：A 版按 CP_ACP 字节（POSIX 下为 UTF-8）解释，W 版按 WCHAR
    // 解释；ASCII 文本两版结果一致，W 版对 UTF-16 代理对按一个字符计。
    for (int backend = 0; backend < 3; ++backend)
    {
        ScintillaSurfaceTestApp app(backend);
        if (!app.ok())
            continue;

        SAutoRefPtr<IRenderTarget> pRT;
        ASSERT_TRUE(app.renderFactory->CreateRenderTarget(&pRT, 240, 100));
        SAutoRefPtr<IFontS> pFont;
        LOGFONT lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfHeight = -16;
        _tcscpy(lf.lfFaceName, _T("Arial"));
        ASSERT_TRUE(app.renderFactory->CreateFont(&pFont, &lf));
        pRT->SelectObject(pFont);

        const char *ascii = "left";
        std::vector<int> dxA(4, 0);
        int nCharsA = 0;
        SIZE szA = { 0, 0 };
        ASSERT_EQ(S_OK, pRT->MeasureTextExA(ascii, 4, &dxA[0], &szA, &nCharsA)) << "backend=" << backend;
        EXPECT_EQ(4, nCharsA) << "backend=" << backend;
        EXPECT_EQ(szA.cx, dxA[3]) << "backend=" << backend;

        const SStringW wideAscii(L"left");
        std::vector<int> dxW(4, 0);
        int nCharsW = 0;
        SIZE szW = { 0, 0 };
        ASSERT_EQ(S_OK, pRT->MeasureTextExW(wideAscii, 4, &dxW[0], &szW, &nCharsW)) << "backend=" << backend;
        EXPECT_EQ(4, nCharsW) << "backend=" << backend;
        EXPECT_EQ(szA.cx, szW.cx) << "backend=" << backend;
        for (int i = 0; i < 4; ++i)
            EXPECT_EQ(dxA[(size_t)i], dxW[(size_t)i]) << "backend=" << backend << " i=" << i;

        // 代理对（非 BMP）在 W 版里必须算一个字符。
        SStringW wideEmoji;
        wideEmoji.AppendChar(L'x');
#if defined(_WIN32)
        wideEmoji.AppendChar((wchar_t)0xD83D);
        wideEmoji.AppendChar((wchar_t)0xDE00);
#else
        wideEmoji.AppendChar((wchar_t)0x1F600);
#endif
        wideEmoji.AppendChar(L'y');
        const int emojiLen = wideEmoji.GetLength();
        std::vector<int> dxE((size_t)emojiLen, 0);
        SIZE szE = { 0, 0 };
        int nCharsE = 0;
        ASSERT_EQ(S_OK, pRT->MeasureTextExW(wideEmoji, emojiLen, &dxE[0], &szE, &nCharsE)) << "backend=" << backend;
        EXPECT_EQ(3, nCharsE) << "backend=" << backend;
        EXPECT_EQ(szE.cx, dxE[2]) << "backend=" << backend;
        EXPECT_GT(dxE[1], dxE[0]) << "backend=" << backend;
        EXPECT_GT(dxE[2], dxE[1]) << "backend=" << backend;
    }
}

TEST(scintilla_surface, multibyte_line_end_caret_matches_text_width)
{
    // demo 中复现问题的文本：`"<tab>3<tab>“”$left`
    const char *text = "\"\t3\t\xE2\x80\x9C\xE2\x80\x9D" "$left";
    const char *leftQuote = "\xE2\x80\x9C";
    const char *rightQuote = "\xE2\x80\x9D";
    const int byteLen = 15;

    for (int backend = 0; backend < 3; ++backend)
    {
        ScintillaSurfaceTestApp app(backend);
        if (!app.ok())
            continue;
        SScintillaSurfaceSOUI_RegisterFactory();
        ASSERT_TRUE(Scintilla_GetSurfaceFactory() != NULL);
        ASSERT_EQ(SC_TECHNOLOGY_HOST, Scintilla_GetSurfaceFactory()->GetTechnology());

        ScintillaSurfaceTestEditor editor;
        ASSERT_TRUE(editor.ok());
        editor.Send(SCI_SETTEXT, 0, (sptr_t)text);
        ASSERT_EQ(byteLen, (int)editor.Send(SCI_GETLENGTH, 0, 0));

        // 光标在行尾时的 x 必须等于最后一个字符 't' 的结束位置。
        const int xEnd = (int)editor.Send(SCI_POINTXFROMPOSITION, 0, byteLen);
        const int xBeforeLeft = (int)editor.Send(SCI_POINTXFROMPOSITION, 0, 11);
        const int leftWidth = (int)editor.Send(SCI_TEXTWIDTH, 0, (sptr_t)"left");
        EXPECT_NEAR(static_cast<double>(leftWidth),
                    static_cast<double>(xEnd - xBeforeLeft), 1.0) << "backend=" << backend;

        // 每个多字节字符的跨度必须等于它自身的宽度，且其各字节共享结束位置。
        const int xBeforeLeftQuote = (int)editor.Send(SCI_POINTXFROMPOSITION, 0, 4);
        const int xAfterLeftQuote = (int)editor.Send(SCI_POINTXFROMPOSITION, 0, 7);
        const int leftQuoteWidth = (int)editor.Send(SCI_TEXTWIDTH, 0, (sptr_t)leftQuote);
        EXPECT_NEAR(static_cast<double>(leftQuoteWidth),
                    static_cast<double>(xAfterLeftQuote - xBeforeLeftQuote), 1.0) << "backend=" << backend;
        EXPECT_EQ(xAfterLeftQuote, (int)editor.Send(SCI_POINTXFROMPOSITION, 0, 5)) << "backend=" << backend;
        EXPECT_EQ(xAfterLeftQuote, (int)editor.Send(SCI_POINTXFROMPOSITION, 0, 6)) << "backend=" << backend;

        const int xAfterRightQuote = (int)editor.Send(SCI_POINTXFROMPOSITION, 0, 10);
        const int rightQuoteWidth = (int)editor.Send(SCI_TEXTWIDTH, 0, (sptr_t)rightQuote);
        EXPECT_NEAR(static_cast<double>(rightQuoteWidth),
                    static_cast<double>(xAfterRightQuote - xAfterLeftQuote), 1.0) << "backend=" << backend;

        // 整行所有位置的 x 必须单调不减。
        int prevX = -1;
        for (int pos = 0; pos <= byteLen; ++pos)
        {
            const int x = (int)editor.Send(SCI_POINTXFROMPOSITION, 0, pos);
            EXPECT_GE(x, prevX) << "backend=" << backend << " pos=" << pos;
            prevX = x;
        }

        // 非 BMP 字符（UTF-8 4 字节 / UTF-16 代理对）也必须独占自己的宽度。
        const char *emojiText = "x\xF0\x9F\x98\x80y";
        const char *emoji = "\xF0\x9F\x98\x80";
        editor.Send(SCI_SETTEXT, 0, (sptr_t)emojiText);
        ASSERT_EQ(6, (int)editor.Send(SCI_GETLENGTH, 0, 0));
        const int xBeforeEmoji = (int)editor.Send(SCI_POINTXFROMPOSITION, 0, 1);
        const int xAfterEmoji = (int)editor.Send(SCI_POINTXFROMPOSITION, 0, 5);
        const int xAfterTail = (int)editor.Send(SCI_POINTXFROMPOSITION, 0, 6);
        const int emojiWidth = (int)editor.Send(SCI_TEXTWIDTH, 0, (sptr_t)emoji);
        const int tailWidth = (int)editor.Send(SCI_TEXTWIDTH, 0, (sptr_t)"y");
        EXPECT_NEAR(static_cast<double>(emojiWidth),
                    static_cast<double>(xAfterEmoji - xBeforeEmoji), 1.0) << "backend=" << backend;
        EXPECT_NEAR(static_cast<double>(tailWidth),
                    static_cast<double>(xAfterTail - xAfterEmoji), 1.0) << "backend=" << backend;
    }
}

TEST(scintilla_surface, draw_text_aw_versions)
{
    // 绘制链路 A/W：ASCII 下两版 DT_CALCRECT 结果一致且都能实际绘制；CJK 与
    // 非 BMP 字符在 W 版（Windows UTF-16 代理对 / POSIX UTF-32）与 A 版
    // （Windows CP_ACP / POSIX UTF-8）下都能正常返回。
    for (int backend = 0; backend < 3; ++backend)
    {
        ScintillaSurfaceTestApp app(backend);
        if (!app.ok())
            continue;

        SAutoRefPtr<IRenderTarget> pRT;
        ASSERT_TRUE(app.renderFactory->CreateRenderTarget(&pRT, 240, 100)) << "backend=" << backend;
        SAutoRefPtr<IFontS> pFont;
        LOGFONT lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfHeight = -16;
        _tcscpy(lf.lfFaceName, _T("Arial"));
        ASSERT_TRUE(app.renderFactory->CreateFont(&pFont, &lf)) << "backend=" << backend;
        pRT->SelectObject(pFont);

        const UINT uCalc = DT_LEFT | DT_TOP | DT_SINGLELINE | DT_CALCRECT;
        RECT rcA = { 0, 0, 0, 0 };
        RECT rcW = { 0, 0, 0, 0 };
        ASSERT_EQ(S_OK, pRT->DrawTextA("left", 4, &rcA, uCalc)) << "backend=" << backend;
        ASSERT_EQ(S_OK, pRT->DrawTextW(L"left", 4, &rcW, uCalc)) << "backend=" << backend;
        EXPECT_GT(rcA.right - rcA.left, 0) << "backend=" << backend;
        EXPECT_EQ(rcA.right - rcA.left, rcW.right - rcW.left) << "backend=" << backend;
        EXPECT_EQ(rcA.bottom - rcA.top, rcW.bottom - rcW.top) << "backend=" << backend;

        const RECT rcDraw = { 0, 0, 160, 24 };
        RECT rc1 = rcDraw;
        RECT rc2 = rcDraw;
        EXPECT_EQ(S_OK, pRT->DrawTextA("left", 4, &rc1, DT_LEFT | DT_TOP | DT_SINGLELINE)) << "backend=" << backend;
        EXPECT_EQ(S_OK, pRT->DrawTextW(L"left", 4, &rc2, DT_LEFT | DT_TOP | DT_SINGLELINE)) << "backend=" << backend;

        // A 版输入在 Windows 为 CP_ACP 字节、POSIX 为 UTF-8 字节。
        const SStringW cjk = S_CA2W(SStringA("\xE4\xB8\xAD\xE6\x96\x87"), CP_UTF8);
        const SStringA cjkA = S_CW2A(cjk, CP_ACP);
        EXPECT_EQ(S_OK, pRT->TextOutA(4, 4, cjkA, cjkA.GetLength())) << "backend=" << backend;
        EXPECT_EQ(S_OK, pRT->TextOutW(4, 4, cjk, cjk.GetLength())) << "backend=" << backend;
        RECT rc3 = rcDraw;
        EXPECT_EQ(S_OK, pRT->DrawTextW(cjk, cjk.GetLength(), &rc3, DT_LEFT | DT_TOP | DT_SINGLELINE)) << "backend=" << backend;

        // 非 BMP 字符：W 版 Windows 为 UTF-16 代理对、POSIX 为 UTF-32 码点。
        SStringW emoji;
        emoji.AppendChar(L'x');
#if defined(_WIN32)
        emoji.AppendChar((wchar_t)0xD83D);
        emoji.AppendChar((wchar_t)0xDE00);
#else
        emoji.AppendChar((wchar_t)0x1F600);
#endif
        emoji.AppendChar(L'y');
        EXPECT_EQ(S_OK, pRT->TextOutW(4, 30, emoji, emoji.GetLength())) << "backend=" << backend;
        RECT rc4 = rcDraw;
        EXPECT_EQ(S_OK, pRT->DrawTextW(emoji, emoji.GetLength(), &rc4, DT_LEFT | DT_TOP | DT_SINGLELINE)) << "backend=" << backend;
    }
}
