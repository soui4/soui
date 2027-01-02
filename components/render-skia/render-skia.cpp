#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif //_CRT_SECURE_NO_WARNINGS

#include <core/SkShader.h>
#include <core/SkDevice.h>
#include <effects/SkDashPathEffect.h>
#include <effects/SkGradientShader.h>
#include <effects/SkBlurMaskFilter.h>
#include <effects/SkDropShadowImageFilter.h>
#include <core/SkGraphics.h>
#include <core/SkThread.h>
#include <core/SkPathMeasure.h>
#include <core/SkImageFilter.h>
#include <src/core/SkScalerContext.h>
#include <src/effects/SkBlurMask.h>
#include <pathops/SkPathOps.h>
#include <svg/SkSVGParser.h>
#include <svg/SkSVGTypes.h>
#include <gdialpha.h>

#include "drawtext-skia.h"

#include "render-skia.h"

#include "GLContext-Skia.h"

#include "skia2rop2.h"
#include "PathEffect-Skia.h"
#include "MaskFilter-Skia.h"
#include "ImageFilter-Skia.h"
#include <tchar.h>
#include <algorithm>
#include <vector>
#include <map>
#ifdef __OHOS__
#include <fontconfig/fontconfig.h>
#include <mutex>
#endif
#include <windows.h>
#include <string/strcpcvt.h>
#include <helper/SAutoBuf.h>
#include <src/nanosvg.h>

#define getTotalClip internal_private_getTotalClip
// #include <vld.h>

#ifndef PI // PI
#define PI ((float)3.141592654f)
#endif

SNSBEGIN
#ifdef __OHOS__
static void InitOhosSkiaFontConfig()
{
    static std::once_flag s_once;
    std::call_once(s_once, []() {
        FcInit();
        FcConfig *config = FcConfigGetCurrent();
        if (!config)
            return;

        const char *fontDirs[] = {
            "/system/fonts",
            "/system/font",
            "/vendor/fonts",
            "/hw_product/fonts",
        };
        for (const char *dir : fontDirs)
            FcConfigAppFontAddDir(config, (const FcChar8 *)dir);
        FcConfigBuildFonts(config);
    });
}

static bool OhosEqualsNoCase(const char *lhs, const char *rhs)
{
    if (!lhs || !rhs)
        return lhs == rhs;
    while (*lhs && *rhs)
    {
        char a = *lhs++;
        char b = *rhs++;
        if (a >= 'A' && a <= 'Z')
            a = char(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = char(b - 'A' + 'a');
        if (a != b)
            return false;
    }
    return *lhs == 0 && *rhs == 0;
}

static bool OhosContainsNonAscii(const char *text)
{
    if (!text)
        return false;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p)
    {
        if ((*p) & 0x80)
            return true;
    }
    return false;
}

static const char *OhosNormalizeSkiaFontFamily(const char *family)
{
    if (!family || !family[0])
        return "HarmonyOS Sans SC";

    const char *aliases[] = {
        "simsun",
        "nsimsun",
        "simhei",
        "microsoft yahei",
        "microsoft jhenghei",
        "arial",
    };
    for (const char *alias : aliases)
    {
        if (OhosEqualsNoCase(family, alias))
            return "HarmonyOS Sans SC";
    }
    if (OhosContainsNonAscii(family))
        return "HarmonyOS Sans SC";
    return family;
}

static SkTypeface *CreateOhosSkiaTypeface(const char *family, SkTypeface::Style style, BYTE charSet)
{
    InitOhosSkiaFontConfig();
    const char *families[] = {
        OhosNormalizeSkiaFontFamily(family),
        "HarmonyOS Sans SC",
        "FZHeiT-SC",
        "FZHeiT-SC-Regular",
        "sans-serif",
    };
    for (const char *candidate : families)
    {
        SkTypeface *typeface = SkTypeface::CreateFromName(candidate, style, charSet);
        if (typeface)
            return typeface;
    }
    return SkTypeface::RefDefault(style);
}
#endif

// PS_SOLID
static const float ps_solid[] = { 1.0f, 0.0f };
static const float ps_dash[] = { 12.0f, 6.0f };
static const float ps_dot[] = { 3.0f, 3.0f };
static const float ps_dashdot[] = { 12.0f, 3.0f, 3.0f, 6.0f };
static const float ps_dashdotdot[] = { 12.0f, 3.0f, 3.0f, 3.0f, 3.0f, 6.0f };
#define MAX_DASH_SEGS  ARRAYSIZE(ps_dashdotdot)
const struct LineDashEffect
{
    const float *fDash;
    int nCount;
} LINEDASHEFFECT[] = {
    { ps_solid, ARRAYSIZE(ps_solid) }, { ps_dash, ARRAYSIZE(ps_dash) }, { ps_dot, ARRAYSIZE(ps_dot) }, { ps_dashdot, ARRAYSIZE(ps_dashdot) }, { ps_dashdotdot, ARRAYSIZE(ps_dashdotdot) },
};

bool String2Bool(const SStringW &value)
{
    SASSERT(!value.IsEmpty());
    return !(value == L"false" || value == L"0");
}

SkIRect toSkIRect(LPCRECT pRc)
{
    SkIRect rc = { (int)pRc->left, (int)pRc->top, (int)pRc->right, (int)pRc->bottom };
    return rc;
}

SkRect toSkRect(LPCRECT pRc)
{
    SkIRect rc = { (int)pRc->left, (int)pRc->top, (int)pRc->right, (int)pRc->bottom };
    return SkRect::Make(rc);
}

void SkRect2RECT(const SkRect &rcIn, RECT *rcOut)
{
    rcOut->left = (int)rcIn.fLeft;
    rcOut->top = (int)rcIn.fTop;
    rcOut->right = (int)(rcIn.fRight + 0.5f);
    rcOut->bottom = (int)(rcIn.fBottom + 0.5f);
}

void InflateSkRect(SkRect *pRect, SkScalar dx, SkScalar dy)
{
    pRect->fLeft -= dx;
    pRect->fRight += dx;
    pRect->fTop -= dy;
    pRect->fBottom += dy;
}

int RectWid(LPCRECT pRc)
{
    return pRc->right - pRc->left;
}
int RectHei(LPCRECT pRc)
{
    return pRc->bottom - pRc->top;
}

#define PS_ENDCAP_ROUND  0x00000000
#define PS_ENDCAP_SQUARE 0x00000100
#define PS_ENDCAP_FLAT   0x00000200
#define PS_ENDCAP_MASK   0x00000F00

#define PS_JOIN_ROUND 0x00000000
#define PS_JOIN_BEVEL 0x00001000
#define PS_JOIN_MITER 0x00002000
#define PS_JOIN_MASK  0x0000F000

#define PS_COSMETIC  0x00000000
#define PS_GEOMETRIC 0x00010000
#define PS_TYPE_MASK 0x000F0000

class SLineDashEffect {
  public:
    SLineDashEffect(int iStyle, int nLineWidth)
        : pDashPathEffect(NULL)
    {
        iStyle = iStyle & PS_STYLE_MASK;
        if (iStyle > PS_SOLID && iStyle <= PS_DASHDOTDOT)
        {
            const LineDashEffect *pEff = &LINEDASHEFFECT[iStyle];
            float pDash[MAX_DASH_SEGS];
            for (int i = 0; i < pEff->nCount; i++)
            {
                pDash[i] = pEff->fDash[i] * nLineWidth;
            }
            pDashPathEffect = SkDashPathEffect::Create(pDash, pEff->nCount, 0.0f);
        }
    }
    ~SLineDashEffect()
    {
        if (pDashPathEffect)
            pDashPathEffect->unref();
    }

    SkDashPathEffect *Get() const
    {
        return pDashPathEffect;
    }

  private:
    SkDashPathEffect *pDashPathEffect;
};

class SStrokeCap {
  public:
    SStrokeCap(int iStyle)
    {
        iStyle = iStyle & PS_ENDCAP_MASK;
        switch (iStyle)
        {
        case PS_ENDCAP_ROUND:
            m_Cap = SkPaint::kRound_Cap;
            break;
        case PS_ENDCAP_SQUARE:
            m_Cap = SkPaint::kSquare_Cap;
            break;
        case PS_ENDCAP_FLAT:
        default:
            m_Cap = SkPaint::kDefault_Cap;
            break;
        }
    }

    SkPaint::Cap Get() const
    {
        return m_Cap;
    }

  private:
    SkPaint::Cap m_Cap;
};

class SStrokeJoin {
  public:
    SStrokeJoin(int iStyle)
    {
        iStyle = iStyle & PS_JOIN_MASK;
        switch (iStyle)
        {
        case PS_JOIN_ROUND:
            m_Join = SkPaint::kRound_Join;
            break;
        case PS_JOIN_BEVEL:
            m_Join = SkPaint::kBevel_Join;
            break;
        case PS_JOIN_MITER:
        default:
            m_Join = SkPaint::kDefault_Join;
            break;
        }
    }
    SkPaint::Join Get() const
    {
        return m_Join;
    }

  private:
    SkPaint::Join m_Join;
};
//////////////////////////////////////////////////////////////////////////
// SRenderFactory_Skia

SRenderFactory_Skia::SRenderFactory_Skia()
{
    SGPURenderEnv::Acquire();
    SkGraphics::Init();
    SkGraphics::SetFontCacheCountLimit(500); // cache up to 500 font resource.

    LOGFONT lf = { 0 };
    lf.lfHeight = 20;
#ifdef _WIN32
    _tcscpy(lf.lfFaceName, _T("宋体"));
#elif defined(__OHOS__)
    _tcscpy(lf.lfFaceName, _T("HarmonyOS Sans SC"));
#else
    _tcscpy(lf.lfFaceName, _T("simsun"));
#endif //_WIN32
    CreateFont(&m_defFont, &lf);
}

SRenderFactory_Skia::~SRenderFactory_Skia()
{
    m_defFont = NULL;
    // Release the process-wide fallback typeface cache before Skia tears down
    // its own caches. Unlike an atexit hook, this stays valid when render-skia
    // is loaded/unloaded repeatedly as a plugin.
    SkScalerContext::ClearFontFallbackCache();
    SkGraphics::Term();
    SGPURenderEnv::Release();
}

void SRenderFactory_Skia::SetImgDecoderFactory(IImgDecoderFactory *pImgDecoderFac)
{
    m_imgDecoderFactory = pImgDecoderFac;
}

IImgDecoderFactory *SRenderFactory_Skia::GetImgDecoderFactory()
{
    return m_imgDecoderFactory;
}

// OpenGL 硬件加速渲染目标开关，默认开启；Render_Skia_EnableGPU 可关闭
static BOOL s_bSkiaEnableGPU = FALSE;

BOOL SRenderFactory_Skia::CreateRenderTarget(IRenderTarget **ppRenderTarget, int nWid, int nHei)
{
    *ppRenderTarget = new SRenderTarget_Skia(this, nWid, nHei);
    return TRUE;
}

BOOL SRenderFactory_Skia::CreateFont(IFontS **ppFont, const LOGFONT *lf)
{
    *ppFont = new SFont_Skia(this, lf);
    return TRUE;
}

BOOL SRenderFactory_Skia::CreateBitmap(IBitmapS **ppBitmap)
{
    *ppBitmap = new SBitmap_Skia(this);
    return TRUE;
}

BOOL SRenderFactory_Skia::CreateRegion(IRegionS **ppRgn)
{
    *ppRgn = new SRegion_Skia(this);
    return TRUE;
}

BOOL SRenderFactory_Skia::CreatePath(IPathS **ppPath)
{
    *ppPath = new SPath_Skia(this);
    return TRUE;
}

BOOL SRenderFactory_Skia::CreatePathEffect(REFGUID guidEffect, IPathEffect **ppPathEffect)
{
    *ppPathEffect = NULL;

    if (guidEffect == __suidof(ICornerPathEffect))
    {
        *ppPathEffect = (IPathEffect *)new SPathEffect_Corner();
    }
    else if (guidEffect == __suidof(IDashPathEffect))
    {
        *ppPathEffect = (IPathEffect *)new SPathEffect_Dash();
    }
    else if (guidEffect == __suidof(IDiscretePathEffect))
    {
        *ppPathEffect = (IPathEffect *)new SPathEffect_Discrete();
    }
    return (*ppPathEffect) != NULL;
}

BOOL SRenderFactory_Skia::CreateMaskFilter(REFGUID guidEffect, IMaskFilter **ppMaskFilter)
{
    *ppMaskFilter = NULL;
    if (guidEffect == __suidof(IMaskFilterBlur))
    {
        *ppMaskFilter = (IMaskFilter *)new SMaskFilter_Blur();
    }
    else if (guidEffect == __suidof(IMaskFilterEmboss))
    {
        *ppMaskFilter = (IMaskFilter *)new SMaskFilter_Emboss();
    }
    return (*ppMaskFilter) != NULL;
}

BOOL SRenderFactory_Skia::CreateImageFilter(REFGUID guidEffect, IImageFilter **ppImageFilter)
{

    *ppImageFilter = NULL;
    if (guidEffect == __suidof(IDropShadowImageFilter))
    {
        *ppImageFilter = (IImageFilter *)new SDropShadowImageFilter();
    }
    else if (guidEffect == __suidof(IBlurImageFilter))
    {
        *ppImageFilter = (IImageFilter *)new SBlurImageFilter();
    }
    else if (guidEffect == __suidof(IComposeImageFilter))
    {
        *ppImageFilter = (IImageFilter *)new SComposeImageFilter();
    }
    else if (guidEffect == __suidof(IMergeImageFilter))
    {
        *ppImageFilter = (IImageFilter *)new SMergeImageFilter();
    }
    else if (guidEffect == __suidof(ITileImageFilter))
    {
        *ppImageFilter = (IImageFilter *)new STileImageFilter();
    }
    else if (guidEffect == __suidof(IOffsetImageFilter))
    {
        *ppImageFilter = (IImageFilter *)new SOffsetImageFilter();
    }

    return (*ppImageFilter) != NULL;
}

BOOL SRenderFactory_Skia::CreateRenderTarget2(THIS_ IRenderTarget **ppRenderTarget, HWND hWnd)
{
    RECT rc;
    ::GetClientRect(hWnd, &rc);
    // 宿主窗口（不需要离屏渲染）优先使用 OpenGL 硬件加速渲染目标，失败时回退软件渲染
    if (s_bSkiaEnableGPU && SRenderTarget_SkiaGL::Create(this, rc.right, rc.bottom, ppRenderTarget))
        return TRUE;
    return CreateRenderTarget(ppRenderTarget, rc.right, rc.bottom);
}

//----------------------------------------------------------------------------------------------
//////////////////////////////////////////////////////////////////////////
SPen_Skia::SPen_Skia(IRenderFactory *pRenderFac, int iStyle /*=PS_SOLID*/, COLORREF cr /*=0xFF000000*/, int cWidth /*=1*/)
    : TSkiaRenderObjImpl<IPenS, OT_PEN>(pRenderFac)
    , m_nWidth(cWidth)
    , m_style(iStyle)
    , m_cr(cr)
{
}

void SPen_Skia::SetColor(THIS_ COLORREF cr)
{
    m_cr = cr;
}

COLORREF SPen_Skia::GetColor(THIS) SCONST
{
    return m_cr;
}

void SPen_Skia::SetStyle(THIS_ int style)
{
    m_style = style;
}

int SPen_Skia::GetStyle(THIS) SCONST
{
    return m_style;
}

void SPen_Skia::SetWidth(THIS_ int nWid)
{
    m_nWidth = nWid;
}

int SPen_Skia::GetWidth(THIS) SCONST
{
    return m_nWidth;
}

//////////////////////////////////////////////////////////////////////////
// SRenderTarget_Skia

SRenderTarget_Skia::SRenderTarget_Skia(IRenderFactory *pRenderFactory, int nWid, int nHei)
    : m_SkCanvas(NULL)
    , m_curColor(0xFF000000) // 默认黑色
    , m_hGetDC(0)
    , m_nGetDC(0)
    , m_bAntiAlias(true)
    , m_xferMode(kSrcOver_Mode)
    , m_lastSave(0)
{
    m_ptOrg.set(0, 0);
    m_ptCur.set(0, 0);
    m_pRenderFactory = pRenderFactory;

    m_SkCanvas = new SkCanvas();
#if WCHAR_SIZE == 4
    m_paint.setTextEncoding(SkPaint::kUTF32_TextEncoding);
#else
    m_paint.setTextEncoding(SkPaint::kUTF16_TextEncoding);
#endif
    m_paint.setAntiAlias(true);
    m_paint.setLCDRenderText(true);
    m_paint.setStyle(SkPaint::kStrokeAndFill_Style);

    CreatePen(PS_SOLID, SColor(0, 0, 0).toCOLORREF(), 1, &m_defPen);
    SelectObject(m_defPen, NULL);

    CreateSolidColorBrush(SColor(0, 0, 0).toCOLORREF(), &m_defBrush);
    SelectObject(m_defBrush, NULL);

    m_defFont = pRenderFactory->GetDefFont();
    SelectObject(m_defFont, NULL);

    pRenderFactory->CreateBitmap(&m_defBmp);
    m_defBmp->Init(nWid, nHei, NULL);
    SelectObject(m_defBmp, NULL);
    SAutoRefPtr<IPenS> pPen;
    CreatePen(PS_SOLID, SColor(0, 0, 0).toCOLORREF(), 1, &pPen);
    SelectObject(pPen, NULL);
}

SRenderTarget_Skia::~SRenderTarget_Skia()
{
    if (m_SkCanvas)
        delete m_SkCanvas;
}

void SRenderTarget_Skia::EndDraw(THIS)
{
#ifndef _WIN32
    m_curBmp->MarkDirty();
#endif //_WIN32
}

HRESULT SRenderTarget_Skia::CreatePen(int iStyle, COLORREF cr, int cWidth, IPenS **ppPen)
{
    *ppPen = new SPen_Skia(m_pRenderFactory, iStyle, cr, cWidth);
    return S_OK;
}

HRESULT SRenderTarget_Skia::CreateSolidColorBrush(COLORREF cr, IBrushS **ppBrush)
{
    *ppBrush = new SBrush_Skia(m_pRenderFactory, cr);
    return S_OK;
}

HRESULT SRenderTarget_Skia::CreateBitmapBrush(IBitmapS *pBmp, TileMode xtm, TileMode ytm, IBrushS **ppBrush)
{
    SBitmap_Skia *pBmpSkia = (SBitmap_Skia *)pBmp;
    *ppBrush = new SBrush_Skia(m_pRenderFactory, pBmpSkia->GetSkBitmap(), xtm, ytm);
    return S_OK;
}

HRESULT SRenderTarget_Skia::CreateGradientBrush(THIS_ const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha, TileMode tileMode, IBrushS **ppBrush)
{
    *ppBrush = new SBrush_Skia(m_pRenderFactory, pGradients, nCount, info, byAlpha, tileMode);
    return S_OK;
}

HRESULT SRenderTarget_Skia::CreateRegion(IRegionS **ppRegion)
{
    return m_pRenderFactory->CreateRegion(ppRegion) ? S_OK : E_OUTOFMEMORY;
}

