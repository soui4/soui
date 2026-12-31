#include <souistd.h>
#include "SScintillaSurfaceSOUI.h"
#include <Platform.h>
#include <Scintilla.h>
#include <SurfaceFactory.h>
#include <helper/SColor.h>
#include <string/strcpcvt.h>
#include <algorithm>
#include <vector>

SNSBEGIN

// Scintilla 的 Surface 渲染抽象在 SOUI 侧的原生实现：把编辑器的绘制请求
// 直接翻译成 IRenderTarget 调用，不向 SOUI 渲染目标索取 HDC，因此不会触发
// GDI 对 32bpp 位图 alpha 通道的清零，也无需 AlphaBackup/AlphaRestore。
// 支持 SOUI 的 GDI / Skia 等所有渲染后端。

namespace {

static COLORREF SOUIColor(::ColourDesired c, int alpha = 255)
{
    return RGBA(c.GetRed(), c.GetGreen(), c.GetBlue(), (BYTE)alpha);
}

static CRect SOUIRect(::PRectangle rc)
{
    return CRect((int)rc.left, (int)rc.top, (int)rc.right, (int)rc.bottom);
}

static int UTF8CharBytes(unsigned char lead)
{
    if (lead < 0x80) return 1;
    if ((lead & 0xE0) == 0xC0) return 2;
    if ((lead & 0xF0) == 0xE0) return 3;
    if ((lead & 0xF8) == 0xF0) return 4;
    return 1;
}

#if defined(_WIN32) && !defined(_UNICODE)
// UTF-8 -> 本机 ANSI 代码页。Windows 的 WideCharToMultiByte 会把一个 UTF-16
// 代理对（非 BMP 字符）拆成两个 '?'，导致 Scintilla 的 1 个字符对应 2 个
// TCHAR，MeasureWidths 的字符映射整体错位；这里先在 UTF-16 层把代理对和
// 孤立代理压成单个 '?'，再做整串批量转换。
static SStringT ConvertUtf8ToAnsi(const char *s, int len)
{
    if (len <= 0)
        return SStringT();
    if (::GetACP() == CP_UTF8)
        return SStringT(s, len);
    const SStringW wstr = S_CA2W(SStringA(s, len), CP_UTF8);
    const int nWide = wstr.GetLength();
    if (nWide <= 0)
        return SStringT(s, len); // 非法 UTF-8：保留原字节，避免丢内容
    const WCHAR *pw = wstr;
    for (int i = 0; i < nWide; ++i)
    {
        if (pw[i] >= 0xD800 && pw[i] <= 0xDFFF)
        {
            SStringW mapped;
            for (int k = 0; k < nWide;)
            {
                const WCHAR ch = pw[k];
                if (ch >= 0xD800 && ch <= 0xDBFF && k + 1 < nWide &&
                    pw[k + 1] >= 0xDC00 && pw[k + 1] <= 0xDFFF)
                {
                    mapped.AppendChar(L'?');
                    k += 2;
                }
                else if (ch >= 0xD800 && ch <= 0xDFFF)
                {
                    mapped.AppendChar(L'?');
                    ++k;
                }
                else
                {
                    mapped.AppendChar(ch);
                    ++k;
                }
            }
            return S_CW2A(mapped, ::GetACP());
        }
    }
    return S_CW2A(wstr, ::GetACP());
}
#endif

} // namespace

class SurfaceSOUI : public ::Surface {
    struct FontEntry {
        ::FontID fid;
        SAutoRefPtr<IFontS> font;
        FontEntry(::FontID f, IFontS *p) : fid(f), font(p) {}
    };

    ::SurfaceFactory *m_pFactory;      // backend factory that created this surface
    IRenderTarget *m_pRT;              // borrowed when bound to a paint RT
    SAutoRefPtr<IRenderTarget> m_pOwnedRT; // set for Init(WindowID) / InitPixMap
    SAutoRefPtr<IRenderObj> m_pOldPen;
    SAutoRefPtr<IRenderObj> m_pOldBrush;
    SAutoRefPtr<IRenderObj> m_pOldFont;
    COLORREF m_crOldText;
    int m_nClipPushes;

