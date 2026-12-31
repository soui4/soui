/**
 * SScintillaView 的 SOUI 原生渲染后端回归用例。
 *
 * 旧的 headless 绘制路径通过 IRenderTarget::GetDC 拿到 HDC 后直接调用
 * Scintilla 的 GDI Surface，GDI 写像素时会把 32bpp 位图的 alpha 清零，
 * 只能靠 AlphaBackup/AlphaRestore 在每次绘制前后整块备份/恢复。
 * 新路径注册 SurfaceSOUI，让 Scintilla 的 Surface 抽象直接落到
 * IRenderTarget 上，完全不索取 HDC，由 SOUI 渲染后端自行维护 alpha。
 *
 * 这里用无头 SApplication + 离屏 IRenderTarget 驱动一次真实排版绘制，断言：
 * 1) 文字确实被绘制（绘制区域出现非背景像素）；
 * 2) 绘制区域 alpha 未被 GDI 清零（保持不透明）；
 * 3) 绘制矩形之外的半透明像素 alpha 保持原值；
 * 4) 渲染目标状态（字体/文本颜色）在绘制后恢复。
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
#include <vector>

using namespace SOUI;

namespace {

#ifdef _WIN32
#define SCINTILLA_TEST_WCHAR_ENC enc_utf16
#else
#define SCINTILLA_TEST_WCHAR_ENC enc_utf32
#endif

// Minimal headless SApplication harness, kept local so this test does not
// depend on fun_test's internal test_container.h.
class ScintillaHeadlessApp
{
public:
    explicit ScintillaHeadlessApp(int backend = 0) : app_(NULL), finalisePlatform(true)
    {
        // 静态库契约：外部主动初始化 Scintilla 平台，释放由析构中的 Finalise 完成。
        ::Platform_Initialise(::GetModuleHandle(NULL));
        BOOL created = FALSE;
        if (backend == 2)
            created = comMgr_.CreateRender_D2D((IObjRef **)&renderFactory);
        else if (backend == 1)
            created = comMgr_.CreateRender_Skia((IObjRef **)&renderFactory);
        else
            created = comMgr_.CreateRender_GDI((IObjRef **)&renderFactory);
        EXPECT_TRUE(created);
        app_ = new SApplication(renderFactory, NULL);
        static const wchar_t kSkinXml[] = L"<skin><scrollbar name=\"_skin.sys.scrollbar\"/></skin>";
        SXmlDoc skinDoc;
        EXPECT_TRUE(skinDoc.load_buffer(kSkinXml, sizeof(kSkinXml) - sizeof(wchar_t),
            xml_parse_default, SCINTILLA_TEST_WCHAR_ENC));
        SXmlNode skinNode = skinDoc.root().child(L"skin");
        EXPECT_TRUE(skinNode);
        if (skinNode)
            GETUIDEF->GetBuiltinSkinPool()->LoadSkins(&skinNode);
    }
    ~ScintillaHeadlessApp()
    {
        delete app_;
        if (finalisePlatform)
            ::Platform_Finalise();
    }
    bool finalisePlatform;
    SComMgr2 comMgr_;
    SAutoRefPtr<IRenderFactory> renderFactory;
    SApplication *app_;
};

class SOUISurfaceListener : public ScintillaHeadlessListener
{
public:
    virtual PRectangle GetClientRectangle() const
    {
        return PRectangle(0, 0, 200, 80);
    }
    virtual void GetIMEWindowOffset(int *px, int *py) const
    {
        if (px) *px = 0;
        if (py) *py = 0;
    }
};

class SOUISurfaceEditor
{
public:
    SOUISurfaceEditor() : m_sci(NULL), m_host(NULL)
    {
        m_host = new ScintillaHeadlessHost((HWND)1, 0, &m_listener);
        m_sci = Scintilla_CreateHeadlessSurface(m_host);
        if (m_sci)
        {
            Send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
            Send(SCI_STYLESETFONT, STYLE_DEFAULT, (sptr_t)"Arial");
            Send(SCI_STYLESETSIZE, STYLE_DEFAULT, 16);
            Send(SCI_STYLECLEARALL, 0, 0);
            Send(SCI_SETTEXT, 0, (sptr_t)"Hello SOUI Surface");
        }
    }
    ~SOUISurfaceEditor()
    {
        if (m_sci)
            Scintilla_DestroyHeadless(m_sci);
        delete m_host;
    }
    bool ok() const { return m_sci != NULL; }
    void *Sci() const { return m_sci; }
    sptr_t Send(unsigned int msg, uptr_t wParam = 0, sptr_t lParam = 0)
    {
        return Scintilla_DirectFunction(m_sci, msg, wParam, lParam);
    }
private:
    SOUISurfaceListener m_listener;
    ScintillaHeadlessHost *m_host;
    void *m_sci;
};

} // namespace

TEST(scintilla_soui_surface, paints_through_render_target_without_zeroing_alpha)
{
    ScintillaHeadlessApp app;
    SScintillaSurfaceSOUI_RegisterFactory();
    ASSERT_TRUE(Scintilla_GetSurfaceFactory() != NULL);
    ASSERT_EQ(SC_TECHNOLOGY_HOST, Scintilla_GetSurfaceFactory()->GetTechnology());

    SAutoRefPtr<IRenderTarget> pRT;
    ASSERT_TRUE(app.renderFactory->CreateRenderTarget(&pRT, 240, 100));
    CRect rcAll(0, 0, 240, 100);
    // 半透明底：若走 HDC + GDI，绘制区域的 alpha 会被清零为 0。
    pRT->FillSolidRect(&rcAll, RGBA(10, 20, 30, 0x40));
    EXPECT_EQ(0x40, (int)GetAValue(pRT->GetPixel(220, 90)));

    SAutoRefPtr<IRenderObj> pOldFont = pRT->GetCurrentObject(OT_FONT);
    COLORREF crOldText = pRT->GetTextColor();

    SOUISurfaceEditor editor;
    ASSERT_TRUE(editor.ok());
    EXPECT_EQ((sptr_t)SC_TECHNOLOGY_HOST, editor.Send(SCI_GETTECHNOLOGY, 0, 0));

    CRect rcPaint(0, 0, 200, 80);
    pRT->BeginDraw();
    Scintilla_PaintHeadlessSurface(editor.Sci(), pRT, &rcPaint);
    pRT->EndDraw();

    // 文字被真实绘制：绘制区域内至少出现一个非底色的像素。
    int nDrawn = 0;
    int nZeroAlpha = 0;
    for (int y = 0; y < 80; ++y)
    {
        for (int x = 0; x < 200; ++x)
        {
            COLORREF cr = pRT->GetPixel(x, y);
            if (cr != RGBA(10, 20, 30, 0x40))
                ++nDrawn;
            if (GetAValue(cr) == 0)
                ++nZeroAlpha;
        }
    }
    EXPECT_GT(nDrawn, 0);
    EXPECT_EQ(0, nZeroAlpha);
    // 绘制矩形之外的半透明像素不受影响。
    EXPECT_EQ(0x40, (int)GetAValue(pRT->GetPixel(220, 90)));

    // SurfaceSOUI 在 Release 时还原渲染目标对象状态。
    SAutoRefPtr<IRenderObj> pFont = pRT->GetCurrentObject(OT_FONT);
    EXPECT_EQ((IRenderObj *)pOldFont, (IRenderObj *)pFont);
    EXPECT_EQ(crOldText, pRT->GetTextColor());
}

TEST(scintilla_soui_surface, measure_widths_returns_cumulative_positions)
{
    ScintillaHeadlessApp app;
    SScintillaSurfaceSOUI_RegisterFactory();

    SAutoRefPtr<IRenderTarget> pRT;
    ASSERT_TRUE(app.renderFactory->CreateRenderTarget(&pRT, 240, 100));

    ::Surface *pSurface = ::Surface::Allocate();
    ASSERT_TRUE(pSurface != NULL);
    pSurface->Init((::SurfaceID)(void *)pRT, (::WindowID)1);
    pSurface->SetUnicodeMode(true);

    ::Font font;
    font.Create(::FontParameters("Arial", 16, 400, false, 0, SC_TECHNOLOGY_HOST, 0));

    const char *szText = "int main()";
    const int len = (int)strlen(szText);
    ::XYPOSITION positions[32];
    pSurface->MeasureWidths(font, szText, len, positions);
    const ::XYPOSITION totalWidth = pSurface->WidthText(font, szText, len);

    // 累计位置必须单调递增，且最后一个字符的结束位置等于整串宽度。
    EXPECT_GT(positions[0], 0.0f);
    for (int i = 1; i < len; ++i)
        EXPECT_GE(positions[i], positions[i - 1]);
    EXPECT_NEAR(totalWidth, positions[len - 1], 1.0f);
    // 曾经的缺陷：写入单字符宽度，导致所有字符定位回退、语法分段重叠。
    EXPECT_GT(positions[len - 1], positions[0] * 3.0f);

    const char *szUtf8 = "\xe4\xb8\xad\xe6\x96\x87" "abc";
    const int utf8Len = (int)strlen(szUtf8);
    pSurface->MeasureWidths(font, szUtf8, utf8Len, positions);
    EXPECT_GT(positions[0], 0.0f);
    EXPECT_EQ(positions[0], positions[1]);
    EXPECT_EQ(positions[1], positions[2]);
    EXPECT_EQ(positions[3], positions[4]);
    EXPECT_EQ(positions[4], positions[5]);
    EXPECT_GT(positions[6], positions[5]);
    EXPECT_NEAR(pSurface->WidthText(font, szUtf8, utf8Len), positions[utf8Len - 1], 1.0f);

    pSurface->Reset();
    delete pSurface;
    font.Release();
}

TEST(scintilla_soui_surface, factory_registry_dispatches_builtin_and_host_backends)
{
    ScintillaHeadlessApp app;
    SScintillaSurfaceSOUI_RegisterFactory();

    // 外部工厂先注册时，Platform_Initialise 不再实例化内置后端；
    // 单一工厂同时负责 Surface 与字体分配。
    ::Surface *pHostSurface = ::Surface::Allocate();
    ASSERT_TRUE(pHostSurface != NULL);

    ::SurfaceFactory *pHost = ::Scintilla_GetSurfaceFactory();
    ASSERT_TRUE(pHost != NULL);
    EXPECT_EQ(SC_TECHNOLOGY_HOST, pHost->GetTechnology());

    // IUnknown 契约：QueryInterface / AddRef / Release 可用。
    ::IUnknown *pUnknown = NULL;
    EXPECT_EQ(S_OK, pHost->QueryInterface(::IID_SurfaceFactory, (void **)&pUnknown));
    EXPECT_TRUE(pUnknown != NULL);
    if (pUnknown) {
        EXPECT_EQ(3UL, pHost->AddRef()); // Scintilla 1 + QueryInterface 1 + 本次 1
        EXPECT_EQ(2UL, pHost->Release());
        EXPECT_EQ(1UL, pUnknown->Release());
    }

    // 按技术 ID 派发 Surface 分配，并可用通用 Win32 字体助手创建字体。
    ::Font font;
    font.Create(::FontParameters("Arial", 16, 400, false, 0, SC_TECHNOLOGY_HOST, 0));
    ASSERT_TRUE(font.GetID() != NULL);
    LOGFONTW lf;
    memset(&lf, 0, sizeof(lf));
    EXPECT_TRUE(pHost->GetFontLogFont(font.GetID(), &lf));
    EXPECT_EQ(0, wcscmp(L"Arial", lf.lfFaceName));
    EXPECT_EQ(-16, (int)lf.lfHeight);
    font.Release();
    delete pHostSurface;

    // 按编译宏创建内置 GDI/D2D 后端，验证其技术 ID 与 Surface 分配。
    ::SurfaceFactory *pBuiltin = ::Scintilla_CreateDefaultSurfaceFactory();
    ASSERT_TRUE(pBuiltin != NULL);
#if defined(SCINTILLA_SURFACE_FACTORY_D2D)
    EXPECT_EQ(SC_TECHNOLOGY_DIRECTWRITE, pBuiltin->GetTechnology());
#else
    EXPECT_EQ(SC_TECHNOLOGY_DEFAULT, pBuiltin->GetTechnology());
#endif
    ::Surface *pBuiltinSurface = pBuiltin->AllocateSurface();
    ASSERT_TRUE(pBuiltinSurface != NULL);
    delete pBuiltinSurface;
    EXPECT_EQ(0UL, pBuiltin->Release());
}

TEST(scintilla_soui_surface, external_factory_is_released_by_scintilla_on_replace)
{
    ScintillaHeadlessApp app;
    SScintillaSurfaceSOUI_RegisterFactory();

    // 宿主自行实例化一个 IUnknown 工厂，注册后释放自己的引用，完全由 Scintilla 持有。
    ::SurfaceFactory *pExternal = ::Scintilla_CreateDefaultSurfaceFactory();
    ASSERT_TRUE(pExternal != NULL);
    EXPECT_EQ(2UL, pExternal->AddRef()); // 模拟宿主持有额外引用
    ::Scintilla_RegisterSurfaceFactory(pExternal);
    EXPECT_EQ(2UL, pExternal->Release()); // 释放宿主引用，本地与 Scintilla 各持有 1 份
    EXPECT_EQ(pExternal, ::Scintilla_GetSurfaceFactory());
#if defined(SCINTILLA_SURFACE_FACTORY_D2D)
    EXPECT_EQ(SC_TECHNOLOGY_DIRECTWRITE, pExternal->GetTechnology());
#else
    EXPECT_EQ(SC_TECHNOLOGY_DEFAULT, pExternal->GetTechnology());
#endif

    // 再次注册 SOUI 工厂会 Release 上一个工厂，不应泄漏或重复释放。
    SScintillaSurfaceSOUI_RegisterFactory();
    EXPECT_NE(pExternal, ::Scintilla_GetSurfaceFactory());
    EXPECT_EQ(SC_TECHNOLOGY_HOST, ::Scintilla_GetSurfaceFactory()->GetTechnology());
    EXPECT_EQ(0UL, pExternal->Release()); // Scintilla 已释放其引用，本地最后一份释放后销毁
}

TEST(scintilla_soui_surface, creation_fails_before_explicit_platform_initialise)
{
    // 静态库不再隐式初始化，也不注册 atexit 钩子；外部必须主动调用
    // Platform_Initialise / Platform_Finalise。
    ::Platform_Finalise();
    EXPECT_TRUE(::Scintilla_GetSurfaceFactory() == NULL);
    EXPECT_TRUE(::Surface::Allocate() == NULL);
    EXPECT_TRUE(::Scintilla_CreateHeadlessSurface(NULL) == NULL);
    ::Font font;
    font.Create(::FontParameters("Arial", 16, 400, false, 0, SC_TECHNOLOGY_HOST, 0));
    EXPECT_TRUE(font.GetID() == NULL);

    ScintillaHeadlessApp app;
    SScintillaSurfaceSOUI_RegisterFactory();
    ::Surface *pSurface = ::Surface::Allocate();
    ASSERT_TRUE(pSurface != NULL);
    delete pSurface;
}

TEST(scintilla_soui_surface, measure_text_ex_matches_measure_text_on_gdi_skia_d2d)
{
    const char *samples[] = { "int main() { return 0; }", "\xe4\xb8\xad\xe6\x96\x87" "abc", "a&&b &File <tag>" };
    for (int backend = 0; backend < 3; ++backend)
    {
        ScintillaHeadlessApp app(backend);
        ASSERT_TRUE(app.renderFactory != NULL);
        SAutoRefPtr<IRenderTarget> pRT;
        ASSERT_TRUE(app.renderFactory->CreateRenderTarget(&pRT, 240, 100));

        SAutoRefPtr<IFontS> pFont;
        LOGFONT lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfHeight = -16;
        _tcscpy(lf.lfFaceName, _T("Arial"));
        ASSERT_TRUE(app.renderFactory->CreateFont(&pFont, &lf));
        pRT->SelectObject(pFont);

        for (int s = 0; s < 3; ++s)
        {
            SStringT str = S_CA2T(SStringA(samples[s]), CP_UTF8);
            const int len = str.GetLength();
            std::vector<int> dx(len, 0);
            int nChars = 0;
            SIZE sz = { 0, 0 }, szEx = { 0, 0 };
            EXPECT_EQ(S_OK, pRT->MeasureTextEx(str, len, &dx[0], &szEx, &nChars));
            EXPECT_EQ(S_OK, pRT->MeasureText(str, len, &sz));
            EXPECT_EQ(sz.cx, szEx.cx);
            int expectedChars = 0;
            for (const char *p = samples[s]; *p; ++p)
            {
                if (((unsigned char)*p & 0xC0) != 0x80)
                    ++expectedChars;
            }
            EXPECT_EQ(expectedChars, nChars);
            EXPECT_GT(dx[0], 0);
            for (int i = 1; i < nChars; ++i)
                EXPECT_GE(dx[i], dx[i - 1]);
            EXPECT_EQ(sz.cx, dx[nChars - 1]);
        }

        // MeasureText 必须测量原始文本，不能像 DrawText 那样把 '&' 当助记符剥离
        SIZE szAmp1 = { 0, 0 }, szAmp2 = { 0, 0 };
        EXPECT_EQ(S_OK, pRT->MeasureText(_T("&"), 1, &szAmp1));
        EXPECT_EQ(S_OK, pRT->MeasureText(_T("&&"), 2, &szAmp2));
        EXPECT_GT(szAmp2.cx, szAmp1.cx);

        // 空串与 psz=NULL 的边界口径一致
        SIZE szEmpty = { 0, 0 }, szEmptyEx = { 0, 0 };
        EXPECT_EQ(S_OK, pRT->MeasureText(_T(""), 0, &szEmpty));
        EXPECT_EQ(S_OK, pRT->MeasureTextEx(_T(""), 0, NULL, &szEmptyEx));
        EXPECT_EQ(0, szEmpty.cx);
        EXPECT_EQ(szEmpty.cx, szEmptyEx.cx);
        EXPECT_EQ(szEmpty.cy, szEmptyEx.cy);
        std::vector<int> dxOne(1, 0);
        int nOne = 0;
        EXPECT_EQ(S_OK, pRT->MeasureTextEx(_T("A"), 1, &dxOne[0], NULL, &nOne));
        EXPECT_EQ(1, nOne);
        EXPECT_EQ(S_OK, pRT->MeasureText(_T("A"), 1, &szEmpty));
        EXPECT_EQ(szEmpty.cx, dxOne[0]);
    }
}

// SScintillaView::OnPaint 直接用 GetClipBox 的结果与 GetClientRect 求交。
// 三个后端都必须返回当前逻辑坐标（已扣除 viewport 原点），否则在带缓存的父窗口
// 下（pRT->SetViewportOrg(-rcWnd.TopLeft())）再按 ptOrg 平移就会造成绘制区域错位。
TEST(scintilla_soui_surface, get_clip_box_returns_logical_coords_with_viewport_origin)
{
    for (int backend = 0; backend < 3; ++backend)
    {
        ScintillaHeadlessApp app(backend);
        ASSERT_TRUE(app.renderFactory != NULL);
        SAutoRefPtr<IRenderTarget> pRT;
        ASSERT_TRUE(app.renderFactory->CreateRenderTarget(&pRT, 600, 400));

        const POINT ptOrg = { -216, -68 };
        const CRect rcClient(250, 192, 500, 360);
        ASSERT_EQ(S_OK, pRT->OffsetViewportOrg(ptOrg.x, ptOrg.y, NULL));
        POINT org = { 0, 0 };
        EXPECT_EQ(S_OK, pRT->GetViewportOrg(&org));
        EXPECT_EQ(ptOrg.x, org.x);
        EXPECT_EQ(ptOrg.y, org.y);

        ASSERT_EQ(S_OK, pRT->PushClipRect(&rcClient, RGN_AND));
        CRect rcClip;
        ASSERT_EQ(S_OK, pRT->GetClipBox(&rcClip));
        // Skia 的 GetClipBox 会四周各内缩 1px，容忍 1px 差异。
        EXPECT_LE(abs(rcClip.left - rcClient.left), 1);
        EXPECT_LE(abs(rcClip.top - rcClient.top), 1);
        EXPECT_LE(abs(rcClip.right - rcClient.right), 1);
        EXPECT_LE(abs(rcClip.bottom - rcClient.bottom), 1);
        pRT->PopClip();
    }
}

#if defined(_WIN32)
TEST(scintilla_soui_surface, view_init_falls_back_to_builtin_gdi_on_windows_gdi_render_factory)
{
    ScintillaHeadlessApp app(false);
    EXPECT_STREQ("gdi", app.renderFactory->Name());
    SScintillaView::Init();
    ASSERT_TRUE(::Scintilla_GetSurfaceFactory() != NULL);
    // Windows GDI 渲染后端下 SScintillaView::OnPaint 把 SOUI 的 HDC 直接交给
    // Scintilla_PaintHeadless，引擎内必须使用内置 GDI Surface；即使构建宏
    // SCINTILLA_SURFACE_FACTORY_D2D=ON（宏已定义），Init 也要切回 GDI 工厂，否则 D2D 的
    // BeginPaint 在 headless HDC 路径下失败并导致编辑器空白。
    EXPECT_EQ(SC_TECHNOLOGY_DEFAULT, ::Scintilla_GetSurfaceFactory()->GetTechnology());
    EXPECT_TRUE(::Scintilla_CreateHeadlessSurface(NULL) == NULL);
    SScintillaView::Finalise();
    app.finalisePlatform = false;
    EXPECT_TRUE(::Scintilla_GetSurfaceFactory() == NULL);
}

TEST(scintilla_soui_surface, view_init_uses_host_surface_on_skia_render_factory)
{
    ScintillaHeadlessApp app(true);
    EXPECT_STREQ("skia", app.renderFactory->Name());
    SScintillaView::Init();
    ASSERT_TRUE(::Scintilla_GetSurfaceFactory() != NULL);
    EXPECT_EQ(SC_TECHNOLOGY_HOST, ::Scintilla_GetSurfaceFactory()->GetTechnology());
    SScintillaView::Finalise();
    app.finalisePlatform = false;
    EXPECT_TRUE(::Scintilla_GetSurfaceFactory() == NULL);
}
#endif