HRESULT SRenderTarget_Skia::Resize(SIZE sz)
{
    HRESULT hr = m_curBmp->Init(sz.cx, sz.cy, NULL);
    if (FAILED(hr))
        return hr;
    delete m_SkCanvas;
    m_SkCanvas = new SkCanvas(m_curBmp->GetSkBitmap());
    return S_OK;
}

//////////////////////////////////////////////////////////////////////////
// SRenderTarget_SkiaGL

SRenderTarget_SkiaGL::SRenderTarget_SkiaGL(IRenderFactory *pRenderFactory, int nWid, int nHei)
    : SRenderTarget_Skia(pRenderFactory, nWid, nHei)
    , m_gpuSurface(NULL)
    , m_bGdiInteropDC(FALSE)
    , m_nDrawDepth(0)
{
}

SRenderTarget_SkiaGL::~SRenderTarget_SkiaGL()
{
    if (m_gpuSurface)
    {
        // canvas 由 surface 所有，随 surface 一起释放
        m_SkCanvas = NULL;
        m_gpuSurface->unref();
        m_gpuSurface = NULL;
    }
}

BOOL SRenderTarget_SkiaGL::Create(IRenderFactory *pRenderFactory, int nWid, int nHei, IRenderTarget **ppRenderTarget)
{
    *ppRenderTarget = NULL;
    if (nWid <= 0 || nHei <= 0)
        return FALSE;
    if (!SGPURenderEnv::GetGrContext())
        return FALSE;

    SRenderTarget_SkiaGL *pRT = new SRenderTarget_SkiaGL(pRenderFactory, nWid, nHei);
    if (!pRT->init(nWid, nHei))
    {
        delete pRT;
        return FALSE;
    }
    *ppRenderTarget = pRT;
    return TRUE;
}

bool SRenderTarget_SkiaGL::init(int nWid, int nHei)
{
    GrContext *grCtx = SGPURenderEnv::GetGrContext();
    if (!grCtx || !m_curBmp)
        return false;

    const SkBitmap &bmp = m_curBmp->GetSkBitmap();
    if (bmp.isNull())
        return false;

    // GPU surface 与 CPU 影子位图使用同一像素布局（kN32Premul），保证无缝回读
    m_gpuSurface = SkSurface::NewRenderTarget(grCtx, bmp.info(), 0);
    if (!m_gpuSurface)
        return false;

    delete m_SkCanvas; // 替换基类构造的空光栅画布
    m_SkCanvas = m_gpuSurface->getCanvas();
    return true;
}

void SRenderTarget_SkiaGL::uploadRegion(const SkBitmap &bmp, const SkRegion &rgn)
{
    SkCanvas *canvas = m_gpuSurface->getCanvas();
    if (rgn.isEmpty())
    {
        canvas->writePixels(bmp.info(), bmp.getPixels(), bmp.rowBytes(), 0, 0);
        return;
    }
    const int nWid = bmp.width(), nHei = bmp.height();
    SkRegion::Iterator it(rgn);
    for (; !it.done(); it.next())
    {
        SkIRect rc = it.rect();
        if (rc.fLeft < 0) rc.fLeft = 0;
        if (rc.fTop < 0) rc.fTop = 0;
        if (rc.fRight > nWid) rc.fRight = nWid;
        if (rc.fBottom > nHei) rc.fBottom = nHei;
        if (rc.isEmpty())
            continue;
        const void *src = (const char *)bmp.getPixels() + rc.fTop * bmp.rowBytes() + rc.fLeft * sizeof(SkPMColor);
        SkImageInfo sub = SkImageInfo::MakeN32Premul(rc.width(), rc.height());
        canvas->writePixels(sub, src, bmp.rowBytes(), rc.fLeft, rc.fTop);
    }
}

void SRenderTarget_SkiaGL::downloadRegion(const SkBitmap &bmp, const SkRegion &rgn)
{
    SkCanvas *canvas = m_gpuSurface->getCanvas();
    if (rgn.isEmpty())
    {
        canvas->readPixels(bmp.info(), bmp.getPixels(), bmp.rowBytes(), 0, 0);
        return;
    }
    const int nWid = bmp.width(), nHei = bmp.height();
    SkRegion::Iterator it(rgn);
    for (; !it.done(); it.next())
    {
        SkIRect rc = it.rect();
        if (rc.fLeft < 0) rc.fLeft = 0;
        if (rc.fTop < 0) rc.fTop = 0;
        if (rc.fRight > nWid) rc.fRight = nWid;
        if (rc.fBottom > nHei) rc.fBottom = nHei;
        if (rc.isEmpty())
            continue;
        void *dst = (char *)bmp.getPixels() + rc.fTop * bmp.rowBytes() + rc.fLeft * sizeof(SkPMColor);
        SkImageInfo sub = SkImageInfo::MakeN32Premul(rc.width(), rc.height());
        canvas->readPixels(sub, dst, bmp.rowBytes(), rc.fLeft, rc.fTop);
    }
}

void SRenderTarget_SkiaGL::syncToBitmap()
{
    if (!m_gpuSurface || !m_curBmp)
        return;
    SkCanvas *canvas = m_gpuSurface->getCanvas();
    canvas->flush();
    // 注意：m47 的 SkBitmap 赋值拷贝会把 fPixels 置空（需 lockPixels 才恢复），
    // 必须以引用持有原对象，否则 getPixels() 返回 NULL，readPixels 会向非法地址写入。
    const SkBitmap &bmp = m_curBmp->GetSkBitmap();
    if (bmp.isNull() || !bmp.getPixels())
        return;
    // 只回读本会话 Push 裁剪覆盖到的矩形。老版 skia 在 macOS 上对复杂区域走
    // stencil 裁剪，存在把像素画到区域边界外的缺陷，脏区外一律保留 CPU 位图
    // 内容，GPU 泄漏不进入呈现画面。
    downloadRegion(bmp, m_rgnDraw);
}

void SRenderTarget_SkiaGL::BeginDraw(THIS)
{
    if (!m_gpuSurface)
        return;
    // SOUI 在绘制过程中可能再次触发 WM_PAINT（例如动画回调里的 Update()），
    // 形成 BeginDraw/EndDraw 的嵌套。嵌套会话必须复用最外层的脏区与 GPU 内容：
    // 不能重置 m_rgnDraw（否则外层已绘制的部分不会被回读），更不能重新上传
    // m_rgnDrawPrev（那会用上一帧的 CPU 内容覆盖掉外层本次刚画好的像素，
    // 表现为旧 item 的 hover/选中状态残留）。
    m_nDrawDepth++;
    if (m_nDrawDepth > 1)
        return;
    // CPU 位图是唯一权威画面：会话内只绘制脏区（Push 裁剪记录到 m_rgnDraw），
    // EndDraw 时也只回读脏区。上传同样按需进行：GPU 上未重绘区域的内容与
    // CPU 位图保持一致（上次同步的结果），只需回传上一会话改动过的区域
    // （m_rgnDrawPrev）；该区域为空（首次绘制或 Resize 后）时整图上传。
    m_rgnDraw.setEmpty();
    const SkBitmap &bmp = m_curBmp->GetSkBitmap();
    if (bmp.isNull() || !bmp.getPixels())
    {
        m_nDrawDepth = 0;
        return;
    }
    uploadRegion(bmp, m_rgnDrawPrev);
}

void SRenderTarget_SkiaGL::EndDraw(THIS)
{
    SASSERT(m_nDrawDepth>0);

    m_nDrawDepth--;
    if (m_nDrawDepth > 0)
        return; // 嵌套会话结束：脏区继续累积，由最外层统一回读与呈现
    syncToBitmap();
    SRenderTarget_Skia::EndDraw();
    // 记录本会话脏区，供下一会话 BeginDraw 增量上传
    m_rgnDrawPrev = m_rgnDraw;
}

HRESULT SRenderTarget_SkiaGL::Resize(SIZE sz)
{
    if (!m_gpuSurface)
        return E_FAIL;
    m_rgnDraw.setEmpty();
    m_rgnDrawPrev.setEmpty(); // 新 surface 内容未初始化，下次 BeginDraw 需整图上传
    HRESULT hr = m_curBmp->Init(sz.cx, sz.cy, NULL);
    if (FAILED(hr))
        return hr;

    // canvas 归 surface 所有，先解除引用再释放 surface，避免 double-free
    m_SkCanvas = NULL;
    m_gpuSurface->unref();
    m_gpuSurface = NULL;
    const SkBitmap &bmp = m_curBmp->GetSkBitmap();
    if (!bmp.isNull())
    {
        m_gpuSurface = SkSurface::NewRenderTarget(SGPURenderEnv::GetGrContext(), bmp.info(), 0);
    }
    if (!m_gpuSurface)
    {
        // GPU surface 重建失败时回退软渲染画布，保证 RT 仍可继续绘制
        m_SkCanvas = new SkCanvas(m_curBmp->GetSkBitmap());
        return E_OUTOFMEMORY;
    }
    m_SkCanvas = m_gpuSurface->getCanvas();
    return S_OK;
}

HRESULT SRenderTarget_SkiaGL::PushClipRect(LPCRECT pRect, UINT mode)
{
	// 记录本次 Push 后的精确裁剪范围（尊重 COPY/AND/DIFF 语义），
	// 作为 EndDraw 时 GPU->CPU 的回读范围：既不能漏掉实际绘制区域，
	// 也不能把裁剪挖除/缩小后未绘制的区域并入（老版 skia macOS stencil
	// 裁剪会把像素画到区域边界外，多记会让泄漏进入 CPU 位图并上屏）。
	HRESULT hr = SRenderTarget_Skia::PushClipRect(pRect, mode);
	if (SUCCEEDED(hr) && m_SkCanvas)
	{
		SkRegion rgnClip = m_SkCanvas->getTotalClip();
		m_rgnDraw.op(rgnClip, SkRegion::kUnion_Op);
	}
	return hr;
}

HRESULT SRenderTarget_SkiaGL::PushClipRegion(IRegionS *pRegion, UINT mode)
{
	HRESULT hr = SRenderTarget_Skia::PushClipRegion(pRegion, mode);
	if (SUCCEEDED(hr) && m_SkCanvas)
	{
		SkRegion rgnClip = m_SkCanvas->getTotalClip();
		m_rgnDraw.op(rgnClip, SkRegion::kUnion_Op);
	}
	return hr;
}

HRESULT SRenderTarget_SkiaGL::ClearRect(LPCRECT pRect,COLORREF cr)
{
	HRESULT hr = SRenderTarget_Skia::ClearRect(pRect, cr);
	if (SUCCEEDED(hr) && m_SkCanvas)
	{
		// 清空同样受当前裁剪约束，并入当前裁剪保证回读完整
		SkRegion rgnClip = m_SkCanvas->getTotalClip();
		m_rgnDraw.op(rgnClip, SkRegion::kUnion_Op);
	}
	return hr;
}

HDC SRenderTarget_SkiaGL::GetDC(UINT uFlag)
{
    // GDI 互操作（uFlag==0，如 DrawIconEx）需要基于最新像素操作，补一次 GPU->CPU 同步；
    // 呈现路径（uFlag!=0）直接使用 EndDraw 时同步好的影子位图，避免每帧额外回读。
    if (uFlag == 0)
    {
        syncToBitmap();
        m_bGdiInteropDC = TRUE;
    }
    return SRenderTarget_Skia::GetDC(uFlag);
}

void SRenderTarget_SkiaGL::ReleaseDC(HDC hdc, LPCRECT pRc)
{
    SRenderTarget_Skia::ReleaseDC(hdc, pRc);
    // GDI 互操作可能修改了 CPU 位图，回传 GPU surface
    if (m_bGdiInteropDC && m_gpuSurface && m_curBmp)
    {
        const SkBitmap &bmp = m_curBmp->GetSkBitmap();
        if (!bmp.isNull() && bmp.getPixels())
        {
            // GDI 互操作的绘制受 GetDC 时同步到 DC 的裁剪限制，范围 ⊆ m_rgnDraw，
            // 按该区域增量回传即可；m_rgnDraw 为空（会话外互操作）时整图回传兜底
            uploadRegion(bmp, m_rgnDraw);
        }
#ifndef _WIN32
        m_curBmp->MarkDirty();
#endif // _WIN32
    }
    m_bGdiInteropDC = FALSE;
}


HRESULT SRenderTarget_Skia::PushClipRect(LPCRECT pRect, UINT mode /*=RGN_AND*/)
{
    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);

    m_SkCanvas->save();

    m_SkCanvas->clipRect(skrc, SRegion_Skia::RGNMODE2SkRgnOP(mode));
    return S_OK;
}

HRESULT SRenderTarget_Skia::PushClipRegion(IRegionS *pRegion, UINT mode /*=RGN_AND*/)
{
    SRegion_Skia *rgn_skia = (SRegion_Skia *)pRegion;
    SkRegion rgn = rgn_skia->GetRegion();
    rgn.translate((int)m_ptOrg.fX, (int)m_ptOrg.fY);

    m_SkCanvas->save();

    m_SkCanvas->clipRegion(rgn, SRegion_Skia::RGNMODE2SkRgnOP(mode));

    return S_OK;
}

HRESULT SRenderTarget_Skia::PopClip()
{
    m_SkCanvas->restore();
    return S_OK;
}

HRESULT SRenderTarget_Skia::ExcludeClipRect(LPCRECT pRc)
{
    SkRect skrc = toSkRect(pRc);
    skrc.offset(m_ptOrg);
    m_SkCanvas->clipRect(skrc, SkRegion::kDifference_Op);
    return S_OK;
}

HRESULT SRenderTarget_Skia::SaveClip(int *pnState)
{
    m_lastSave = m_SkCanvas->save();
    if (pnState)
        *pnState = m_lastSave;
    return S_OK;
}

HRESULT SRenderTarget_Skia::RestoreClip(int nState /*=-1*/)
{
    if (nState == -1)
        nState = m_lastSave;
    m_SkCanvas->restoreToCount(nState);
    return S_OK;
}

HRESULT SRenderTarget_Skia::GetClipRegion(IRegionS **ppRegion)
{
    SRegion_Skia *pRgn = new SRegion_Skia(m_pRenderFactory);
    SkRegion rgn = m_SkCanvas->getTotalClip();
    // 需要将rect的viewOrg还原
    rgn.translate((int)-m_ptOrg.fX, (int)-m_ptOrg.fY);
    pRgn->SetRegion(rgn);
    *ppRegion = pRgn;
    return S_OK;
}

HRESULT SRenderTarget_Skia::GetClipBox(LPRECT prc)
{
    SkRect skrc = { 0,0,0,0 };
    m_SkCanvas->getClipBounds(&skrc);
    // 需要将rect的viewOrg还原
    skrc.offset(-m_ptOrg);

    prc->left = (LONG)skrc.fLeft;
    prc->top = (LONG)skrc.fTop;
    prc->right = (LONG)skrc.fRight;
    prc->bottom = (LONG)skrc.fBottom;
    // 需要4周缩小一个单位才是和GDI相同的剪裁区
    ::InflateRect(prc, -1, -1);
    return S_OK;
}