    SAutoRefPtr<IPenS> m_pen;
    COLORREF m_crPen;
    SAutoRefPtr<IBrushS> m_brush;
    COLORREF m_crBrush;
    COLORREF m_crBk;                   // ETO_OPAQUE background for DrawText*
    std::vector<FontEntry> m_fonts;
    ::FontID m_curFontId;
    IFontS *m_pCurFont;                // owned by m_fonts
    TEXTMETRIC m_tm;
    bool m_bMetricsValid;
    bool m_unicodeMode;
    int m_codePage;

    SurfaceSOUI(const SurfaceSOUI &);
    SurfaceSOUI &operator=(const SurfaceSOUI &);

    IRenderFactory *GetRenderFactory() const
    {
        if (m_pRT)
        {
            IRenderObj *pObj = m_pRT->GetCurrentObject(OT_FONT);
            if (pObj)
                return pObj->GetRenderFactory();
        }
        return GETRENDERFACTORY;
    }

    bool SelectPen(COLORREF cr)
    {
        if (!m_pRT)
            return false;
        if (m_pen && m_crPen == cr)
            return true;
        SAutoRefPtr<IPenS> pPen;
        if (FAILED(m_pRT->CreatePen(PS_SOLID, cr & 0x00ffffff, 1, &pPen)) || !pPen)
            return false;
        m_pRT->SelectObject(pPen);
        m_pen = pPen;
        m_crPen = cr;
        return true;
    }

    bool SelectBrush(COLORREF cr)
    {
        if (!m_pRT)
            return false;
        if (m_brush && m_crBrush == cr)
            return true;
        SAutoRefPtr<IBrushS> pBrush;
        if (FAILED(m_pRT->CreateSolidColorBrush(cr, &pBrush)) || !pBrush)
            return false;
        m_pRT->SelectObject(pBrush);
        m_brush = pBrush;
        m_crBrush = cr;
        return true;
    }

    bool SetFont(::Font &font_)
    {
        ::FontID fid = font_.GetID();
        if (!m_pRT || !fid)
            return false;
        if (m_pCurFont && m_curFontId == fid)
            return true;
        LOGFONTW lf;
        memset(&lf, 0, sizeof(lf));
        // 由本工厂 realization 的字体携带 LOGFONTW。
        if (!m_pFactory || !m_pFactory->GetFontLogFont(fid, &lf))
            return false;
        IFontS *pFont = NULL;
        for (size_t i = 0; i < m_fonts.size(); ++i)
        {
            if (m_fonts[i].fid == fid)
            {
                pFont = m_fonts[i].font;
                break;
            }
        }
        if (!pFont)
        {
            IRenderFactory *pFac = GetRenderFactory();
            if (!pFac || !pFac->CreateFont(&pFont, (const LOGFONT *)&lf) || !pFont)
                return false;
            m_fonts.push_back(FontEntry(fid, pFont));
        }
        m_pRT->SelectObject(pFont);
        m_pCurFont = pFont;
        m_curFontId = fid;
        m_bMetricsValid = false;
        return true;
    }

    void UpdateMetrics()
    {
        if (m_bMetricsValid || !m_pRT)
            return;
        memset(&m_tm, 0, sizeof(m_tm));
        m_pRT->GetFontMetrics(&m_tm);
        m_bMetricsValid = true;
    }

    SStringT ConvertText(const char *s, int len) const
    {
#if defined(_UNICODE)
        const UINT cp = m_unicodeMode ? CP_UTF8 : (m_codePage ? m_codePage : CP_ACP);
        return S_CA2W(SStringA(s, len), cp);
#elif defined(_WIN32)
        // Windows ANSI(MBCS) 构建的 TCHAR 是 ACP 字节串，渲染后端按 ACP 解释
        // LPCTSTR；Scintilla 在 UTF-8 模式下给的是 UTF-8 字节，必须先转 ACP，
        // 否则中文/emoji 会被按 ACP 误解码，宽度与光标全部错位。
        if (m_unicodeMode)
            return ConvertUtf8ToAnsi(s, len);
        const UINT cp = m_codePage ? m_codePage : CP_ACP;
        return S_CA2T(SStringA(s, len), cp);
#else
        // POSIX / wasm 的 TCHAR 串本身按 UTF-8 使用，可直接返回。
        if (m_unicodeMode)
            return SStringT(s, len);
        const UINT cp = m_codePage ? m_codePage : CP_ACP;
        return S_CA2T(SStringA(s, len), cp);
#endif
    }

    void DrawTextCommon(::PRectangle rc, ::Font &font_, ::XYPOSITION ybase, const char *s, int len, UINT fuOptions)
    {
        if (!SetFont(font_) || !s || len <= 0)
            return;
        SStringT strT = ConvertText(s, len);
        if (strT.IsEmpty())
            return;
        UpdateMetrics();
        CRect rcw = SOUIRect(rc);
        // SOUI 的 TextOut 使用 TA_TOP，而 Scintilla 传入的是 baseline，
        // 减去当前字体的 ascent 即可对齐到同一基线（GDI / Skia 一致）。
        const int x = (int)rc.left;
        const int y = (int)ybase - (int)m_tm.tmAscent;
        if (fuOptions & ETO_OPAQUE)
            m_pRT->FillSolidRect(&rcw, m_crBk);
        const bool bClipped = (fuOptions & ETO_CLIPPED) != 0;
        if (bClipped)
        {
            m_pRT->PushClipRect(&rcw, RGN_AND);
            ++m_nClipPushes;
        }
        m_pRT->TextOut(x, y, strT, strT.GetLength());
        if (bClipped)
        {
            m_pRT->PopClip();
            --m_nClipPushes;
            // PopClip 在 GDI 后端会 RestoreDC 恢复 pen/brush/font，缓存失效。
            FlushCachedState();
        }
    }

public:
    explicit SurfaceSOUI(::SurfaceFactory *pFactory)
        : m_pFactory(pFactory)
        , m_pRT(NULL)
        , m_crOldText(0)
        , m_nClipPushes(0)
        , m_crPen(0xFFFFFFFF)
        , m_crBrush(0xFFFFFFFF)
        , m_crBk(0xFFFFFFFF)
        , m_curFontId(0)
        , m_pCurFont(NULL)
        , m_bMetricsValid(false)
        , m_unicodeMode(false)
        , m_codePage(0)
    {
        memset(&m_tm, 0, sizeof(m_tm));
    }

    virtual ~SurfaceSOUI()
    {
        Reset();
    }

    void Init(::WindowID)
    {
        Reset();
        SAutoRefPtr<IRenderTarget> pRT;
        if (GETRENDERFACTORY->CreateRenderTarget(&pRT, 1, 1))
        {
            m_pOwnedRT = pRT;
            m_pRT = m_pOwnedRT;
            m_pOldPen = m_pRT->GetCurrentObject(OT_PEN);
            m_pOldBrush = m_pRT->GetCurrentObject(OT_BRUSH);
            m_pOldFont = m_pRT->GetCurrentObject(OT_FONT);
            m_crOldText = m_pRT->GetTextColor();
        }
    }

    void Init(::SurfaceID sid, ::WindowID)
    {
        Reset();
        m_pRT = static_cast<IRenderTarget *>(sid);
        if (!m_pRT)
            return;
        m_pOldPen = m_pRT->GetCurrentObject(OT_PEN);
        m_pOldBrush = m_pRT->GetCurrentObject(OT_BRUSH);
        m_pOldFont = m_pRT->GetCurrentObject(OT_FONT);
        m_crOldText = m_pRT->GetTextColor();
    }

    void InitPixMap(int width, int height, ::Surface *surface_, ::WindowID)
    {
        Reset();
        SurfaceSOUI *pOther = static_cast<SurfaceSOUI *>(surface_);
        if (pOther)
        {
            SetUnicodeMode(pOther->m_unicodeMode);
            SetDBCSMode(pOther->m_codePage);
        }
        if (width <= 0) width = 1;
        if (height <= 0) height = 1;
        IRenderFactory *pFac = pOther ? pOther->GetRenderFactory() : GETRENDERFACTORY;
        SAutoRefPtr<IRenderTarget> pRT;
        if (!pFac || !pFac->CreateRenderTarget(&pRT, width, height))
            return;
        m_pOwnedRT = pRT;
        m_pRT = m_pOwnedRT;
        m_pOldPen = m_pRT->GetCurrentObject(OT_PEN);
        m_pOldBrush = m_pRT->GetCurrentObject(OT_BRUSH);
        m_pOldFont = m_pRT->GetCurrentObject(OT_FONT);
        m_crOldText = m_pRT->GetTextColor();
    }