HRESULT SRenderTarget_Skia::BitBlt(LPCRECT pRcDest, IRenderTarget *pRTSour, int xSrc, int ySrc, DWORD dwRop /*=SRCCOPY*/)
{
    SkPaint paint = m_paint;
    paint.setStyle(SkPaint::kFill_Style);
    SetPaintXferMode(paint, dwRop);

    SRenderTarget_Skia *pRtSourSkia = (SRenderTarget_Skia *)pRTSour;
    const SkBitmap &bmpSrc = pRtSourSkia->m_curBmp->GetSkBitmap();
    POINT ptSourViewport;
    pRtSourSkia->GetViewportOrg(&ptSourViewport);
    xSrc += ptSourViewport.x;
    ySrc += ptSourViewport.y;

    SkIRect isrc = { xSrc, ySrc, xSrc + RectWid(pRcDest), ySrc + RectHei(pRcDest) };
    SkRect skrc = toSkRect(pRcDest);
    skrc.offset(m_ptOrg);
    m_SkCanvas->drawBitmapRect(bmpSrc, &isrc, skrc, &paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawTextA(LPCSTR pszText, int cchLen, LPRECT pRc, UINT uFormat)
{
    if (!pszText)
        return E_INVALIDARG;
    if (cchLen < 0)
        cchLen = (int)strlen(pszText);
#if defined(_WIN32)
    const SStringW strW = S_CA2W(SStringA(pszText, cchLen), CP_ACP);
#else
    const SStringW strW = S_CA2W(SStringA(pszText, cchLen), CP_UTF8);
#endif
    return DrawTextW(strW, strW.GetLength(), pRc, uFormat);
}

HRESULT SRenderTarget_Skia::DrawTextW(LPCWSTR pszText, int cchLen, LPRECT pRc, UINT uFormat)
{
    if (!pszText)
        return E_INVALIDARG;
    if (cchLen < 0)
        cchLen = (int)wcslen(pszText);
    if (cchLen == 0)
    {
        if (uFormat & DT_CALCRECT)
        {
            pRc->right = pRc->left;
            pRc->bottom = pRc->top;
        }
        return S_OK;
    }

    SStringW strW(pszText, cchLen);
    SkPaint txtPaint = m_paint;
    SFont_Skia *pFont = m_curFont;
    txtPaint.setTypeface(pFont->GetFont());
    txtPaint.setTextSize(SkIntToScalar(abs(pFont->TextSize())));
    txtPaint.setUnderlineText(!!pFont->IsUnderline());
    txtPaint.setStrikeThruText(!!pFont->IsStrikeOut());
    txtPaint.setStyle(SkPaint::Style(pFont->m_fillStyle));
    txtPaint.setLCDRenderText(!!pFont->m_bLcdText);
    if (pFont->m_maskFilter)
    {
        SkMaskFilter *maskFilter = (SkMaskFilter *)pFont->m_maskFilter->GetPtr();
        txtPaint.setMaskFilter(maskFilter);
    }

    if (uFormat & DT_CENTER)
        txtPaint.setTextAlign(SkPaint::kCenter_Align);
    else if (uFormat & DT_RIGHT)
        txtPaint.setTextAlign(SkPaint::kRight_Align);
    else
        txtPaint.setTextAlign(SkPaint::kLeft_Align);
    SkRect skrc = toSkRect(pRc);
    skrc.offset(m_ptOrg);
    if (uFormat & DT_CALCRECT)
    {
        skrc = DrawText_Skia(m_SkCanvas, strW, strW.GetLength(), skrc, txtPaint, uFormat);
        pRc->left = (int)skrc.fLeft;
        pRc->top = (int)skrc.fTop;
        pRc->right = (int)skrc.fRight;
        pRc->bottom = (int)skrc.fBottom;
    }
    else if (m_curFont->LogFont()->lfEscapement != 0)
    {
        // calc draw size
        SkRect skrcContent = DrawText_Skia(m_SkCanvas, strW, strW.GetLength(), skrc, txtPaint, uFormat | DT_CALCRECT);
        if (uFormat & DT_CENTER)
        {
            skrc.fLeft += (skrc.width() - skrcContent.width()) / 2;
        }
        else if (uFormat & DT_RIGHT)
        {
            skrc.fLeft += skrc.width() - skrcContent.width();
        }
        skrc.fRight = skrc.fLeft + skrcContent.width();
        if (uFormat & DT_VCENTER)
        {
            skrc.fTop += (skrc.height() - skrcContent.height()) / 2;
        }
        else if (uFormat & DT_BOTTOM)
        {
            skrc.fTop += skrc.height() - skrcContent.height();
        }
        skrc.fBottom = skrc.fTop + skrcContent.height();

        SkMatrix oldMtx = m_SkCanvas->getTotalMatrix();
        SkScalar fx = skrc.fLeft;
        SkScalar fy = skrc.fTop;
        SkMatrix mtx;
        float degree = (float)m_curFont->LogFont()->lfEscapement;
        degree /= 10;
        degree = 360.f - degree; // change to clockwise.
        mtx.setRotate(degree);
        mtx.preTranslate(-fx, -fy);
        mtx.postTranslate(fx, fy);
        mtx.postConcat(oldMtx);
        m_SkCanvas->setMatrix(mtx);
        skrc = DrawText_Skia(m_SkCanvas, strW, strW.GetLength(), skrc, txtPaint, uFormat);
        m_SkCanvas->setMatrix(oldMtx);
    }
    else
    {
        DrawText_Skia(m_SkCanvas, strW, strW.GetLength(), skrc, txtPaint, uFormat);
    }
    return S_OK;
}

// MeasureTextExA/W 设置好文本编码与指针后的公共测量实现。
static HRESULT MeasureText_Skia(SkPaint &txtPaint, const void *pText, size_t cbText,
    int nWidthsCap, int cchOut, int *pDx, SIZE *psz, int *pCharCount)
{
    // getTextWidths 与 measureText 使用同一套 glyphCacheProc / advance /
    // SkAutoKern 调整（见 third-part/skia/src/core/SkPaint.cpp），逐字符
    // advance 累加就是整串总宽；MeasureText 与 MeasureTextEx 共用这一条
    // 原始文本测量路径，保证两者结果严格一致。
    SkScalar stackWidths[64];
    std::vector<SkScalar> heapWidths;
    SkScalar *widths = stackWidths;
    if (nWidthsCap > (int)(sizeof(stackWidths) / sizeof(stackWidths[0])))
    {
        heapWidths.resize((size_t)nWidthsCap, 0);
        widths = &heapWidths[0];
    }
    const int count = txtPaint.getTextWidths(pText, cbText, widths);
    double acc = 0.0;
    for (int i = 0; i < count && i < nWidthsCap; ++i)
    {
        acc += widths[i];
        if (pDx && i < cchOut)
            pDx[i] = (int)acc;
    }
    if (pCharCount)
        *pCharCount = count < cchOut ? count : cchOut;
    if (psz)
    {
        psz->cx = (int)acc;
        psz->cy = (int)GetTextHeight_Skia(txtPaint);
    }
    return S_OK;
}

HRESULT SRenderTarget_Skia::MeasureTextA(LPCSTR pszText, int cchLen, SIZE *psz)
{
    return MeasureTextExA(pszText, cchLen, NULL, psz, NULL);
}

HRESULT SRenderTarget_Skia::MeasureTextW(LPCWSTR pszText, int cchLen, SIZE *psz)
{
    return MeasureTextExW(pszText, cchLen, NULL, psz, NULL);
}

HRESULT SRenderTarget_Skia::MeasureTextExA(LPCSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount)
{
    if (pCharCount)
        *pCharCount = 0;
    if (cchLen < 0)
        cchLen = (int)strlen(pszText);

    SkPaint txtPaint = m_paint;
    txtPaint.setTypeface(m_curFont->GetFont());
    txtPaint.setTextSize(SkIntToScalar(abs(m_curFont->TextSize())));

    if (cchLen <= 0)
    {
        if (psz)
        {
            psz->cx = 0;
            psz->cy = (int)GetTextHeight_Skia(txtPaint);
        }
        return S_OK;
    }

#if defined(_WIN32)
    // Windows 的 A 版输入是本机 ANSI 代码页（CP_ACP）字节串，Skia 只认 Unicode，
    // 转成 UTF-16 后复用 W 版；pDx 仍按 Unicode 字符输出。
    const SStringW strW = S_CA2W(SStringA(pszText, cchLen), CP_ACP);
    const int nWide = strW.GetLength();
    if (nWide <= 0)
    {
        if (psz)
        {
            psz->cx = 0;
            psz->cy = (int)GetTextHeight_Skia(txtPaint);
        }
        return S_OK;
    }
    return MeasureText_Skia(txtPaint, (const wchar_t *)strW, (size_t)nWide * sizeof(wchar_t),
        nWide > cchLen ? nWide : cchLen, cchLen, pDx, psz, pCharCount);
#else
    // POSIX / wasm 的 A 版输入即 UTF-8 字节串，Skia 可直接测量。
    txtPaint.setTextEncoding(SkPaint::kUTF8_TextEncoding);
    return MeasureText_Skia(txtPaint, pszText, (size_t)cchLen, cchLen, cchLen, pDx, psz, pCharCount);
#endif
}

HRESULT SRenderTarget_Skia::MeasureTextExW(LPCWSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount)
{
    if (pCharCount)
        *pCharCount = 0;
    if (cchLen < 0)
        cchLen = (int)wcslen(pszText);

    SkPaint txtPaint = m_paint;
    txtPaint.setTypeface(m_curFont->GetFont());
    txtPaint.setTextSize(SkIntToScalar(abs(m_curFont->TextSize())));

    if (cchLen <= 0)
    {
        if (psz)
        {
            psz->cx = 0;
            psz->cy = (int)GetTextHeight_Skia(txtPaint);
        }
        return S_OK;
    }

    // W 版直接把 WCHAR 喂给 Skia：Windows 为 UTF-16、POSIX 为 UTF-32，
    // 与 m_paint 按 WCHAR_SIZE 初始化的编码一致，无需中间转换。
    return MeasureText_Skia(txtPaint, pszText, (size_t)cchLen * sizeof(WCHAR),
        cchLen, cchLen, pDx, psz, pCharCount);
}

HRESULT SRenderTarget_Skia::GetFontMetrics(TEXTMETRIC *ptm)
{
    SkPaint txtPaint = m_paint;
    if (m_curFont)
    {
        txtPaint.setTypeface(m_curFont->GetFont());
        txtPaint.setTextSize(SkIntToScalar(abs(m_curFont->TextSize())));
    }
    SkPaint::FontMetrics m;
    txtPaint.getFontMetrics(&m);
    memset(ptm, 0, sizeof(TEXTMETRIC));
    ptm->tmAscent = (LONG)ceilf(-m.fAscent);
    ptm->tmDescent = (LONG)ceilf(m.fDescent);
    ptm->tmHeight = (LONG)ceilf(-m.fAscent + m.fDescent + m.fLeading);
    ptm->tmInternalLeading = (LONG)ceilf(m.fLeading);
    SIZE sz = { 0, 0 };
    MeasureText(_T("x"), 1, &sz);
    ptm->tmAveCharWidth = sz.cx;
    ptm->tmMaxCharWidth = sz.cx * 2;
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawRectangle(LPCRECT pRect)
{
    SkPaint paint = m_paint;
    paint.setColor(SColor(m_curPen->GetColor()).toARGB());
    SLineDashEffect skDash(m_curPen->GetStyle(), m_curPen->GetWidth());
    paint.setPathEffect(skDash.Get());
    SStrokeCap strokeCap(m_curPen->GetStyle());
    paint.setStrokeCap(strokeCap.Get());
    SStrokeJoin strokeJoin(m_curPen->GetStyle());
    paint.setStrokeJoin(strokeJoin.Get());
    if (m_bAntiAlias)
    {
        paint.setAntiAlias(true);
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth() - 0.5f);
    }
    else
    {
        paint.setAntiAlias(false);
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth());
    }
    paint.setStyle(SkPaint::kStroke_Style);
    ApplyImageFilter(paint);

    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    InflateSkRect(&skrc, -0.5f, -0.5f);
    m_SkCanvas->drawRect(skrc, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::FillRectangle(LPCRECT pRect)
{
    SkPaint paint = m_paint;
    paint.setStyle(SkPaint::kFill_Style);

    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    m_curBrush->InitPaint(paint, skrc);
    ApplyImageFilter(paint);
    InflateSkRect(&skrc, -0.5f, -0.5f);
    m_SkCanvas->drawRect(skrc, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawRoundRect(LPCRECT pRect, POINT pt)
{
    SkPaint paint = m_paint;
    paint.setColor(SColor(m_curPen->GetColor()).toARGB());
    SLineDashEffect skDash(m_curPen->GetStyle(), m_curPen->GetWidth());
    paint.setPathEffect(skDash.Get());
    paint.setStyle(SkPaint::kStroke_Style);
    if (m_bAntiAlias)
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth() - 0.5f);
    }
    else
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth());
    }

    SkRect skrc = toSkRect(pRect);
    InflateSkRect(&skrc, -0.5f, -0.5f); // 要缩小0.5显示效果才和GDI一致。
    skrc.offset(m_ptOrg);
    m_SkCanvas->drawRoundRect(skrc, (SkScalar)pt.x, (SkScalar)pt.y, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::FillRoundRect(LPCRECT pRect, POINT pt)
{
    SkPaint paint = m_paint;

    paint.setStyle(SkPaint::kFill_Style);

    SkRect skrc = toSkRect(pRect);
    InflateSkRect(&skrc, -0.5f, -0.5f); // 要缩小 0.5 显示效果才和 GDI 一致。
    skrc.offset(m_ptOrg);
    m_curBrush->InitPaint(paint, skrc);
    ApplyImageFilter(paint);

    m_SkCanvas->drawRoundRect(skrc, (SkScalar)pt.x, (SkScalar)pt.y, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::FillSolidRoundRect(LPCRECT pRect, POINT pt, COLORREF cr)
{
    SkPaint paint = m_paint;

    paint.setFilterLevel(SkPaint::kNone_FilterLevel);
    paint.setColor(SColor(cr).toARGB());
    paint.setStyle(SkPaint::kFill_Style);

    SkRect skrc = toSkRect(pRect);
    InflateSkRect(&skrc, -0.5f, -0.5f); // 要缩小 0.5 显示效果才和 GDI 一致。
    skrc.offset(m_ptOrg);
    ApplyImageFilter(paint);

    m_SkCanvas->drawRoundRect(skrc, (SkScalar)pt.x, (SkScalar)pt.y, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawLines(LPPOINT pPt, size_t nCount)
{
    SkPoint *pts = new SkPoint[nCount];
    for (size_t i = 0; i < nCount; i++)
    {
        pts[i].fX = (SkScalar)pPt[i].x;
        pts[i].fY = (SkScalar)pPt[i].y;
    }
    SkPoint::Offset(pts, (int)nCount, m_ptOrg);

    SkPaint paint = m_paint;
    if (m_bAntiAlias)
    {
        SkScalar wid = (SkScalar)m_curPen->GetWidth();
        if (wid > 1.0f)
            wid -= 0.5f;
        paint.setStrokeWidth(wid);
    }
    else
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth());
    }

    paint.setColor(SColor(m_curPen->GetColor()).toARGB());
    SLineDashEffect skDash(m_curPen->GetStyle(), m_curPen->GetWidth());
    paint.setPathEffect(skDash.Get());
    SStrokeCap strokeCap(m_curPen->GetStyle());
    paint.setStrokeCap(strokeCap.Get());
    SStrokeJoin strokeJoin(m_curPen->GetStyle());
    paint.setStrokeJoin(strokeJoin.Get());
    paint.setStyle(SkPaint::kStroke_Style);
    m_SkCanvas->drawPoints(SkCanvas::kPolygon_PointMode, nCount, pts, paint);
    delete[] pts;

    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawPolygon(LPPOINT pPt, size_t nCount)
{
    if (!pPt || nCount < 3)
        return E_INVALIDARG;

    SkPath path;
    path.moveTo((SkScalar)pPt[0].x + m_ptOrg.fX, (SkScalar)pPt[0].y + m_ptOrg.fY);
    for (size_t i = 1; i < nCount; i++)
    {
        path.lineTo((SkScalar)pPt[i].x + m_ptOrg.fX, (SkScalar)pPt[i].y + m_ptOrg.fY);
    }
    path.close();

    SkPaint paint = m_paint;
    if (m_bAntiAlias)
    {
        SkScalar wid = (SkScalar)m_curPen->GetWidth();
        if (wid > 1.0f)
            wid -= 0.5f;
        paint.setStrokeWidth(wid);
    }
    else
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth());
    }

    paint.setColor(SColor(m_curPen->GetColor()).toARGB());
    SLineDashEffect skDash(m_curPen->GetStyle(), m_curPen->GetWidth());
    paint.setPathEffect(skDash.Get());
    SStrokeCap strokeCap(m_curPen->GetStyle());
    paint.setStrokeCap(strokeCap.Get());
    SStrokeJoin strokeJoin(m_curPen->GetStyle());
    paint.setStrokeJoin(strokeJoin.Get());
    paint.setStyle(SkPaint::kStroke_Style);

    m_SkCanvas->drawPath(path, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::FillPolygon(LPPOINT pPt, size_t nCount)
{
    if (!pPt || nCount < 3)
        return E_INVALIDARG;

    SkPath path;
    path.moveTo((SkScalar)pPt[0].x + m_ptOrg.fX, (SkScalar)pPt[0].y + m_ptOrg.fY);
    for (size_t i = 1; i < nCount; i++)
    {
        path.lineTo((SkScalar)pPt[i].x + m_ptOrg.fX, (SkScalar)pPt[i].y + m_ptOrg.fY);
    }
    path.close();
    SkRect rcPath = path.getBounds();
    SkPaint paint = m_paint;
    m_curBrush->InitPaint(paint, rcPath);
    ApplyImageFilter(paint);
    m_SkCanvas->drawPath(path, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::MoveToEx(POINT pt, LPPOINT lpPoint)
{
    if (lpPoint)
    {
        lpPoint->x = (LONG)m_ptCur.fX;
        lpPoint->y = (LONG)m_ptCur.fY;
    }
    m_ptCur.set((SkScalar)pt.x, (SkScalar)pt.y);
    return S_OK;
}

HRESULT SRenderTarget_Skia::LineTo(POINT pt)
{
    SkPaint paint = m_paint;
    paint.setColor(SColor(m_curPen->GetColor()).toARGB());
    SLineDashEffect skDash(m_curPen->GetStyle(), m_curPen->GetWidth());
    paint.setPathEffect(skDash.Get());
    paint.setStyle(SkPaint::kStroke_Style);
    m_SkCanvas->drawLine(m_ptCur.fX + m_ptOrg.fX, m_ptCur.fY + m_ptOrg.fY, pt.x + m_ptOrg.fX, pt.y + m_ptOrg.fY, paint);
    m_ptCur.set((SkScalar)pt.x, (SkScalar)pt.y);
    return S_OK;
}

HRESULT SRenderTarget_Skia::GetCurrentPositionEx(LPPOINT lpPoint)
{
    if (lpPoint)
    {
        lpPoint->x = (LONG)m_ptCur.fX;
        lpPoint->y = (LONG)m_ptCur.fY;
    }
    return S_OK;
}

HRESULT SRenderTarget_Skia::TextOutA(int x, int y, LPCSTR lpszString, int nCount)
{
    if (!lpszString)
        return E_INVALIDARG;
    if (nCount < 0)
        nCount = (int)strlen(lpszString);
#if defined(_WIN32)
    const SStringW strW = S_CA2W(SStringA(lpszString, nCount), CP_ACP);
#else
    const SStringW strW = S_CA2W(SStringA(lpszString, nCount), CP_UTF8);
#endif
    return TextOutW(x, y, strW, strW.GetLength());
}

HRESULT SRenderTarget_Skia::TextOutW(int x, int y, LPCWSTR lpszString, int nCount)
{
    if (!lpszString)
        return E_INVALIDARG;
    if (nCount < 0)
        nCount = (int)wcslen(lpszString);
    SkPaint txtPaint = m_paint;
    txtPaint.setStyle(SkPaint::kStrokeAndFill_Style);
    txtPaint.setTypeface(m_curFont->GetFont());
    txtPaint.setTextSize(SkIntToScalar(abs(m_curFont->TextSize())));
    txtPaint.setUnderlineText(!!m_curFont->IsUnderline());
    txtPaint.setStrikeThruText(!!m_curFont->IsStrikeOut());

    SkPaint::FontMetrics metrics;
    txtPaint.getFontMetrics(&metrics);
    float lineSpan = GetTextHeightFromMetrics(metrics);
    bool  bUseAllHeight = (lineSpan == -metrics.fTop + metrics.fBottom);

    SkScalar fx = m_ptOrg.fX + x;
    SkScalar fy = m_ptOrg.fY + y;

    SkMatrix oldMtx = m_SkCanvas->getTotalMatrix();
    if (m_curFont->LogFont()->lfEscapement != 0)
    {
        SkMatrix mtx;
        float degree = (float)m_curFont->LogFont()->lfEscapement;
        degree /= 10;
        degree = 360.f - degree; // change to clockwise.
        mtx.setRotate(degree);
        mtx.preTranslate(-fx, -fy);
        mtx.postTranslate(fx, fy);
        mtx.postConcat(oldMtx);
        m_SkCanvas->setMatrix(mtx);
    }
    fy += -(bUseAllHeight?metrics.fTop:metrics.fAscent);
    //fy += -metrics.fTop;
    m_SkCanvas->drawText((LPCWSTR)lpszString, (size_t)nCount * sizeof(WCHAR), fx, fy, txtPaint);
    if (m_curFont->LogFont()->lfEscapement != 0)
    {
        m_SkCanvas->setMatrix(oldMtx);
    }
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawIconEx(int xLeft, int yTop, HICON hIcon, int cxWidth, int cyWidth, UINT diFlags)
{
    HDC hdc = GetDC(0);
#ifdef _WIN32
    ICONINFO ii = { 0 };
    ::GetIconInfo(hIcon, &ii);
    SASSERT(ii.hbmColor);
    BITMAP bm;
    ::GetObject(ii.hbmColor, sizeof(bm), &bm);

    ALPHAINFO ai;
    RECT rc = { xLeft, yTop, xLeft + cxWidth, yTop + cyWidth };
    CGdiAlpha::AlphaBackup(hdc, &rc, ai);
    BOOL bRet = ::DrawIconEx(hdc, xLeft, yTop, hIcon, cxWidth, cyWidth, 0, NULL, diFlags);
    CGdiAlpha::AlphaRestore(ai);
    if (ii.hbmColor)
        DeleteObject(ii.hbmColor);
    if (ii.hbmMask)
        DeleteObject(ii.hbmMask);
#else
    BOOL bRet = ::DrawIconEx(hdc, xLeft, yTop, hIcon, cxWidth, cyWidth, 0, NULL, diFlags);
#endif //_WIN32
    ReleaseDC(hdc, NULL);
    return bRet ? S_OK : S_FALSE;
}

HRESULT SRenderTarget_Skia::DrawBitmap(LPCRECT pRcDest, const IBitmapS *pBitmap, int xSrc, int ySrc, BYTE byAlpha /*=0xFF*/)
{
    SBitmap_Skia *pBmp = (SBitmap_Skia *)pBitmap;
    const SkBitmap &bmp = pBmp->GetSkBitmap();

    SIZE szBmp = pBmp->Size();
    int nWid = (std::min)(pRcDest->right - pRcDest->left, szBmp.cx);
    int nHei = (std::min)(pRcDest->bottom - pRcDest->top, szBmp.cy);

    RECT rcSrc = { xSrc, ySrc, xSrc + nWid, ySrc + nHei };
    RECT rcDst = { pRcDest->left, pRcDest->top, pRcDest->left + nWid, pRcDest->top + nHei };

    SkRect skrcSrc = toSkRect(&rcSrc);
    SkRect skrcDst = toSkRect(&rcDst);

    skrcDst.offset(m_ptOrg);

    SkPaint paint = m_paint;
    BYTE oldAlpha = paint.getAlpha();
    paint.setAlpha(byAlpha);
    m_SkCanvas->drawBitmapRectToRect(bmp, &skrcSrc, skrcDst, &paint);
    paint.setAlpha(oldAlpha);
    return S_OK;
}

HRESULT SRenderTarget_Skia::AlphaBlend(LPCRECT pRcDest, IRenderTarget *pRTSrc, LPCRECT pRcSrc, BYTE byAlpha)
{
    IBitmapS *pBmp = (IBitmapS *)pRTSrc->GetCurrentObject(OT_BITMAP);
    if (!pBmp)
        return S_FALSE;
    RECT rcSrc = *pRcSrc;
    POINT ptSrcOrg;
    pRTSrc->GetViewportOrg(&ptSrcOrg);
    SRenderTarget_Skia *pRTSrc_Skia = (SRenderTarget_Skia *)pRTSrc;
    SkMatrix mtx = pRTSrc_Skia->m_SkCanvas->getTotalMatrix();
    if (!mtx.isIdentity())
    {
        SkRect rc = toSkRect(&rcSrc);
        mtx.mapRect(&rc);
        SkRect2RECT(rc, &rcSrc);
    }
    OffsetRect(&rcSrc, ptSrcOrg.x, ptSrcOrg.y);
    return DrawBitmapEx(pRcDest, pBmp, &rcSrc, MAKELONG(EM_STRETCH, kUndef_FilterLevel), byAlpha);
}

HRESULT SRenderTarget_Skia::DrawBitmapEx(LPCRECT pRcDest, const IBitmapS *pBitmap, LPCRECT pRcSrc, UINT expendMode, BYTE byAlpha /*=0xFF*/)
{
    UINT expendModeLow = LOWORD(expendMode);

    const SkMatrix &m = m_SkCanvas->getTotalMatrix();

    if (m.isIdentity() && (expendModeLow == EM_NULL || (RectWid(pRcDest) == RectWid(pRcSrc) && RectHei(pRcDest) == RectHei(pRcSrc))))
        return DrawBitmap(pRcDest, pBitmap, pRcSrc->left, pRcSrc->top, byAlpha);

    SBitmap_Skia *pBmp = (SBitmap_Skia *)pBitmap;
    const SkBitmap &bmp = pBmp->GetSkBitmap();

    RECT rcSour = { 0, 0, bmp.width(), bmp.height() };
    if (!pRcSrc)
        pRcSrc = &rcSour;
    SkRect rcSrc = toSkRect(pRcSrc);
    SkRect rcDest = toSkRect(pRcDest);
    rcDest.offset(m_ptOrg);

    SkPaint paint = m_paint;
    BYTE oldAlpha = paint.getAlpha();
    paint.setAlpha(byAlpha);

    SkPaint::FilterLevel fl = (SkPaint::FilterLevel)HIWORD(expendMode); // SkPaint::kNone_FilterLevel;
    if (SOUI::FilterLevel(fl) != SOUI::kUndef_FilterLevel)
        paint.setFilterLevel(fl);

    if (expendModeLow == EM_STRETCH)
    {
        m_SkCanvas->drawBitmapRectToRect(bmp, &rcSrc, rcDest, &paint);
    }
    else
    {
        PushClipRect(pRcDest, RGN_AND);

        SkIRect rcSrc = toSkIRect(pRcSrc);
        SkRect rcSubDest = { 0.0f, 0.0f, (float)rcSrc.width(), (float)rcSrc.height() };
        for (float y = rcDest.fTop; y < rcDest.fBottom; y += rcSrc.height())
        {
            rcSubDest.offsetTo(rcDest.fLeft, y);
            for (float x = rcDest.fLeft; x < rcDest.fRight; x += rcSrc.width())
            {
                m_SkCanvas->drawBitmapRect(bmp, &rcSrc, rcSubDest, &paint);
                rcSubDest.offset((float)rcSrc.width(), 0.0f);
            }
        }

        PopClip();
    }
    paint.setAlpha(oldAlpha);
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawBitmap9Patch(LPCRECT pRcDest, const IBitmapS *pBitmap, LPCRECT pRcSrc, LPCRECT pRcSourMargin, UINT expendMode, BYTE byAlpha /*=0xFF*/)
{
    LONG xDest[4] = { pRcDest->left, pRcDest->left + pRcSourMargin->left, pRcDest->right - pRcSourMargin->right, pRcDest->right };
    LONG xSrc[4] = { pRcSrc->left, pRcSrc->left + pRcSourMargin->left, pRcSrc->right - pRcSourMargin->right, pRcSrc->right };
    LONG yDest[4] = { pRcDest->top, pRcDest->top + pRcSourMargin->top, pRcDest->bottom - pRcSourMargin->bottom, pRcDest->bottom };
    LONG ySrc[4] = { pRcSrc->top, pRcSrc->top + pRcSourMargin->top, pRcSrc->bottom - pRcSourMargin->bottom, pRcSrc->bottom };

    // 首先保证九宫分割正常
    if (!(xSrc[0] <= xSrc[1] && xSrc[1] <= xSrc[2] && xSrc[2] <= xSrc[3]))
        return S_FALSE;
    if (!(ySrc[0] <= ySrc[1] && ySrc[1] <= ySrc[2] && ySrc[2] <= ySrc[3]))
        return S_FALSE;

    // 调整目标位置
    int nDestWid = pRcDest->right - pRcDest->left;
    int nDestHei = pRcDest->bottom - pRcDest->top;

    if ((pRcSourMargin->left + pRcSourMargin->right) > nDestWid)
    { // 边缘宽度大于目标宽度的处理
        if (pRcSourMargin->left >= nDestWid)
        { // 只绘制左边部分
            xSrc[1] = xSrc[2] = xSrc[3] = xSrc[0] + nDestWid;
            xDest[1] = xDest[2] = xDest[3] = xDest[0] + nDestWid;
        }
        else if (pRcSourMargin->right >= nDestWid)
        { // 只绘制右边部分
            xSrc[0] = xSrc[1] = xSrc[2] = xSrc[3] - nDestWid;
            xDest[0] = xDest[1] = xDest[2] = xDest[3] - nDestWid;
        }
        else
        { // 先绘制左边部分，剩余的用右边填充
            int nRemain = xDest[3] - xDest[1];
            xSrc[2] = xSrc[3] - nRemain;
            xDest[2] = xDest[3] - nRemain;
        }
    }

    if (pRcSourMargin->top + pRcSourMargin->bottom > nDestHei)
    {
        if (pRcSourMargin->top >= nDestHei)
        { // 只绘制上边部分
            ySrc[1] = ySrc[2] = ySrc[3] = ySrc[0] + nDestHei;
            yDest[1] = yDest[2] = yDest[3] = yDest[0] + nDestHei;
        }
        else if (pRcSourMargin->bottom >= nDestHei)
        { // 只绘制下边部分
            ySrc[0] = ySrc[1] = ySrc[2] = ySrc[3] - nDestHei;
            yDest[0] = yDest[1] = yDest[2] = yDest[3] - nDestHei;
        }
        else
        { // 先绘制左边部分，剩余的用右边填充
            int nRemain = yDest[3] - yDest[1];
            ySrc[2] = ySrc[3] - nRemain;
            yDest[2] = yDest[3] - nRemain;
        }
    }

    // 定义绘制模式
    UINT mode[3][3] = { { EM_NULL, expendMode, EM_NULL }, { expendMode, expendMode, expendMode }, { EM_NULL, expendMode, EM_NULL } };
    bool bAntiAlias = m_paint.isAntiAlias();
    m_paint.setAntiAlias(false);
    for (int y = 0; y < 3; y++)
    {
        if (ySrc[y] == ySrc[y + 1])
            continue;
        for (int x = 0; x < 3; x++)
        {
            if (xSrc[x] == xSrc[x + 1])
                continue;
            RECT rcSrc = { xSrc[x], ySrc[y], xSrc[x + 1], ySrc[y + 1] };
            RECT rcDest = { xDest[x], yDest[y], xDest[x + 1], yDest[y + 1] };
            DrawBitmapEx(&rcDest, pBitmap, &rcSrc, mode[y][x], byAlpha);
        }
    }
    m_paint.setAntiAlias(bAntiAlias);
    return S_OK;
}

IRenderObj *SRenderTarget_Skia::GetCurrentObject(OBJTYPE uType)
{
    IRenderObj *pRet = NULL;
    switch (uType)
    {
    case OT_BITMAP:
        pRet = m_curBmp;
        break;
    case OT_PEN:
        pRet = m_curPen;
        break;
    case OT_BRUSH:
        pRet = m_curBrush;
        break;
    case OT_FONT:
        pRet = m_curFont;
        break;
    }
    return pRet;
}

HRESULT SRenderTarget_Skia::SelectDefaultObject(OBJTYPE objType, IRenderObj **ppOldObj /*= NULL*/)
{
    IRenderObj *pDefObj = NULL;
    switch (objType)
    {
    case OT_BITMAP:
        pDefObj = m_defBmp;
        break;
    case OT_PEN:
        pDefObj = m_defPen;
        break;
    case OT_BRUSH:
        pDefObj = m_defBrush;
        break;
    case OT_FONT:
        pDefObj = m_defFont;
        break;
    default:
        return E_INVALIDARG;
    }
    if (pDefObj == GetCurrentObject(objType))
        return S_FALSE;
    return SelectObject(pDefObj, ppOldObj);
}

HRESULT SRenderTarget_Skia::SelectObject(IRenderObj *pObj, IRenderObj **ppOldObj /*= NULL*/)
{
    SAutoRefPtr<IRenderObj> pRet;
    switch (pObj->ObjectType())
    {
    case OT_BITMAP:
        pRet = m_curBmp;
        m_curBmp = (SBitmap_Skia *)pObj;
        // 重新生成clip
        SASSERT(m_SkCanvas);
        delete m_SkCanvas;
        m_SkCanvas = new SkCanvas(m_curBmp->GetSkBitmap());
        break;
    case OT_PEN:
        pRet = m_curPen;
        m_curPen = (SPen_Skia *)pObj;
        break;
    case OT_BRUSH:
        pRet = m_curBrush;
        m_curBrush = (SBrush_Skia *)pObj;
        break;
    case OT_FONT:
        pRet = m_curFont;
        m_curFont = (SFont_Skia *)pObj;
        break;
    }
    if (pRet && ppOldObj)
    { // 由调用者调用Release释放该RenderObj
        pRet->AddRef();
        *ppOldObj = pRet;
    }
    return S_OK;
}

HRESULT SRenderTarget_Skia::OffsetViewportOrg(int xOff, int yOff, LPPOINT lpPoint)
{
    SkPoint ptOff = { (SkScalar)xOff, (SkScalar)yOff };
    if (lpPoint)
    {
        lpPoint->x = (LONG)m_ptOrg.fX;
        lpPoint->y = (LONG)m_ptOrg.fY;
    }
    m_ptOrg.offset(ptOff.fX, ptOff.fY);
    return S_OK;
}

HRESULT SRenderTarget_Skia::GetViewportOrg(LPPOINT lpPoint)
{
    if (lpPoint)
    {
        lpPoint->x = (LONG)m_ptOrg.fX;
        lpPoint->y = (LONG)m_ptOrg.fY;
    }
    return S_OK;
}

HRESULT SRenderTarget_Skia::SetViewportOrg(POINT pt)
{
    m_ptOrg.fX = SkIntToScalar(pt.x);
    m_ptOrg.fY = SkIntToScalar(pt.y);
    return S_OK;
}

HDC SRenderTarget_Skia::GetDC(UINT uFlag)
{
    if (m_hGetDC)
    {
        m_nGetDC++;
        return m_hGetDC;
    }

    HBITMAP bmp = m_curBmp->GetBitmap();
    HDC hdc_desk = ::GetDC(0);
    m_hGetDC = CreateCompatibleDC(hdc_desk);
    ::ReleaseDC(0, hdc_desk);

    ::SelectObject(m_hGetDC, bmp);
    if (m_SkCanvas->isClipEmpty())
    {
        ::IntersectClipRect(m_hGetDC, 0, 0, 0, 0);
    }
    else if (m_SkCanvas->isClipRect())
    {
        SkRect rcClip;
        m_SkCanvas->getClipBounds(&rcClip);
        RECT rc = { (int)rcClip.left(), (int)rcClip.top(), (int)rcClip.right(), (int)rcClip.bottom() };
        ::InflateRect(&rc, -1, -1); // 注意需要向内缩小一个象素
        ::IntersectClipRect(m_hGetDC, rc.left, rc.top, rc.right, rc.bottom);
    }
    else
    {
        SkRegion rgn = m_SkCanvas->getTotalClip();
        SkRegion::Iterator it(rgn);
        int nCount = 0;
        for (; !it.done(); it.next())
        {
            nCount++;
        }
        it.rewind();

        int nSize = sizeof(RGNDATAHEADER) + nCount * sizeof(RECT);
        RGNDATA *rgnData = (RGNDATA *)malloc(nSize);
        memset(rgnData, 0, nSize);
        rgnData->rdh.dwSize = sizeof(RGNDATAHEADER);
        rgnData->rdh.iType = RDH_RECTANGLES;
        rgnData->rdh.nCount = nCount;
        rgnData->rdh.rcBound.right = m_curBmp->Width();
        rgnData->rdh.rcBound.bottom = m_curBmp->Height();

        nCount = 0;
        LPRECT pRc = (LPRECT)rgnData->Buffer;
        for (; !it.done(); it.next())
        {
            SkIRect skrc = it.rect();
            RECT rc = { skrc.fLeft, skrc.fTop, skrc.fRight, skrc.fBottom };
            pRc[nCount++] = rc;
        }

        HRGN hRgn = ExtCreateRegion(NULL, nSize, rgnData);
        free(rgnData);
        ::SelectClipRgn(m_hGetDC, hRgn);
        DeleteObject(hRgn);
    }

    ::SetGraphicsMode(m_hGetDC, GM_ADVANCED);
    ::SetViewportOrgEx(m_hGetDC, (int)m_ptOrg.x(), (int)m_ptOrg.y(), NULL);

    SkMatrix mtx = m_SkCanvas->getTotalMatrix();
    XFORM xForm = { mtx.get(kMScaleX), mtx.get(kMSkewY), mtx.get(kMSkewX), mtx.get(kMScaleY), mtx.get(kMTransX), mtx.get(kMTransY) };
    ::SetWorldTransform(m_hGetDC, &xForm);

    m_nGetDC = 1;
    return m_hGetDC;
}

void SRenderTarget_Skia::ReleaseDC(HDC hdc, LPCRECT pRc)
{
    if (hdc == m_hGetDC)
    {
        if (--m_nGetDC == 0)
        {
            DeleteDC(hdc);
            m_hGetDC = 0;
        }
    }
}

static bool fequal(float a, float b)
{
    return fabs(a - b) < 0.0000001f;
}

static void calc_linear_endpoint(float angle, float wid, float hei, SkPoint skPts[2])
{
    float halfWid = wid / 2;
    float halfHei = hei / 2;

    // 1. 归一化角度到 [0, 360)
    float a = fmodf(angle, 360.0f);
    if (a < 0)
        a += 360.0f;

    // 2. 处理轴对齐的特殊情况（0°, 90°, 180°, 270°）
    if (fequal(a, 90.0f) || fequal(a, 270.0f))
    {
        skPts[0].set((float)halfWid, 0.0f);
        skPts[1].set((float)halfWid, (float)hei);
        return;
    }
    if (fequal(a, 0.0f) || fequal(a, 180.0f))
    {
        skPts[0].set(0.0f, (float)halfHei);
        skPts[1].set((float)wid, (float)halfHei);
        return;
    }

    // 3. 确定象限，并计算参考角度（第一象限 0~90°）
    int quadrant = (int)(a / 90.0f);
    float ref_angle = a - quadrant * 90.0f; // 0~90°
    float rad = ref_angle * PI / 180.0f;
    float tan_angle = (float)tan(rad);
    float cot_angle = 1.0f / tan_angle; // 避免除零（ref_angle不会是0或90）

    // 4. 计算第一象限下的两个交点（相对于矩形中心，中心为(0,0)）
    SkPoint p1, p2;
    // 与左右边（x = -halfWid 和 x = halfWid）的交点 y 坐标
    float y_left = -halfWid * tan_angle;
    float y_right = halfWid * tan_angle;

    // 与上下边（y = -halfHei 和 y = halfHei）的交点 x 坐标
    float x_top = -halfHei * cot_angle;
    float x_bottom = halfHei * cot_angle;

    // 根据 y_right 是否在 [-halfHei, halfHei] 内选择使用哪一组交点
    if (fabs(y_right) <= halfHei + 1e-9f)
    {
        // 直线与左右边相交
        p1.set((float)-halfWid, (float)y_left);
        p2.set((float)halfWid, (float)y_right);
    }
    else
    {
        // 直线与上下边相交
        p1.set((float)x_top, (float)-halfHei);
        p2.set((float)x_bottom, (float)halfHei);
    }

    // 5. 根据实际象限对交点坐标进行镜像变换
    SkPoint transformed[2];
    switch (quadrant)
    {
    case 0: // 0° ~ 90°
        transformed[0] = p1;
        transformed[1] = p2;
        break;
    case 1: // 90° ~ 180°
        transformed[0].set(-p1.fX, p1.fY);
        transformed[1].set(-p2.fX, p2.fY);
        break;
    case 2: // 180° ~ 270°
        transformed[0].set(-p1.fX, -p1.fY);
        transformed[1].set(-p2.fX, -p2.fY);
        break;
    case 3: // 270° ~ 360°
    default:
        transformed[0].set(p1.fX, -p1.fY);
        transformed[1].set(p2.fX, -p2.fY);
        break;
    }

    // 6. 将交点平移到实际矩形坐标系（左上角为原点）
    skPts[0].set((float)(transformed[0].fX + halfWid), (float)(transformed[0].fY + halfHei));
    skPts[1].set((float)(transformed[1].fX + halfWid), (float)(transformed[1].fY + halfHei));
}

static SkShader *CreateShader(const SkRect &skrc, const GradientInfo *info, const GradientItem *pGradients, int nCount, BYTE byAlpha, SkShader::TileMode tileMode)
{
    SkColor stack_colors[3];
    SkScalar stack_pos[3];
    SkColor *skColors = nCount <= 3 ? stack_colors : new SkColor[nCount];
    SkScalar *pos = nCount <= 3 ? stack_pos : new SkScalar[nCount];
    for (int i = 0; i < nCount; i++)
    {
        skColors[i] = SColor(pGradients[i].cr, byAlpha).toARGB();
        pos[i] = pGradients[i].pos;
    }

    SkScalar wid = skrc.width();
    SkScalar hei = skrc.height();
    SkShader *pShader = NULL;
    if (info->type == linear)
    {
        SkPoint skPts[2];
        calc_linear_endpoint(info->angle, wid, hei, skPts);
        SkPoint::Offset(skPts, 2, skrc.fLeft, skrc.fTop);
        pShader = SkGradientShader::CreateLinear(skPts, skColors, pos, nCount, tileMode);
    }
    else if (info->type == radial)
    {
        SkPoint skCenter;
        skCenter.set(wid * info->radial.centerX, hei * info->radial.centerY);
        SkPoint::Offset(&skCenter, 1, skrc.fLeft, skrc.fTop);
        pShader = SkGradientShader::CreateRadial(skCenter, info->radial.radius, skColors, pos, nCount, tileMode);
    }
    else if (info->type == sweep)
    {
        SkScalar centerX = skrc.fLeft + skrc.width() * info->sweep.centerX;
        SkScalar centerY = skrc.fTop + skrc.height() * info->sweep.centerY;
        SkMatrix localMtx;
        localMtx.reset();
        if (info->sweep.startAngle != 0.0f)
        {
            localMtx.setRotate(info->sweep.startAngle, centerX, centerY);
        }
        pShader = SkGradientShader::CreateSweep(centerX, centerY, skColors, pos, nCount, 0, &localMtx);
    }
    if (nCount > 3)
    {
        delete[] skColors;
        delete[] pos;
    }
    return pShader;
}

HRESULT SRenderTarget_Skia::DrawGradientRectEx(THIS_ LPCRECT pRect, POINT ptRoundCorner, const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha)
{
    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    SkShader *pShader = CreateShader(skrc, info, pGradients, nCount, byAlpha, SkShader::kRepeat_TileMode);
    if (!pShader)
    {
        return E_INVALIDARG;
    }

    SkPaint paint = m_paint;
    paint.setShader(pShader)->unref();
    ApplyImageFilter(paint);
    if (ptRoundCorner.x == 0 && ptRoundCorner.y == 0)
        m_SkCanvas->drawRect(skrc, paint);
    else
        m_SkCanvas->drawRoundRect(skrc, (SkScalar)ptRoundCorner.x, (SkScalar)ptRoundCorner.y, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawGradientPath(THIS_ const IPathS *path, const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha, LPCRECT pRcBox)
{
    RECT rc = { 0 };
    if (pRcBox)
    {
        rc = *pRcBox;
    }
    else
    {
        path->getBounds(&rc);
    }
    SkRect skrc = toSkRect(&rc);
    skrc.offset(m_ptOrg);
    SkShader *pShader = CreateShader(skrc, info, pGradients, nCount, byAlpha, SkShader::kClamp_TileMode);
    if (!pShader)
    {
        return E_INVALIDARG;
    }

    const SPath_Skia *path2 = (const SPath_Skia *)path;
    SkPaint paint = m_paint;

    SLineDashEffect skDash(m_curPen->GetStyle(), m_curPen->GetWidth());
    paint.setPathEffect(skDash.Get());
    SStrokeCap strokeCap(m_curPen->GetStyle());
    paint.setStrokeCap(strokeCap.Get());
    SStrokeJoin strokeJoin(m_curPen->GetStyle());
    paint.setStrokeJoin(strokeJoin.Get());
    paint.setStyle(SkPaint::kStroke_Style);
    if (m_bAntiAlias)
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth() - 0.5f);
    }
    else
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth());
    }
    paint.setShader(pShader)->unref();
    ApplyImageFilter(paint);

    SkPath skPath;
    path2->m_skPath.offset(m_ptOrg.fX, m_ptOrg.fY, &skPath);
    m_SkCanvas->drawPath(skPath, paint);

    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawGradientRect(THIS_ LPCRECT pRect, BOOL bVert, POINT ptRoundCorner, const GradientItem *pGradients, int nCount, BYTE byAlpha)
{
    GradientInfo info = { linear, { bVert ? 90.0f : 0.0f } };
    return DrawGradientRectEx(pRect, ptRoundCorner, pGradients, nCount, &info, byAlpha);
}

HRESULT SRenderTarget_Skia::FillSolidRect(LPCRECT pRect, COLORREF cr)
{
    SkPaint paint = m_paint;
    paint.setStyle(SkPaint::kFill_Style);
    paint.setColor(SColor(cr).toARGB());

    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    ApplyImageFilter(paint);
    m_SkCanvas->drawRect(skrc, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::ClearRect(LPCRECT pRect, COLORREF cr)
{
    SkPaint paint = m_paint;
    paint.setStyle(SkPaint::kFill_Style);
    paint.setColor(SColor(cr).toARGB());
    paint.setXfermodeMode(SkXfermode::kSrc_Mode);

    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    ApplyImageFilter(paint);
    m_SkCanvas->drawRect(skrc, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::InvertRect(LPCRECT pRect)
{
    SkPaint paint = m_paint;
    paint.setStyle(SkPaint::kFill_Style);
    paint.setXfermode(new ProcXfermode(ProcXfermode::Rop2_Invert));
    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    ApplyImageFilter(paint);
    m_SkCanvas->drawRect(skrc, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawEllipse(LPCRECT pRect)
{
    SkPaint paint = m_paint;
    paint.setColor(SColor(m_curPen->GetColor()).toARGB());
    SLineDashEffect skDash(m_curPen->GetStyle(), m_curPen->GetWidth());
    paint.setPathEffect(skDash.Get());
    paint.setStyle(SkPaint::kStroke_Style);
    if (m_bAntiAlias)
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth() - 0.5f);
    }
    else
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth());
    }

    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    m_SkCanvas->drawOval(skrc, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::FillEllipse(LPCRECT pRect)
{
    SkPaint paint = m_paint;
    paint.setStyle(SkPaint::kFill_Style);
    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    m_curBrush->InitPaint(paint, skrc);
    m_SkCanvas->drawOval(skrc, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::FillSolidEllipse(LPCRECT pRect, COLORREF cr)
{
    SkPaint paint = m_paint;
    paint.setFilterLevel(SkPaint::kNone_FilterLevel);
    paint.setColor(SColor(cr).toARGB());
    paint.setStyle(SkPaint::kFill_Style);
    ApplyImageFilter(paint);

    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    m_SkCanvas->drawOval(skrc, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawArc(LPCRECT pRect, float startAngle, float sweepAngle, BOOL useCenter)
{
    SkPaint paint = m_paint;
    paint.setColor(SColor(m_curPen->GetColor()).toARGB());
    SLineDashEffect skDash(m_curPen->GetStyle(), m_curPen->GetWidth());
    paint.setPathEffect(skDash.Get());
    SStrokeCap strokeCap(m_curPen->GetStyle());
    paint.setStrokeCap(strokeCap.Get());
    paint.setStyle(SkPaint::kStroke_Style);
    if (m_bAntiAlias)
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth() - 0.5f);
    }
    else
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth());
    }

    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    m_SkCanvas->drawArc(skrc, startAngle, sweepAngle, !!useCenter, paint);
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawArc2(LPCRECT pRect, float startAngle, float sweepAngle, int width)
{
    SkPaint paint = m_paint;
    paint.setStrokeCap(SkPaint::kButt_Cap);
    paint.setStyle(SkPaint::kStroke_Style);
    if (m_bAntiAlias)
    {
        paint.setStrokeWidth((SkScalar)width - 0.5f);
    }
    else
    {
        paint.setStrokeWidth((SkScalar)width);
    }

    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    m_SkCanvas->translate(skrc.centerX(), skrc.centerY());
    m_SkCanvas->rotate(startAngle);
    SkRect skrc2 = skrc;
    skrc2.offset(-skrc.centerX(), -skrc.centerY());
    m_curBrush->InitPaint(paint, skrc2);
    m_SkCanvas->drawArc(skrc2, 0, sweepAngle, false, paint);
    m_SkCanvas->rotate(-startAngle);
    m_SkCanvas->translate(-skrc.centerX(), -skrc.centerY());
    return S_OK;
}

HRESULT SRenderTarget_Skia::FillArc(LPCRECT pRect, float startAngle, float sweepAngle)
{
    SkPaint paint = m_paint;
    paint.setStyle(SkPaint::kFill_Style);
    SkRect skrc = toSkRect(pRect);
    skrc.offset(m_ptOrg);
    m_curBrush->InitPaint(paint, skrc);
    m_SkCanvas->drawArc(skrc, startAngle, sweepAngle, true, paint);
    return S_OK;
}

void drawRectWithDropShadow(SkCanvas *canvas)
{
    // 1. 创建画笔并设置阴影滤镜
    SkPaint paint;
    paint.setColor(SK_ColorBLUE); // 矩形本身的颜色
    paint.setAntiAlias(true);

    // 创建投影滤镜
    // 参数: (dx, dy, sigmaX, sigmaY, color, input)
    SkImageFilter *dropShadow = SkDropShadowImageFilter::Create(10.0f,         // X 轴偏移量
                                                                10.0f,         // Y 轴偏移量
                                                                8.0f,          // X 方向模糊半径 (sigma)
                                                                8.0f,          // Y 方向模糊半径 (sigma)
                                                                SK_ColorBLACK, // 阴影颜色
                                                                NULL           // 输入图像滤镜，nullptr 表示作用于后续绘制的图形
    );
    paint.setImageFilter(dropShadow);
    dropShadow->unref();
    // 2. 定义矩形并绘制
    SkRect rect = SkRect::MakeXYWH(100, 100, 200, 150);
    canvas->drawRect(rect, paint);
}

HRESULT SRenderTarget_Skia::SetTransform(const float matrix[9], float oldMatrix[9])
{
    SASSERT(matrix);
    if (oldMatrix)
        GetTransform(oldMatrix);
    SkMatrix m;
    m.setAll(matrix[kMScaleX], matrix[kMSkewX], matrix[kMTransX], matrix[kMSkewY], matrix[kMScaleY], matrix[kMTransY], matrix[kMPersp0], matrix[kMPersp1], matrix[kMPersp2]);
    if (m_ptOrg.fX != 0.0f || m_ptOrg.fY != 0.0f)
    {
        m.preTranslate(-m_ptOrg.fX, -m_ptOrg.fY);
        m.postTranslate(m_ptOrg.fX, m_ptOrg.fY);
    }
    m_SkCanvas->setMatrix(m);
    if (m.isIdentity())
    {
        m_paint.setFilterLevel(SkPaint::kNone_FilterLevel);
    }
    else
    {
        m_paint.setFilterLevel(SkPaint::kHigh_FilterLevel);
    }
    return S_OK;
}

HRESULT SRenderTarget_Skia::GetTransform(float matrix[9]) const
{
    SASSERT(matrix);
    const SkMatrix &m = m_SkCanvas->getTotalMatrix();
    matrix[kMScaleX] = m.getScaleX();
    matrix[kMSkewX] = m.getSkewX();
    matrix[kMTransX] = m.getTranslateX();
    matrix[kMSkewY] = m.getSkewY();
    matrix[kMScaleY] = m.getScaleY();
    matrix[kMTransY] = m.getTranslateY();
    matrix[kMPersp0] = m.getPerspX();
    matrix[kMPersp1] = m.getPerspY();
    matrix[kMPersp2] = m.get(SkMatrix::kMPersp2);

    return S_OK;
}

COLORREF SRenderTarget_Skia::GetPixel(int x, int y)
{
    if (!m_curBmp)
        return CR_INVALID;
    const COLORREF *pBits = (const COLORREF *)m_curBmp->GetPixelBits();
    POINT pt;
    GetViewportOrg(&pt);
    x += pt.x;
    y += pt.y;
    if (x < 0 || x >= (int)m_curBmp->Width() || y < 0 || y >= (int)m_curBmp->Height())
        return CR_INVALID;

    return pBits[y * m_curBmp->Width() + x];
}

COLORREF SRenderTarget_Skia::SetPixel(int x, int y, COLORREF cr)
{
    if (!m_curBmp)
        return CR_INVALID;
    COLORREF *pBits = (COLORREF *)m_curBmp->LockPixelBits();
    POINT pt;
    GetViewportOrg(&pt);
    x += pt.x;
    y += pt.y;

    if (x >= (int)m_curBmp->Width() || y >= (int)m_curBmp->Height())
        return CR_INVALID;

    COLORREF crRet = pBits[y * m_curBmp->Width() + x];

    pBits[y * m_curBmp->Width() + x] = cr;

    m_curBmp->UnlockPixelBits(pBits);

    return crRet;
}

HRESULT SRenderTarget_Skia::PushClipPath(const IPathS *path, UINT mode, BOOL doAntiAlias /*= false*/)
{
    const SPath_Skia *path2 = (const SPath_Skia *)path;
    m_SkCanvas->clipPath(path2->m_skPath, SRegion_Skia::RGNMODE2SkRgnOP(mode), !!doAntiAlias);
    return S_OK;
}

HRESULT SRenderTarget_Skia::DrawPath(const IPathS *path, IPathEffect *pathEffect)
{
    const SPath_Skia *path2 = (const SPath_Skia *)path;

    SkPaint paint = m_paint;
    paint.setColor(SColor(m_curPen->GetColor()).toARGB());
    SLineDashEffect skDash(m_curPen->GetStyle(), m_curPen->GetWidth());
    paint.setPathEffect(skDash.Get());
    SStrokeCap strokeCap(m_curPen->GetStyle());
    paint.setStrokeCap(strokeCap.Get());
    SStrokeJoin strokeJoin(m_curPen->GetStyle());
    paint.setStrokeJoin(strokeJoin.Get());
    paint.setStyle(SkPaint::kStroke_Style);
    if (m_bAntiAlias)
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth() - 0.5f);
    }
    else
    {
        paint.setStrokeWidth((SkScalar)m_curPen->GetWidth());
    }

    if (pathEffect != NULL)
    {
        SkPathEffect *skPathEffect = (SkPathEffect *)pathEffect->GetRealPathEffect();
        SkComposePathEffect *composeEffect = SkComposePathEffect::Create(skPathEffect, skDash.Get());
        paint.setPathEffect(composeEffect);
        composeEffect->unref();
    }
    ApplyImageFilter(paint);
    SkPath skPath;
    path2->m_skPath.offset(m_ptOrg.fX, m_ptOrg.fY, &skPath);
    m_SkCanvas->drawPath(skPath, paint);

    return S_OK;
}

HRESULT SRenderTarget_Skia::FillPath(const IPathS *path)
{
    const SPath_Skia *path2 = (const SPath_Skia *)path;

    SkPaint paint = m_paint;
    paint.setStyle(SkPaint::kFill_Style);

    SkPath skPath;
    path2->m_skPath.offset(m_ptOrg.fX, m_ptOrg.fY, &skPath);
    const SkRect &rcBound = skPath.getBounds();
    m_curBrush->InitPaint(paint, rcBound);
    ApplyImageFilter(paint);

    m_SkCanvas->drawPath(skPath, paint);

    return S_OK;
}

HRESULT SRenderTarget_Skia::SetXfermode(int mode, int *pOldMode /* =NULL */)
{
    if (pOldMode)
        *pOldMode = m_xferMode;
    m_xferMode = mode;
    SetPaintXferMode(m_paint, m_xferMode);
    return S_OK;
}

bool SRenderTarget_Skia::SetPaintXferMode(SkPaint &paint, int nRopMode)
{
    bool bRet = true;
    switch (nRopMode)
    {
    case kSrcCopy:
        paint.setXfermodeMode(SkXfermode::kSrc_Mode);
        break;
    case kDstInvert:
        paint.setXfermode(new ProcXfermode(ProcXfermode::Rop2_Invert));
        break;
    case kSrcInvert:
        paint.setXfermode(new ProcXfermode(ProcXfermode::Rop2_Xor));
        break;
    case kSrcAnd:
        paint.setXfermode(new ProcXfermode(ProcXfermode::Rop2_And));
        break;
    default:
        if (nRopMode >= kClear_Mode && nRopMode <= kLuminosity_Mode)
            paint.setXfermodeMode((SkXfermode::Mode)nRopMode);
        else
            bRet = false;
        break;
    }
    return bRet;
}

BOOL SRenderTarget_Skia::SetAntiAlias(BOOL bAntilias)
{
    BOOL bRet = m_bAntiAlias;
    m_bAntiAlias = !!bAntilias;
    m_paint.setAntiAlias(m_bAntiAlias);
    return bRet;
}

BOOL SRenderTarget_Skia::GetAntiAlias(THIS) SCONST
{
    return m_bAntiAlias;
}

COLORREF SRenderTarget_Skia::GetTextColor()
{
    return m_curColor.toCOLORREF();
}

COLORREF SRenderTarget_Skia::SetTextColor(COLORREF color)
{
    COLORREF crOld = m_curColor.toCOLORREF();
    m_curColor.setRGB(color);
    m_paint.setColor(m_curColor.toARGB());
    return crOld;
}

IMaskFilter *SRenderTarget_Skia::GetMaskFilter()
{
    return m_curMaskFilter;
}

void SRenderTarget_Skia::SetMaskFilter(IMaskFilter *pMaskFilter)
{
    m_curMaskFilter = pMaskFilter;
    SMaskFilter_Skia *pMaskFilter2 = (SMaskFilter_Skia *)pMaskFilter;
    if (pMaskFilter2)
    {
        m_paint.setMaskFilter(pMaskFilter2->m_maskFilter);
    }
    else
    {
        m_paint.setMaskFilter(NULL);
    }
}
void SRenderTarget_Skia::SetImageFilter(THIS_ IImageFilter *pImageFilter)
{
    m_curImageFilter = pImageFilter;
}

IImageFilter *SRenderTarget_Skia::GetImageFilter(CTHIS) SCONST
{
    return m_curImageFilter;
}

static void nsvgPathToSkPath(const NSVGpath *nsvgPath, SkPath &skPath)
{
    if (!nsvgPath || !nsvgPath->pts || nsvgPath->npts < 1)
        return;

    const float *pts = nsvgPath->pts;
    int npts = nsvgPath->npts;

    skPath.moveTo(pts[0], pts[1]);

    for (int i = 0; i < npts - 1; i += 3)
    {
        if (i + 6 <= npts * 2)
        {
            float cp1x = pts[i * 2 + 2];
            float cp1y = pts[i * 2 + 3];
            float cp2x = pts[i * 2 + 4];
            float cp2y = pts[i * 2 + 5];
            float endx = pts[i * 2 + 6];
            float endy = pts[i * 2 + 7];
            skPath.cubicTo(cp1x, cp1y, cp2x, cp2y, endx, endy);
        }
    }

    if (nsvgPath->closed)
        skPath.close();
}

static SkColor nsvgColorToSkColor(unsigned int color, float opacity)
{
    unsigned char a = (unsigned char)((color >> 24) & 0xFF);
    unsigned char r = (unsigned char)(color & 0xFF);
    unsigned char g = (unsigned char)((color >> 8) & 0xFF);
    unsigned char b = (unsigned char)((color >> 16) & 0xFF);
    a = (unsigned char)(a * opacity);
    return SkColorSetARGB(a, r, g, b);
}

static void nsvgPaintToSkPaint(const NSVGpaint *paint, float opacity, SkPaint &skPaint, SkPath & skPath)
{
    if (!paint)
    {
        skPaint.setColor(SK_ColorTRANSPARENT);
        return;
    }

    switch (paint->type)
    {
    case NSVG_PAINT_NONE:
        skPaint.setColor(SK_ColorTRANSPARENT);
        break;
    case NSVG_PAINT_COLOR:
        skPaint.setColor(nsvgColorToSkColor(paint->color, opacity));
        break;
    case NSVG_PAINT_LINEAR_GRADIENT:
    case NSVG_PAINT_RADIAL_GRADIENT:
    {
        NSVGgradient *grad = paint->gradient;
        if (!grad || grad->nstops <= 0)
        {
            skPaint.setColor(SK_ColorTRANSPARENT);
            break;
        }

        SkPoint pts[2];
        SkColor colors[8];
        SkScalar pos[8];
        int nstops = grad->nstops > 8 ? 8 : grad->nstops;

        for (int i = 0; i < nstops; i++)
        {
            pos[i] = grad->stops[i].offset;
            colors[i] = nsvgColorToSkColor(grad->stops[i].color, opacity);
        }
        const SkRect &rcBox = skPath.getBounds();
        if (paint->type == NSVG_PAINT_LINEAR_GRADIENT)
        {
            pts[0].fX = nsvgConvertToPixels(grad->linear.x1, rcBox.fLeft, rcBox.width(), 0);
            pts[0].fY = nsvgConvertToPixels(grad->linear.y1, rcBox.fTop, rcBox.height(), 0);
            pts[1].fX = nsvgConvertToPixels(grad->linear.x2, rcBox.fLeft, rcBox.width(), 0);
            pts[1].fY = nsvgConvertToPixels(grad->linear.y2, rcBox.fTop, rcBox.height(), 0);
            SkShader *shader = SkGradientShader::CreateLinear(pts, colors, pos, nstops, (SkShader::TileMode)grad->spread);
            skPaint.setShader(shader);
            shader->unref();
        }
        else
        {
            SkPoint center;
            center.fX = nsvgConvertToPixels(grad->radial.cx, rcBox.fLeft, rcBox.width(), 0);
            center.fY = nsvgConvertToPixels(grad->radial.cy, rcBox.fTop, rcBox.height(), 0);
            SkScalar radius = nsvgConvertToPixels(grad->radial.r, 0, (rcBox.width()+rcBox.height())/2, 25);            
            SkShader *shader = SkGradientShader::CreateRadial(center, radius, colors, pos, nstops, (SkShader::TileMode)grad->spread);
            skPaint.setShader(shader);
            shader->unref();
        }
    }
    break;
    default:
        skPaint.setColor(SK_ColorTRANSPARENT);
        break;
    }
}

static bool nsvgIntersectsSrcRect(float left, float top, float right, float bottom, LPCRECT prcSrc)
{
    if (!prcSrc)
        return true;

    return right > (float)prcSrc->left && left < (float)prcSrc->right && bottom > (float)prcSrc->top && top < (float)prcSrc->bottom;
}

static bool nsvgShapeIntersectsSrcRect(const NSVGshape *shape, LPCRECT prcSrc)
{
    if (!shape)
        return false;

    float inflate = 0.0f;
    if (shape->stroke.type != NSVG_PAINT_NONE && shape->strokeWidth > 0)
        inflate = shape->strokeWidth * 0.5f + 1.0f;

    return nsvgIntersectsSrcRect(shape->bounds[0] - inflate, shape->bounds[1] - inflate, shape->bounds[2] + inflate, shape->bounds[3] + inflate, prcSrc);
}


static bool nsvgBuildCombinedSkPath(const NSVGshape *shape, SkPath &combinedPath)
{
    if (!shape)
        return false;

    bool hasPath = false;
    for (const NSVGpath *path = shape->paths; path != NULL; path = path->next)
    {
        SkPath subPath;
        nsvgPathToSkPath(path, subPath);
        if (subPath.isEmpty())
            continue;
        combinedPath.addPath(subPath);
        hasPath = true;
    }

    if (!hasPath)
        return false;

    if (shape->fillRule == NSVG_FILLRULE_EVENODD)
        combinedPath.setFillType(SkPath::kEvenOdd_FillType);
    else
        combinedPath.setFillType(SkPath::kWinding_FillType);
    return true;
}

static bool nsvgTextIntersectsSrcRect(const NSVGtext *text, const SkPaint &paint, size_t textLen, LPCRECT prcSrc)
{
    if (!text || !prcSrc)
        return true;

    SkRect bounds;
    paint.measureText(text->text, textLen, &bounds);

    float offsetX = 0.0f;
    switch (text->anchor)
    {
    case NSVG_ANCHOR_MIDDLE:
        offsetX = -bounds.width() / 2.0f;
        break;
    case NSVG_ANCHOR_END:
        offsetX = -bounds.width();
        break;
    default:
        break;
    }

    float localLeft = offsetX + bounds.fLeft;
    float localTop = bounds.fTop;
    float localRight = offsetX + bounds.fRight;
    float localBottom = bounds.fBottom;

    SkMatrix textMatrix;
    textMatrix.setAll(text->xform[0], text->xform[2], text->xform[4], text->xform[1], text->xform[3], text->xform[5], 0, 0, 1);

    SkPoint pts[4];
    pts[0].set(localLeft, localTop);
    pts[1].set(localRight, localTop);
    pts[2].set(localRight, localBottom);
    pts[3].set(localLeft, localBottom);

    textMatrix.mapPoints(pts, 4);
    bool hasTransform = !textMatrix.isIdentity();

    float minX = pts[0].fX;
    float minY = pts[0].fY;
    float maxX = minX;
    float maxY = minY;
    for (int i = 1; i < 4; i++)
    {
        float x = pts[i].fX;
        float y = pts[i].fY;
        minX = (std::min)(minX, x);
        minY = (std::min)(minY, y);
        maxX = (std::max)(maxX, x);
        maxY = (std::max)(maxY, y);
    }

    if (!hasTransform)
    {
        minX += text->x;
        minY += text->y;
        maxX += text->x;
        maxY += text->y;
    }

    return nsvgIntersectsSrcRect(minX, minY, maxX, maxY, prcSrc);
}

static void renderNSVGshape(const SkPaint &paint, SkCanvas *canvas, const NSVGimage *image, const NSVGshape *shape, BYTE byAlpha, LPCRECT prcSrc)
{
    if (!shape || !canvas)
        return;

    if (!(shape->flags & NSVG_FLAGS_VISIBLE))
        return;

    if (!nsvgShapeIntersectsSrcRect(shape, prcSrc))
        return;

    // Check if the shape has a clipPath
    bool hasClipPath = false;
    if (shape->clipPath[0] != '\0')
    {
        NSVGclipPathData* clipPath = nsvgFindClipPath(image, shape->clipPath);
        if (clipPath && clipPath->paths)
        {
            // Save the current canvas state
            canvas->save();
            
            // Create a clipping path
            SkPath clipSkPath;
            for (const NSVGpath* path = clipPath->paths; path != NULL; path = path->next)
            {
                SkPath pathSkPath;
                nsvgPathToSkPath(path, pathSkPath);
                clipSkPath.addPath(pathSkPath);
            }
            
            // Apply the clipping path
            canvas->clipPath(clipSkPath, SkRegion::kIntersect_Op, true);
            hasClipPath = true;
        }
    }

    SkPaint fillPaint = paint;
    fillPaint.setAntiAlias(true);
    fillPaint.setStyle(SkPaint::kFill_Style);

    SkPaint strokePaint = paint;
    strokePaint.setAntiAlias(true);
    strokePaint.setStyle(SkPaint::kStroke_Style);
    strokePaint.setStrokeWidth(shape->strokeWidth);
    strokePaint.setStrokeMiter(shape->miterLimit);

    switch (shape->strokeLineCap)
    {
    case NSVG_CAP_BUTT:
        strokePaint.setStrokeCap(SkPaint::kButt_Cap);
        break;
    case NSVG_CAP_ROUND:
        strokePaint.setStrokeCap(SkPaint::kRound_Cap);
        break;
    case NSVG_CAP_SQUARE:
        strokePaint.setStrokeCap(SkPaint::kSquare_Cap);
        break;
    }

    switch (shape->strokeLineJoin)
    {
    case NSVG_JOIN_MITER:
        strokePaint.setStrokeJoin(SkPaint::kMiter_Join);
        break;
    case NSVG_JOIN_ROUND:
        strokePaint.setStrokeJoin(SkPaint::kRound_Join);
        break;
    case NSVG_JOIN_BEVEL:
        strokePaint.setStrokeJoin(SkPaint::kBevel_Join);
        break;
    }

    // Set stroke dash pattern if specified
    if (shape->strokeDashCount > 0)
    {
        strokePaint.setPathEffect(SkDashPathEffect::Create(shape->strokeDashArray, shape->strokeDashCount, shape->strokeDashOffset));
    }

    float opacity = shape->opacity * (byAlpha / 255.0f);
	SkPath combinedFillPath;
    bool hasCombinedFillPath = nsvgBuildCombinedSkPath(shape, combinedFillPath);
    bool fillDrawn = false;

    for (const NSVGpath *path = shape->paths; path != NULL; path = path->next)
    {
        SkPath skPath;
        nsvgPathToSkPath(path, skPath);

        unsigned char paintOrder = shape->paintOrder;
        for (int j = 0; j < 3; j++)
        {
            unsigned char order = (paintOrder >> (2 * j)) & 0x03;

            if (order == NSVG_PAINT_FILL && shape->fill.type != NSVG_PAINT_NONE)
            {
                if (fillDrawn)
                    continue;
                if (hasCombinedFillPath)
                {
                    nsvgPaintToSkPaint(&shape->fill, opacity, fillPaint, combinedFillPath);
                    canvas->drawPath(combinedFillPath, fillPaint);
                    fillDrawn = true;
                }
            }
            else if (order == NSVG_PAINT_STROKE && shape->stroke.type != NSVG_PAINT_NONE && shape->strokeWidth > 0)
            {
                nsvgPaintToSkPaint(&shape->stroke, opacity, strokePaint, skPath);
                canvas->drawPath(skPath, strokePaint);
            }
        }
    }
    
    // Restore the canvas state if a clipPath was applied
    if (hasClipPath)
    {
        canvas->restore();
    }
}

static void renderNSVGtext(SkPaint paint, SkCanvas *canvas, const NSVGtext *text, BYTE byAlpha, LPCRECT prcSrc)
{
    if (!text || !canvas || text->text[0] == '\0')
        return;

    size_t textLen = strlen(text->text);
    if (textLen == 0)
        return;
    paint.setAntiAlias(true);
    paint.setTextEncoding(SkPaint::kUTF8_TextEncoding);

    float fontSize = text->fontSize;
    if (fontSize <= 0)
        fontSize = 16.0f;
    paint.setTextSize(fontSize);

    SkTypeface::Style style = SkTypeface::kNormal;
    if (text->fontStyle == 1 || text->fontStyle == 2)
    {
        style = SkTypeface::kItalic;
    }
    if (text->fontWeight >= 7)
    {
        style = (SkTypeface::Style)(style | SkTypeface::kBold);
    }

    SkTypeface *typeface = SkTypeface::CreateFromName(text->fontFamily, style);
    if (typeface)
    {
        paint.setTypeface(typeface);
        typeface->unref();
    }

    float opacity = text->opacity * (byAlpha / 255.0f);
    paint.setColor(nsvgColorToSkColor(text->fillColor, opacity));

    if (!nsvgTextIntersectsSrcRect(text, paint, textLen, prcSrc))
        return;

    float x = text->x;
    float y = text->y;

    SkRect bounds;
    paint.measureText(text->text, textLen, &bounds);

    switch (text->anchor)
    {
    case NSVG_ANCHOR_MIDDLE:
        x -= bounds.width() / 2.0f;
        break;
    case NSVG_ANCHOR_END:
        x -= bounds.width();
        break;
    default:
        break;
    }

    SkMatrix textMatrix;
    textMatrix.setAll(text->xform[0], text->xform[2], text->xform[4], text->xform[1], text->xform[3], text->xform[5], 0, 0, 1);

    bool hasTransform = !textMatrix.isIdentity();

    if (hasTransform)
    {
        canvas->save();
        canvas->concat(textMatrix);

        float localX = 0;
        float localY = 0;

        SkRect localBounds;
        paint.measureText(text->text, textLen, &localBounds);

        switch (text->anchor)
        {
        case NSVG_ANCHOR_MIDDLE:
            localX -= localBounds.width() / 2.0f;
            break;
        case NSVG_ANCHOR_END:
            localX -= localBounds.width();
            break;
        default:
            break;
        }

        canvas->drawText(text->text, textLen, localX, localY, paint);
        canvas->restore();
    }
    else
    {
        canvas->drawText(text->text, textLen, x, y, paint);
    }
}

HRESULT SRenderTarget_Skia::DrawSVG(THIS_ ISvgObj *pSvgObj, LPCRECT pRect, LPCRECT prcSrc, BYTE byAlpha)
{
    if (!pSvgObj || !pRect)
        return E_INVALIDARG;

    if (!m_SkCanvas)
        return E_FAIL;

    NSVGimage *pSvg = (NSVGimage *)pSvgObj->GetPtr();

    SkRect skRect = toSkRect(pRect);
    skRect.offset(m_ptOrg);

    float srcX = 0.0f, srcY = 0.0f;
    float srcWidth = pSvg->width;
    float srcHeight = pSvg->height;
    if (prcSrc)
    {
        srcX = (float)prcSrc->left;
        srcY = (float)prcSrc->top;
        srcWidth = (float)(prcSrc->right - prcSrc->left);
        srcHeight = (float)(prcSrc->bottom - prcSrc->top);
    }

    float scaleX = (pRect->right - pRect->left) / srcWidth;
    float scaleY = (pRect->bottom - pRect->top) / srcHeight;

    float tx = skRect.fLeft;
    float ty = skRect.fTop;

    m_SkCanvas->save();
    m_SkCanvas->clipRect(skRect);
    m_SkCanvas->translate(tx, ty);
    m_SkCanvas->scale(scaleX, scaleY);
    m_SkCanvas->translate(-srcX, -srcY);

    for (NSVGshape *shape = pSvg->shapes; shape != NULL; shape = shape->next)
    {
        renderNSVGshape(m_paint, m_SkCanvas, pSvg, shape, byAlpha, prcSrc);
    }

    for (NSVGtext *text = pSvg->texts; text != NULL; text = text->next)
    {
        renderNSVGtext(m_paint, m_SkCanvas, text, byAlpha, prcSrc);
    }
    m_SkCanvas->restore();
    return S_OK;
}

static int s_cBmp = 0;
SBitmap_Skia::SBitmap_Skia(IRenderFactory *pRenderFac)
    : TSkiaRenderObjImpl<IBitmapS, OT_BITMAP>(pRenderFac)
    , m_hBmp(0)
{
    //         STRACE(L"bitmap new; objects = %d",++s_cBmp);
}

SBitmap_Skia::~SBitmap_Skia()
{
    m_bitmap.reset();
    if (m_hBmp)
        DeleteObject(m_hBmp);
    //         STRACE(L"bitmap delete objects = %d",--s_cBmp);
}

HBITMAP SBitmap_Skia::CreateGDIBitmap(int nWid, int nHei, void **ppBits)
{
    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = nWid;
    bmi.bmiHeader.biHeight = -nHei; // top-down image
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    bmi.bmiHeader.biSizeImage = 0;

    HDC hdc = GetDC(0);
    HBITMAP hBmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, ppBits, 0, 0);
    ReleaseDC(0, hdc);
    return hBmp;
}

HRESULT SBitmap_Skia::Init(int nWid, int nHei, const LPVOID pBits /*=NULL*/)
{
    if (nWid <= 0 || nHei <= 0)
        return E_INVALIDARG;

    LPVOID pBmpBits = NULL;
    HBITMAP hBmp = CreateGDIBitmap(nWid, nHei, &pBmpBits);
    if (!hBmp || !pBmpBits)
    {
        if (hBmp)
            DeleteObject(hBmp);
        return E_OUTOFMEMORY;
    }
    //clear old bitmap
    m_bitmap.reset();
    if (m_hBmp)
    {
	    DeleteObject(m_hBmp);
        m_hBmp=NULL;
    }
    m_bitmap.setInfo(SkImageInfo::Make(nWid, nHei, kN32_SkColorType, kPremul_SkAlphaType));
    if (pBits)
    {
        memcpy(pBmpBits, pBits, (size_t)nWid * nHei * 4);
    }
    else
    {
        memset(pBmpBits, 0, (size_t)nWid * nHei * 4);
    }
    m_bitmap.setPixels(pBmpBits);

    m_hBmp = hBmp;
    return S_OK;
}

HRESULT SBitmap_Skia::Init2(IImgFrame *pFrame)
{
    UINT uWid = 0, uHei = 0;
    pFrame->GetSize(&uWid, &uHei);

    if (m_hBmp)
        DeleteObject(m_hBmp);
    m_bitmap.reset();
    m_bitmap.setInfo(SkImageInfo::Make(uWid, uHei, kN32_SkColorType, kPremul_SkAlphaType));
    void *pBits = NULL;
    m_hBmp = CreateGDIBitmap(uWid, uHei, &pBits);

    if (!m_hBmp || !pBits)
    {
        if (m_hBmp)
            DeleteObject(m_hBmp);
        m_hBmp = NULL;
        return E_OUTOFMEMORY;
    }
    m_bitmap.setPixels(pBits);

    memcpy(m_bitmap.getPixels(), pFrame->GetPixels(), m_bitmap.rowBytes() * uHei);
    return S_OK;
}

HRESULT SBitmap_Skia::LoadFromFile(LPCTSTR pszFileName)
{
    SAutoRefPtr<IImgX> imgDecoder;
    GetRenderFactory()->GetImgDecoderFactory()->CreateImgX(&imgDecoder);
#ifdef _UNICODE
    if (imgDecoder->LoadFromFileW(pszFileName) == 0)
        return E_FAIL;
#else
    if (imgDecoder->LoadFromFileA(pszFileName) == 0)
        return E_FAIL;
#endif
    return ImgFromDecoder(imgDecoder);
}

HRESULT SBitmap_Skia::LoadFromMemory(LPBYTE pBuf, size_t szLen)
{
    SAutoRefPtr<IImgX> imgDecoder;
    GetRenderFactory()->GetImgDecoderFactory()->CreateImgX(&imgDecoder);
    if (imgDecoder->LoadFromMemory(pBuf, szLen) == 0)
        return S_FALSE;
    return ImgFromDecoder(imgDecoder);
}

HRESULT SBitmap_Skia::ImgFromDecoder(IImgX *imgDecoder)
{
    IImgFrame *pFrame = imgDecoder->GetFrame(0);
    UINT uWid = 0, uHei = 0;
    pFrame->GetSize(&uWid, &uHei);

    if (m_hBmp)
        DeleteObject(m_hBmp);
    m_bitmap.reset();
    m_bitmap.setInfo(SkImageInfo::Make(uWid, uHei, kN32_SkColorType, kPremul_SkAlphaType));
    void *pBits = NULL;
    m_hBmp = CreateGDIBitmap(uWid, uHei, &pBits);

    if (!m_hBmp)
        return E_OUTOFMEMORY;
    m_bitmap.setPixels(pBits);

    memcpy(m_bitmap.getPixels(), pFrame->GetPixels(), m_bitmap.rowBytes() * uHei);
    return S_OK;
}

UINT SBitmap_Skia::Width() const
{
    return m_bitmap.width();
}

UINT SBitmap_Skia::Height() const
{
    return m_bitmap.height();
}

SIZE SBitmap_Skia::Size() const
{
    SIZE sz = { m_bitmap.width(), m_bitmap.height() };
    return sz;
}

LPVOID SBitmap_Skia::LockPixelBits()
{
    return m_bitmap.getPixels();
}

void SBitmap_Skia::UnlockPixelBits(LPVOID pBuf)
{
    if (!pBuf || pBuf != m_bitmap.getPixels())
        return;
#ifndef _WIN32
    MarkDirty();
#endif
}

const LPVOID SBitmap_Skia::GetPixelBits() const
{
    return m_bitmap.getPixels();
}

HRESULT SBitmap_Skia::Clone(IBitmapS **ppClone) const
{
    HRESULT hr = E_UNEXPECTED;
    if (!m_hBmp)
        return hr;
    BOOL bOK = GetRenderFactory()->CreateBitmap(ppClone);
    if (bOK)
    {
        hr = (*ppClone)->Init(Width(), Height(), GetPixelBits());
        if (S_OK != hr)
        {
            (*ppClone)->Release();
            (*ppClone) = NULL;
        }
    }
    return hr;
}

HRESULT SBitmap_Skia::Scale(IBitmapS **ppOutput, int nScale, FilterLevel filterLevel) SCONST
{
    int wid = MulDiv(Width(), nScale, 100);
    int hei = MulDiv(Height(), nScale, 100);
    return Scale2(ppOutput, wid, hei, filterLevel);
}

HRESULT SBitmap_Skia::Scale2(IBitmapS **pOutput, int nWid, int nHei, FilterLevel filterLevel) SCONST
{
    if (nWid == Width() && nHei == Height())
    {
        return Clone(pOutput);
    }
    HRESULT hr = E_UNEXPECTED;
    IRenderTarget *pRT = NULL;
    if (GetRenderFactory()->CreateRenderTarget(&pRT, nWid, nHei))
    {
        RECT rcSrc = { 0, 0, (LONG)Width(), (LONG)Height() };
        RECT rcDst = { 0, 0, nWid, nHei };
        hr = pRT->DrawBitmapEx(&rcDst, this, &rcSrc, MAKELONG(EM_STRETCH, filterLevel), 255);
        if (hr == S_OK)
        {
            *pOutput = (IBitmapS *)pRT->GetCurrentObject(OT_BITMAP);
            (*pOutput)->AddRef();
        }
        pRT->Release();
    }
    else
    {
        hr = E_OUTOFMEMORY;
    }
    return hr;
}

static void premultiply_to_non_premultiply(unsigned char *data, int width, int height)
{
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            int idx = (y * width + x) * 4;
            unsigned char alpha = data[idx + 3];
            if (alpha != 0)
            {
                data[idx + 0] = (data[idx + 0] * 255) / alpha; // R
                data[idx + 1] = (data[idx + 1] * 255) / alpha; // G
                data[idx + 2] = (data[idx + 2] * 255) / alpha; // B
            }
            else
            {
                data[idx + 0] = 0; // R
                data[idx + 1] = 0; // G
                data[idx + 2] = 0; // B
            }
        }
    }
}

HRESULT SBitmap_Skia::Save(LPCWSTR pszFileName, const LPVOID pFormat) SCONST
{
    LPBYTE pBits = (LPBYTE)GetPixelBits();
    int nWid = Width();
    int nHei = Height();
    SAutoBuf buf(nWid * 4 * nHei);
    if (!buf)
        return E_OUTOFMEMORY;
    memcpy(buf, pBits, nWid * 4 * nHei);
    premultiply_to_non_premultiply((unsigned char *)(char *)buf, nWid, nHei);
    return GetRenderFactory()->GetImgDecoderFactory()->SaveImage((BYTE *)(char *)buf, nWid, nHei, pszFileName, pFormat);
}

HRESULT SBitmap_Skia::Save2(CTHIS_ LPCWSTR pszFileName, ImgFmt imgFmt) SCONST
{
    LPBYTE pBits = (LPBYTE)GetPixelBits();
    int nWid = Width();
    int nHei = Height();
    SAutoBuf buf(nWid * 4 * nHei);
    if (!buf)
        return E_OUTOFMEMORY;
    memcpy(buf, pBits, nWid * 4 * nHei);
    premultiply_to_non_premultiply((unsigned char *)(char *)buf, nWid, nHei);

    return GetRenderFactory()->GetImgDecoderFactory()->SaveImage2((BYTE *)(char *)buf, nWid, nHei, pszFileName, imgFmt);
}

HBITMAP SBitmap_Skia::ToHBITMAP() const
{
    const LPBYTE pSrcBits = (const LPBYTE)GetPixelBits();
    LPVOID pDstBits = NULL;
    int nWid = Width();
    int nHei = Height();
    HBITMAP hRet = CreateGDIBitmap(nWid, nHei, &pDstBits);
    memcpy(pDstBits, pSrcBits, nWid * 4 * nHei);
    return hRet;
}

//////////////////////////////////////////////////////////////////////////
static int s_cRgn = 0;
SRegion_Skia::SRegion_Skia(IRenderFactory *pRenderFac)
    : TSkiaRenderObjImpl<IRegionS, OT_RGN>(pRenderFac)
{
    //         STRACE(L"region new; objects = %d",++s_cRgn);
}

SRegion_Skia::~SRegion_Skia()
{
    //         STRACE(L"region delete; objects = %d",--s_cRgn);
}

void SRegion_Skia::CombineRect(LPCRECT lprect, int nCombineMode)
{
    m_rgn.op(toSkIRect(lprect), RGNMODE2SkRgnOP(nCombineMode));
}

void SRegion_Skia::CombineRoundRect(LPCRECT lprect, POINT ptRadius, int nCombineMode)
{
    SkPath skPath;
    skPath.addRoundRect(toSkRect(lprect), SkScalar(ptRadius.x), SkScalar(ptRadius.y));
    SkRegion clip;
    clip.setRect(lprect->left, lprect->top, lprect->right, lprect->bottom);
    SkRegion rgn;
    rgn.setPath(skPath, clip);

    m_rgn.op(rgn, RGNMODE2SkRgnOP(nCombineMode));
}

void SRegion_Skia::CombineEllipse(LPCRECT lprect, int nCombineMode)
{
    SkPath skPath;
    skPath.addOval(toSkRect(lprect));
    SkRegion clip;
    clip.setRect(lprect->left, lprect->top, lprect->right, lprect->bottom);
    SkRegion rgn;
    rgn.setPath(skPath, clip);

    m_rgn.op(rgn, RGNMODE2SkRgnOP(nCombineMode));
}

void SRegion_Skia::CombinePolygon(const POINT *pts, int count, int nPolygonMode, int nCombineMode)
{
    SkPoint *spts = new SkPoint[count];
    RECT rc = { 0 };
    for (int i = 0; i < count; i++)
    {
        if (rc.left > pts[i].x)
            rc.left = pts[i].x;
        if (rc.right < pts[i].x)
            rc.right = pts[i].x;
        if (rc.top > pts[i].y)
            rc.top = pts[i].y;
        if (rc.bottom < pts[i].y)
            rc.bottom = pts[i].y;
        spts[i].iset(pts[i].x, pts[i].y);
    }
    SkPath skPath;
    skPath.addPoly(spts, count, true);
    delete[] spts;

    SkRegion clip;
    clip.setRect(rc.left, rc.top, rc.right, rc.bottom);
    SkRegion rgn;
    rgn.setPath(skPath, clip);

    m_rgn.op(rgn, RGNMODE2SkRgnOP(nCombineMode));
}

void SRegion_Skia::CombineRgn(const IRegionS *pRgnSrc, int nCombineMode)
{
    const SRegion_Skia *pRgnSrc2 = (const SRegion_Skia *)pRgnSrc;
    m_rgn.op(pRgnSrc2->GetRegion(), RGNMODE2SkRgnOP(nCombineMode));
}

BOOL SRegion_Skia::PtInRegion(POINT pt) const
{
    return m_rgn.contains(pt.x, pt.y);
}

BOOL SRegion_Skia::RectInRegion(LPCRECT lprect) const
{
    SASSERT(lprect);
    return m_rgn.intersects(toSkIRect(lprect));
}

void SRegion_Skia::GetRgnBox(LPRECT lprect) const
{
    SASSERT(lprect);
    SkIRect rc = m_rgn.getBounds();
    lprect->left = rc.left();
    lprect->top = rc.top();
    lprect->right = rc.right();
    lprect->bottom = rc.bottom();
}

BOOL SRegion_Skia::IsEmpty() const
{
    return m_rgn.isEmpty();
}

void SRegion_Skia::Offset(POINT pt)
{
    m_rgn.translate(pt.x, pt.y);
}

SkRegion SRegion_Skia::GetRegion() const
{
    return m_rgn;
}

void SRegion_Skia::SetRegion(const SkRegion &rgn)
{
    m_rgn = rgn;
}

SkRegion::Op SRegion_Skia::RGNMODE2SkRgnOP(UINT mode)
{
    SkRegion::Op op = SkRegion::kReplace_Op;
    switch (mode)
    {
    case RGN_COPY:
        op = SkRegion::kReplace_Op;
        break;
    case RGN_AND:
        op = SkRegion::kIntersect_Op;
        break;
    case RGN_OR:
        op = SkRegion::kUnion_Op;
        break;
    case RGN_DIFF:
        op = SkRegion::kDifference_Op;
        break;
    case RGN_XOR:
        op = SkRegion::kXOR_Op;
        break;
    default:
        SASSERT(FALSE);
        break;
    }
    return op;
}

void SRegion_Skia::Clear()
{
    m_rgn.setEmpty();
}

//////////////////////////////////////////////////////////////////////////
// SFont_Skia

SStringT FindPropValue(const SStringT &strProp, const SStringT &strKey)
{
    SStringT strValue;
    int nPos1 = strProp.Find(strKey);
    if (nPos1 != -1)
    {
        nPos1 += strKey.GetLength();
        if (nPos1 < strProp.GetLength() && strProp[nPos1] == _T(':'))
        {
            nPos1++;
            int nPos2 = strProp.FindChar(_T(','), nPos1);
            if (nPos2 == -1)
                nPos2 = strProp.GetLength();
            strValue = strProp.Mid(nPos1, nPos2 - nPos1);
        }
    }
    return strValue;
}

static int s_cFont = 0;
SFont_Skia::SFont_Skia(IRenderFactory *pRenderFac, const LOGFONT *plf)
    : TSkiaRenderObjImpl<IFontS, OT_FONT>(pRenderFac)
    , m_skFont(NULL)
    , m_fillStyle(kStrokeAndFill_Style)
    , m_bLcdText(TRUE)
{
    memcpy(&m_lf, plf, sizeof(LOGFONT));
#ifdef UNICODE
    SStringA strFace = S_CT2A(plf->lfFaceName, CP_UTF8);
#else
    SStringA strFace = plf->lfFaceName;
#endif
    BYTE style = SkTypeface::kNormal;
    if (plf->lfItalic)
        style |= SkTypeface::kItalic;
    if (plf->lfWeight == FW_BOLD)
        style |= SkTypeface::kBold;
#ifdef __OHOS__
    m_skFont = CreateOhosSkiaTypeface(strFace, (SkTypeface::Style)style, plf->lfCharSet);
#else
    m_skFont = SkTypeface::CreateFromName(strFace, (SkTypeface::Style)style, plf->lfCharSet);
#endif
    //         STRACE(L"font new: objects = %d", ++s_cFont);
}

SFont_Skia::~SFont_Skia()
{
    if (m_skFont)
        m_skFont->unref();
    //         STRACE(L"font delete: objects = %d", --s_cFont);
}

void SFont_Skia::SetProp(THIS_ IXmlNode *pXmlNode)
{
    if (!pXmlNode)
        return;
    BlurStyle blurStyle = kNone_BLurStyle;
    BlurFlags blurFlags = kNone_BlurFlag;
    float blurRadius = 0.0f;

    IXmlAttr *pAttr = pXmlNode->FirstAttribute();
    while (pAttr)
    {
        LPCWSTR attrName = pAttr->Name();
        LPCWSTR attrValue = pAttr->Value();
        if (wcsicmp(attrName, L"blurStyle") == 0)
        {
            if (wcsicmp(attrValue, L"normal") == 0)
                blurStyle = kNormal_BlurStyle;
            else if (wcsicmp(attrValue, L"solid") == 0)
                blurStyle = kSolid_BlurStyle;
            else if (wcsicmp(attrValue, L"outer") == 0)
                blurStyle = kOuter_BlurStyle;
            else if (wcsicmp(attrValue, L"inner") == 0)
                blurStyle = kInner_BlurStyle;
        }
        else if (wcsicmp(attrName, L"blurRadius") == 0)
        {
            blurRadius = (float)_wtof(attrValue);
        }
        else if (wcsicmp(attrName, L"blurFlags") == 0)
        {
            if (wcsicmp(attrValue, L"ignoreTransform") == 0)
                blurFlags = kIgnoreTransform_BlurFlag;
            else if (wcsicmp(attrValue, L"HighQuality") == 0)
                blurFlags = kHighQuality_BlurFlag;
            else if (wcsicmp(attrValue, L"All") == 0)
                blurFlags = kAll_BlurFlag;
        }
        else if (wcsicmp(attrName, L"style") == 0)
        {
            if (wcsicmp(attrValue, L"strokeAndFill") == 0)
                m_fillStyle = kStrokeAndFill_Style;
            else if (wcsicmp(attrValue, L"fill") != 0)
                m_fillStyle = kFill_Style;
            else if (wcsicmp(attrValue, L"stroke") == 0)
                m_fillStyle = kStroke_Style;
        }
        else if (wcsicmp(attrName, L"lcdText") == 0)
        {
            m_bLcdText = String2Bool(attrValue);
        }

        pAttr = pAttr->Next();
    }

    if (blurStyle != SOUI::kNone_BLurStyle && blurRadius > 0.0f)
    {
        SAutoRefPtr<IMaskFilterBlur> blurFilter;
        GetRenderFactory()->CreateMaskFilter(IID_IMaskFilterBlur, (IMaskFilter **)&blurFilter);
        if (blurFilter)
        {
            blurFilter->Init(blurRadius, blurStyle, blurFlags);
            m_maskFilter = blurFilter;
        }
    }
}

BOOL SFont_Skia::UpdateFont(const LOGFONT *plf)
{
    if (!m_skFont)
        return FALSE;

    memcpy(&m_lf, plf, sizeof(LOGFONT));

#ifdef UNICODE
    SStringA strFace = S_CT2A(plf->lfFaceName, CP_UTF8);
#else
    SStringA strFace = plf->lfFaceName;
#endif
    BYTE style = SkTypeface::kNormal;
    if (plf->lfItalic)
        style |= SkTypeface::kItalic;
    if (plf->lfWeight == FW_BOLD)
        style |= SkTypeface::kBold;
    m_skFont->unref();
#ifdef __OHOS__
    m_skFont = CreateOhosSkiaTypeface(strFace, (SkTypeface::Style)style, plf->lfCharSet);
#else
    m_skFont = SkTypeface::CreateFromName(strFace, (SkTypeface::Style)style, plf->lfCharSet);
#endif

    return TRUE;
}

BOOL SFont_Skia::IsStrikeOut() const
{
    return m_lf.lfStrikeOut;
}

BOOL SFont_Skia::IsItalic() const
{
    return m_lf.lfItalic;
}

BOOL SFont_Skia::IsUnderline() const
{
    return m_lf.lfUnderline;
}

BOOL SFont_Skia::IsBold() const
{
    return m_lf.lfWeight == FW_BOLD;
}

int SFont_Skia::TextSize() const
{
    return m_lf.lfHeight;
}

LPCTSTR SFont_Skia::FamilyName() const
{
    return m_lf.lfFaceName;
}

const LOGFONT *SFont_Skia::LogFont() const
{
    return &m_lf;
}

//////////////////////////////////////////////////////////////////////////

SBrush_Skia::SBrush_Skia(IRenderFactory *pRenderFac, const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha, TileMode tileMode)
    : TSkiaRenderObjImpl<IBrushS, OT_BRUSH>(pRenderFac)
    , m_brushType(Brush_Shader)
{
    m_tileMode = (SkShader::TileMode)tileMode;
    m_byAlpha = byAlpha;
    m_gradInfo = *info;
    m_arrGradItem.SetCount(nCount);
    memcpy(m_arrGradItem.GetData(), pGradients, sizeof(GradientItem) * nCount);
}

SBrush_Skia::SBrush_Skia(IRenderFactory *pRenderFac, SkBitmap bmp, TileMode xtm, TileMode ytm)
    : TSkiaRenderObjImpl<IBrushS, OT_BRUSH>(pRenderFac)
    , m_brushType(Brush_Bitmap)
{
    m_bmp = bmp;
    m_xtm = (SkShader::TileMode)xtm;
    m_ytm = (SkShader::TileMode)ytm;
}

SBrush_Skia::SBrush_Skia(IRenderFactory *pRenderFac, COLORREF cr)
    : TSkiaRenderObjImpl<IBrushS, OT_BRUSH>(pRenderFac)
    , m_brushType(Brush_Color)
{
    SColor tmp(cr);
    m_cr = tmp.toARGB();
}

SBrush_Skia::~SBrush_Skia()
{
}

void SBrush_Skia::InitPaint(SkPaint &paint, const SkRect &skrc)
{
    if (m_brushType == Brush_Color)
    {
        paint.setFilterLevel(SkPaint::kNone_FilterLevel);
        paint.setColor(m_cr);
    }
    else if (m_brushType == Brush_Bitmap)
    {
        SkMatrix mtx;
        mtx.setTranslate(skrc.fLeft, skrc.fTop);
        paint.setShader(SkShader::CreateBitmapShader(m_bmp, m_xtm, m_ytm, &mtx))->unref();
    }
    else // if(m_brushType == Brush_Shader)
    {
        SkShader *pShader = CreateShader(skrc, &m_gradInfo, m_arrGradItem.GetData(), (int)m_arrGradItem.GetCount(), m_byAlpha, m_tileMode);
        if (!pShader)
            return;
        paint.setShader(pShader)->unref();
    }
}

//////////////////////////////////////////////////////////////////////////
static int s_cPath = 0;
SPath_Skia::SPath_Skia(IRenderFactory *pRenderFac)
    : TSkiaRenderObjImpl<IPathS, OT_PATH>(pRenderFac)
{
    //         STRACE(L"path new; objects = %d",++s_cPath);
}

SPath_Skia::~SPath_Skia()
{
    //         STRACE(L"path delete; objects = %d",--s_cPath);
}

FillType SPath_Skia::getFillType() const
{
    return (FillType)m_skPath.getFillType();
}

void SPath_Skia::setFillType(FillType ft)
{
    m_skPath.setFillType((SkPath::FillType)ft);
}

void SPath_Skia::reset()
{
    m_skPath.reset();
}

BOOL SPath_Skia::isEmpty() const
{
    return m_skPath.isEmpty();
}

void SPath_Skia::getBounds(LPRECT prc) const
{
    const SkRect &rc = m_skPath.getBounds();
    SkRect2RECT(rc, prc);
}

void SPath_Skia::moveTo(float x, float y)
{
    m_skPath.moveTo(x, y);
}

void SPath_Skia::rMoveTo(float dx, float dy)
{
    m_skPath.rMoveTo(dx, dy);
}

void SPath_Skia::lineTo(float x, float y)
{
    m_skPath.lineTo(x, y);
}

void SPath_Skia::rLineTo(float dx, float dy)
{
    m_skPath.rLineTo(dx, dy);
}

void SPath_Skia::quadTo(float x1, float y1, float x2, float y2)
{
    m_skPath.quadTo(x1, y1, x2, y2);
}

void SPath_Skia::rQuadTo(float dx1, float dy1, float dx2, float dy2)
{
    m_skPath.rQuadTo(dx1, dy1, dx2, dy2);
}

void SPath_Skia::conicTo(float x1, float y1, float x2, float y2, float w)
{
    m_skPath.conicTo(x1, y1, x2, y2, w);
}

void SPath_Skia::rConicTo(float dx1, float dy1, float dx2, float dy2, float w)
{
    m_skPath.rConicTo(dx1, dy1, dx2, dy2, w);
}

void SPath_Skia::cubicTo(float x1, float y1, float x2, float y2, float x3, float y3)
{
    m_skPath.cubicTo(x1, y1, x2, y2, x3, y3);
}

void SPath_Skia::rCubicTo(float dx1, float dy1, float dx2, float dy2, float dx3, float dy3)
{
    m_skPath.rCubicTo(dx1, dy1, dx2, dy2, dx3, dy3);
}

void SPath_Skia::close()
{
}

void SPath_Skia::addRect(const RECT *rect, Direction dir /*= kCW_Direction*/)
{
    SkRect skRc = toSkRect(rect);
    m_skPath.addRect(skRc, (SkPath::Direction)dir);
}

void SPath_Skia::addRect2(float left, float top, float right, float bottom, Direction dir /*= kCW_Direction*/)
{
    m_skPath.addRect(left, top, right, bottom, (SkPath::Direction)dir);
}

void SPath_Skia::addOval(const RECT *oval, Direction dir /*= kCW_Direction*/)
{
    SkRect skRc = toSkRect(oval);
    m_skPath.addOval(skRc, (SkPath::Direction)dir);
}

void SPath_Skia::addOval2(THIS_ float left, float top, float right, float bottom, Direction dir)
{
    SkRect skRc = { left, top, right, bottom };
    m_skPath.addOval(skRc, (SkPath::Direction)dir);
}

void SPath_Skia::addCircle(float x, float y, float radius, Direction dir /*= kCW_Direction*/)
{
    m_skPath.addCircle(x, y, radius, (SkPath::Direction)dir);
}

void SPath_Skia::addArc(const RECT *oval, float startAngle, float sweepAngle)
{
    SkRect skRc = toSkRect(oval);
    m_skPath.addArc(skRc, startAngle, sweepAngle);
}

void SPath_Skia::addArc2(THIS_ float left, float top, float right, float bottom, float startAngle, float sweepAngle)
{
    SkRect skRc = { left, top, right, bottom };
    m_skPath.addArc(skRc, startAngle, sweepAngle);
}

void SPath_Skia::addRoundRect(const RECT *rect, float rx, float ry, Direction dir /*= kCW_Direction*/)
{
    SkRect skRc = toSkRect(rect);
    m_skPath.addRoundRect(skRc, rx, ry, (SkPath::Direction)dir);
}

void SPath_Skia::addRoundRect2(float left, float top, float right, float bottom, float rx, float ry, Direction dir /*= kCW_Direction*/)
{
    SkRect skRc = { left, top, right, bottom };
    m_skPath.addRoundRect(skRc, rx, ry, (SkPath::Direction)dir);
}

void SPath_Skia::addPoly(const POINT pts[], int count, BOOL close)
{
    SkPoint *skPts = new SkPoint[count];
    for (int i = 0; i < count; i++)
    {
        skPts[i].fX = (float)pts[i].x;
        skPts[i].fY = (float)pts[i].y;
    }

    m_skPath.addPoly(skPts, count, !!close);
    delete[] skPts;
}

void SPath_Skia::offset(float dx, float dy)
{
    m_skPath.offset(dx, dy);
}

void SPath_Skia::transform(const IxForm *xForm)
{
    SkMatrix mat;
    mat.setAll(xForm->fMat[kMScaleX], xForm->fMat[kMSkewX], xForm->fMat[kMTransX], xForm->fMat[kMSkewY], xForm->fMat[kMScaleY], xForm->fMat[kMTransY], xForm->fMat[kMPersp0], xForm->fMat[kMPersp1], xForm->fMat[kMPersp2]);
    m_skPath.transform(mat);
}

BOOL SPath_Skia::getLastPt(fPoint *lastPt) const
{
    SkPoint pt;
    bool bRet = m_skPath.getLastPt(&pt);
    if (lastPt)
    {
        lastPt->fX = pt.fX;
        lastPt->fY = pt.fY;
    }
    return bRet;
}

void SPath_Skia::addString(LPCTSTR pszText, int nLen, float x, float y, const IFontS *pFont)
{
    const SFont_Skia *pFontSkia = (const SFont_Skia *)pFont;
    if (nLen < 0)
        nLen = (int)_tcslen(pszText);
    SkPaint paint;
#if WCHAR_SIZE == 4
    paint.setTextEncoding(SkPaint::kUTF32_TextEncoding);
#else
    paint.setTextEncoding(SkPaint::kUTF16_TextEncoding);
#endif
    paint.setTypeface(pFontSkia->GetFont());
    const LOGFONT *plf = pFont->LogFont();
    paint.setTextSize(SkIntToScalar(abs(plf->lfHeight)));
    paint.setUnderlineText(!!plf->lfUnderline);
    paint.setStrikeThruText(!!plf->lfStrikeOut);

    SkPath path;
#ifdef _UNICODE
    paint.getTextPath(pszText, nLen * (int)sizeof(WCHAR), 0.0f, 0.0f, &path);
#else
    SStringW str = S_CT2W(SStringT(pszText, nLen));
    paint.getTextPath((LPCWSTR)str, str.GetLength() * (int)sizeof(WCHAR), 0.0f, 0.0f, &path);
#endif
    SkRect rcBound = path.getBounds();
    path.offset(-rcBound.fLeft, -rcBound.fTop);
    m_skPath.addPath(path, x, y, SkPath::kAppend_AddPathMode);
}

static void addLine(std::vector<SkPoint> &segmentPoints, std::vector<float> &lengths, const SkPoint &toPoint)
{
    if (segmentPoints.empty())
    {
        segmentPoints.push_back(SkPoint::Make(0, 0));
        lengths.push_back(0);
    }
    else if (segmentPoints.back() == toPoint)
    {
        return; // Empty line
    }
    float length = lengths.back() + SkPoint::Distance(segmentPoints.back(), toPoint);
    segmentPoints.push_back(toPoint);
    lengths.push_back(length);
}
typedef SkPoint (*bezierCalculation)(float t, const SkPoint *points);

static float cubicCoordinateCalculation(float t, float p0, float p1, float p2, float p3)
{
    float oneMinusT = 1 - t;
    float oneMinusTSquared = oneMinusT * oneMinusT;
    float oneMinusTCubed = oneMinusTSquared * oneMinusT;
    float tSquared = t * t;
    float tCubed = tSquared * t;
    return (oneMinusTCubed * p0) + (3 * oneMinusTSquared * t * p1) + (3 * oneMinusT * tSquared * p2) + (tCubed * p3);
}

static SkPoint cubicBezierCalculation(float t, const SkPoint *points)
{
    float x = cubicCoordinateCalculation(t, points[0].x(), points[1].x(), points[2].x(), points[3].x());
    float y = cubicCoordinateCalculation(t, points[0].y(), points[1].y(), points[2].y(), points[3].y());
    return SkPoint::Make(x, y);
}

static float quadraticCoordinateCalculation(float t, float p0, float p1, float p2)
{
    float oneMinusT = 1 - t;
    return oneMinusT * ((oneMinusT * p0) + (t * p1)) + t * ((oneMinusT * p1) + (t * p2));
}

static SkPoint quadraticBezierCalculation(float t, const SkPoint *points)
{
    float x = quadraticCoordinateCalculation(t, points[0].x(), points[1].x(), points[2].x());
    float y = quadraticCoordinateCalculation(t, points[0].y(), points[1].y(), points[2].y());
    return SkPoint::Make(x, y);
}

// Subdivide a section of the Bezier curve, set the mid-point and the mid-t value.
// Returns true if further subdivision is necessary as defined by errorSquared.
static bool subdividePoints(const SkPoint *points, bezierCalculation bezierFunction, float t0, const SkPoint &p0, float t1, const SkPoint &p1, float &midT, SkPoint &midPoint, float errorSquared)
{
    midT = (t1 + t0) / 2;
    float midX = (p1.x() + p0.x()) / 2;
    float midY = (p1.y() + p0.y()) / 2;

    midPoint = (*bezierFunction)(midT, points);
    float xError = midPoint.x() - midX;
    float yError = midPoint.y() - midY;
    float midErrorSquared = (xError * xError) + (yError * yError);
    return midErrorSquared > errorSquared;
}

static void addBezier(const SkPoint *points, bezierCalculation bezierFunction, std::vector<SkPoint> &segmentPoints, std::vector<float> &lengths, float errorSquared, bool doubleCheckDivision)
{
    typedef std::map<float, SkPoint> PointMap;
    PointMap tToPoint;

    tToPoint[0] = (*bezierFunction)(0, points);
    tToPoint[1] = (*bezierFunction)(1, points);

    PointMap::iterator iter = tToPoint.begin();
    PointMap::iterator next = iter;
    ++next;
    while (next != tToPoint.end())
    {
        bool needsSubdivision = true;
        SkPoint midPoint;
        do
        {
            float midT;
            needsSubdivision = subdividePoints(points, bezierFunction, iter->first, iter->second, next->first, next->second, midT, midPoint, errorSquared);
            if (!needsSubdivision && doubleCheckDivision)
            {
                SkPoint quarterPoint;
                float quarterT;
                needsSubdivision = subdividePoints(points, bezierFunction, iter->first, iter->second, midT, midPoint, quarterT, quarterPoint, errorSquared);
                if (needsSubdivision)
                {
                    // Found an inflection point. No need to double-check.
                    doubleCheckDivision = false;
                }
            }
            if (needsSubdivision)
            {
                next = tToPoint.insert(iter, PointMap::value_type(midT, midPoint));
            }
        } while (needsSubdivision);
        iter = next;
        next++;
    }

    // Now that each division can use linear interpolation with less than the allowed error
    for (iter = tToPoint.begin(); iter != tToPoint.end(); ++iter)
    {
        addLine(segmentPoints, lengths, iter->second);
    }
}

static void addMove(std::vector<SkPoint> &segmentPoints, std::vector<float> &lengths, const SkPoint &point)
{
    float length = 0;
    if (!lengths.empty())
    {
        length = lengths.back();
    }
    segmentPoints.push_back(point);
    lengths.push_back(length);
}

static void createVerbSegments(SkPath::Verb verb, const SkPoint *points, std::vector<SkPoint> &segmentPoints, std::vector<float> &lengths, float errorSquared)
{
    switch (verb)
    {
    case SkPath::kMove_Verb:
        addMove(segmentPoints, lengths, points[0]);
        break;
    case SkPath::kClose_Verb:
        addLine(segmentPoints, lengths, points[0]);
        break;
    case SkPath::kLine_Verb:
        addLine(segmentPoints, lengths, points[1]);
        break;
    case SkPath::kQuad_Verb:
        addBezier(points, quadraticBezierCalculation, segmentPoints, lengths, errorSquared, false);
        break;
    case SkPath::kCubic_Verb:
        addBezier(points, cubicBezierCalculation, segmentPoints, lengths, errorSquared, true);
        break;
    default:
        // Leave element as NULL, Conic sections are not supported.
        break;
    }
}

IPathS *SPath_Skia::clone(CTHIS) const
{
    SPath_Skia *ret = new SPath_Skia(GetRenderFactory());
    ret->m_skPath = m_skPath;
    return ret;
}

float SPath_Skia::getLength(CTHIS) const
{
    SkPathMeasure pathMeasure;
    pathMeasure.setPath(&m_skPath, false);
    return pathMeasure.getLength();
}

BOOL SPath_Skia::getPosTan(CTHIS_ float distance, fPoint *pos, fPoint *vec) const
{
    SkPathMeasure pathMeasure;
    pathMeasure.setPath(&m_skPath, false);
    return pathMeasure.getPosTan(distance, (SkPoint *)pos, (SkPoint *)vec);
}

BOOL SPath_Skia::hitTest(CTHIS_ float x, float y) const
{
    return m_skPath.contains(x, y);
}

BOOL SPath_Skia::hitTestStroke(CTHIS_ float x, float y, float strokeSize) const
{
    if (m_skPath.isEmpty())
    {
        return FALSE;
    }

    // 创建一个 SkPaint 对象用于描述 stroke 属性
    SkPaint paint;
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(strokeSize);

    // 使用 getFillPath 将 stroke 路径转换为填充路径
    // stroke 的轮廓会被转换为一个可填充的区域
    SkPath strokePath;
    if (!paint.getFillPath(m_skPath, &strokePath))
    {
        // 如果转换失败（例如 hairline stroke），使用简单的距离检测
        // 对于 hairline，strokeSize 应该很小
        SkScalar halfStroke = strokeSize * 0.5f;
        SkScalar minDistSqd = halfStroke * halfStroke;
        SkPoint testPt = SkPoint::Make(x, y);

        SkPath::Iter iter(m_skPath, false);
        SkPoint pts[4];
        SkPath::Verb verb;

        while ((verb = iter.next(pts)) != SkPath::kDone_Verb)
        {
            if (verb == SkPath::kLine_Verb)
            {
                SkScalar distSqd = testPt.distanceToLineSegmentBetweenSqd(pts[0], pts[1]);
                if (distSqd <= minDistSqd)
                {
                    return TRUE;
                }
            }
        }
        return FALSE;
    }

    // 检测点是否在 stroke 形成的填充区域内
    return strokePath.contains(x, y);
}

BOOL SPath_Skia::op(const IPathS *other, PathOP op, IPathS *out) const
{
    if (!other || !out)
        return FALSE;
    const SPath_Skia *pPath2 = (const SPath_Skia *)other;
    SPath_Skia *pOut = (SPath_Skia *)out;
    return Op(m_skPath, pPath2->m_skPath, (SkPathOp)op, &pOut->m_skPath);
}
//--------------------------------------------------------------------------------
SMaskFilter_Skia::SMaskFilter_Skia(SkMaskFilter *maskFilter)
    : m_maskFilter(maskFilter)
{
}

SMaskFilter_Skia::~SMaskFilter_Skia()
{
    if (m_maskFilter)
    {
        m_maskFilter->unref();
    }
}

void *SMaskFilter_Skia::GetPtr()
{
    return m_maskFilter;
}

namespace RENDER_SKIA
{
SOUI_COM_C BOOL SOUI_COM_API SCreateInstance(IObjRef **ppRenderFactory)
{
    *ppRenderFactory = new SRenderFactory_Skia;
    return TRUE;
}
} // namespace RENDER_SKIA

SNSEND

EXTERN_C BOOL Render_Skia_SCreateInstance(IObjRef **ppRenderFactory)
{
    return SNS::RENDER_SKIA::SCreateInstance(ppRenderFactory);
}

static FontFallback s_fontFallback = NULL;
static SkMutex s_fontFallbackMutex;

// FontFallback receives wchar_t units: UTF-16 units on Windows, UTF-32 on
// platforms where wchar_t is 4 bytes. The old code cast &uniChar to wchar_t*
// and always reported length 1, which truncated non-BMP characters.
static size_t fontFallbackWord(SkUnichar uniChar, wchar_t word[2]) {
    if (sizeof(wchar_t) == 4 || uniChar <= 0xFFFF) {
        word[0] = (wchar_t)uniChar;
        return 1;
    }
    SkUnichar c = uniChar - 0x10000;
    word[0] = (wchar_t)(0xD800 + (c >> 10));
    word[1] = (wchar_t)(0xDC00 + (c & 0x3FF));
    return 2;
}

SkTypeface *SkiaFontFallback(SkTypeface *font, SkUnichar uniChar)
{
    FontFallback callback = NULL;
    {
        SkAutoMutexAcquire ac(s_fontFallbackMutex);
        callback = s_fontFallback;
    }
    if (!callback)
        return NULL;
    SkString curFontName;
    font->getFamilyName(&curFontName);

    wchar_t word[2] = { 0, 0 };
    size_t wordLen = fontFallbackWord(uniChar, word);
    char fontName[100] = { 0 };
    int nCharSet = DEFAULT_CHARSET;
    if (!callback(curFontName.c_str(), word, wordLen, fontName, &nCharSet))
        return NULL;
    return SkTypeface::CreateFromName(fontName, font->style(), (unsigned)nCharSet);
}

EXTERN_C void Render_Skia_SetFontFallback(FontFallback fontFallback)
{
    FontFallback old = NULL;
    {
        SkAutoMutexAcquire ac(s_fontFallbackMutex);
        old = s_fontFallback;
        s_fontFallback = fontFallback;
    }
    if (old == fontFallback)
        return;
    SkScalerContext::SetFontFallback(fontFallback ? SkiaFontFallback : NULL);
    // Cached glyphs and the shared typeface-selection cache came from the
    // previous callback; drop both so a runtime change of the second font
    // takes effect immediately.
    SkScalerContext::ClearFontFallbackCache();
    SkGraphics::PurgeFontCache();
}

EXTERN_C void Render_Skia_EnableGPU(BOOL bEnable)
{
    SNS::s_bSkiaEnableGPU = bEnable;
    // 尚未创建 GrContext 时直接释放 GL 环境；已创建时保留，避免影响存活的渲染目标
    if (!bEnable && !SNS::SGPURenderEnv::IsAlive())
    {
        SNS::SGPURenderEnv::Shutdown();
    }
}