    void Reset()
    {
        if (m_pRT)
        {
            while (m_nClipPushes > 0)
            {
                m_pRT->PopClip();
                --m_nClipPushes;
            }
            if (m_pOldPen)   m_pRT->SelectObject(m_pOldPen);
            if (m_pOldBrush) m_pRT->SelectObject(m_pOldBrush);
            if (m_pOldFont)  m_pRT->SelectObject(m_pOldFont);
            m_pRT->SetTextColor(m_crOldText);
        }
        m_pOldPen = NULL;
        m_pOldBrush = NULL;
        m_pOldFont = NULL;
        m_pen = NULL;
        m_brush = NULL;
        m_pCurFont = NULL;
        m_curFontId = 0;
        m_fonts.clear();
        m_crPen = 0xFFFFFFFF;
        m_crBrush = 0xFFFFFFFF;
        m_bMetricsValid = false;
        m_pOwnedRT = NULL;
        m_pRT = NULL;
    }

    bool Initialised() { return m_pRT != NULL; }
    void PenColour(::ColourDesired fore) { SelectPen(SOUIColor(fore)); }

    int LogPixelsY()
    {
        static int s_dpiY = 0;
        if (s_dpiY == 0)
        {
            HDC hdc = ::GetDC(NULL);
            s_dpiY = hdc ? ::GetDeviceCaps(hdc, LOGPIXELSY) : 96;
            if (hdc)
                ::ReleaseDC(NULL, hdc);
        }
        return s_dpiY;
    }

    int DeviceHeightFont(int points) { return MulDiv(points, LogPixelsY(), 72); }
    void MoveTo(int x_, int y_) { if (m_pRT) m_pRT->MoveToEx(CPoint(x_, y_), NULL); }
    void LineTo(int x_, int y_) { if (m_pRT) m_pRT->LineTo(CPoint(x_, y_)); }

    void Polygon(::Point *pts, int npts, ::ColourDesired fore, ::ColourDesired back)
    {
        if (!m_pRT || npts < 3 || !pts)
            return;
        PenColour(fore);
        SelectBrush(SOUIColor(back));
        std::vector<POINT> outline(npts);
        for (int i = 0; i < npts; ++i)
        {
            outline[i].x = (LONG)pts[i].x;
            outline[i].y = (LONG)pts[i].y;
        }
        m_pRT->FillPolygon(&outline[0], outline.size());
        m_pRT->DrawPolygon(&outline[0], outline.size());
    }

    void RectangleDraw(::PRectangle rc, ::ColourDesired fore, ::ColourDesired back)
    {
        if (!m_pRT)
            return;
        PenColour(fore);
        SelectBrush(SOUIColor(back));
        CRect rcw = SOUIRect(rc);
        m_pRT->FillRectangle(&rcw);
        m_pRT->DrawRectangle(&rcw);
    }

    void FillRectangle(::PRectangle rc, ::ColourDesired back)
    {
        if (!m_pRT)
            return;
        CRect rcw = SOUIRect(rc);
        m_pRT->FillSolidRect(&rcw, SOUIColor(back));
    }

    void FillRectangle(::PRectangle rc, ::Surface &surfacePattern)
    {
        if (!m_pRT)
            return;
        CRect rcw = SOUIRect(rc);
        SurfaceSOUI *pSrc = static_cast<SurfaceSOUI *>(&surfacePattern);
        IRenderObj *pBmpObj = (pSrc && pSrc->m_pRT) ? pSrc->m_pRT->GetCurrentObject(OT_BITMAP) : NULL;
        if (!pBmpObj || pBmpObj->ObjectType() != OT_BITMAP)
        {
            m_pRT->FillSolidRect(&rcw, RGB(255, 0, 0));
            return;
        }
        SAutoRefPtr<IBrushS> pBrush;
        if (FAILED(m_pRT->CreateBitmapBrush((IBitmapS *)pBmpObj, kRepeat_TileMode, kRepeat_TileMode, &pBrush)))
            return;
        m_pRT->SelectObject(pBrush);
        m_pRT->FillRectangle(&rcw);
        m_brush = NULL; // 当前 brush 已被替换为图案 brush，下次重新选择
        m_crBrush = 0xFFFFFFFF;
    }

    void RoundedRectangle(::PRectangle rc, ::ColourDesired fore, ::ColourDesired back)
    {
        if (!m_pRT)
            return;
        PenColour(fore);
        SelectBrush(SOUIColor(back));
        const POINT pt = { 4, 4 };
        CRect rcw = SOUIRect(rc);
        rcw.left += 1;
        rcw.right -= 1;
        m_pRT->FillRoundRect(&rcw, pt);
        m_pRT->DrawRoundRect(&rcw, pt);
    }

    void AlphaRectangle(::PRectangle rc, int cornerSize, ::ColourDesired fill, int alphaFill,
        ::ColourDesired outline, int alphaOutline, int /*flags*/)
    {
        if (!m_pRT)
            return;
        CRect rcw = SOUIRect(rc);
        if (rcw.Width() <= 0 || rcw.Height() <= 0)
            return;
        const COLORREF crFill = SOUIColor(fill, alphaFill);
        const COLORREF crOutline = SOUIColor(outline, alphaOutline);
        int corner = cornerSize;
        const int maxCorner = (smin(rcw.Width(), rcw.Height()) / 2) - 2;
        if (corner > maxCorner)
            corner = maxCorner > 0 ? maxCorner : 0;
        const POINT pt = { corner, corner };
        if (corner > 0)
        {
            m_pRT->FillSolidRoundRect(&rcw, pt, crOutline);
            CRect rcInner = rcw;
            rcInner.DeflateRect(1, 1);
            if (rcInner.Width() > 0 && rcInner.Height() > 0)
                m_pRT->FillSolidRoundRect(&rcInner, pt, crFill);
        }
        else
        {
            if (crFill == crOutline)
            {
                // 选区/当前行高亮常见 fill==outline，单次填充避免边缘二次混合。
                m_pRT->FillSolidRect(&rcw, crFill);
            }
            else
            {
                m_pRT->FillSolidRect(&rcw, crFill);
                CRect rcEdge;
                rcEdge.SetRect(rcw.left, rcw.top, rcw.right, rcw.top + 1);
                m_pRT->FillSolidRect(&rcEdge, crOutline);
                rcEdge.SetRect(rcw.left, rcw.bottom - 1, rcw.right, rcw.bottom);
                m_pRT->FillSolidRect(&rcEdge, crOutline);
                rcEdge.SetRect(rcw.left, rcw.top + 1, rcw.left + 1, rcw.bottom - 1);
                m_pRT->FillSolidRect(&rcEdge, crOutline);
                rcEdge.SetRect(rcw.right - 1, rcw.top + 1, rcw.right, rcw.bottom - 1);
                m_pRT->FillSolidRect(&rcEdge, crOutline);
            }
        }
    }

    void DrawRGBAImage(::PRectangle rc, int width, int height, const unsigned char *pixelsImage)
    {
        if (!m_pRT || width <= 0 || height <= 0 || !pixelsImage)
            return;
        CRect rcw = SOUIRect(rc);
        if (rcw.Width() > width)
            rcw.left += (rcw.Width() - width) / 2;
        rcw.right = rcw.left + width;
        if (rcw.Height() > height)
            rcw.top += (rcw.Height() - height) / 2;
        rcw.bottom = rcw.top + height;
        // SOUI 的 IBitmapS 期望预乘 alpha 的 BGRA 像素（自顶向下）。
        std::vector<BYTE> bgra((size_t)width * height * 4);
        const unsigned char *pSrc = pixelsImage;
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                const BYTE a = pSrc[3];
                BYTE *pDst = &bgra[((size_t)y * width + x) * 4];
                pDst[0] = (BYTE)(pSrc[2] * a / 255);
                pDst[1] = (BYTE)(pSrc[1] * a / 255);
                pDst[2] = (BYTE)(pSrc[0] * a / 255);
                pDst[3] = a;
                pSrc += 4;
            }
        }
        SAutoRefPtr<IBitmapS> pBmp;
        IRenderFactory *pFac = GetRenderFactory();
        if (!pFac || !pFac->CreateBitmap(&pBmp) || !pBmp)
            return;
        if (FAILED(pBmp->Init(width, height, &bgra[0])))
            return;
        m_pRT->DrawBitmap(&rcw, pBmp, 0, 0, 0xFF);
    }

    void Ellipse(::PRectangle rc, ::ColourDesired fore, ::ColourDesired back)
    {
        if (!m_pRT)
            return;
        PenColour(fore);
        SelectBrush(SOUIColor(back));
        CRect rcw = SOUIRect(rc);
        m_pRT->FillEllipse(&rcw);
        m_pRT->DrawEllipse(&rcw);
    }

    void Copy(::PRectangle rc, ::Point from, ::Surface &surfaceSource)
    {
        if (!m_pRT)
            return;
        SurfaceSOUI *pSrc = static_cast<SurfaceSOUI *>(&surfaceSource);
        if (!pSrc || !pSrc->m_pRT)
            return;
        CRect rcw = SOUIRect(rc);
        m_pRT->BitBlt(&rcw, pSrc->m_pRT, (int)from.x, (int)from.y, kSrcCopy);
    }

    void DrawTextNoClip(::PRectangle rc, ::Font &font_, ::XYPOSITION ybase, const char *s, int len,
        ::ColourDesired fore, ::ColourDesired back)
    {
        if (!m_pRT)
            return;
        m_crBk = SOUIColor(back);
        m_pRT->SetTextColor(SOUIColor(fore));
        DrawTextCommon(rc, font_, ybase, s, len, ETO_OPAQUE);
    }

    void DrawTextClipped(::PRectangle rc, ::Font &font_, ::XYPOSITION ybase, const char *s, int len,
        ::ColourDesired fore, ::ColourDesired back)
    {
        if (!m_pRT)
            return;
        m_crBk = SOUIColor(back);
        m_pRT->SetTextColor(SOUIColor(fore));
        DrawTextCommon(rc, font_, ybase, s, len, ETO_OPAQUE | ETO_CLIPPED);
    }

    void DrawTextTransparent(::PRectangle rc, ::Font &font_, ::XYPOSITION ybase, const char *s, int len,
        ::ColourDesired fore)
    {
        // 与 SurfaceGDI 一致：全空格时不输出，避免覆盖高亮背景。
        for (int i = 0; i < len; ++i)
        {
            if (s[i] != ' ')
            {
                if (!m_pRT)
                    return;
                m_pRT->SetTextColor(SOUIColor(fore));
                DrawTextCommon(rc, font_, ybase, s, len, 0);
                return;
            }
        }
    }

    void MeasureWidths(::Font &font_, const char *s, int len, ::XYPOSITION *positions)
    {
        std::fill(positions, positions + len, 0.0f);
        if (!SetFont(font_) || !s || len <= 0)
            return;

        // 整段转换成 TCHAR 序列后一次测量。MeasureTextEx 按 Unicode 字符输出
        // 累计结束位置（每个字符一项），与 Scintilla 的输入字符一一对应，
        // 无需在 TCHAR 跨度与输入字节之间来回映射。
        const SStringT text = ConvertText(s, len);
        if (text.IsEmpty())
            return;

        // pDx 缓冲区需容纳 text 的 TCHAR 数；实际写入的字符数不大于源字节数。
        std::vector<int> dx((size_t)text.GetLength(), 0);
        int nChars = 0;
        if (FAILED(m_pRT->MeasureTextEx(text, text.GetLength(), &dx[0], NULL, &nChars)) || nChars <= 0)
            return;

        int bytePos = 0;
        int charIndex = 0;
        int lastX = 0;
        while (bytePos < len)
        {
            const int nBytes = m_unicodeMode
                ? UTF8CharBytes((unsigned char)s[bytePos])
                : ::Platform::DBCSCharLength(m_codePage, s + bytePos);
            const int step = (nBytes >= 1 && bytePos + nBytes <= len) ? nBytes : 1;
            // 一个 Scintilla 字符对应 MeasureTextEx 的一个字符；转换异常丢失
            // 字符时沿用上一个结束位置，保持 positions 单调。
            if (charIndex < nChars)
                lastX = dx[charIndex++];
            for (int b = 0; b < step && bytePos + b < len; ++b)
                positions[bytePos + b] = (::XYPOSITION)lastX;
            bytePos += step;
        }
    }

    ::XYPOSITION WidthText(::Font &font_, const char *s, int len)
    {
        if (!SetFont(font_) || !s || len <= 0)
            return 0;
        SStringT strT = ConvertText(s, len);
        SIZE sz = { 0, 0 };
        m_pRT->MeasureText(strT, strT.GetLength(), &sz);
        return (XYPOSITION)sz.cx;
    }

    ::XYPOSITION WidthChar(::Font &font_, char ch) { return WidthText(font_, &ch, 1); }
    ::XYPOSITION Ascent(::Font &font_) { SetFont(font_); UpdateMetrics(); return (::XYPOSITION)m_tm.tmAscent; }
    ::XYPOSITION Descent(::Font &font_) { SetFont(font_); UpdateMetrics(); return (::XYPOSITION)m_tm.tmDescent; }
    ::XYPOSITION InternalLeading(::Font &font_) { SetFont(font_); UpdateMetrics(); return (::XYPOSITION)m_tm.tmInternalLeading; }
    ::XYPOSITION ExternalLeading(::Font &font_) { SetFont(font_); UpdateMetrics(); return (::XYPOSITION)m_tm.tmExternalLeading; }
    ::XYPOSITION Height(::Font &font_) { SetFont(font_); UpdateMetrics(); return (::XYPOSITION)m_tm.tmHeight; }
    ::XYPOSITION AverageCharWidth(::Font &font_) { SetFont(font_); UpdateMetrics(); return (::XYPOSITION)m_tm.tmAveCharWidth; }

    void SetClip(::PRectangle rc)
    {
        if (!m_pRT)
            return;
        CRect rcw = SOUIRect(rc);
        if (rcw.Width() > 0 && rcw.Height() > 0)
        {
            m_pRT->PushClipRect(&rcw, RGN_AND);
            ++m_nClipPushes;
        }
    }

    void FlushCachedState()
    {
        m_pen = NULL;
        m_brush = NULL;
        m_pCurFont = NULL;
        m_curFontId = 0;
        m_bMetricsValid = false;
    }

    void SetUnicodeMode(bool unicodeMode_) { m_unicodeMode = unicodeMode_; }
    void SetDBCSMode(int codePage) { m_codePage = codePage; }
};

// 外部渲染后端通过工厂向 Scintilla 注册，编辑器/平台代码完全不依赖 SOUI 类型。
class SurfaceFactorySOUI : public ::SurfaceFactoryBase
{
public:
    virtual int GetTechnology() const { return SC_TECHNOLOGY_HOST; }
    virtual ::Surface *AllocateSurface() { return new SurfaceSOUI(this); }
    virtual ::FontID CreateFont(const ::FontParameters &fp)
    {
        LOGFONTW lf;
        memset(&lf, 0, sizeof(lf));
        ::Scintilla_BuildLogFont(fp, &lf);
        return ::Scintilla_CreateFontFromLogFont(&lf, fp.extraFontFlag, fp.characterSet);
    }
    virtual bool GetFontLogFont(::FontID fid, void *pLogFontW) const
    {
        return ::Scintilla_GetFontLogFont(fid, pLogFontW);
    }
    virtual ::SurfaceID BeginPaint(::WindowID, ::SurfaceID sid, const ::PRectangle &)
    {
        return sid;
    }
    virtual bool EndPaint(::WindowID, ::SurfaceID, ::SurfaceID)
    {
        return true;
    }
};

void SScintillaSurfaceSOUI_RegisterFactory()
{
    // 已是宿主工厂时直接复用，保证 SScintillaView::Init() 幂等。
    ::SurfaceFactory *pCurrent = ::Scintilla_GetSurfaceFactory();
    if (!pCurrent || pCurrent->GetTechnology() != SC_TECHNOLOGY_HOST)
    {
        // 由外部 new 出 IUnknown 工厂并交给 Scintilla 持有引用；Registration
        // 内部会 AddRef，因此这里释放外部初始引用。
        SurfaceFactorySOUI *pFactory = new SurfaceFactorySOUI;
        ::Scintilla_RegisterSurfaceFactory(pFactory);
        pFactory->Release();
    }
    // 静态库要求外部主动初始化平台；放在注册之后，避免先创建内置后端。
    ::Platform_Initialise(::GetModuleHandle(NULL));
}

SNSEND
