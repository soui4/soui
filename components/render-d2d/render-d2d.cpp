// render-gdi.cpp : Defines the exported functions for the DLL application.
//

#include "render-d2d.h"
#include <gdialpha.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include <tchar.h>
#include <algorithm>
#include <vector>
#include <atl.mini/SComHelper.h>
#include <wtl.mini/souimisc.h>
#include <string/strcpcvt.h>
#include <helper/SAutoBuf.h>
#include <float.h>

#include <src/nanosvg.h>
#pragma comment(lib, "Msimg32")
#pragma comment(lib, "windowscodecs.lib")
#if USE_D2D1_1
#include <d2d1_1.h>
#else
typedef enum D2D1_COMPOSITE_MODE
{
    D2D1_COMPOSITE_MODE_SOURCE_OVER = 0,
    D2D1_COMPOSITE_MODE_DESTINATION_OVER = 1,
    D2D1_COMPOSITE_MODE_SOURCE_IN = 2,
    D2D1_COMPOSITE_MODE_DESTINATION_IN = 3,
    D2D1_COMPOSITE_MODE_SOURCE_OUT = 4,
    D2D1_COMPOSITE_MODE_DESTINATION_OUT = 5,
    D2D1_COMPOSITE_MODE_SOURCE_ATOP = 6,
    D2D1_COMPOSITE_MODE_DESTINATION_ATOP = 7,
    D2D1_COMPOSITE_MODE_XOR = 8,
    D2D1_COMPOSITE_MODE_PLUS = 9,
    D2D1_COMPOSITE_MODE_SOURCE_COPY = 10,
    D2D1_COMPOSITE_MODE_BOUNDED_SOURCE_COPY = 11,
    D2D1_COMPOSITE_MODE_MASK_INVERT = 12,
    D2D1_COMPOSITE_MODE_FORCE_DWORD = 0xffffffff

} D2D1_COMPOSITE_MODE;
#endif // USE_D2D1_1
#include <initguid.h>
// b859ee5a-d838-4b5b-a2e8-1adc7d93db48
DEFINE_GUID(IID_IDWriteFactory, 0xb859ee5a, 0xd838, 0x4b5b, 0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48);
// 2cd906bb-12e2-11dc-9fed-001143a055f9
DEFINE_GUID(IID_ID2D1TransformedGeometry, 0x2cd906bb, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);

#pragma warning(disable : 4244 4018)

using namespace D2D1;

SNSBEGIN
class D2DColor {
  public:
    D2DColor(BYTE r, BYTE g, BYTE b, BYTE a = 0xFF)
        : a(a)
        , b(b)
        , g(g)
        , r(r)
    {
    }

    D2DColor(COLORREF cr)
    {
        memcpy(this, &cr, 4);
    }

    D2DColor(D2D1_COLOR_F cf)
    {
        r = (BYTE)(cf.r * 255);
        g = (BYTE)(cf.g * 255);
        b = (BYTE)(cf.b * 255);
        a = (BYTE)(cf.a * 255);
    }

    D2D1_COLOR_F toD2DColor() const
    {
        D2D1_COLOR_F ret;
        ret.r = float(r) / 255;
        ret.g = float(g) / 255;
        ret.b = float(b) / 255;
        ret.a = float(a) / 255;
        return ret;
    }
    operator const COLORREF() const
    {
        DWORD cr;
        memcpy(&cr, this, 4);
        return cr;
    }

    void UpdateAlpha(BYTE alpha)
    {
        float a2 = alpha * 1.0f / 255;
        r = r * a2;
        g = g * a2;
        b = b * a2;
        a = a * a2;
    }
    DWORD r : 8;
    DWORD g : 8;
    DWORD b : 8;
    DWORD a : 8;
};

//////////////////////////////////////////////////////////////////////////
// SRenderFactory_D2D
static ID2D1Factory *toD2DFac(IRenderFactory *pFac)
{
    SRenderFactory_D2D *pFacD2D = (SRenderFactory_D2D *)pFac;
    return pFacD2D->GetD2D1Factory();
}

static IDWriteFactory *toD2DWriteFac(IRenderFactory *pFac)
{
    SRenderFactory_D2D *pFacD2D = (SRenderFactory_D2D *)pFac;
    return pFacD2D->GetDWriteFactory();
}

static IWICImagingFactory *toD2DWicImgFac(IRenderFactory *pFac)
{
    SRenderFactory_D2D *pFacD2D = (SRenderFactory_D2D *)pFac;
    return pFacD2D->GetWicImgFactory();
}

static D2D1_RECT_F toRectF(LPCRECT pRc, BOOL bDec5 = FALSE)
{
    D2D1_RECT_F ret = { (float)pRc->left, (float)pRc->top, (float)pRc->right, (float)pRc->bottom };
    if (bDec5)
    {
        ret.left += 0.5f;
        ret.top += 0.5f;
        ret.right -= 0.5f;
        ret.bottom -= 0.5;
    }
    return ret;
}

static D2D1_POINT_2F toPointF(POINT pt)
{
    D2D1_POINT_2F ret = { (float)pt.x, (float)pt.y };
    return ret;
}

SRenderFactory_D2D::SRenderFactory_D2D()
{
    CoInitialize(NULL);
    Init();
}

SRenderFactory_D2D::~SRenderFactory_D2D()
{
    m_pWICImageFactory = NULL;
    m_pDWriteFactory = NULL;
    m_pD2DFactory = NULL;
    m_defFont = NULL;
    CoUninitialize();
}

BOOL SRenderFactory_D2D::Init()
{
    // MULTI_THREADED: the factory is shared by all UI threads; resources
    // created from a SINGLE_THREADED factory are not safe for concurrent use
    // from multiple threads.
    HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_MULTI_THREADED, &m_pD2DFactory);
    if (!SUCCEEDED(hr))
        return FALSE;

    hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, IID_IDWriteFactory, reinterpret_cast<IUnknown **>(&m_pDWriteFactory));
    if (!SUCCEEDED(hr))
        return FALSE;

    // Create WIC factory.
    hr = CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, reinterpret_cast<void **>(&m_pWICImageFactory));
    if (!SUCCEEDED(hr))
        return FALSE;

    LOGFONT lf = { 0 };
    lf.lfHeight = 20;
    _tcscpy(lf.lfFaceName, _T("宋体"));
    CreateFont(&m_defFont, &lf);

    return TRUE;
}

BOOL SRenderFactory_D2D::CreateRenderTarget(IRenderTarget **ppRenderTarget, int nWid, int nHei)
{
    *ppRenderTarget = new SRenderTarget_D2D(this, nWid, nHei);
    return TRUE;
}

BOOL SRenderFactory_D2D::CreateRenderTarget2(THIS_ IRenderTarget **ppRenderTarget, HWND hWnd)
{
    *ppRenderTarget = new SRenderTarget_D2D(this, hWnd);
    return TRUE;
}

BOOL SRenderFactory_D2D::CreateFont(IFontS **ppFont, const LOGFONT *lf)
{
    *ppFont = new SFont_D2D(this, lf);
    return TRUE;
}

BOOL SRenderFactory_D2D::CreateBitmap(IBitmapS **ppBitmap)
{
    *ppBitmap = new SBitmap_D2D(this);
    return TRUE;
}

BOOL SRenderFactory_D2D::CreateRegion(IRegionS **ppRgn)
{
    *ppRgn = new SRegion_D2D(this);
    return TRUE;
}

BOOL SRenderFactory_D2D::CreatePath(IPathS **ppPath)
{
    *ppPath = new SPath_D2D(this);
    return TRUE;
}

BOOL SRenderFactory_D2D::CreatePathEffect(REFGUID guidEffect, IPathEffect **ppPathEffect)
{
    return FALSE;
}

void SRenderFactory_D2D::SetImgDecoderFactory(IImgDecoderFactory *pImgDecoderFac)
{
    m_imgDecoderFactory = pImgDecoderFac;
}

IImgDecoderFactory *SRenderFactory_D2D::GetImgDecoderFactory()
{
    return m_imgDecoderFactory;
}

//////////////////////////////////////////////////////////////////////////

void SPen_D2D::SetColor(THIS_ COLORREF cr)
{
    m_cr = cr;
    UpdatePen();
}

STDMETHODIMP_(COLORREF) SPen_D2D::GetColor(THIS) SCONST
{
    return m_cr;
}

void SPen_D2D::SetStyle(THIS_ int nStyle)
{
    m_style = nStyle;
    UpdatePen();
}

int SPen_D2D::GetStyle(THIS) SCONST
{
    return m_style;
}

void SPen_D2D::SetWidth(THIS_ int nWid)
{
    m_nWidth = nWid;
    UpdatePen();
}

int SPen_D2D::GetWidth(THIS) SCONST
{
    return m_nWidth;
}

SPen_D2D::SPen_D2D(IRenderFactory *pRenderFac, int iStyle /*=PS_SOLID*/, COLORREF cr /*=0*/, int cWidth /*=1*/)
    : TD2DRenderObjImpl<IPenS, OT_PEN>(pRenderFac)
    , m_nWidth(cWidth)
    , m_style(iStyle)
    , m_cr(cr)
{
    UpdatePen();
}

SPen_D2D::~SPen_D2D()
{
}

void SPen_D2D::UpdatePen()
{
    m_pen = NULL;
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    D2D1_STROKE_STYLE_PROPERTIES prop = D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_SQUARE, D2D1_CAP_STYLE_SQUARE, D2D1_CAP_STYLE_FLAT, D2D1_LINE_JOIN_ROUND, 0.0f, D2D1_DASH_STYLE_SOLID, 0.0f);
    switch (m_style & PS_STYLE_MASK)
    {
    case PS_SOLID:
        prop.dashStyle = D2D1_DASH_STYLE_SOLID;
        break;
    case PS_DASH:
        prop.dashStyle = D2D1_DASH_STYLE_DASH;
        break;
    case PS_DASHDOT:
        prop.dashStyle = D2D1_DASH_STYLE_DASH_DOT;
        break;
    case PS_DASHDOTDOT:
        prop.dashStyle = D2D1_DASH_STYLE_DASH_DOT_DOT;
        break;
    case PS_DOT:
        prop.dashStyle = D2D1_DASH_STYLE_DOT;
        break;
    }
    switch (m_style & PS_ENDCAP_MASK)
    {
    case PS_ENDCAP_ROUND:
        prop.startCap = prop.endCap = D2D1_CAP_STYLE_ROUND;
        break;
    case PS_ENDCAP_SQUARE:
        prop.startCap = prop.endCap = D2D1_CAP_STYLE_SQUARE;
        break;
    case PS_ENDCAP_FLAT:
        prop.startCap = prop.endCap = D2D1_CAP_STYLE_FLAT;
        break;
    }
    switch (m_style & PS_JOIN_MASK)
    {
    case PS_JOIN_ROUND:
        prop.lineJoin = D2D1_LINE_JOIN_ROUND;
        break;
    case PS_JOIN_BEVEL:
        prop.lineJoin = D2D1_LINE_JOIN_BEVEL;
        break;
    case PS_JOIN_MITER:
        prop.lineJoin = D2D1_LINE_JOIN_MITER;
        break;
    }
    pFac->CreateStrokeStyle(prop, NULL, 0, (ID2D1StrokeStyle **)&m_pen);
}

SComPtr<ID2D1Brush> SPen_D2D::GetColorBrush(ID2D1RenderTarget *pRT)
{
    SComPtr<ID2D1SolidColorBrush> br;
    D2DColor color(m_cr);
    pRT->CreateSolidColorBrush(color.toD2DColor(), &br);
    return SComPtr<ID2D1Brush>(br);
}

//////////////////////////////////////////////////////////////////////////

const LOGFONT *SFont_D2D::LogFont() SCONST
{
    return &m_lf;
}

LPCTSTR SFont_D2D::FamilyName() SCONST
{
    return m_lf.lfFaceName;
}

int SFont_D2D::TextSize() SCONST
{
    return m_lf.lfHeight;
}

BOOL SFont_D2D::IsBold() SCONST
{
    return m_lf.lfWeight == FW_BOLD;
}

BOOL SFont_D2D::IsItalic() SCONST
{
    return m_lf.lfItalic;
}

BOOL SFont_D2D::IsUnderline() SCONST
{
    return m_lf.lfUnderline;
}

BOOL SFont_D2D::IsStrikeOut() SCONST
{
    return m_lf.lfStrikeOut;
}

BOOL SFont_D2D::UpdateFont(const LOGFONT *pLogFont)
{
    if (!m_hFont)
        return FALSE;
    m_hFont = NULL;
    memcpy(&m_lf, pLogFont, sizeof(LOGFONT));
    CreateD2DFont();
    return TRUE;
}

void SFont_D2D::SetProp(IXmlNode *pXmlNode)
{
}

SFont_D2D::SFont_D2D(IRenderFactory *pRenderFac, const LOGFONT *plf)
    : TD2DRenderObjImpl<IFontS, OT_FONT>(pRenderFac)
{
    memcpy(&m_lf, plf, sizeof(LOGFONT));
    CreateD2DFont();
}

SFont_D2D::~SFont_D2D()
{
    m_hFont = NULL;
}

static DWRITE_FONT_WEIGHT ConvertFontWeight(LONG lfWeight)
{
    if (lfWeight == 0)
    {
        return DWRITE_FONT_WEIGHT_NORMAL;
    }
    else if (lfWeight <= FW_THIN)
    {
        return DWRITE_FONT_WEIGHT_THIN;
    }
    else if (lfWeight <= FW_EXTRALIGHT)
    {
        return DWRITE_FONT_WEIGHT_EXTRA_LIGHT;
    }
    else if (lfWeight <= FW_LIGHT)
    {
        return DWRITE_FONT_WEIGHT_LIGHT;
    }
    else if (lfWeight <= FW_NORMAL)
    {
        return DWRITE_FONT_WEIGHT_NORMAL;
    }
    else if (lfWeight <= FW_MEDIUM)
    {
        return DWRITE_FONT_WEIGHT_MEDIUM;
    }
    else if (lfWeight <= FW_SEMIBOLD)
    {
        return DWRITE_FONT_WEIGHT_SEMI_BOLD;
    }
    else if (lfWeight <= FW_BOLD)
    {
        return DWRITE_FONT_WEIGHT_BOLD;
    }
    else if (lfWeight <= FW_EXTRABOLD)
    {
        return DWRITE_FONT_WEIGHT_EXTRA_BOLD;
    }
    else
    {
        return DWRITE_FONT_WEIGHT_BLACK;
    }
}
BOOL SFont_D2D::CreateD2DFont()
{
    IDWriteFactory *pFac = toD2DWriteFac(GetRenderFactory());
    SASSERT(!m_hFont);
    SStringW strFaceName = S_CT2W(m_lf.lfFaceName);
    DWRITE_FONT_WEIGHT fontWeight = (DWRITE_FONT_WEIGHT)m_lf.lfWeight;
    DWRITE_FONT_STYLE fontStyle = DWRITE_FONT_STYLE_NORMAL;
    if (m_lf.lfItalic)
        fontStyle = DWRITE_FONT_STYLE_ITALIC;
    DWRITE_FONT_STRETCH fontStetch = DWRITE_FONT_STRETCH_NORMAL;
    HRESULT hr = pFac->CreateTextFormat(strFaceName.c_str(), NULL, ConvertFontWeight(m_lf.lfWeight), m_lf.lfItalic ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, abs(m_lf.lfHeight), L"", &m_hFont);
    SASSERT(SUCCEEDED(hr));
    return hr == S_OK;
}

//////////////////////////////////////////////////////////////////////////
SBrush_D2D::SBrush_D2D(IRenderFactory *pRenderFac, COLORREF cr)
    : TD2DRenderObjImpl<IBrushS, OT_BRUSH>(pRenderFac)
    , m_cr(cr)
    , m_brushType(Brush_Color)
{
}

SBrush_D2D::SBrush_D2D(IRenderFactory *pRenderFac, IWICBitmap *hBmp)
    : TD2DRenderObjImpl<IBrushS, OT_BRUSH>(pRenderFac)
    , m_cr(CR_INVALID)
    , m_brushType(Brush_Bitmap)
{
    m_bmp = hBmp;
}

SBrush_D2D::SBrush_D2D(IRenderFactory *pRenderFac, const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha, TileMode tileMode)
    : TD2DRenderObjImpl<IBrushS, OT_BRUSH>(pRenderFac)
    , m_brushType(Brush_Shader)
{
    m_tileMode = tileMode;
    m_byAlpha = byAlpha;
    m_gradInfo = *info;
    m_arrGradItem.SetCount(nCount);
    memcpy(m_arrGradItem.GetData(), pGradients, sizeof(GradientItem) * nCount);
}

SBrush_D2D::~SBrush_D2D()
{
}
const float PI = 3.1415926f;

static bool fequal(float a, float b)
{
    return fabs(a - b) < 0.0000001f;
}

struct SkPoint{
    float fX, fY;
    void set(float x, float y)
    {
        fX = x;
        fY = y;
    }
    void offset(float dx, float dy)
    {
        fX += dx;
        fY += dy;
    }
};

static void calc_linear_endpoint(float angle, double wid, double hei, SkPoint skPts[2])
{
    double halfWid = wid / 2;
    double halfHei = hei / 2;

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
    float tan_angle = tan(rad);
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


SComPtr<ID2D1Brush> SBrush_D2D::toBrush(ID2D1RenderTarget *pRT, LPCRECT pRect) const
{
    switch (m_brushType)
    {
    case Brush_Color:
    {
        D2DColor crD2d(m_cr);
        SComPtr<ID2D1SolidColorBrush> br;
        pRT->CreateSolidColorBrush(crD2d.toD2DColor(), &br);
        return SComPtr<ID2D1Brush>(br);
    }
    break;
    case Brush_Bitmap:
    {
        SComPtr<ID2D1BitmapBrush> br;
        SComPtr<ID2D1Bitmap> bmp;
        pRT->CreateBitmapFromWicBitmap(m_bmp, &bmp);
        pRT->CreateBitmapBrush(bmp, &br);
        return SComPtr<ID2D1Brush>(br);
    }
    break;
    case Brush_Shader:
    {
        SComPtr<ID2D1GradientStopCollection> collection;
        int nCount = (int)m_arrGradItem.GetCount();
        D2D1_GRADIENT_STOP *gradientStops = new D2D1_GRADIENT_STOP[nCount];
        for (int i = 0; i < nCount; i++)
        {
            gradientStops[i].position = m_arrGradItem[i].pos;
            D2DColor cr(m_arrGradItem[i].cr);
            cr.UpdateAlpha(m_byAlpha);
            gradientStops[i].color = cr.toD2DColor();
        }
        HRESULT hr = pRT->CreateGradientStopCollection(gradientStops, nCount, &collection);
        delete[] gradientStops;
        if (!collection)
            break;
        switch (m_gradInfo.type)
        {
        case linear:
        {
            SComPtr<ID2D1LinearGradientBrush> brush;
            D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES properties;
            CRect rc(pRect);
            SkPoint skPts[2];
            calc_linear_endpoint(m_gradInfo.angle, rc.Width(), rc.Height(), skPts);
            skPts[0].offset(rc.left, rc.top);
            skPts[1].offset(rc.left,rc.top);
            properties.startPoint.x = skPts[0].fX;
            properties.startPoint.y = skPts[0].fY;
            properties.endPoint.x = skPts[1].fX;
            properties.endPoint.y = skPts[1].fY;
            if (SUCCEEDED(hr = pRT->CreateLinearGradientBrush(properties, collection, &brush)))
                return (ID2D1Brush *)brush;
        }
        break;
        case radial:
        {
            SComPtr<ID2D1RadialGradientBrush> brush;
            D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES properties;
            properties.center.x = m_gradInfo.radial.centerX * (pRect->right - pRect->left);
            properties.center.y = m_gradInfo.radial.centerY * (pRect->bottom - pRect->top);
            properties.gradientOriginOffset.x = properties.gradientOriginOffset.y = 0.0f;
            properties.radiusX = properties.radiusY = m_gradInfo.radial.radius;
            if (SUCCEEDED(hr = pRT->CreateRadialGradientBrush(properties, collection, &brush)))
                return (ID2D1Brush *)brush;
        }
        break;
        default:
            break;
        }
    }
    default:
        break;
    }
    return SComPtr<ID2D1Brush>();
}

//////////////////////////////////////////////////////////////////////////
//  SBitmap_D2D

SBitmap_D2D::SBitmap_D2D(IRenderFactory *pRenderFac)
    : TD2DRenderObjImpl<IBitmapS, OT_BITMAP>(pRenderFac)
    , m_lock(NULL)
{
    m_sz.cx = m_sz.cy = 0;
}

HRESULT SBitmap_D2D::Init(int nWid, int nHei, const LPVOID pBits /*=NULL*/)
{
    m_bmp2 = NULL;
    m_sz.cx = nWid;
    m_sz.cy = nHei;
    if (nWid == 0)
        nWid = 1;
    if (nHei == 0)
        nHei = 1;
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    IWICImagingFactory *pFac2 = toD2DWicImgFac(GetRenderFactory());
    HRESULT hr = E_FAIL;
    if (pBits)
        hr = pFac2->CreateBitmapFromMemory(nWid, nHei, GUID_WICPixelFormat32bppPBGRA, nWid * 4, nWid * nHei * 4, (BYTE *)pBits, &m_bmp2);
    else
        hr = pFac2->CreateBitmap(nWid, nHei, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &m_bmp2);
    if (!SUCCEEDED(hr))
    {
        m_sz.cx = m_sz.cy = 0;
    }
    return hr;
}

HRESULT SBitmap_D2D::Init2(IImgFrame *pFrame)
{
    HRESULT hr = S_OK;
    UINT nWid, nHei;
    pFrame->GetSize(&nWid, &nHei);
    do
    {
        HRESULT hr = Init(nWid, nHei, NULL);
        if (hr != S_OK)
            break;
        WICRect rc = { 0, 0, (int)nWid, (int)nHei };
        IWICBitmapLock *lock = NULL;
        hr = m_bmp2->Lock(&rc, WICBitmapLockWrite, &lock);
        if (hr != S_OK)
            break;
        RECT rc2 = { 0, 0, (LONG)nWid, (LONG)nHei };
        UINT stride = 0;
        lock->GetStride(&stride);
        UINT bufSize = 0;
        BYTE *pBuf = NULL;
        lock->GetDataPointer(&bufSize, &pBuf);
        memcpy(pBuf, pFrame->GetPixels(), nHei * stride);
        lock->Release();
        m_sz.cx = nWid;
        m_sz.cy = nHei;
    } while (false);
    return hr;
}

HRESULT SBitmap_D2D::LoadFromFile(LPCTSTR pszFileName)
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

HRESULT SBitmap_D2D::LoadFromMemory(const LPBYTE pBuf, size_t szLen)
{
    SAutoRefPtr<IImgX> imgDecoder;
    GetRenderFactory()->GetImgDecoderFactory()->CreateImgX(&imgDecoder);
    if (imgDecoder->LoadFromMemory(pBuf, szLen) == 0)
        return S_FALSE;
    return ImgFromDecoder(imgDecoder);
}

HRESULT SBitmap_D2D::ImgFromDecoder(IImgX *imgDecoder)
{
    IImgFrame *pFrame = imgDecoder->GetFrame(0);
    return Init2(pFrame);
}

UINT SBitmap_D2D::Width() const
{
    return m_sz.cx;
}

UINT SBitmap_D2D::Height() const
{
    return m_sz.cy;
}

SIZE SBitmap_D2D::Size() const
{
    return m_sz;
}

LPVOID SBitmap_D2D::LockPixelBits()
{
    if (!m_bmp2)
        return NULL;
    if (m_lock)
    {
        m_lock->AddRef();
    }
    else
    {
        WICRect rc = { 0, 0, m_sz.cx, m_sz.cy };
        HRESULT hr = m_bmp2->Lock(&rc, WICBitmapLockWrite, &m_lock);
        if (hr != S_OK)
            return NULL;
    }
    BYTE *pBuf = NULL;
    UINT uSize = 0;
    m_lock->GetDataPointer(&uSize, &pBuf);
    return pBuf;
}

void SBitmap_D2D::UnlockPixelBits(LPVOID pBuf)
{
    SASSERT(m_lock);
    if (m_lock->Release() == 0)
    {
        m_lock = NULL;
    }
}

const LPVOID SBitmap_D2D::GetPixelBits() const
{
    WICRect rc = { 0, 0, m_sz.cx, m_sz.cy };
    SComPtr<IWICBitmapLock> lock;
    HRESULT hr = m_bmp2->Lock(&rc, WICBitmapLockRead, &lock);
    if (hr != S_OK)
        return NULL;
    BYTE *pBuf = NULL;
    UINT uSize = 0;
    lock->GetDataPointer(&uSize, &pBuf);
    return pBuf;
}

HRESULT SBitmap_D2D::Clone(IBitmapS **ppClone) const
{
    HRESULT hr = E_UNEXPECTED;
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

HRESULT SBitmap_D2D::Scale(IBitmapS **ppOutput, int nScale, FilterLevel filterLevel) SCONST
{
    int wid = MulDiv(Width(), nScale, 100);
    int hei = MulDiv(Height(), nScale, 100);
    return Scale2(ppOutput, wid, hei, filterLevel);
}

HRESULT SBitmap_D2D::Scale2(IBitmapS **pOutput, int nWid, int nHei, FilterLevel filterLevel) SCONST
{
    if (nWid == Width() && nHei == Height())
    {
        return Clone(pOutput);
    }
    HRESULT hr = E_UNEXPECTED;
    IRenderTarget *pRT = NULL;
    if (GetRenderFactory()->CreateRenderTarget(&pRT, nWid, nHei))
    {
        RECT rcSrc = { 0, 0, (long)Width(), (long)Height() };
        RECT rcDst = { 0, 0, nWid, nHei };
        pRT->BeginDraw();
        hr = pRT->DrawBitmapEx(&rcDst, this, &rcSrc, MAKELONG(EM_STRETCH, filterLevel), 255);
        pRT->EndDraw();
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

HRESULT SBitmap_D2D::Save(LPCWSTR pszFileName, const LPVOID pFormat) SCONST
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

HRESULT SBitmap_D2D::Save2(CTHIS_ LPCWSTR pszFileName, ImgFmt imgFmt) SCONST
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

SComPtr<ID2D1Bitmap> SBitmap_D2D::toD2D1Bitmap(ID2D1RenderTarget *pRT) const
{
    SComPtr<ID2D1Bitmap> ret;
    pRT->CreateBitmapFromWicBitmap(m_bmp2, &ret);
    return ret;
}

HBITMAP SBitmap_D2D::CreateGDIBitmap(int nWid, int nHei, void **ppBits)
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

    HDC hdc = GetDC(NULL);
    // LPVOID pBits=NULL;
    HBITMAP hBmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, ppBits, 0, 0);
    ReleaseDC(NULL, hdc);
    return hBmp;
}

HBITMAP SBitmap_D2D::ToHBITMAP() const
{
    const LPBYTE pSrcBits = (const LPBYTE)GetPixelBits();
    LPVOID pDstBits = NULL;
    HBITMAP hRet = CreateGDIBitmap(m_sz.cx, m_sz.cy, &pDstBits);
    memcpy(pDstBits, pSrcBits, m_sz.cx * 4 * m_sz.cy);
    return hRet;
}

//////////////////////////////////////////////////////////////////////////
//	SRegion_D2D
SRegion_D2D::SRegion_D2D(IRenderFactory *pRenderFac, ID2D1Geometry *rgn)
    : TD2DRenderObjImpl<IRegionS, OT_RGN>(pRenderFac)
{
    if (!rgn)
    {
        ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
        D2D1_RECT_F rc = { 0 };
        SComPtr<ID2D1RectangleGeometry> rgn2;
        pFac->CreateRectangleGeometry(&rc, &rgn2);
        m_hRgn = rgn2;
        m_bRect = TRUE;
    }
    else
    {
        m_hRgn = rgn;
    }
}

SRegion_D2D::~SRegion_D2D()
{
    m_hRgn = NULL;
}

/*
int CombineRgn(  HRGN hrgnDest,      // handle to destination region
HRGN hrgnSrc1,      // handle to source region
HRGN hrgnSrc2,      // handle to source region
int fnCombineMode   // region combining mode);

RGN_AND Creates the intersection of the two combined regions.
RGN_COPY Creates a copy of the region identified by hrgnSrc1.
RGN_DIFF Combines the parts of hrgnSrc1 that are not part of hrgnSrc2.
RGN_OR Creates the union of two combined regions.
RGN_XOR Creates the union of two combined regions except for any overlapping areas.

注意 RGN_DIFF 和 RGN_COPY对于hrgnSrc1的使用差异
*/
void SRegion_D2D::CombineRect(LPCRECT lprect, int nCombineMode)
{
    SComPtr<ID2D1RectangleGeometry> hRgn;
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    pFac->CreateRectangleGeometry(toRectF(lprect), &hRgn);
    CombineGeometry((ID2D1Geometry *)hRgn, nCombineMode);
    if (m_bRect)
    {
        if (nCombineMode == RGN_COPY || nCombineMode == RGN_AND)
            m_bRect = TRUE;
        else if (nCombineMode == RGN_OR)
            m_bRect = IsRectGeometry(m_hRgn);
        else
            m_bRect = FALSE;
    }
}

void SRegion_D2D::CombinePolygon(const POINT *pts, int count, int nPolygonMode, int nCombineMode)
{
    if (count < 3)
        return;
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    SComPtr<ID2D1PathGeometry> hRgn;
    pFac->CreatePathGeometry(&hRgn);
    SComPtr<ID2D1GeometrySink> sink;
    hRgn->Open(&sink);
    sink->BeginFigure(Point2F(pts[count - 1].x, pts[count - 1].y), D2D1_FIGURE_BEGIN_FILLED);
    for (int i = 0; i < count; i++)
    {
        sink->AddLine(Point2F(pts[i].x, pts[i].y));
    }
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    sink->Close();

    CombineGeometry(hRgn, nCombineMode);
    m_bRect = FALSE;
}

void SRegion_D2D::CombineRgn(const IRegionS *pRgnSrc, int nCombineMode)
{
    const SRegion_D2D *pRgnSrc2 = (const SRegion_D2D *)pRgnSrc;
    if (pRgnSrc2->IsRect())
    {
        CRect rcBox;
        pRgnSrc2->GetRgnBox(&rcBox);
        CombineRect(&rcBox, nCombineMode);
    }
    else
    {
        CombineGeometry(pRgnSrc2->GetRegion(), nCombineMode);
        m_bRect = FALSE;
    }
}

void SRegion_D2D::CombineGeometry(ID2D1Geometry *hRgn, int nCombineMode)
{
    SComPtr<ID2D1PathGeometry> pIPathGeo;
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    pFac->CreatePathGeometry(&pIPathGeo);

    SComPtr<ID2D1GeometrySink> pSink;
    HRESULT hr = pIPathGeo->Open(&pSink);
    if (hr != S_OK)
    {
        return;
    }
    if (nCombineMode == RGN_COPY)
    {
        hr = hRgn->CombineWithGeometry(hRgn, D2D1_COMBINE_MODE_UNION, NULL, D2D1_DEFAULT_FLATTENING_TOLERANCE, pSink);
    }
    else
    {
        D2D1_COMBINE_MODE d2dCombineMode;
        switch (nCombineMode)
        {
        case RGN_OR:
            d2dCombineMode = D2D1_COMBINE_MODE_UNION;
            break;
        case RGN_AND:
            d2dCombineMode = D2D1_COMBINE_MODE_INTERSECT;
            break;
        case RGN_DIFF:
            d2dCombineMode = D2D1_COMBINE_MODE_EXCLUDE;
            break;
        case RGN_XOR:
            d2dCombineMode = D2D1_COMBINE_MODE_XOR;
            break;
        }
        hr = m_hRgn->CombineWithGeometry(hRgn, d2dCombineMode, NULL, D2D1_DEFAULT_FLATTENING_TOLERANCE, pSink);
    }
    pSink->Close();

    m_hRgn = pIPathGeo;
}

BOOL SRegion_D2D::PtInRegion(POINT pt) const
{
    BOOL bInRegin = FALSE;
    m_hRgn->FillContainsPoint(Point2F((float)pt.x, (float)pt.y), NULL, 0, &bInRegin);
    return bInRegin;
}

BOOL SRegion_D2D::RectInRegion(LPCRECT lprect) const
{
    D2D1_GEOMETRY_RELATION relation = D2D1_GEOMETRY_RELATION_UNKNOWN;
    SComPtr<ID2D1RectangleGeometry> pRcGeo;
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    pFac->CreateRectangleGeometry(toRectF(lprect), &pRcGeo);
    m_hRgn->CompareWithGeometry(pRcGeo, NULL, 0, &relation);
    return relation != D2D1_GEOMETRY_RELATION_DISJOINT;
}

void SRegion_D2D::GetRgnBox(LPRECT lprect) const
{
    D2D1_RECT_F rc = { 0 };
    HRESULT hr = m_hRgn->GetBounds(NULL, &rc);
    if (SUCCEEDED(hr))
    {
        lprect->left = (int)rc.left;
        lprect->top = (int)rc.top;
        lprect->right = (int)rc.right;
        lprect->bottom = (int)rc.bottom;
    }
    else
    {
        memset(lprect, 0, sizeof(RECT));
    }
}

BOOL SRegion_D2D::IsEmpty() const
{
    RECT rcBox;
    GetRgnBox(&rcBox);
    return (rcBox.left == rcBox.right) || (rcBox.top == rcBox.bottom);
}

void SRegion_D2D::Offset(POINT pt)
{
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    SComPtr<ID2D1TransformedGeometry> hrgn2;
    HRESULT hr = pFac->CreateTransformedGeometry(m_hRgn, D2D1::Matrix3x2F::Translation(pt.x, pt.y), &hrgn2);
    m_hRgn = hrgn2;
}

ID2D1Geometry *SRegion_D2D::GetRegion() const
{
    return m_hRgn;
}

void SRegion_D2D::Clear()
{
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    D2D1_RECT_F rc = { 0 };
    SComPtr<ID2D1RectangleGeometry> rgn;
    pFac->CreateRectangleGeometry(&rc, &rgn);
    m_hRgn = rgn;
    m_bRect = TRUE;
}

void SRegion_D2D::CombineRoundRect(LPCRECT lprect, POINT ptRadius, int nCombineMode)
{
    if (ptRadius.x == 0 || ptRadius.y == 0)
        CombineRect(lprect, nCombineMode);
    else
    {
        ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
        SComPtr<ID2D1RoundedRectangleGeometry> hrgn;
        D2D1_ROUNDED_RECT rc = { toRectF(lprect), (float)ptRadius.x, (float)ptRadius.y };
        pFac->CreateRoundedRectangleGeometry(rc, &hrgn);
        CombineGeometry(hrgn, nCombineMode);
        m_bRect = FALSE;
    }
}

void SRegion_D2D::CombineEllipse(LPCRECT lprect, int nCombineMode)
{
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    SComPtr<ID2D1EllipseGeometry> hrgn;
    D2D1_ELLIPSE ellipse;
    ellipse.point.x = (lprect->left + lprect->right) / 2;
    ellipse.point.y = (lprect->top + lprect->bottom) / 2;
    ellipse.radiusX = (lprect->right - lprect->left) / 2;
    ellipse.radiusY = (lprect->bottom - lprect->top) / 2;
    pFac->CreateEllipseGeometry(ellipse, &hrgn);
    CombineGeometry(hrgn, nCombineMode);
    m_bRect = FALSE;
}

BOOL SRegion_D2D::IsRectGeometry(ID2D1Geometry *geo) const
{
    D2D1_RECT_F rcBox;
    geo->GetBounds(NULL, &rcBox);
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    D2D1_RECT_F rc = { 0 };
    SComPtr<ID2D1RectangleGeometry> rgn;
    pFac->CreateRectangleGeometry(rcBox, &rgn);
    SRegion_D2D rgn2(m_pRenderFactory, (ID2D1Geometry *)rgn);
    rgn2.CombineGeometry(geo, RGN_DIFF);
    return rgn2.IsEmpty();
}

//////////////////////////////////////////////////////////////////////////
//	SRenderTarget_D2D
//////////////////////////////////////////////////////////////////////////

SRenderTarget_D2D::SRenderTarget_D2D(IRenderFactory *pRenderFactory, int nWid, int nHei)
    : m_curColor(0xFF000000) // 默认黑色
    , m_bAntiAlias(TRUE)
    , m_hWnd(NULL)
    , m_cDrawing(0)
    , m_hBmp(NULL)
    , m_cachedPenColor(CR_INVALID) // 初始化缓存
    , m_xferMode(kSrcOver_Mode)    // 默认混合模式
{
    m_pRenderFactory = pRenderFactory;

    SRenderFactory_D2D *pFactoryD2D = (SRenderFactory_D2D *)pRenderFactory;
    pFactoryD2D->CreateBitmap((IBitmapS **)&m_curBmp);
    m_curBmp->Init(nWid, nHei, NULL);

    ID2D1Factory *pD2DFac = pFactoryD2D->GetD2D1Factory();
    IWICBitmap *pBmp = m_curBmp->GetBitmap();

    // 优化: 使用硬件渲染而不是软件模式提升性能
    D2D1_RENDER_TARGET_TYPE targetType = D2D1_RENDER_TARGET_TYPE_DEFAULT;
    D2D1_PIXEL_FORMAT pixelFormat = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);

    HRESULT hr = pD2DFac->CreateWicBitmapRenderTarget(pBmp, D2D1::RenderTargetProperties(targetType, pixelFormat, 0.0, 0.0, D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE), (ID2D1RenderTarget **)&m_rt);
    m_ptOrg.x = m_ptOrg.y = 0;
    m_ptCur.x = m_ptCur.y = 0;
    m_mtx = Matrix3x2F::Identity();
    SetAntiAlias(m_bAntiAlias);

    CreatePen(PS_SOLID, SColor(0, 0, 0).toCOLORREF(), 1, &m_defPen);

    CreateSolidColorBrush(SColor(0, 0, 0).toCOLORREF(), &m_defBrush);

    m_defFont = pRenderFactory->GetDefFont();

    SelectObject(m_defBrush, NULL);
    SelectObject(m_defPen, NULL);
    SelectObject(m_defFont, NULL);

    m_canvsSize.cx = nWid;
    m_canvsSize.cy = nHei;
    m_clipStack.Attach(new SClipStack(m_pRenderFactory, nWid, nHei));
}

SRenderTarget_D2D::SRenderTarget_D2D(IRenderFactory *pRenderFactory, HWND hWnd)
    : m_pRenderFactory(pRenderFactory)
    , m_hWnd(hWnd)
    , m_bAntiAlias(TRUE)
    , m_curColor(0xFF000000) // 默认黑色
    , m_cDrawing(0)
    , m_hBmp(NULL)
    , m_cachedPenColor(CR_INVALID) // 初始化缓存
    , m_xferMode(kSrcOver_Mode)    // 默认混合模式
{
    SRenderFactory_D2D *pFactoryD2D = (SRenderFactory_D2D *)pRenderFactory;
    ID2D1Factory *pD2DFac = pFactoryD2D->GetD2D1Factory();

    CRect rc;
    GetClientRect(m_hWnd, &rc);
    D2D1_SIZE_U size = D2D1::SizeU(static_cast<UINT32>(rc.Width()), static_cast<UINT32>(rc.Height()));
    D2D1_PIXEL_FORMAT pixelFormat = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);

    ID2D1HwndRenderTarget *rt = NULL;
    HRESULT hr = pD2DFac->CreateHwndRenderTarget(D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_HARDWARE, pixelFormat, 0.0, 0.0, D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE), D2D1::HwndRenderTargetProperties(m_hWnd, size, D2D1_PRESENT_OPTIONS_RETAIN_CONTENTS), &rt);
    if (SUCCEEDED(hr))
    {
        rt->SetDpi(96, 96);
        m_rt = rt;
        rt->Release();
    }
    SetAntiAlias(m_bAntiAlias);

    m_ptOrg.x = m_ptOrg.y = 0;
    m_mtx = Matrix3x2F::Identity();

    CreatePen(PS_SOLID, SColor(0, 0, 0).toCOLORREF(), 1, &m_defPen);

    CreateSolidColorBrush(SColor(0, 0, 0).toCOLORREF(), &m_defBrush);

    LOGFONT lf = { 0 };
    lf.lfHeight = 20;
    _tcscpy(lf.lfFaceName, _T("宋体"));
    pRenderFactory->CreateFont(&m_defFont, &lf);

    SelectObject(m_defBrush, NULL);
    SelectObject(m_defPen, NULL);
    SelectObject(m_defFont, NULL);

    m_canvsSize = rc.Size();
    m_clipStack.Attach(new SClipStack(m_pRenderFactory, rc.right, rc.bottom));
}

SRenderTarget_D2D::~SRenderTarget_D2D()
{
}

HRESULT SRenderTarget_D2D::CreatePen(int iStyle, COLORREF cr, int cWidth, IPenS **ppPen)
{
    *ppPen = new SPen_D2D(m_pRenderFactory, iStyle, cr, cWidth);
    return S_OK;
}

HRESULT SRenderTarget_D2D::CreateSolidColorBrush(COLORREF cr, IBrushS **ppBrush)
{
    *ppBrush = SBrush_D2D::CreateSolidBrush(m_pRenderFactory, cr);
    return S_OK;
}

HRESULT SRenderTarget_D2D::CreateBitmapBrush(IBitmapS *pBmp, TileMode xtm, TileMode ytm, IBrushS **ppBrush)
{
    SBitmap_D2D *pBmp2 = (SBitmap_D2D *)pBmp;
    *ppBrush = SBrush_D2D::CreateBitmapBrush(m_pRenderFactory, pBmp2->GetBitmap());
    return S_OK;
}

HRESULT SRenderTarget_D2D::CreateGradientBrush(THIS_ const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha, TileMode tileMode, IBrushS **ppBrush)
{
    *ppBrush = SBrush_D2D::CreateGradientBrush(m_pRenderFactory, pGradients, nCount, info, byAlpha, tileMode);
    return S_OK;
}

HRESULT SRenderTarget_D2D::Resize(SIZE sz)
{
    if (IsOffscreen())
    {
        SASSERT(m_cDrawing == 0);
        m_rt = NULL;
        m_curBmp = NULL;

        m_pRenderFactory->CreateBitmap((IBitmapS **)&m_curBmp);
        m_curBmp->Init(sz.cx, sz.cy, NULL);

        ID2D1Factory *pD2DFac = toD2DFac(m_pRenderFactory);
        IWICBitmap *pBmp = m_curBmp->GetBitmap();

        // 优化: 使用默认渲染模式而不是软件
        D2D1_RENDER_TARGET_TYPE targetType = D2D1_RENDER_TARGET_TYPE_DEFAULT;
        D2D1_PIXEL_FORMAT pixelFormat = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);

        HRESULT hr = pD2DFac->CreateWicBitmapRenderTarget(pBmp, D2D1::RenderTargetProperties(targetType, pixelFormat, 0.0, 0.0, D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE), (ID2D1RenderTarget **)&m_rt);
    }
    else
    {
        D2D1_SIZE_U size;
        size.width = sz.cx;
        size.height = sz.cy;

        ID2D1Factory *pD2DFac = toD2DFac(m_pRenderFactory);

        ID2D1HwndRenderTarget *rt = NULL;
        D2D1_PIXEL_FORMAT pixelFormat = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
        HRESULT hr = pD2DFac->CreateHwndRenderTarget(D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_HARDWARE, pixelFormat, 0.0, 0.0, D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE), D2D1::HwndRenderTargetProperties(m_hWnd, size, D2D1_PRESENT_OPTIONS_RETAIN_CONTENTS), &rt);
        if (SUCCEEDED(hr))
        {
            m_rt = rt;
            rt->SetDpi(96, 96);
            rt->Release();
        }
    }
    SASSERT(m_rt);
    SetAntiAlias(m_bAntiAlias);

    m_ptOrg = CPoint(0, 0);
    m_mtx = Matrix3x2F::Identity();
    m_canvsSize = sz;
    m_clipStack.Attach(new SClipStack(m_pRenderFactory, sz.cx, sz.cy));
    return S_OK;
}

HRESULT SRenderTarget_D2D::PushClipRect(LPCRECT pRect, UINT mode /*=RGN_AND*/)
{
    if (mode == RGN_AND || mode == RGN_COPY)
    {
        m_rt->PushAxisAlignedClip(toRectF(pRect), D2D1_ANTIALIAS_MODE_ALIASED);
        CRect rc(pRect);
        rc.OffsetRect(m_ptOrg);
        m_clipStack->PushClipRect(&rc, mode);
        return S_OK;
    }
    else if (mode == RGN_DIFF)
    {
        SAutoRefPtr<IRegionS> rgn;
        this->CreateRegion(&rgn);
        rgn->CombineRect(CRect(0, 0, m_canvsSize.cx, m_canvsSize.cy), RGN_COPY);
        rgn->CombineRect(pRect, RGN_DIFF);
        return PushClipRegion(rgn, RGN_AND);
    }
    return E_INVALIDARG;
}

HRESULT SRenderTarget_D2D::PopClip()
{
    if (m_clipStack->GetLayerCount() < 2)
        return E_UNEXPECTED;
    bool bLayer = m_clipStack->PopClip();
    if (bLayer)
    {
        m_rt->PopLayer();
    }
    else
    {
        m_rt->PopAxisAlignedClip();
    }
    return S_OK;
}

HRESULT SRenderTarget_D2D::ExcludeClipRect(LPCRECT pRect)
{
    return PushClipRect(pRect, RGN_DIFF);
}

HRESULT SRenderTarget_D2D::SaveClip(int *pnState)
{
    m_saveState = m_clipStack->GetLayerCount();
    if (pnState)
        *pnState = m_saveState;
    return S_OK;
}

HRESULT SRenderTarget_D2D::RestoreClip(int nState /*=-1*/)
{
    if (nState == -1)
        nState = m_saveState;
    while (m_clipStack->GetLayerCount() > nState)
    {
        bool bLayer = m_clipStack->PopClip();
        if (bLayer)
        {
            m_rt->PopLayer();
        }
        else
        {
            m_rt->PopAxisAlignedClip();
        }
    }
    return S_OK;
}

HRESULT SRenderTarget_D2D::PushClipRegion(IRegionS *pRegion, UINT mode /*=RGN_AND*/)
{
    if (mode != RGN_AND && mode != RGN_COPY)
        return E_INVALIDARG;
    SRegion_D2D *pRegionD2D = (SRegion_D2D *)(IRegionS *)(pRegion);
    SASSERT(pRegionD2D);
    if (pRegionD2D->IsRect())
    {
        CRect rcBox;
        pRegionD2D->GetRgnBox(&rcBox);
        return PushClipRect(&rcBox, mode);
    }

    SComPtr<ID2D1Layer> pLayer;
    m_rt->CreateLayer(&pLayer);
    ID2D1Geometry *pPath = ((SRegion_D2D *)(IRegionS *)pRegion)->GetRegion();
    m_rt->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), pPath, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE), pLayer);

    m_clipStack->PushClipRegion(pRegion, RGN_AND);
    return S_OK;
}

HRESULT SRenderTarget_D2D::GetClipRegion(IRegionS **ppRegion)
{
    SRegion_D2D *pRgn = new SRegion_D2D(m_pRenderFactory);
    SAutoRefPtr<IRegionS> rgn = m_clipStack->GetRegion();
    pRgn->CombineRgn(rgn, RGN_COPY);
    pRgn->Offset(-CPoint(m_ptOrg));
    *ppRegion = pRgn;
    return S_OK;
}

HRESULT SRenderTarget_D2D::GetClipBox(LPRECT prc)
{
    SAutoRefPtr<IRegionS> rgn = m_clipStack->GetRegion();
    rgn->GetRgnBox(prc);
    ::OffsetRect(prc, -m_ptOrg.x, -m_ptOrg.y);
    return S_OK;
}

HRESULT SRenderTarget_D2D::BitBlt(LPCRECT pRcDest, IRenderTarget *pRTSour, int xSrc, int ySrc, DWORD dwRop /*=SRCCOPY*/)
{
    if (!pRTSour->IsOffscreen())
        return E_INVALIDARG;

    SRenderTarget_D2D *pRTGdiSrc = (SRenderTarget_D2D *)pRTSour;
    bool bDrawing = pRTGdiSrc->m_cDrawing > 0;
    if (bDrawing)
        pRTGdiSrc->m_rt->EndDraw();
    SBitmap_D2D *pSrc = pRTGdiSrc->m_curBmp;
    CRect rcDst(pRcDest);
    CRect rcSrc(xSrc, ySrc, xSrc + rcDst.Width(), ySrc + rcDst.Height());
    rcSrc.OffsetRect(pRTGdiSrc->m_ptOrg);
    D2D1_RECT_F rcSrcF = toRectF(&rcSrc);
    ApplyXfermodeForBitmap(pSrc->toD2D1Bitmap(m_rt), toRectF(pRcDest), 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, &rcSrcF);
    if (bDrawing)
        pRTGdiSrc->m_rt->BeginDraw();
    return S_OK;
}

HRESULT SRenderTarget_D2D::DrawTextA(LPCSTR pszText, int cchLen, LPRECT pRc, UINT uFormat)
{
    if (!pszText)
        return E_INVALIDARG;
    if (cchLen < 0)
        cchLen = (int)strlen(pszText);
    // A 版输入为本机 ANSI 代码页（CP_ACP）字节串，DirectWrite 只接受 UTF-16。
    const SStringW wstr = S_CA2W(SStringA(pszText, cchLen), CP_ACP);
    return DrawTextW(wstr, wstr.GetLength(), pRc, uFormat);
}

HRESULT SRenderTarget_D2D::DrawTextW(LPCWSTR pszText, int cchLen, LPRECT pRc, UINT uFormat)
{
    if (!pszText)
        return E_INVALIDARG;
    if (cchLen < 0)
        cchLen = (int)wcslen(pszText);
    SStringW wstr(pszText, cchLen);
    ID2D1Factory *pFac = toD2DFac(m_pRenderFactory);
    IDWriteFactory *pWriteFac = toD2DWriteFac(m_pRenderFactory);
    SFont_D2D *pFont = m_curFont;
    const LOGFONT *lf = pFont->LogFont();
    IDWriteTextFormat *txtFormat = pFont->GetFont();
    if (uFormat & DT_SINGLELINE)
        txtFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    else
        txtFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);

    if (uFormat & DT_CENTER)
        txtFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    else if (uFormat & DT_RIGHT)
        txtFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
    else
        txtFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

    if (uFormat & DT_VCENTER)
        txtFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    else if (uFormat & DT_BOTTOM)
        txtFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);
    else
        txtFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

    SComPtr<IDWriteInlineObject> signObj;
    if (uFormat & (DT_END_ELLIPSIS | DT_PATH_ELLIPSIS | DT_WORD_ELLIPSIS))
    {
        DWRITE_TRIMMING trimming;
        trimming.granularity = (uFormat & DT_WORD_ELLIPSIS) ? DWRITE_TRIMMING_GRANULARITY_WORD : DWRITE_TRIMMING_GRANULARITY_CHARACTER;
        trimming.delimiter = 0;
        trimming.delimiterCount = 0;
        pWriteFac->CreateEllipsisTrimmingSign(txtFormat, (IDWriteInlineObject **)&signObj);
        txtFormat->SetTrimming(&trimming, signObj);
    }
    // 处理&字符，解析为下划线
    SStringW processedText;
    std::vector<DWRITE_TEXT_RANGE> underlineRanges;
    if (uFormat & DT_NOPREFIX)
    {
        processedText = wstr;
    }
    else
    {
        int processedLen = 0;
        int wstrLen = wstr.GetLength();
        const LPCWSTR wstrPtr = wstr.c_str();
        for (int i = 0; i < wstrLen;)
        {
            // 获取当前字符的长度
            wchar_t *pCurrentEnd = wchar_traits::CharNext((wchar_t *)wstrPtr + i);
            int currentLen = pCurrentEnd - (wstrPtr + i);

            if (currentLen == 1 && wstrPtr[i] == L'&')
            {
                // 处理&符号
                if (i + 1 < wstrLen)
                {
                    // 获取&后面的字符的长度
                    wchar_t *pNextEnd = wchar_traits::CharNext(pCurrentEnd);
                    int nextLen = pNextEnd - pCurrentEnd;

                    // 确保&后面的字符在字符串范围内
                    if (i + 1 + nextLen <= wstrLen)
                    {
                        // 将&后面的字符添加到处理后的字符串
                        processedText += SStringW(pCurrentEnd, nextLen);
                        if ((*pCurrentEnd) != L'&')
                        {
                            // 为该字符添加下划线范围
                            DWRITE_TEXT_RANGE range;
                            range.startPosition = processedLen;
                            range.length = nextLen;
                            underlineRanges.push_back(range);
                        }

                        processedLen += nextLen;
                        i += 1 + nextLen; // 跳过&和后面的字符
                    }
                    else
                    {
                        // &后面的字符超出范围，只添加&符号
                        processedText += L'&';
                        processedLen++;
                        i++;
                    }
                }
                else
                {
                    // &是字符串的最后一个字符，直接添加
                    processedText += L'&';
                    processedLen++;
                    i++;
                }
            }
            else
            {
                if(!(uFormat & DT_SINGLELINE) || (wstrPtr[i] != L'\n' && wstrPtr[i] != L'\r')){
                    // 正常字符，直接添加
                    processedText += SStringW(wstrPtr + i, currentLen);
                    processedLen += currentLen;
                }
                i += currentLen;
            }
        }
    }
    SComPtr<IDWriteTextLayout> layout;
    int finalLen = processedText.GetLength();
    pWriteFac->CreateTextLayout(processedText, finalLen, txtFormat, RectWidth(pRc), RectHeight(pRc), &layout);
    if (uFormat & DT_CALCRECT)
    {
        DWRITE_TEXT_METRICS metrics;
        layout->GetMetrics(&metrics);
        pRc->right = pRc->left + (int)ceil(metrics.widthIncludingTrailingWhitespace);
        pRc->bottom = pRc->top + (int)ceil(metrics.height);
    }
    else if (finalLen > 0)
    {
        DWRITE_TEXT_RANGE range;
        range.startPosition = 0;
        range.length = finalLen;
        layout->SetStrikethrough(lf->lfStrikeOut, range);
        layout->SetUnderline(lf->lfUnderline, range);

        // 设置&字符解析出的下划线
        for (size_t i = 0; i < underlineRanges.size(); i++)
        {
            layout->SetUnderline(TRUE, underlineRanges[i]);
        }

        SBrush_D2D *pBr = SBrush_D2D::CreateSolidBrush(m_pRenderFactory, m_curColor.toCOLORREF());
        D2D1_POINT_2F pt = { (float)pRc->left, (float)pRc->top };
        m_rt->PushAxisAlignedClip(toRectF(pRc), D2D1_ANTIALIAS_MODE_ALIASED);
        m_rt->DrawTextLayout(pt, layout, pBr->toBrush(m_rt, NULL));
        m_rt->PopAxisAlignedClip();
        pBr->Release();
    }
    if (signObj)
    {
        DWRITE_TRIMMING trimming;
        trimming.granularity = DWRITE_TRIMMING_GRANULARITY_NONE;
        trimming.delimiter = 0;
        trimming.delimiterCount = 0;
        txtFormat->SetTrimming(&trimming, NULL);
    }

    return S_OK;
}

// DirectWrite 的 cluster 长度与 pszText 下标都以 UTF-16 码元计；统计其中
// Unicode 字符数（代理对按 1 个字符算）。
static int D2DCountChars(const WCHAR *pszText, int start, int units)
{
    int count = 0;
    for (int i = 0; i < units;)
    {
        const unsigned int ch = (unsigned int)(unsigned short)pszText[start + i];
        if (ch >= 0xD800 && ch <= 0xDBFF && i + 1 < units)
        {
            const unsigned int low = (unsigned int)(unsigned short)pszText[start + i + 1];
            if (low >= 0xDC00 && low <= 0xDFFF)
                ++i;
        }
        ++i;
        ++count;
    }
    return count;
}

HRESULT SRenderTarget_D2D::MeasureTextA(LPCSTR pszText, int cchLen, SIZE *psz)
{
    return MeasureTextExA(pszText, cchLen, NULL, psz, NULL);
}

HRESULT SRenderTarget_D2D::MeasureTextW(LPCWSTR pszText, int cchLen, SIZE *psz)
{
    return MeasureTextExW(pszText, cchLen, NULL, psz, NULL);
}

HRESULT SRenderTarget_D2D::MeasureTextExA(LPCSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount)
{
    if (!pszText)
        return E_INVALIDARG;
    if (cchLen < 0)
        cchLen = (int)strlen(pszText);
    // A 版输入是本机 ANSI 代码页（CP_ACP）字节串；DirectWrite 只接受 UTF-16，
    // 转成宽串后复用 W 版，pDx/pCharCount 仍按 Unicode 字符输出。
    const SStringW strW = S_CA2W(SStringA(pszText, cchLen), CP_ACP);
    return MeasureTextExW(strW, strW.GetLength(), pDx, psz, pCharCount);
}

HRESULT SRenderTarget_D2D::MeasureTextExW(LPCWSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount)
{
    if (!pszText)
        return E_INVALIDARG;
    if (pCharCount)
        *pCharCount = 0;
    if (cchLen < 0)
        cchLen = (int)wcslen(pszText);

    SRenderFactory_D2D *pFactoryD2D = (SRenderFactory_D2D *)(IRenderFactory *)m_pRenderFactory;
    IDWriteFactory *pWriteFac = pFactoryD2D ? pFactoryD2D->GetDWriteFactory() : NULL;
    SFont_D2D *pFontD2D = (SFont_D2D *)m_curFont;
    IDWriteTextFormat *txtFormat = pFontD2D ? pFontD2D->GetFont() : NULL;
    if (!pWriteFac || !txtFormat)
        return E_FAIL;

    const WCHAR *pszW = pszText;
    const int nWide = cchLen;

    // 只测量原始数据：不经过 DrawText（DT_CALCRECT 会剥离 '&' 助记符并处理
    // '\n'/'\r'，破坏测量语义）。MeasureText 与 MeasureTextEx 共用同一 layout。
    SComPtr<IDWriteTextLayout> layout;
    HRESULT hr = pWriteFac->CreateTextLayout(pszW, (UINT32)nWide,
        txtFormat, 10000000.0f, 10000000.0f, &layout);
    if (FAILED(hr) || !layout)
        return E_FAIL;

    DWRITE_TEXT_METRICS metrics;
    if (FAILED(layout->GetMetrics(&metrics)))
        return E_FAIL;
    const int totalWidth = (int)ceil(metrics.widthIncludingTrailingWhitespace);
    if (psz)
    {
        psz->cx = totalWidth;
        psz->cy = (int)ceil(metrics.height);
    }
    if (!pDx)
    {
        if (pCharCount && nWide > 0)
            *pCharCount = D2DCountChars(pszW, 0, nWide);
        return S_OK;
    }
    if (nWide <= 0)
        return S_OK;

    UINT32 cClusters = 0;
    layout->GetClusterMetrics(NULL, 0, &cClusters);
    if (cClusters == 0)
        return E_FAIL;

    std::vector<DWRITE_CLUSTER_METRICS> clusters(cClusters);
    UINT32 cActual = 0;
    hr = layout->GetClusterMetrics(&clusters[0], cClusters, &cActual);
    if (FAILED(hr) || cActual == 0)
        return E_FAIL;

    // DirectWrite 的 cluster 宽度已含 shaping/kerning。按 cluster 内的 Unicode
    // 字符数分摊（代理对算一个字符），直接得到每个字符的累计结束位置。
    // 累计位置保留浮点，再按与总宽相同的 ceil 取整：若按 (int) 截断，首字符的
    // 累计位置会小于单独测量该字符的 ceil 结果（如 5 vs 6），与 GDI/Skia 口径
    // 不一致，也会让光标在首字符后偏左 1px。
    std::vector<double> cumWidths;
    cumWidths.reserve((size_t)nWide);
    double acc = 0.0;
    int textPos = 0;
    for (UINT32 c = 0; c < cActual && textPos < nWide; ++c)
    {
        int units = (int)clusters[c].length;
        if (units <= 0)
            continue;
        if (textPos + units > nWide)
            units = nWide - textPos;
        const int nChars = D2DCountChars(pszW, textPos, units);
        textPos += units;
        if (nChars <= 0)
            continue;
        const double step = clusters[c].width / nChars;
        for (int k = 0; k < nChars; ++k)
        {
            acc += step;
            cumWidths.push_back(acc);
        }
    }
    // 控制字符等可能不产生 cluster，尾部字符按当前累计宽度补齐。
    if (textPos < nWide)
    {
        const int nTail = D2DCountChars(pszW, textPos, nWide - textPos);
        for (int k = 0; k < nTail; ++k)
            cumWidths.push_back(acc);
    }
    const int nOut = (int)cumWidths.size();
    if (pCharCount)
        *pCharCount = nOut;
    if (nOut <= 0)
        return E_FAIL;

    // 与 layout 报告的总宽对齐，避免 cluster 累加的浮点误差导致光标/选区错位
    double scale = 1.0;
    if (acc > 0.0 && totalWidth > 0)
        scale = (double)totalWidth / acc;
    for (int i = 0; i < nOut; ++i)
    {
        int px = (int)ceil(cumWidths[i] * scale);
        if (px > totalWidth)
            px = totalWidth;
        pDx[i] = px;
    }
    pDx[nOut - 1] = totalWidth;
    return S_OK;
}

HRESULT SRenderTarget_D2D::GetFontMetrics(TEXTMETRIC *ptm)
{
    memset(ptm, 0, sizeof(TEXTMETRIC));
    if (!m_curFont)
        return E_FAIL;
    HDC hdc = ::GetDC(0);
    if (hdc)
    {
        const LOGFONT *plf = m_curFont->LogFont();
        HFONT hFont = ::CreateFontIndirect(plf);
        HGDIOBJ hOldFont = ::SelectObject(hdc, hFont);
        ::GetTextMetrics(hdc, ptm);
        ::SelectObject(hdc, hOldFont);
        ::DeleteObject(hFont);
    }
    ::ReleaseDC(0, hdc);
    return S_OK;
}

HRESULT SRenderTarget_D2D::DrawRectangle(LPCRECT pRect)
{
    if (!m_curPen)
        return E_INVALIDARG;
    {
        SPen_D2D *pen = (SPen_D2D *)(IPenS *)m_curPen;
        SComPtr<ID2D1Brush> br = pen->GetColorBrush(m_rt);
        m_rt->DrawRectangle(toRectF(pRect, TRUE), br, m_curPen->GetWidth(), pen->GetStrokeStyle());
    }
    return S_OK;
}

HRESULT SRenderTarget_D2D::FillRectangle(LPCRECT pRect)
{
    SComPtr<ID2D1Brush> br = m_curBrush->toBrush(m_rt, pRect);
    D2D1_RECT_F rcF = toRectF(pRect, TRUE);

    // 对于默认的SrcOver模式，直接填充
    if (m_xferMode == kSrcOver_Mode)
    {
        m_rt->FillRectangle(rcF, br);
        return S_OK;
    }

    // 创建矩形几何图形并应用混合模式
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    SComPtr<ID2D1RectangleGeometry> rectGeo;
    fac->CreateRectangleGeometry(rcF, &rectGeo);
    if (rectGeo)
    {
        ApplyXfermodeForGeometry(rectGeo, br);
    }
    else
    {
        // 如果创建几何图形失败，回退到普通填充
        m_rt->FillRectangle(rcF, br);
    }
    return S_OK;
}

HRESULT SRenderTarget_D2D::DrawRoundRect(LPCRECT pRect, POINT pt)
{
    SPen_D2D *pen = (SPen_D2D *)(IPenS *)m_curPen;
    SComPtr<ID2D1Brush> br = pen->GetColorBrush(m_rt);
    D2D1_ROUNDED_RECT rcRound = { toRectF(pRect, TRUE), (float)pt.x, (float)pt.y };
    m_rt->DrawRoundedRectangle(rcRound, br, m_curPen->GetWidth(), pen->GetStrokeStyle());
    return S_OK;
}

HRESULT SRenderTarget_D2D::FillRoundRect(LPCRECT pRect, POINT pt)
{
    SComPtr<ID2D1Brush> br = m_curBrush->toBrush(m_rt, pRect);
    D2D1_ROUNDED_RECT rcRound = { toRectF(pRect, TRUE), (float)pt.x, (float)pt.y };

    // 对于默认的SrcOver模式，直接填充
    if (m_xferMode == kSrcOver_Mode)
    {
        m_rt->FillRoundedRectangle(rcRound, br);
        return S_OK;
    }

    // 创建圆角矩形几何图形并应用混合模式
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    SComPtr<ID2D1RoundedRectangleGeometry> roundRectGeo;
    fac->CreateRoundedRectangleGeometry(rcRound, &roundRectGeo);
    if (roundRectGeo)
    {
        ApplyXfermodeForGeometry(roundRectGeo, br);
    }
    else
    {
        // 如果创建几何图形失败，回退到普通填充
        m_rt->FillRoundedRectangle(rcRound, br);
    }
    return S_OK;
}

HRESULT SRenderTarget_D2D::FillSolidRoundRect(LPCRECT pRect, POINT pt, COLORREF cr)
{
    SBrush_D2D *pBr = SBrush_D2D::CreateSolidBrush(m_pRenderFactory, cr);
    D2D1_ROUNDED_RECT rcRound = { toRectF(pRect, TRUE), (float)pt.x, (float)pt.y };
    SComPtr<ID2D1Brush> br = pBr->toBrush(m_rt, pRect);

    // 对于默认的SrcOver模式，直接填充
    if (m_xferMode == kSrcOver_Mode)
    {
        m_rt->FillRoundedRectangle(rcRound, br);
        pBr->Release();
        return S_OK;
    }

    // 创建圆角矩形几何图形并应用混合模式
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    SComPtr<ID2D1RoundedRectangleGeometry> roundRectGeo;
    fac->CreateRoundedRectangleGeometry(rcRound, &roundRectGeo);
    if (roundRectGeo)
    {
        ApplyXfermodeForGeometry(roundRectGeo, br);
    }
    else
    {
        // 如果创建几何图形失败，回退到普通填充
        m_rt->FillRoundedRectangle(rcRound, br);
    }

    pBr->Release();
    return S_OK;
}

HRESULT SRenderTarget_D2D::DrawLines(LPPOINT pts, size_t nCount)
{
    SComPtr<ID2D1PathGeometry> path;
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    fac->CreatePathGeometry(&path);
    SComPtr<ID2D1GeometrySink> sink;
    path->Open(&sink);
    sink->BeginFigure(Point2F(pts[0].x, pts[0].y), D2D1_FIGURE_BEGIN_HOLLOW);
    for (int i = 1; i < nCount; i++)
    {
        sink->AddLine(Point2F(pts[i].x, pts[i].y));
    }
    sink->EndFigure(D2D1_FIGURE_END_OPEN);
    sink->Close();

    SPen_D2D *pen = (SPen_D2D *)(IPenS *)m_curPen;
    SComPtr<ID2D1Brush> br = pen->GetColorBrush(m_rt);
    m_rt->DrawGeometry(path, br, pen->GetWidth(), pen->GetStrokeStyle());
    return S_OK;
}

HRESULT SRenderTarget_D2D::DrawPolygon(LPPOINT pts, size_t nCount)
{
    if (!pts || nCount < 3)
        return E_INVALIDARG;

    SComPtr<ID2D1PathGeometry> path;
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    fac->CreatePathGeometry(&path);
    SComPtr<ID2D1GeometrySink> sink;
    path->Open(&sink);
    sink->BeginFigure(Point2F(pts[0].x, pts[0].y), D2D1_FIGURE_BEGIN_HOLLOW);
    for (size_t i = 1; i < nCount; i++)
    {
        sink->AddLine(Point2F(pts[i].x, pts[i].y));
    }
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    sink->Close();

    SPen_D2D *pen = (SPen_D2D *)(IPenS *)m_curPen;
    SComPtr<ID2D1Brush> br = pen->GetColorBrush(m_rt);
    m_rt->DrawGeometry(path, br, pen->GetWidth(), pen->GetStrokeStyle());
    return S_OK;
}

HRESULT SRenderTarget_D2D::FillPolygon(LPPOINT pts, size_t nCount)
{
    if (!pts || nCount < 3)
        return E_INVALIDARG;

    SComPtr<ID2D1PathGeometry> path;
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    fac->CreatePathGeometry(&path);
    SComPtr<ID2D1GeometrySink> sink;
    path->Open(&sink);
    sink->BeginFigure(Point2F(pts[0].x, pts[0].y), D2D1_FIGURE_BEGIN_FILLED);
    for (size_t i = 1; i < nCount; i++)
    {
        sink->AddLine(Point2F(pts[i].x, pts[i].y));
    }
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    sink->Close();

    D2D1_RECT_F rcBox;
    path->GetBounds(NULL, &rcBox);
    RECT rcBox2;
    rcBox2.left = rcBox.left;
    rcBox2.top = rcBox.top;
    rcBox2.right = rcBox.right;
    rcBox2.bottom = rcBox.bottom;
    SComPtr<ID2D1Brush> br = m_curBrush->toBrush(m_rt, &rcBox2);

    // 应用混合模式
    ApplyXfermodeForGeometry(path, br);
    return S_OK;
}

HRESULT SRenderTarget_D2D::MoveToEx(POINT pt, LPPOINT lpPointRet)
{
    if (lpPointRet)
        *lpPointRet = m_ptCur;
    m_ptCur = pt;
    return S_OK;
}
HRESULT SRenderTarget_D2D::LineTo(POINT pt)
{
    if (!m_curPen)
        return E_INVALIDARG;
    POINT pts[2] = { m_ptCur, pt };
    HRESULT hr = DrawLines(pts, 2);
    if (SUCCEEDED(hr))
        m_ptCur = pt;
    return hr;
}

HRESULT SRenderTarget_D2D::GetCurrentPositionEx(LPPOINT lpPoint)
{
    if (!lpPoint)
        return E_INVALIDARG;
    *lpPoint = m_ptCur;
    return S_OK;
}

HRESULT SRenderTarget_D2D::TextOutA(int x, int y, LPCSTR lpszString, int nCount)
{
    if (!lpszString)
        return E_INVALIDARG;
    if (nCount < 0)
        nCount = (int)strlen(lpszString);
    const SStringW wstr = S_CA2W(SStringA(lpszString, nCount), CP_ACP);
    return TextOutW(x, y, wstr, wstr.GetLength());
}

HRESULT SRenderTarget_D2D::TextOutW(int x, int y, LPCWSTR lpszString, int nCount)
{
    if (!lpszString)
        return E_INVALIDARG;
    if (nCount < 0)
        nCount = (int)wcslen(lpszString);
    RECT rc = { x, y, x + 1000000, y + 1000000 };
    return DrawTextW(lpszString, nCount, &rc, DT_LEFT | DT_SINGLELINE);
}

HRESULT SRenderTarget_D2D::DrawIconEx(int xLeft, int yTop, HICON hIcon, int cxWidth, int cyWidth, UINT diFlags)
{
    IWICImagingFactory *imgFac = toD2DWicImgFac(m_pRenderFactory);
    SComPtr<IWICBitmap> bmp;
    // 获取图标信息
    ICONINFO iconInfo;
    GetIconInfo(hIcon, &iconInfo);

    HRESULT hr = imgFac->CreateBitmapFromHBITMAP(iconInfo.hbmColor, NULL, WICBitmapUsePremultipliedAlpha, &bmp);
    if (hr == S_OK)
    {
        SComPtr<ID2D1Bitmap> pBitmap;
        hr = m_rt->CreateBitmapFromWicBitmap(bmp, &pBitmap);
        if (hr == S_OK)
        {
            D2D1_RECT_F rcDest = D2D1::RectF(xLeft, yTop, xLeft + cxWidth, yTop + cyWidth);
            ApplyXfermodeForBitmap(pBitmap, rcDest, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, NULL);
        }
    }
    if (iconInfo.hbmColor)
    {
        DeleteObject(iconInfo.hbmColor);
    }
    if (iconInfo.hbmMask)
    {
        DeleteObject(iconInfo.hbmMask);
    }

    return hr;
}

HRESULT SRenderTarget_D2D::DrawBitmap(LPCRECT pRcDest, const IBitmapS *pBitmap, int xSrc, int ySrc, BYTE byAlpha /*=0xFF*/)
{
    SBitmap_D2D *pBmp = (SBitmap_D2D *)pBitmap;
    SComPtr<ID2D1Bitmap> bmp = pBmp->toD2D1Bitmap(m_rt);
    D2D1_RECT_F rcSrc = RectF(xSrc, ySrc, xSrc + RectWidth(pRcDest), ySrc + RectHeight(pRcDest));
    ApplyXfermodeForBitmap(bmp, toRectF(pRcDest), float(byAlpha) / 255.f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, &rcSrc);
    return S_OK;
}

HRESULT SRenderTarget_D2D::AlphaBlend(LPCRECT pRcDest, IRenderTarget *pRTSrc, LPCRECT pRcSrc, BYTE byAlpha)
{
    if (!pRTSrc->IsOffscreen())
        return E_INVALIDARG;
    SRenderTarget_D2D *pRTGdiSrc = (SRenderTarget_D2D *)pRTSrc;
    bool bDrawing = pRTGdiSrc->m_cDrawing > 0;
    if (bDrawing)
        pRTGdiSrc->m_rt->EndDraw();
    SBitmap_D2D *pSrc = pRTGdiSrc->m_curBmp;
    CRect rcSrc(pRcSrc);
    rcSrc.OffsetRect(pRTGdiSrc->m_ptOrg);
    D2D1_RECT_F rcSrcF = toRectF(&rcSrc);
    ApplyXfermodeForBitmap(pSrc->toD2D1Bitmap(m_rt), toRectF(pRcDest), float(byAlpha) / 255.f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, &rcSrcF);
    if (bDrawing)
        pRTGdiSrc->m_rt->BeginDraw();

    return S_OK;
}

HRESULT SRenderTarget_D2D::DrawBitmapEx(LPCRECT pRcDest, const IBitmapS *pBitmap, LPCRECT pRcSrc, UINT expendMode, BYTE byAlpha /*=0xFF*/)
{
    UINT expandModeLow = LOWORD(expendMode);
    FilterLevel quality = (FilterLevel)HIWORD(expendMode);

    if (expandModeLow == EM_NULL)
        return DrawBitmap(pRcDest, pBitmap, pRcSrc->left, pRcSrc->top, byAlpha);

    SBitmap_D2D *pBmp = (SBitmap_D2D *)pBitmap;

    BLENDFUNCTION bf = { AC_SRC_OVER, 0, byAlpha, AC_SRC_ALPHA };
    SComPtr<ID2D1Bitmap> bmp = pBmp->toD2D1Bitmap(m_rt);

    D2D1_BITMAP_INTERPOLATION_MODE mode = quality < kMedium_FilterLevel ? D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR : D2D1_BITMAP_INTERPOLATION_MODE_LINEAR;
    if (expandModeLow == EM_STRETCH)
    {
        D2D1_RECT_F rcSrcF = toRectF(pRcSrc);
        ApplyXfermodeForBitmap(bmp, toRectF(pRcDest), float(byAlpha) / 255.f, mode, &rcSrcF);
    }
    else
    { // tile mode
        PushClipRect(pRcDest, RGN_AND);

        CRect rcDest(pRcDest);
        CRect rcSrc(pRcSrc);
        CRect rcSubDest(0, 0, rcSrc.Width(), rcSrc.Height());
        D2D1_RECT_F rcSrcF = toRectF(rcSrc);
        for (int y = rcDest.top; y < rcDest.bottom; y += rcSrc.Height())
        {
            rcSubDest.OffsetRect(rcDest.left, y);
            for (int x = rcDest.left; x < rcDest.right; x += rcSrc.Width())
            {
                ApplyXfermodeForBitmap(bmp, toRectF(rcSubDest), float(byAlpha) / 255.f, mode, &rcSrcF);
                rcSubDest.OffsetRect(rcSrc.Width(), 0);
            }
        }
        PopClip();
    }
    return S_OK;
}

HRESULT SRenderTarget_D2D::DrawBitmap9Patch(LPCRECT pRcDest, const IBitmapS *pBitmap, LPCRECT pRcSrc, LPCRECT pRcSourMargin, UINT expendMode, BYTE byAlpha /*=0xFF*/)
{
    int xDest[4] = { pRcDest->left, pRcDest->left + pRcSourMargin->left, pRcDest->right - pRcSourMargin->right, pRcDest->right };
    int xSrc[4] = { pRcSrc->left, pRcSrc->left + pRcSourMargin->left, pRcSrc->right - pRcSourMargin->right, pRcSrc->right };
    int yDest[4] = { pRcDest->top, pRcDest->top + pRcSourMargin->top, pRcDest->bottom - pRcSourMargin->bottom, pRcDest->bottom };
    int ySrc[4] = { pRcSrc->top, pRcSrc->top + pRcSourMargin->top, pRcSrc->bottom - pRcSourMargin->bottom, pRcSrc->bottom };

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
    D2D1_ANTIALIAS_MODE oldAntiAliasMode = m_rt->GetAntialiasMode();
    m_rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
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
    m_rt->SetAntialiasMode(oldAntiAliasMode);
    return S_OK;
}

IRenderObj *SRenderTarget_D2D::GetCurrentObject(OBJTYPE uType)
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

HRESULT SRenderTarget_D2D::SelectDefaultObject(OBJTYPE objType, IRenderObj **ppOldObj)
{
    IRenderObj *pDefObj = NULL;
    switch (objType)
    {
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

HRESULT SRenderTarget_D2D::SelectObject(IRenderObj *pObj, IRenderObj **ppOldObj /*= NULL*/)
{
    HRESULT hr = S_OK;
    SAutoRefPtr<IRenderObj> pRet;
    switch (pObj->ObjectType())
    {
    case OT_BITMAP:
        if (IsOffscreen())
        {
            ID2D1Factory *pD2DFac = toD2DFac(m_pRenderFactory);
            // 优化: 使用新位图的数据而不是旧位图
            IWICBitmap *pBmp = ((SBitmap_D2D *)pObj)->GetBitmap();

            pRet = m_curBmp;
            m_curBmp = (SBitmap_D2D *)pObj;
            m_rt = NULL;

            // 优化: 也改成默认渲染模式以获得更好的硬件加速
            D2D1_RENDER_TARGET_TYPE targetType = D2D1_RENDER_TARGET_TYPE_DEFAULT;
            D2D1_PIXEL_FORMAT pixelFormat = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
            pD2DFac->CreateWicBitmapRenderTarget(pBmp, D2D1::RenderTargetProperties(targetType, pixelFormat, 0.0, 0.0, D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE), (ID2D1RenderTarget **)&m_rt);
        }
        else
        {
            SASSERT(FALSE);
            hr = E_INVALIDARG;
        }
        break;
    case OT_PEN:
        pRet = m_curPen;
        m_curPen = (SPen_D2D *)pObj;
        break;
    case OT_BRUSH:
        pRet = m_curBrush;
        m_curBrush = (SBrush_D2D *)pObj;
        break;
    case OT_FONT:
        pRet = m_curFont;
        m_curFont = (SFont_D2D *)pObj;
        break;
    }
    if (pRet && ppOldObj)
    { // 由调用者调用Release释放该RenderObj
        pRet->AddRef();
        *ppOldObj = pRet;
    }
    return hr;
}

HRESULT SRenderTarget_D2D::OffsetViewportOrg(int xOff, int yOff, LPPOINT lpPoint)
{
    if (lpPoint)
    {
        *lpPoint = m_ptOrg;
    }
    POINT ptOrg = m_ptOrg;
    ptOrg.x += xOff;
    ptOrg.y += yOff;
    return SetViewportOrg(ptOrg);
}

HRESULT SRenderTarget_D2D::GetViewportOrg(LPPOINT lpPoint)
{
    if (lpPoint)
    {
        *lpPoint = m_ptOrg;
    }
    return S_OK;
}

HRESULT SRenderTarget_D2D::SetViewportOrg(POINT pt)
{
    m_ptOrg = pt;
    if (m_mtx.IsIdentity())
    {
        m_rt->SetTransform(Matrix3x2F::Translation(pt.x, pt.y));
    }
    else
    {
        Matrix3x2F mtx = Matrix3x2F::Translation(m_ptOrg.x, m_ptOrg.y) * Matrix3x2F::Translation(-m_ptOrg.x, -m_ptOrg.y) * m_mtx * Matrix3x2F::Translation(m_ptOrg.x, m_ptOrg.y);
        m_rt->SetTransform(mtx);
    }
    return S_OK;
}

HDC SRenderTarget_D2D::GetDC(UINT uFlag)
{
    if (m_cDrawing || !IsOffscreen())
    {
        if (m_rtGdi)
        {
            SASSERT(FALSE);
        }
        m_rtGdi = m_rt;
        HDC hdc = 0;
        if (!m_cDrawing)
            m_rt->BeginDraw();
        HRESULT hr = m_rtGdi->GetDC(D2D1_DC_INITIALIZE_MODE_COPY, &hdc);
        if (hdc)
        {
            ::SetViewportOrgEx(hdc, m_ptOrg.x, m_ptOrg.y, NULL);
        }
        return hdc;
    }
    else
    {
        SAutoRefPtr<SBitmap_D2D> bmp2 = m_curBmp;
        HBITMAP bmp = bmp2->ToHBITMAP();
        HDC hdc_desk = ::GetDC(NULL);
        HDC hdc = CreateCompatibleDC(hdc_desk);
        ::ReleaseDC(NULL, hdc_desk);
        ::SelectObject(hdc, bmp);
        ::SetViewportOrgEx(hdc, m_ptOrg.x, m_ptOrg.y, NULL);
        m_hBmp = bmp;
        return hdc;
    }
}

void SRenderTarget_D2D::ReleaseDC(HDC hdc, LPCRECT pRc)
{
    // update bitmap data to m_curBmp
    if (m_cDrawing || !IsOffscreen())
    {
        if (hdc)
        {
            if (pRc)
            {
                CRect rc(pRc);
                rc.OffsetRect(m_ptOrg);
                m_rtGdi->ReleaseDC(&rc);
            }
            else
            {
                m_rtGdi->ReleaseDC(NULL);
            }
        }
        if (!m_cDrawing)
            m_rt->EndDraw();
        m_rtGdi = NULL;
    }
    else
    {
        DeleteDC(hdc);
        LPVOID pBits = m_curBmp->LockPixelBits();
        if (pBits)
        {
            BITMAP bm;
            GetObject(m_hBmp, sizeof(bm), &bm);
            memcpy(pBits, bm.bmBits, bm.bmWidth * 4 * bm.bmHeight);
            m_curBmp->UnlockPixelBits(pBits);
        }
        ::DeleteObject(m_hBmp);
        m_hBmp = NULL;
    }
}

HRESULT SRenderTarget_D2D::DrawGradientRect(LPCRECT pRect, BOOL bVert, POINT ptRoundCorner, const GradientItem *pGradients, int nCount, BYTE byAlpha)
{
    GradientInfo info;
    info.type = linear;
    info.angle = bVert ? 90.0f : 0.0f;
    return DrawGradientRectEx(pRect, ptRoundCorner, pGradients, nCount, &info, byAlpha);
}

HRESULT SRenderTarget_D2D::DrawGradientRectEx(LPCRECT pRect, POINT ptRoundCorner, const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha)
{
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    if (pRect->left == pRect->right || pRect->top == pRect->bottom)
        return S_OK;

    SComPtr<ID2D1Geometry> path;
    HRESULT hr = E_FAIL;
    if (ptRoundCorner.x != 0 || ptRoundCorner.y != 0)
    {
        D2D1_ROUNDED_RECT rect;
        rect.rect = toRectF(pRect);
        rect.radiusX = ptRoundCorner.x;
        rect.radiusY = ptRoundCorner.y;
        SComPtr<ID2D1RoundedRectangleGeometry> path2;
        hr = fac->CreateRoundedRectangleGeometry(rect, &path2);
        path = path2;
    }
    else
    {
        SComPtr<ID2D1RectangleGeometry> path2;
        D2D1_RECT_F rect = toRectF(pRect);
        hr = fac->CreateRectangleGeometry(rect, &path2);
        path = path2;
    }
    if (!path)
        return hr;
    SAutoRefPtr<SBrush_D2D> br;
    hr = CreateGradientBrush(pGradients, nCount, info, byAlpha, kClamp_TileMode, (IBrushS **)&br);
    SComPtr<ID2D1Brush> d2dBr = br->toBrush(m_rt, pRect);
    if (d2dBr)
    {
        m_rt->FillGeometry(path, d2dBr);
    }
    return hr;
}

HRESULT SRenderTarget_D2D::DrawGradientPath(THIS_ const IPathS *path, const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha, LPCRECT pRcBox)
{
    SPath_D2D *path2 = (SPath_D2D *)path;
    SAutoRefPtr<SBrush_D2D> br;
    CreateGradientBrush(pGradients, nCount, info, byAlpha, kClamp_TileMode, (IBrushS **)&br);
    CRect rcBox;
    if (pRcBox)
    {
        rcBox = *pRcBox;
    }
    else
    {
        path->getBounds(&rcBox);
    }
    SComPtr<ID2D1Brush> d2dBr = br->toBrush(m_rt, &rcBox);
    SPen_D2D *pen = (SPen_D2D *)(IPenS *)m_curPen;
    SComPtr<ID2D1Brush> penBr = pen->GetColorBrush(m_rt);
    m_rt->DrawGeometry(path2->GetPath(), penBr, pen->GetWidth(), pen->GetStrokeStyle());
    return S_OK;
}

// 通过一个内存位图来填充位置的alpha值
HRESULT SRenderTarget_D2D::FillSolidRect(LPCRECT pRect, COLORREF cr)
{
    SBrush_D2D *pBr = SBrush_D2D::CreateSolidBrush(m_pRenderFactory, cr);
    D2D1_MATRIX_3X2_F mtx;
    m_rt->GetTransform(&mtx);
    D2D1_RECT_F rcF = toRectF(pRect);
    SComPtr<ID2D1Brush> br = pBr->toBrush(m_rt, pRect);

    // 对于默认的SrcOver模式，直接填充
    if (m_xferMode == kSrcOver_Mode)
    {
        m_rt->FillRectangle(rcF, br);
        pBr->Release();
        return S_OK;
    }

    // 创建矩形几何图形并应用混合模式
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    SComPtr<ID2D1RectangleGeometry> rectGeo;
    fac->CreateRectangleGeometry(rcF, &rectGeo);
    if (rectGeo)
    {
        ApplyXfermodeForGeometry(rectGeo, br);
    }
    else
    {
        // 如果创建几何图形失败，回退到普通填充
        m_rt->FillRectangle(rcF, br);
    }

    pBr->Release();
    return S_OK;
}

HRESULT SRenderTarget_D2D::ClearRect(LPCRECT pRect, COLORREF cr)
{
    int nWid = pRect->right - pRect->left;
    int nHei = pRect->bottom - pRect->top;
    if (nWid == 0 || nHei == 0)
        return S_OK;

    m_rt->PushAxisAlignedClip(toRectF(pRect), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    D2DColor color(cr);
    m_rt->Clear(color.toD2DColor());
    m_rt->PopAxisAlignedClip();

    return S_OK;
}

HRESULT SRenderTarget_D2D::InvertRect(LPCRECT pRect)
{
    SComPtr<ID2D1GdiInteropRenderTarget> gdiRt;
    m_rt->QueryInterface(__uuidof(ID2D1GdiInteropRenderTarget), (void **)&gdiRt);
    if (!gdiRt)
        return E_FAIL;
    HDC hdc = 0;
    gdiRt->GetDC(D2D1_DC_INITIALIZE_MODE_COPY, &hdc);
    if (hdc)
    {
        ::InvertRect(hdc, pRect);
        gdiRt->ReleaseDC(pRect);
    }
    return S_OK;
}

HRESULT SRenderTarget_D2D::DrawEllipse(LPCRECT pRect)
{
    if (!m_curPen)
        return E_INVALIDARG;
    D2D1_ELLIPSE shape = { { (float)(pRect->left + pRect->right) / 2, (float)(pRect->top + pRect->bottom) / 2 }, (float)RectWidth(pRect) / 2, (float)RectHeight(pRect) / 2 };
    SPen_D2D *pen = m_curPen;
    SComPtr<ID2D1Brush> br = pen->GetColorBrush(m_rt);
    m_rt->DrawEllipse(shape, br, pen->GetWidth(), pen->GetStrokeStyle());
    return S_OK;
}

HRESULT SRenderTarget_D2D::FillEllipse(LPCRECT pRect)
{
    D2D1_ELLIPSE shape = { { (float)(pRect->left + pRect->right) / 2, (float)(pRect->top + pRect->bottom) / 2 }, (float)RectWidth(pRect) / 2, (float)RectHeight(pRect) / 2 };
    SComPtr<ID2D1Brush> br = m_curBrush->toBrush(m_rt, pRect);

    // 对于默认的SrcOver模式，直接填充
    if (m_xferMode == kSrcOver_Mode)
    {
        m_rt->FillEllipse(shape, br);
        return S_OK;
    }

    // 创建椭圆几何图形并应用混合模式
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    SComPtr<ID2D1EllipseGeometry> ellipseGeo;
    fac->CreateEllipseGeometry(shape, &ellipseGeo);
    if (ellipseGeo)
    {
        ApplyXfermodeForGeometry(ellipseGeo, br);
    }
    else
    {
        // 如果创建几何图形失败，回退到普通填充
        m_rt->FillEllipse(shape, br);
    }
    return S_OK;
}

HRESULT SRenderTarget_D2D::FillSolidEllipse(LPCRECT pRect, COLORREF cr)
{
    D2D1_ELLIPSE shape = { { (float)(pRect->left + pRect->right) / 2, (float)(pRect->top + pRect->bottom) / 2 }, (float)RectWidth(pRect) / 2, (float)RectHeight(pRect) / 2 };
    SBrush_D2D *pBr = SBrush_D2D::CreateSolidBrush(m_pRenderFactory, cr);
    SComPtr<ID2D1Brush> br = pBr->toBrush(m_rt, pRect);

    // 对于默认的SrcOver模式，直接填充
    if (m_xferMode == kSrcOver_Mode)
    {
        m_rt->FillEllipse(shape, br);
        pBr->Release();
        return S_OK;
    }

    // 创建椭圆几何图形并应用混合模式
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    SComPtr<ID2D1EllipseGeometry> ellipseGeo;
    fac->CreateEllipseGeometry(shape, &ellipseGeo);
    if (ellipseGeo)
    {
        ApplyXfermodeForGeometry(ellipseGeo, br);
    }
    else
    {
        // 如果创建几何图形失败，回退到普通填充
        m_rt->FillEllipse(shape, br);
    }

    pBr->Release();
    return S_OK;
}

HRESULT SRenderTarget_D2D::DrawArc(LPCRECT pRect, float startAngle, float sweepAngle, BOOL useCenter)
{
    SPath_D2D path(m_pRenderFactory);
    D2D1_POINT_2F start = path.getArcStart(pRect->left, pRect->top, pRect->right, pRect->bottom, startAngle, sweepAngle);
    if (useCenter)
    {
        float centerX = (float)(pRect->left + pRect->right) / 2;
        float centerY = (float)(pRect->top + pRect->bottom) / 2;
        path.beginFigure(centerX, centerY, FALSE);
        path.lineTo(start.x, start.y);
    }
    else
    {
        path.beginFigure(start.x, start.y, FALSE);
    }
    path.addArc(pRect, startAngle, sweepAngle);
    path.endFigure(useCenter);
    path.close();
    return DrawPath(&path, NULL);
}

HRESULT SRenderTarget_D2D::DrawArc2(LPCRECT pRect, float startAngle, float sweepAngle, int width)
{
    if (!m_curPen)
        return E_INVALIDARG;
    // Create a path for the arc
    SPath_D2D path(m_pRenderFactory);
    D2D1_POINT_2F start = path.getArcStart(pRect->left, pRect->top, pRect->right, pRect->bottom, startAngle, sweepAngle);
    path.beginFigure(start.x, start.y, FALSE);
    path.addArc(pRect, startAngle, sweepAngle);
    path.endFigure(FALSE);
    path.close();

    SComPtr<ID2D1Brush> br = m_curPen->GetColorBrush(m_rt);
    m_rt->DrawGeometry(path.GetPath(), br, width, m_curPen->GetStrokeStyle());
    return S_OK;
}

HRESULT SRenderTarget_D2D::FillArc(LPCRECT pRect, float startAngle, float sweepAngle)
{
    SPath_D2D path(m_pRenderFactory);
    D2D1_POINT_2F start = path.getArcStart(pRect->left, pRect->top, pRect->right, pRect->bottom, startAngle, sweepAngle);
    float centerX = (float)(pRect->left + pRect->right) / 2;
    float centerY = (float)(pRect->top + pRect->bottom) / 2;
    path.beginFigure(centerX, centerY, TRUE);
    path.lineTo(start.x, start.y);
    path.addArc(pRect, startAngle, sweepAngle);
    path.endFigure(TRUE);
    path.close();
    return FillPath(&path);
}

HRESULT SRenderTarget_D2D::SetTransform(const float matrix[9], float oldMatrix[9])
{

    Matrix3x2F xForm(matrix[kMScaleX], matrix[kMSkewY], matrix[kMSkewX], matrix[kMScaleY], matrix[kMTransX], matrix[kMTransY]);
    if (oldMatrix)
    {
        GetTransform(oldMatrix);
    }
    m_mtx = xForm;
    if (m_ptOrg.x != 0 || m_ptOrg.y != 0)
    {
        xForm = Matrix3x2F::Translation(m_ptOrg.x, m_ptOrg.y) * Matrix3x2F::Translation(-m_ptOrg.x, -m_ptOrg.y) * xForm * Matrix3x2F::Translation(m_ptOrg.x, m_ptOrg.y);
    }
    m_rt->SetTransform(&xForm);
    return S_OK;
}

HRESULT SRenderTarget_D2D::GetTransform(float matrix[9]) const
{
    SASSERT(matrix);
    matrix[kMScaleX] = m_mtx._11;
    matrix[kMSkewX] = m_mtx._21;
    matrix[kMTransX] = m_mtx._31;
    matrix[kMSkewY] = m_mtx._12;
    matrix[kMScaleY] = m_mtx._22;
    matrix[kMTransY] = m_mtx._32;

    matrix[kMPersp0] = 0.0f;
    matrix[kMPersp1] = 0.0f;
    matrix[kMPersp2] = 1.0f;
    return S_OK;
}

COLORREF SRenderTarget_D2D::GetPixel(int x, int y)
{
    SComPtr<ID2D1GdiInteropRenderTarget> gdiRt;
    m_rt->QueryInterface(__uuidof(ID2D1GdiInteropRenderTarget), (void **)&gdiRt);
    if (gdiRt)
    {
        HDC hdc = 0;
        gdiRt->GetDC(D2D1_DC_INITIALIZE_MODE_COPY, &hdc);
        COLORREF crRet = ::GetPixel(hdc, x, y);
        RECT rcUpdate = { 0, 0, 0, 0 };
        gdiRt->ReleaseDC(&rcUpdate);
        return crRet;
    }
    return CR_INVALID;
}

COLORREF SRenderTarget_D2D::SetPixel(int x, int y, COLORREF cr)
{
    SComPtr<ID2D1GdiInteropRenderTarget> gdiRt;
    m_rt->QueryInterface(__uuidof(ID2D1GdiInteropRenderTarget), (void **)&gdiRt);
    if (gdiRt)
    {
        HDC hdc = 0;
        gdiRt->GetDC(D2D1_DC_INITIALIZE_MODE_COPY, &hdc);
        RECT rcUpdate = { x, y, x + 1, y + 1 };
        COLORREF crRet = ::GetPixel(hdc, x, y); // 保存旧颜色
        ::SetPixel(hdc, x, y, cr);              // 设置新颜色
        gdiRt->ReleaseDC(&rcUpdate);
        return crRet; // 返回旧颜色
    }
    return CR_INVALID;
}

HRESULT SRenderTarget_D2D::CreateRegion(IRegionS **ppRegion)
{
    return m_pRenderFactory->CreateRegion(ppRegion) ? S_OK : E_OUTOFMEMORY;
}

HRESULT SRenderTarget_D2D::PushClipPath(const IPathS *path, UINT mode, BOOL doAntiAlias /*= false*/)
{
    SPath_D2D *path2 = (SPath_D2D *)path;
    SRegion_D2D region(m_pRenderFactory, path2->GetPath());
    return PushClipRegion(&region, mode);
}

HRESULT SRenderTarget_D2D::DrawPath(const IPathS *path, IPathEffect *pathEffect)
{
    SPath_D2D *path2 = (SPath_D2D *)path;
    SComPtr<ID2D1Brush> br = m_curPen->GetColorBrush(m_rt);
    m_rt->DrawGeometry(path2->GetPath(), br, m_curPen->GetWidth(), m_curPen->GetStrokeStyle());
    return S_OK;
}

HRESULT SRenderTarget_D2D::FillPath(const IPathS *path)
{
    SPath_D2D *path2 = (SPath_D2D *)path;
    RECT rcBox;
    path->getBounds(&rcBox);
    SComPtr<ID2D1Brush> br = m_curBrush->toBrush(m_rt, &rcBox);

    // 应用混合模式
    ApplyXfermodeForGeometry(path2->GetPath(), br);
    return S_OK;
}

HRESULT SRenderTarget_D2D::SetXfermode(int mode, int *pOldMode)
{
    // 保存旧模式
    if (pOldMode)
        *pOldMode = m_xferMode;

    // 验证模式是否有效
    bool bValidMode = false;
    switch (mode)
    {
    // 基本ROP2模式 (通过GDI互操作支持)
    case kSrcCopy:
    case kDstInvert:
    case kSrcInvert:
    case kSrcAnd:
        bValidMode = true;
        break;
    // Porter-Duff混合模式 (Direct2D 1.1+支持，但需要ID2D1DeviceContext)
    case kClear_Mode:
    case kSrc_Mode:
    case kDst_Mode:
    case kSrcOver_Mode:
    case kDstOver_Mode:
    case kSrcIn_Mode:
    case kDstIn_Mode:
    case kSrcOut_Mode:
    case kDstOut_Mode:
    case kSrcATop_Mode:
    case kDstATop_Mode:
    case kXor_Mode:
    case kPlus_Mode:
    case kModulate_Mode:
    case kScreen_Mode:
    case kOverlay_Mode:
    case kDarken_Mode:
    case kLighten_Mode:
    case kColorDodge_Mode:
    case kColorBurn_Mode:
    case kHardLight_Mode:
    case kSoftLight_Mode:
    case kDifference_Mode:
    case kExclusion_Mode:
    case kMultiply_Mode:
    case kHue_Mode:
    case kSaturation_Mode:
    case kColor_Mode:
    case kLuminosity_Mode:
        bValidMode = true;
        break;
    default:
        return E_INVALIDARG;
    }

    if (!bValidMode)
        return E_INVALIDARG;

    // 保存新模式
    m_xferMode = mode;

    // 注意: Direct2D 1.0 (ID2D1RenderTarget) 不直接支持混合模式设置
    // Direct2D 1.1+ (ID2D1DeviceContext) 通过SetPrimitiveBlend支持部分模式
    //
    // 实现说明:
    // 1. 对于基本ROP2模式(kSrcCopy, kDstInvert, kSrcInvert, kSrcAnd)，
    //    可以在需要时通过GDI互操作(GetDC/ReleaseDC)配合SetROP2实现
    // 2. 对于Porter-Duff混合模式，Direct2D主要通过以下方式支持:
    //    - DrawBitmap的compositeMode参数 (仅影响位图绘制)
    //    - ID2D1DeviceContext::SetPrimitiveBlend (需要D2D 1.1+, Windows 8+)
    //    - 使用图层(ID2D1Layer)配合不同的参数
    // 3. 当前实现仅保存模式状态，具体的混合效果需要在各个绘制函数中
    //    根据m_xferMode的值来应用相应的混合逻辑

    return S_OK;
}

// 辅助函数：将SOUI的blend mode映射到D2D1_COMPOSITE_MODE
static bool MapXfermodeToCompositeMode(int xferMode, D2D1_COMPOSITE_MODE *pCompositeMode)
{
    switch (xferMode)
    {
    case kClear_Mode:
        // Clear模式没有直接对应，返回false
        return false;
    case kSrc_Mode:
    case kSrcCopy:
        *pCompositeMode = D2D1_COMPOSITE_MODE_SOURCE_COPY;
        return true;
    case kDst_Mode:
        // Dst模式（不绘制）没有直接对应
        return false;
    case kSrcOver_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_SOURCE_OVER;
        return true;
    case kDstOver_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_DESTINATION_OVER;
        return true;
    case kSrcIn_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_SOURCE_IN;
        return true;
    case kDstIn_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_DESTINATION_IN;
        return true;
    case kSrcOut_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_SOURCE_OUT;
        return true;
    case kDstOut_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_DESTINATION_OUT;
        return true;
    case kSrcATop_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_SOURCE_ATOP;
        return true;
    case kDstATop_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_DESTINATION_ATOP;
        return true;
    case kXor_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_XOR;
        return true;
    case kPlus_Mode:
        *pCompositeMode = D2D1_COMPOSITE_MODE_PLUS;
        return true;
    default:
        // 其他高级混合模式（kScreen_Mode, kMultiply_Mode等）在D2D1_COMPOSITE_MODE中没有对应
        // 需要使用效果(Effects)来实现
        return false;
    }
}

// 辅助函数：应用混合模式到位图绘制
void SRenderTarget_D2D::ApplyXfermodeForBitmap(ID2D1Bitmap *pBitmap, const D2D1_RECT_F &rcDest, float opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F *pRcSrc)
{
    // 对于默认的SrcOver模式，直接绘制
    if (m_xferMode == kSrcOver_Mode)
    {
        m_rt->DrawBitmap(pBitmap, rcDest, opacity, interpolationMode, pRcSrc);
        return;
    }
#if USE_D2D1_1
    // 尝试使用Direct2D 1.1的ID2D1DeviceContext接口
    SComPtr<ID2D1DeviceContext> deviceContext;
    HRESULT hr = m_rt->QueryInterface(IID_ID2D1DeviceContext, (void **)&deviceContext);

    if (SUCCEEDED(hr) && deviceContext)
    {
        // 成功获取ID2D1DeviceContext，使用DrawImage配合CompositeMode
        D2D1_COMPOSITE_MODE compositeMode;
        if (MapXfermodeToCompositeMode(m_xferMode, &compositeMode))
        {
            // 使用DrawImage方法，它支持D2D1_COMPOSITE_MODE参数
            // 注意：DrawImage需要ID2D1Image，而ID2D1Bitmap继承自ID2D1Image

            // 计算源矩形
            D2D1_RECT_F srcRect;
            if (pRcSrc)
            {
                srcRect = *pRcSrc;
            }
            else
            {
                // 如果没有指定源矩形，使用整个位图
                D2D1_SIZE_F bmpSize = pBitmap->GetSize();
                srcRect = D2D1::RectF(0, 0, bmpSize.width, bmpSize.height);
            }

            // 计算源和目标的尺寸
            float srcWidth = srcRect.right - srcRect.left;
            float srcHeight = srcRect.bottom - srcRect.top;
            float destWidth = rcDest.right - rcDest.left;
            float destHeight = rcDest.bottom - rcDest.top;

            // 检查是否需要拉伸
            bool needScale = (fabs(srcWidth - destWidth) > 0.01f || fabs(srcHeight - destHeight) > 0.01f);

            if (needScale)
            {
                // DrawImage不支持拉伸，需要使用变换矩阵
                // 保存当前变换
                D2D1::Matrix3x2F oldTransform;
                deviceContext->GetTransform(&oldTransform);

                // 计算缩放比例
                float scaleX = destWidth / srcWidth;
                float scaleY = destHeight / srcHeight;

                // 创建新的变换矩阵：先缩放，再平移到目标位置
                // 注意：DrawImage的destPoint是相对于变换后的坐标系
                D2D1::Matrix3x2F scaleTransform = D2D1::Matrix3x2F::Scale(scaleX, scaleY, D2D1::Point2F(0, 0));
                D2D1::Matrix3x2F translateTransform = D2D1::Matrix3x2F::Translation(rcDest.left, rcDest.top);
                D2D1::Matrix3x2F newTransform = scaleTransform * translateTransform * oldTransform;

                deviceContext->SetTransform(newTransform);

                // 使用DrawImage绘制，目标点为(0,0)因为已经通过变换定位了
                D2D1_POINT_2F destPoint = D2D1::Point2F(0, 0);
                deviceContext->DrawImage(pBitmap, &destPoint, &srcRect, interpolationMode == D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR ? D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR : D2D1_INTERPOLATION_MODE_LINEAR, compositeMode);

                // 恢复变换
                deviceContext->SetTransform(oldTransform);
            }
            else
            {
                // 不需要拉伸，直接绘制
                D2D1_POINT_2F destPoint = D2D1::Point2F(rcDest.left, rcDest.top);
                deviceContext->DrawImage(pBitmap, &destPoint, &srcRect, interpolationMode == D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR ? D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR : D2D1_INTERPOLATION_MODE_LINEAR, compositeMode);
            }
            return;
        }
    }

    // 对于基本ROP2模式，使用GDI互操作
    if (m_xferMode == kSrcCopy || m_xferMode == kDstInvert || m_xferMode == kSrcInvert || m_xferMode == kSrcAnd)
    {
        // 使用GDI互操作实现ROP2模式
        SComPtr<ID2D1GdiInteropRenderTarget> gdiRt;
        hr = m_rt->QueryInterface(__uuidof(ID2D1GdiInteropRenderTarget), (void **)&gdiRt);
        if (SUCCEEDED(hr) && gdiRt)
        {
            HDC hdc = 0;
            hr = gdiRt->GetDC(D2D1_DC_INITIALIZE_MODE_COPY, &hdc);
            if (SUCCEEDED(hr) && hdc)
            {
                // 设置ROP2模式
                int oldRop = ::SetROP2(hdc, m_xferMode);

                // 创建临时DC和位图来绘制
                HDC hdcMem = ::CreateCompatibleDC(hdc);
                UINT width = pBitmap->GetPixelSize().width;
                UINT height = pBitmap->GetPixelSize().height;

                // 从D2D位图获取像素数据并使用GDI绘制
                // 注意：这是一个简化实现，完整实现需要处理像素格式转换

                ::DeleteDC(hdcMem);
                ::SetROP2(hdc, oldRop);

                RECT rcUpdate = { (LONG)rcDest.left, (LONG)rcDest.top, (LONG)rcDest.right, (LONG)rcDest.bottom };
                gdiRt->ReleaseDC(&rcUpdate);
                return;
            }
        }
        // 如果GDI互操作失败，回退到普通绘制
        m_rt->DrawBitmap(pBitmap, rcDest, opacity, interpolationMode, pRcSrc);
        return;
    }

    // 对于kSrc_Mode (源复制)，可以通过清除目标区域然后绘制来实现
    if (m_xferMode == kSrc_Mode || m_xferMode == kSrcCopy)
    {
        // 先清除目标区域
        m_rt->PushAxisAlignedClip(rcDest, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        m_rt->Clear(D2D1::ColorF(0, 0, 0, 0));
        m_rt->PopAxisAlignedClip();
        // 然后绘制位图
        m_rt->DrawBitmap(pBitmap, rcDest, opacity, interpolationMode, pRcSrc);
        return;
    }

    // 对于kClear_Mode，只清除目标区域
    if (m_xferMode == kClear_Mode)
    {
        m_rt->PushAxisAlignedClip(rcDest, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        m_rt->Clear(D2D1::ColorF(0, 0, 0, 0));
        m_rt->PopAxisAlignedClip();
        return;
    }

    // 对于其他模式，暂时使用默认绘制
    // TODO: 实现更多混合模式，可能需要使用效果(Effects)或自定义着色器
    m_rt->DrawBitmap(pBitmap, rcDest, opacity, interpolationMode, pRcSrc);
#else
    m_rt->DrawBitmap(pBitmap, rcDest, opacity, interpolationMode, pRcSrc);
#endif // USE_D2D1_1
}

// 辅助函数：创建临时位图用于几何图形渲染
static HRESULT CreateTemporaryBitmap(ID2D1RenderTarget *pRT, const D2D1_RECT_F &bounds, ID2D1Bitmap **ppBitmap, ID2D1BitmapRenderTarget **ppBitmapRT)
{
    if (!pRT || !ppBitmap || !ppBitmapRT)
        return E_INVALIDARG;

    // 计算位图大小
    UINT32 width = (UINT32)ceil(bounds.right - bounds.left);
    UINT32 height = (UINT32)ceil(bounds.bottom - bounds.top);

    if (width == 0 || height == 0)
        return E_INVALIDARG;

    // 创建兼容的位图渲染目标
    D2D1_SIZE_F size = D2D1::SizeF((FLOAT)width, (FLOAT)height);
    HRESULT hr = pRT->CreateCompatibleRenderTarget(&size, NULL, NULL, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, ppBitmapRT);

    if (FAILED(hr))
        return hr;

    // 从位图渲染目标获取位图
    hr = (*ppBitmapRT)->GetBitmap(ppBitmap);
    return hr;
}

// 辅助函数：应用混合模式到几何图形填充
void SRenderTarget_D2D::ApplyXfermodeForGeometry(ID2D1Geometry *pGeometry, ID2D1Brush *pBrush)
{
    // 对于默认的SrcOver模式，直接填充
    if (m_xferMode == kSrcOver_Mode)
    {
        m_rt->FillGeometry(pGeometry, pBrush);
        return;
    }
#if USE_D2D1_1
    // 尝试使用Direct2D 1.1的ID2D1DeviceContext接口
    SComPtr<ID2D1DeviceContext> deviceContext;
    HRESULT hr = m_rt->QueryInterface(IID_ID2D1DeviceContext, (void **)&deviceContext);

    if (SUCCEEDED(hr) && deviceContext)
    {
        // 成功获取ID2D1DeviceContext，使用DrawImage配合CompositeMode
        D2D1_COMPOSITE_MODE compositeMode;
        if (MapXfermodeToCompositeMode(m_xferMode, &compositeMode))
        {
            // 获取几何图形的边界
            D2D1_RECT_F bounds;
            pGeometry->GetBounds(NULL, &bounds);

            // 创建临时位图来渲染几何图形
            SComPtr<ID2D1Bitmap> tempBitmap;
            SComPtr<ID2D1BitmapRenderTarget> bitmapRT;
            hr = CreateTemporaryBitmap(m_rt, bounds, &tempBitmap, &bitmapRT);

            if (SUCCEEDED(hr) && tempBitmap && bitmapRT)
            {
                // 在临时位图上绘制几何图形
                bitmapRT->BeginDraw();
                bitmapRT->Clear(D2D1::ColorF(0, 0, 0, 0)); // 透明背景

                // 调整几何图形的位置，使其相对于临时位图的原点
                D2D1::Matrix3x2F translation = D2D1::Matrix3x2F::Translation(-bounds.left, -bounds.top);
                bitmapRT->SetTransform(translation);

                // 填充几何图形
                bitmapRT->FillGeometry(pGeometry, pBrush);

                hr = bitmapRT->EndDraw();

                if (SUCCEEDED(hr))
                {
                    // 使用DrawImage将临时位图绘制到目标，应用混合模式
                    D2D1_POINT_2F destPoint = D2D1::Point2F(bounds.left, bounds.top);
                    D2D1_RECT_F srcRect = D2D1::RectF(0, 0, bounds.right - bounds.left, bounds.bottom - bounds.top);

                    deviceContext->DrawImage(tempBitmap, &destPoint, &srcRect, D2D1_INTERPOLATION_MODE_LINEAR, compositeMode);
                    return;
                }
            }
            // 如果创建临时位图失败，回退到基本实现
        }
    }

    // 对于kSrc_Mode，先清除区域再填充
    if (m_xferMode == kSrc_Mode || m_xferMode == kSrcCopy)
    {
        D2D1_RECT_F bounds;
        pGeometry->GetBounds(NULL, &bounds);
        m_rt->PushAxisAlignedClip(bounds, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        m_rt->Clear(D2D1::ColorF(0, 0, 0, 0));
        m_rt->PopAxisAlignedClip();
        m_rt->FillGeometry(pGeometry, pBrush);
        return;
    }

    // 对于kClear_Mode
    if (m_xferMode == kClear_Mode)
    {
        D2D1_RECT_F bounds;
        pGeometry->GetBounds(NULL, &bounds);
        m_rt->PushAxisAlignedClip(bounds, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        m_rt->Clear(D2D1::ColorF(0, 0, 0, 0));
        m_rt->PopAxisAlignedClip();
        return;
    }

    // 对于其他模式，暂时使用默认填充
    m_rt->FillGeometry(pGeometry, pBrush);
#else
    m_rt->FillGeometry(pGeometry, pBrush);
#endif // USE_D2D1_1
}

BOOL SRenderTarget_D2D::SetAntiAlias(BOOL bAntiAlias)
{
    m_bAntiAlias = bAntiAlias;
    if (bAntiAlias)
        m_rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    else
        m_rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
    return TRUE;
}

BOOL SRenderTarget_D2D::GetAntiAlias() SCONST
{
    return m_bAntiAlias;
}

COLORREF SRenderTarget_D2D::GetTextColor()
{
    return m_curColor.toCOLORREF();
}

COLORREF SRenderTarget_D2D::SetTextColor(COLORREF color)
{
    COLORREF crOld = m_curColor.toCOLORREF();
    m_curColor.setRGB(color);
    return crOld;
}

void SRenderTarget_D2D::BeginDraw(THIS)
{
    if (0 == m_cDrawing++)
        m_rt->BeginDraw();
}

void SRenderTarget_D2D::EndDraw(THIS)
{
    if (--m_cDrawing == 0)
    {
        HRESULT hr = m_rt->EndDraw();
        if (hr == D2DERR_RECREATE_TARGET)
        {
            Resize(m_canvsSize); // recreate render target.
        }
        else if (hr == S_OK)
        {
            m_rt->Flush();
        }
    }
}

BOOL SRenderTarget_D2D::IsOffscreen(CTHIS) SCONST
{
    return m_hWnd == NULL;
}

static D2D1_COLOR_F nsvgColorToD2DColor(unsigned int color, float opacity)
{
    unsigned char a = (unsigned char)((color >> 24) & 0xFF);
    unsigned char r = (unsigned char)(color & 0xFF);
    unsigned char g = (unsigned char)((color >> 8) & 0xFF);
    unsigned char b = (unsigned char)((color >> 16) & 0xFF);
    a = (unsigned char)(a * opacity);
    D2D1_COLOR_F cf;
    cf.r = r / 255.0f;
    cf.g = g / 255.0f;
    cf.b = b / 255.0f;
    cf.a = a / 255.0f;
    return cf;
}

static D2D1_COLOR_F nsvgPaintToD2DColor(const NSVGpaint *paint, float opacity)
{
    if (paint && paint->type == NSVG_PAINT_COLOR)
        return nsvgColorToD2DColor(paint->color, opacity);
    return nsvgColorToD2DColor(0xFF000000, opacity);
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

static void nsvgPathToD2DGeometry(const NSVGpath *nsvgPath, ID2D1Factory *pFactory, D2D1_FILL_MODE fillMode, ID2D1PathGeometry **ppGeometry)
{
    *ppGeometry = NULL;
    if (!nsvgPath || !nsvgPath->pts || nsvgPath->npts < 1 || !pFactory || !ppGeometry)
        return;

    ID2D1PathGeometry *pGeometry = NULL;
    HRESULT hr = pFactory->CreatePathGeometry(&pGeometry);
    if (FAILED(hr))
        return;

    SComPtr<ID2D1GeometrySink> pSink;
    hr = pGeometry->Open(&pSink);
    if (FAILED(hr))
    {
        pGeometry->Release();
        return;
    }

    pSink->SetFillMode(fillMode);

    const float *pts = nsvgPath->pts;
    int npts = nsvgPath->npts;

    pSink->BeginFigure(D2D1::Point2F(pts[0], pts[1]), D2D1_FIGURE_BEGIN_FILLED);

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
            pSink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(cp1x, cp1y), D2D1::Point2F(cp2x, cp2y), D2D1::Point2F(endx, endy)));
        }
    }

    if (nsvgPath->closed)
        pSink->EndFigure(D2D1_FIGURE_END_CLOSED);
    else
        pSink->EndFigure(D2D1_FIGURE_END_OPEN);

    hr = pSink->Close();
    if (FAILED(hr))
    {
        pGeometry->Release();
        return;
    }

    *ppGeometry = pGeometry;
}


static bool nsvgAppendPathToD2DGeometrySink(const NSVGpath *nsvgPath, ID2D1GeometrySink *pSink)
{
    if (!nsvgPath || !nsvgPath->pts || nsvgPath->npts < 1 || !pSink)
        return false;

    const float *pts = nsvgPath->pts;
    int npts = nsvgPath->npts;

    pSink->BeginFigure(D2D1::Point2F(pts[0], pts[1]), D2D1_FIGURE_BEGIN_FILLED);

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
            pSink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(cp1x, cp1y), D2D1::Point2F(cp2x, cp2y), D2D1::Point2F(endx, endy)));
        }
    }

    pSink->EndFigure(nsvgPath->closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
    return true;
}

static void nsvgShapeToD2DGeometry(const NSVGshape *shape, ID2D1Factory *pFactory, D2D1_FILL_MODE fillMode, ID2D1PathGeometry **ppGeometry)
{
    *ppGeometry = NULL;
    if (!shape || !pFactory || !ppGeometry)
        return;

    ID2D1PathGeometry *pGeometry = NULL;
    HRESULT hr = pFactory->CreatePathGeometry(&pGeometry);
    if (FAILED(hr))
        return;

    SComPtr<ID2D1GeometrySink> pSink;
    hr = pGeometry->Open(&pSink);
    if (FAILED(hr))
    {
        pGeometry->Release();
        return;
    }

    pSink->SetFillMode(fillMode);
    bool hasPath = false;
    for (const NSVGpath *path = shape->paths; path != NULL; path = path->next)
    {
        hasPath = nsvgAppendPathToD2DGeometrySink(path, pSink) || hasPath;
    }

    hr = pSink->Close();
    if (FAILED(hr) || !hasPath)
    {
        pGeometry->Release();
        return;
    }

    *ppGeometry = pGeometry;
}



static float nsvgGetTextBaseline(IDWriteTextLayout *pTextLayout, const DWRITE_TEXT_METRICS &metrics)
{
    if (!pTextLayout)
        return metrics.height;

    DWRITE_LINE_METRICS lineMetrics = {};
    UINT32 actualLineCount = 0;
    if (FAILED(pTextLayout->GetLineMetrics(&lineMetrics, 1, &actualLineCount)) || actualLineCount == 0 || lineMetrics.baseline <= 0.0f)
        return metrics.height;

    return lineMetrics.baseline;
}

static bool nsvgGetTextHitTestBounds(IDWriteTextLayout *pTextLayout, UINT32 textLength, const DWRITE_TEXT_METRICS &metrics, float originX, float originY, D2D1_RECT_F *pBounds)
{
    if (!pTextLayout || !pBounds || textLength == 0)
        return false;

    UINT32 maxHitTestMetricsCount = metrics.lineCount * metrics.maxBidiReorderingDepth;
    if (maxHitTestMetricsCount == 0)
        maxHitTestMetricsCount = 1;

    std::vector<DWRITE_HIT_TEST_METRICS> hitTestMetrics(maxHitTestMetricsCount);
    UINT32 actualHitTestMetricsCount = 0;
    HRESULT hr = pTextLayout->HitTestTextRange(0, textLength, originX, originY, &hitTestMetrics[0], maxHitTestMetricsCount, &actualHitTestMetricsCount);

    if (hr == HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER) && actualHitTestMetricsCount > maxHitTestMetricsCount)
    {
        hitTestMetrics.resize(actualHitTestMetricsCount);
        maxHitTestMetricsCount = actualHitTestMetricsCount;
        hr = pTextLayout->HitTestTextRange(0, textLength, originX, originY, &hitTestMetrics[0], maxHitTestMetricsCount, &actualHitTestMetricsCount);
    }

    if (FAILED(hr) || actualHitTestMetricsCount == 0)
        return false;

    float minX = hitTestMetrics[0].left;
    float minY = hitTestMetrics[0].top;
    float maxX = hitTestMetrics[0].left + hitTestMetrics[0].width;
    float maxY = hitTestMetrics[0].top + hitTestMetrics[0].height;

    for (UINT32 i = 1; i < actualHitTestMetricsCount; ++i)
    {
        const DWRITE_HIT_TEST_METRICS &hit = hitTestMetrics[i];
        minX = (std::min)(minX, hit.left);
        minY = (std::min)(minY, hit.top);
        maxX = (std::max)(maxX, hit.left + hit.width);
        maxY = (std::max)(maxY, hit.top + hit.height);
    }

    *pBounds = D2D1::RectF(minX, minY, maxX, maxY);
    return true;
}

static bool nsvgTextIntersectsSrcRect(const NSVGtext *text, IDWriteTextLayout *pTextLayout, UINT32 textLength, LPCRECT prcSrc)
{
    if (!text || !prcSrc || !pTextLayout)
        return true;

    DWRITE_TEXT_METRICS metrics = {};
    if (FAILED(pTextLayout->GetMetrics(&metrics)))
        return true;

    float baseline = nsvgGetTextBaseline(pTextLayout, metrics);

    float offsetX = 0.0f;
    switch (text->anchor)
    {
    case NSVG_ANCHOR_MIDDLE:
        offsetX = -metrics.widthIncludingTrailingWhitespace / 2.0f;
        break;
    case NSVG_ANCHOR_END:
        offsetX = -metrics.widthIncludingTrailingWhitespace;
        break;
    default:
        break;
    }

    float localLeft = 0.0f;
    float localTop = 0.0f;
    float localRight = 0.0f;
    float localBottom = 0.0f;

    D2D1_RECT_F hitTestBounds = {};
    if (nsvgGetTextHitTestBounds(pTextLayout, textLength, metrics, offsetX, -baseline, &hitTestBounds))
    {
        localLeft = hitTestBounds.left;
        localTop = hitTestBounds.top;
        localRight = hitTestBounds.right;
        localBottom = hitTestBounds.bottom;
    }
    else
    {
        DWRITE_OVERHANG_METRICS overhang = {};
        pTextLayout->GetOverhangMetrics(&overhang);
        localLeft = offsetX - overhang.left;
        localTop = -baseline - overhang.top;
        localRight = offsetX + metrics.widthIncludingTrailingWhitespace + overhang.right;
        localBottom = -baseline + metrics.height + overhang.bottom;
    }

    D2D1::Matrix3x2F textMatrix(text->xform[0], text->xform[1], text->xform[2], text->xform[3], text->xform[4], text->xform[5]);

    D2D1_POINT_2F pts[4] = {
        D2D1::Point2F(localLeft, localTop),
        D2D1::Point2F(localRight, localTop),
        D2D1::Point2F(localRight, localBottom),
        D2D1::Point2F(localLeft, localBottom),
    };

    for (int i = 0; i < 4; ++i)
        pts[i] = textMatrix.TransformPoint(pts[i]);

    bool hasTransform = textMatrix.IsIdentity() ? false : true;
    float minX = pts[0].x;
    float minY = pts[0].y;
    float maxX = minX;
    float maxY = minY;
    for (int i = 1; i < 4; ++i)
    {
        minX = (std::min)(minX, pts[i].x);
        minY = (std::min)(minY, pts[i].y);
        maxX = (std::max)(maxX, pts[i].x);
        maxY = (std::max)(maxY, pts[i].y);
    }

    if (!hasTransform)
    {
        minX += text->x;
        minY += text->y;
        maxX += text->x;
        maxY += text->y;
    }

    const float inflate = 1.0f;
    return nsvgIntersectsSrcRect(minX - inflate, minY - inflate, maxX + inflate, maxY + inflate, prcSrc);
}

static void renderNSVGshape(ID2D1RenderTarget *pRT, ID2D1Factory *pFactory, const NSVGimage *image, const NSVGshape *shape, BYTE byAlpha, LPCRECT prcSrc)
{
    if (!shape || !pRT || !pFactory)
        return;
    if (!(shape->flags & NSVG_FLAGS_VISIBLE))
        return;
    if (!nsvgShapeIntersectsSrcRect(shape, prcSrc))
        return;

    float opacity = shape->opacity * (byAlpha / 255.0f);
    D2D1_FILL_MODE fillMode = shape->fillRule == NSVG_FILLRULE_EVENODD ? D2D1_FILL_MODE_ALTERNATE : D2D1_FILL_MODE_WINDING;
    SComPtr<ID2D1PathGeometry> pCombinedFillGeometry;
    nsvgShapeToD2DGeometry(shape, pFactory, fillMode, &pCombinedFillGeometry);
    bool fillDrawn = false;
	
    // Check if the shape has a clipPath
    SComPtr<ID2D1Geometry> pClipGeometry;
    bool hasClipPath = false;
    if (image && shape->clipPath[0] != '\0')
    {
        NSVGclipPathData* clipPath = nsvgFindClipPath(image, shape->clipPath);
        if (clipPath && clipPath->paths)
        {
            // Create a geometry group for all clip paths
            D2D1_FILL_MODE clipFillMode = D2D1_FILL_MODE_WINDING;
            bool isFirstClipPath = true;
            
            for (const NSVGpath* clipPathItem = clipPath->paths; clipPathItem != NULL; clipPathItem = clipPathItem->next)
            {
                SComPtr<ID2D1PathGeometry> pClipPathGeometry;
                nsvgPathToD2DGeometry(clipPathItem, pFactory, clipFillMode, &pClipPathGeometry);
                if (!pClipPathGeometry)
                    continue;

                if (isFirstClipPath)
                {
                    pClipGeometry = pClipPathGeometry;
                    isFirstClipPath = false;
                }
                else
                {
                    SComPtr<ID2D1PathGeometry> pCombinePath;
                    pFactory->CreatePathGeometry(&pCombinePath);
                    SComPtr<ID2D1GeometrySink> pSink;
                    HRESULT hr = pCombinePath->Open(&pSink);
                    pClipGeometry->CombineWithGeometry(pClipPathGeometry, D2D1_COMBINE_MODE_UNION, NULL, pSink);
                    pSink->Close();
                    pClipGeometry = pCombinePath;
                }
            }

            if (pClipGeometry)
            {
                hasClipPath = true;
                D2D1_LAYER_PARAMETERS layerParams = D2D1::LayerParameters();
                layerParams.geometricMask = pClipGeometry;
                layerParams.maskAntialiasMode = D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
                layerParams.contentBounds = D2D1::InfiniteRect();
                
                SComPtr<ID2D1Layer> pLayer;
                pRT->CreateLayer(NULL, &pLayer);
                if (pLayer)
                    pRT->PushLayer(layerParams, pLayer);
            }
        }
    }

    for (const NSVGpath *path = shape->paths; path != NULL; path = path->next)
    {
        SComPtr<ID2D1PathGeometry> pGeometry;
        nsvgPathToD2DGeometry(path, pFactory, fillMode, &pGeometry);
        if (!pGeometry)
            continue;

        unsigned char paintOrder = shape->paintOrder;
        for (int j = 0; j < 3; j++)
        {
            unsigned char order = (paintOrder >> (2 * j)) & 0x03;

            if (order == NSVG_PAINT_FILL && shape->fill.type != NSVG_PAINT_NONE)
            {
                if (fillDrawn)
                    continue;
                if (!pCombinedFillGeometry)
                    continue;
                if (shape->fill.type == NSVG_PAINT_COLOR)
                {
                    SComPtr<ID2D1SolidColorBrush> pFillBrush;
                    pRT->CreateSolidColorBrush(nsvgPaintToD2DColor(&shape->fill, opacity), &pFillBrush);
                    if (pFillBrush)
                    {
                        pRT->FillGeometry(pCombinedFillGeometry, pFillBrush, NULL);
                        fillDrawn = true;
                    }
                }
                else if (shape->fill.type == NSVG_PAINT_LINEAR_GRADIENT || shape->fill.type == NSVG_PAINT_RADIAL_GRADIENT)
                {
                    NSVGgradient *grad = shape->fill.gradient;
                    if (grad && grad->nstops > 0)
                    {
                        int nstops = grad->nstops > 8 ? 8 : grad->nstops;
                        D2D1_GRADIENT_STOP stops[8];
                        for (int i = 0; i < nstops; i++)
                        {
                            stops[i].position = grad->stops[i].offset;
                            stops[i].color = nsvgColorToD2DColor(grad->stops[i].color, opacity);
                        }

                        D2D1_MATRIX_3X2_F gradMatrix = D2D1::Matrix3x2F(grad->xform[0], grad->xform[1], grad->xform[2], grad->xform[3], grad->xform[4], grad->xform[5]);

                        // Get path bounds for gradient calculation
                        D2D1_RECT_F bounds;
                        pCombinedFillGeometry->GetBounds(NULL, &bounds);
                        float width = bounds.right - bounds.left;
                        float height = bounds.bottom - bounds.top;

                        if (shape->fill.type == NSVG_PAINT_LINEAR_GRADIENT)
                        {
                            // Calculate gradient points based on transform
                            float x1 = nsvgConvertToPixels(grad->linear.x1, bounds.left, width, 0);
                            float y1 = nsvgConvertToPixels(grad->linear.y1, bounds.top, height, 0);
                            float x2 = nsvgConvertToPixels(grad->linear.x2, bounds.left, width, 0);
                            float y2 = nsvgConvertToPixels(grad->linear.y2, bounds.top, height, 0);
                            D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES linearProps = {};
                            linearProps.startPoint = D2D1::Point2F(x1, y1);
                            linearProps.endPoint = D2D1::Point2F(x2, y2);

                            SComPtr<ID2D1GradientStopCollection> pGradientStops;
                            pRT->CreateGradientStopCollection(stops, nstops, &pGradientStops);
                            if (pGradientStops)
                            {
                                SComPtr<ID2D1LinearGradientBrush> pLinearBrush;
                                pRT->CreateLinearGradientBrush(&linearProps, NULL, pGradientStops, &pLinearBrush);
                                if (pLinearBrush)
                                {
                                    pRT->FillGeometry(pCombinedFillGeometry, pLinearBrush, NULL);
                                    fillDrawn = true;
                                }
                            }
                        }
                        else
                        {
                            float cx = nsvgConvertToPixels(grad->radial.cx, bounds.left, width, 0);
                            float cy = nsvgConvertToPixels(grad->radial.cy, bounds.top, height, 0);
                            float radius = nsvgConvertToPixels(grad->radial.r, 0, (width + height)/2, 25);            

                            D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES radialProps = {};
                            radialProps.center = D2D1::Point2F(cx, cy);
                            radialProps.radiusX = radius;
                            radialProps.radiusY = radius;

                            SComPtr<ID2D1GradientStopCollection> pGradientStops;
                            pRT->CreateGradientStopCollection(stops, nstops, &pGradientStops);
                            if (pGradientStops)
                            {
                                SComPtr<ID2D1RadialGradientBrush> pRadialBrush;
                                pRT->CreateRadialGradientBrush(&radialProps, NULL, pGradientStops, &pRadialBrush);
                                if (pRadialBrush)
                                {
                                    pRT->FillGeometry(pCombinedFillGeometry, pRadialBrush, NULL);
                                    fillDrawn = true;
                                }
                            }
                        }
                    }
                }
            }
            else if (order == NSVG_PAINT_STROKE && shape->stroke.type != NSVG_PAINT_NONE && shape->strokeWidth > 0)
            {
                D2D1_CAP_STYLE capStyle = D2D1_CAP_STYLE_FLAT;
                switch (shape->strokeLineCap)
                {
                case NSVG_CAP_BUTT:
                    capStyle = D2D1_CAP_STYLE_FLAT;
                    break;
                case NSVG_CAP_ROUND:
                    capStyle = D2D1_CAP_STYLE_ROUND;
                    break;
                case NSVG_CAP_SQUARE:
                    capStyle = D2D1_CAP_STYLE_SQUARE;
                    break;
                }

                D2D1_LINE_JOIN joinStyle = D2D1_LINE_JOIN_MITER;
                switch (shape->strokeLineJoin)
                {
                case NSVG_JOIN_MITER:
                    joinStyle = D2D1_LINE_JOIN_MITER;
                    break;
                case NSVG_JOIN_ROUND:
                    joinStyle = D2D1_LINE_JOIN_ROUND;
                    break;
                case NSVG_JOIN_BEVEL:
                    joinStyle = D2D1_LINE_JOIN_BEVEL;
                    break;
                }

                D2D1_STROKE_STYLE_PROPERTIES strokeProps = {};
                strokeProps.startCap = capStyle;
                strokeProps.endCap = capStyle;
                strokeProps.dashCap = capStyle;
                strokeProps.lineJoin = joinStyle;
                strokeProps.miterLimit = shape->miterLimit;
                strokeProps.dashStyle = D2D1_DASH_STYLE_SOLID;
                strokeProps.dashOffset = shape->strokeDashOffset;

                const FLOAT* dashes = NULL;
                UINT32 dashCount = 0;
                if (shape->strokeDashCount > 0)
                {
                    strokeProps.dashStyle = D2D1_DASH_STYLE_CUSTOM;
                    dashes = shape->strokeDashArray;
                    dashCount = shape->strokeDashCount;
                }

                SComPtr<ID2D1StrokeStyle> pStrokeStyle;
                pFactory->CreateStrokeStyle(&strokeProps, dashes, dashCount, &pStrokeStyle);

                // Handle stroke with gradient support
                if (shape->stroke.type == NSVG_PAINT_COLOR)
                {
                    SComPtr<ID2D1SolidColorBrush> pStrokeBrush;
                    pRT->CreateSolidColorBrush(nsvgPaintToD2DColor(&shape->stroke, opacity), &pStrokeBrush);
                    if (pStrokeBrush)
                        pRT->DrawGeometry(pGeometry, pStrokeBrush, shape->strokeWidth, pStrokeStyle);
                }
                else if (shape->stroke.type == NSVG_PAINT_LINEAR_GRADIENT || shape->stroke.type == NSVG_PAINT_RADIAL_GRADIENT)
                {
                    NSVGgradient *grad = shape->stroke.gradient;
                    if (grad && grad->nstops > 0)
                    {
                        int nstops = grad->nstops > 8 ? 8 : grad->nstops;
                        D2D1_GRADIENT_STOP stops[8];
                        for (int i = 0; i < nstops; i++)
                        {
                            stops[i].position = grad->stops[i].offset;
                            stops[i].color = nsvgColorToD2DColor(grad->stops[i].color, opacity);
                        }

                        // Get path bounds for gradient calculation
                        D2D1_RECT_F bounds;
                        pGeometry->GetBounds(NULL, &bounds);
                        float width = bounds.right - bounds.left;
                        float height = bounds.bottom - bounds.top;

                        if (shape->stroke.type == NSVG_PAINT_LINEAR_GRADIENT)
                        {
                            // Calculate gradient points based on transform
                            float x1 = nsvgConvertToPixels(grad->linear.x1, bounds.left, width, 0);
                            float y1 = nsvgConvertToPixels(grad->linear.y1, bounds.top, height, 0);
                            float x2 = nsvgConvertToPixels(grad->linear.x2, bounds.left, width, 0);
                            float y2 = nsvgConvertToPixels(grad->linear.y2, bounds.top, height, 0);
                            D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES linearProps = {};
                            linearProps.startPoint = D2D1::Point2F(x1, y1);
                            linearProps.endPoint = D2D1::Point2F(x2, y2);

                            SComPtr<ID2D1GradientStopCollection> pGradientStops;
                            pRT->CreateGradientStopCollection(stops, nstops, &pGradientStops);
                            if (pGradientStops)
                            {
                                SComPtr<ID2D1LinearGradientBrush> pLinearBrush;
                                pRT->CreateLinearGradientBrush(&linearProps, NULL, pGradientStops, &pLinearBrush);
                                if (pLinearBrush)
                                {
                                    pRT->DrawGeometry(pGeometry, pLinearBrush, shape->strokeWidth, pStrokeStyle);
                                }
                            }
                        }
                        else // RADIAL_GRADIENT
                        {
                            float cx = nsvgConvertToPixels(grad->radial.cx, bounds.left, width, 0);
                            float cy = nsvgConvertToPixels(grad->radial.cy, bounds.top, height, 0);
                            float radius = nsvgConvertToPixels(grad->radial.r, 0, (width + height)/2, 25);

                            D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES radialProps = {};
                            radialProps.center = D2D1::Point2F(cx, cy);
                            radialProps.radiusX = radius;
                            radialProps.radiusY = radius;

                            SComPtr<ID2D1GradientStopCollection> pGradientStops;
                            pRT->CreateGradientStopCollection(stops, nstops, &pGradientStops);
                            if (pGradientStops)
                            {
                                SComPtr<ID2D1RadialGradientBrush> pRadialBrush;
                                pRT->CreateRadialGradientBrush(&radialProps, NULL, pGradientStops, &pRadialBrush);
                                if (pRadialBrush)
                                {
                                    pRT->DrawGeometry(pGeometry, pRadialBrush, shape->strokeWidth, pStrokeStyle);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Restore the render target state if a clipPath was applied
    if (hasClipPath)
    {
        pRT->PopLayer();
    }
}

static void renderNSVGtext(ID2D1RenderTarget *pRT, IDWriteFactory *pWriteFactory, const NSVGtext *text, BYTE byAlpha, LPCRECT prcSrc)
{
    if (!text || !pRT || !pWriteFactory || text->text[0] == '\0')
        return;

    float fontSize = text->fontSize;
    if (fontSize <= 0)
        fontSize = 16.0f;

    DWRITE_FONT_WEIGHT fontWeight = text->fontWeight >= 7 ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL;
    DWRITE_FONT_STYLE fontStyle = (text->fontStyle == 1 || text->fontStyle == 2) ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL;

    SComPtr<IDWriteTextFormat> pTextFormat;
    HRESULT hr = pWriteFactory->CreateTextFormat(S_CA2W(text->fontFamily), NULL, fontWeight, fontStyle, DWRITE_FONT_STRETCH_NORMAL, fontSize, L"", &pTextFormat);
    if (FAILED(hr) || !pTextFormat)
        return;

    pTextFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    pTextFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

    SStringW strText = S_CA2W(text->text, CP_UTF8);
    if (strText.IsEmpty())
        return;

    SComPtr<IDWriteTextLayout> pTextLayout;
    hr = pWriteFactory->CreateTextLayout(strText, strText.GetLength(), pTextFormat, 10000.0f, 10000.0f, &pTextLayout);
    if (FAILED(hr) || !pTextLayout)
        return;

    UINT32 textLength = (UINT32)strText.GetLength();
    if (!nsvgTextIntersectsSrcRect(text, pTextLayout, textLength, prcSrc))
        return;

    DWRITE_TEXT_METRICS metrics = {};
    if (FAILED(pTextLayout->GetMetrics(&metrics)))
        return;

    float baseline = nsvgGetTextBaseline(pTextLayout, metrics);

    float x = text->x;
    float y = text->y;
    switch (text->anchor)
    {
    case NSVG_ANCHOR_MIDDLE:
        x -= metrics.widthIncludingTrailingWhitespace / 2.0f;
        break;
    case NSVG_ANCHOR_END:
        x -= metrics.widthIncludingTrailingWhitespace;
        break;
    default:
        break;
    }

    float opacity = text->opacity * (byAlpha / 255.0f);
    SComPtr<ID2D1SolidColorBrush> pTextBrush;
    pRT->CreateSolidColorBrush(nsvgColorToD2DColor(text->fillColor, opacity), &pTextBrush);
    if (!pTextBrush)
        return;

    D2D1::Matrix3x2F textMatrix(text->xform[0], text->xform[1], text->xform[2], text->xform[3], text->xform[4], text->xform[5]);
    bool hasTransform = textMatrix.IsIdentity() ? false : true;

    if (hasTransform)
    {
        float localX = 0.0f;
        float localY = -baseline;
        switch (text->anchor)
        {
        case NSVG_ANCHOR_MIDDLE:
            localX -= metrics.widthIncludingTrailingWhitespace / 2.0f;
            break;
        case NSVG_ANCHOR_END:
            localX -= metrics.widthIncludingTrailingWhitespace;
            break;
        default:
            break;
        }

        D2D1_MATRIX_3X2_F oldTransform;
        pRT->GetTransform(&oldTransform);
        pRT->SetTransform(textMatrix * oldTransform);
        pRT->DrawTextLayout(D2D1::Point2F(localX, localY), pTextLayout, pTextBrush);
        pRT->SetTransform(oldTransform);
    }
    else
    {
        pRT->DrawTextLayout(D2D1::Point2F(x, y - baseline), pTextLayout, pTextBrush);
    }
}

HRESULT SRenderTarget_D2D::DrawSVG(ISvgObj *pSvgObj, LPCRECT pRect, LPCRECT prcSrc, BYTE byAlpha)
{
    if (!pSvgObj || !pRect)
        return E_INVALIDARG;
    if (!m_rt)
        return E_FAIL;

    NSVGimage *pSvg = (NSVGimage *)pSvgObj->GetPtr();
    if (!pSvg)
        return E_INVALIDARG;
    int nDstWidth = pRect->right - pRect->left;
    int nDstHeight = pRect->bottom - pRect->top;
    float dstWidth = (float)nDstWidth;
    float dstHeight = (float)nDstHeight;

    if (m_xferMode == kSrcOver_Mode)
    {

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

        if (srcWidth <= 0 || srcHeight <= 0)
        {
            srcWidth = (float)(pRect->right - pRect->left);
            srcHeight = (float)(pRect->bottom - pRect->top);
        }

        float scaleX = dstWidth / srcWidth;
        float scaleY = dstHeight / srcHeight;
        float tx = (float)pRect->left;
        float ty = (float)pRect->top;

        SRenderFactory_D2D *pFactoryD2D = (SRenderFactory_D2D *)(IRenderFactory *)m_pRenderFactory;
        ID2D1Factory *pFactory = toD2DFac(m_pRenderFactory);
        IDWriteFactory *pWriteFactory = pFactoryD2D->GetDWriteFactory();

        SComPtr<ID2D1DrawingStateBlock> stateBlock;
        pFactory->CreateDrawingStateBlock(NULL, NULL, &stateBlock);
        m_rt->SaveDrawingState(stateBlock);

        D2D1_RECT_F clipRect = D2D1::RectF(tx, ty, tx + dstWidth, ty + dstHeight);
        m_rt->PushAxisAlignedClip(clipRect, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

        D2D1_MATRIX_3X2_F oldTransform;
        m_rt->GetTransform(&oldTransform);
        D2D1::Matrix3x2F oldTransformMatrix(oldTransform._11, oldTransform._12, oldTransform._21, oldTransform._22, oldTransform._31, oldTransform._32);
        D2D1::Matrix3x2F globalTransform = D2D1::Matrix3x2F::Translation(-srcX, -srcY) * D2D1::Matrix3x2F::Scale(scaleX, scaleY) * D2D1::Matrix3x2F::Translation(tx, ty) * oldTransformMatrix;
        m_rt->SetTransform(globalTransform);

        for (NSVGshape *shape = pSvg->shapes; shape != NULL; shape = shape->next)
            renderNSVGshape(m_rt, pFactory, pSvg, shape, byAlpha, prcSrc);

        for (NSVGtext *text = pSvg->texts; text != NULL; text = text->next)
            renderNSVGtext(m_rt, pWriteFactory, text, byAlpha, prcSrc);

        m_rt->PopAxisAlignedClip();
        m_rt->RestoreDrawingState(stateBlock);
    }
    else
    {
        IRenderTarget *pTempRT = NULL;
        if (!m_pRenderFactory->CreateRenderTarget(&pTempRT, nDstWidth, nDstHeight))
            return E_FAIL;
        SRenderTarget_D2D *pTempRT_D2D = static_cast<SRenderTarget_D2D *>(pTempRT);
        pTempRT_D2D->BeginDraw();
        RECT rcDst = { 0, 0, nDstWidth, nDstHeight };
        pTempRT_D2D->DrawSVG(pSvgObj, &rcDst, prcSrc, 0xFF);
        pTempRT_D2D->EndDraw();
        SBitmap_D2D *pTempBmp = static_cast<SBitmap_D2D *>(pTempRT_D2D->m_curBmp);
        DrawBitmap(pRect,pTempBmp,0,0,byAlpha);
        pTempRT->Release();
    }
    return S_OK;
}

//////////////////////////////////////////////////////////////////////////
namespace RENDER_D2D
{
BOOL SCreateInstance(IObjRef **ppRenderFactory)
{
    *ppRenderFactory = new SRenderFactory_D2D;
    return TRUE;
}
} // namespace RENDER_D2D

//////////////////////////////////////////////////////////////////////////
SClipStack::SClipStack(IRenderFactory *pRenderFactory, int nWid, int nHei)
{
    m_fac = pRenderFactory;
    SAutoRefPtr<IRegionS> rgnInit;
    m_fac->CreateRegion((IRegionS **)&rgnInit);
    RECT rc = { 0, 0, nWid, nHei };
    rgnInit->CombineRect(&rc, RGN_COPY);
    LayerInfo info = { rgnInit, false };
    m_stack.AddTail(info);
}

void SClipStack::PushClipRect(LPCRECT pRect, UINT mode)
{
    SRegion_D2D rgn(m_fac);
    rgn.CombineRect(pRect, RGN_COPY);
    SAutoRefPtr<IRegionS> rgn2 = CombineRegion(&rgn, mode);
    LayerInfo layer = { rgn2, false };
    m_stack.AddTail(layer);
}

SAutoRefPtr<IRegionS> SClipStack::CombineRegion(IRegionS *rgn, UINT mode)
{
    LayerInfo &layer = m_stack.GetTail();
    SAutoRefPtr<IRegionS> rgnTmp;
    m_fac->CreateRegion(&rgnTmp);
    rgnTmp->CombineRgn(layer.rgn, RGN_COPY);
    rgnTmp->CombineRgn(rgn, mode);
    return rgnTmp;
}

void SClipStack::PushClipRegion(SAutoRefPtr<IRegionS> rgn, UINT mode)
{
    SAutoRefPtr<IRegionS> rgn2 = CombineRegion(rgn, mode);
    LayerInfo layer = { rgn2, true };
    m_stack.AddTail(layer);
}

bool SClipStack::PopClip()
{
    SASSERT(m_stack.GetCount() >= 2);
    return m_stack.RemoveTail().bLayer;
}

SAutoRefPtr<IRegionS> SClipStack::GetRegion() const
{
    return m_stack.GetTail().rgn;
}

int SClipStack::GetLayerCount() const
{
    return (int)m_stack.GetCount();
}

//////////////////////////////////////////////////////////////////////////
SPath_D2D::SPath_D2D(IRenderFactory *pRenderFac)
    : TD2DRenderObjImpl<IPathS, OT_PATH>(pRenderFac)
    , m_fillType(kWinding_FillType)
    , m_bFigureOpen(FALSE)
{
    reset();
}

FillType SPath_D2D::getFillType(THIS) const
{
    return m_fillType;
}

void SPath_D2D::setFillType(THIS_ FillType ft)
{
    m_fillType = ft;
    if (m_sink)
    {
        D2D1_FILL_MODE fillMode = ft == kWinding_FillType ? D2D1_FILL_MODE_WINDING : D2D1_FILL_MODE_ALTERNATE;
        m_sink->SetFillMode(fillMode);
    }
}

void SPath_D2D::reset(THIS)
{
    ID2D1Factory *pFac = toD2DFac(GetRenderFactory());
    m_sink = NULL;
    m_path = NULL;
    HRESULT hr = pFac->CreatePathGeometry(&m_path);
    m_bFigureOpen = FALSE;
    hr = m_path->Open(&m_sink);
    if (m_sink)
    {
        D2D1_FILL_MODE fillMode = m_fillType == kWinding_FillType ? D2D1_FILL_MODE_WINDING : D2D1_FILL_MODE_ALTERNATE;
        m_sink->SetFillMode(fillMode);
    }
    m_geometry = m_path;
}

BOOL SPath_D2D::isEmpty(THIS) const
{
    UINT32 nSegCount = 0;
    m_path->GetSegmentCount(&nSegCount);
    return nSegCount == 0;
}

void SPath_D2D::getBounds(CTHIS_ LPRECT prc) const
{
    D2D1_RECT_F rc;
    HRESULT hr = m_path->GetBounds(NULL, &rc);
    if (SUCCEEDED(hr))
    {
        prc->left = rc.left;
        prc->top = rc.top;
        prc->right = rc.right;
        prc->bottom = rc.bottom;
    }
}

void SPath_D2D::moveTo(THIS_ float x, float y)
{
    if (m_bFigureOpen)
        endFigure(FALSE);
    beginFigure(x, y, TRUE);
}

void SPath_D2D::rMoveTo(THIS_ float dx, float dy)
{
    moveTo(m_lastPt.x + dx, m_lastPt.y + dy);
}

void SPath_D2D::lineTo(THIS_ float x, float y)
{
    if (!m_bFigureOpen)
        return;
    D2D1_POINT_2F pt = { x, y };
    m_sink->AddLine(pt);
    m_lastPt = pt;
}

void SPath_D2D::rLineTo(THIS_ float dx, float dy)
{
    lineTo(m_lastPt.x + dx, m_lastPt.y + dy);
}

void SPath_D2D::quadTo(THIS_ float x1, float y1, float x2, float y2)
{
    if (!m_bFigureOpen)
        return;
    D2D1_QUADRATIC_BEZIER_SEGMENT bezier;
    bezier.point1.x = x1;
    bezier.point1.y = y1;
    bezier.point2.x = x2;
    bezier.point2.y = y2;
    m_sink->AddQuadraticBezier(&bezier);
    m_lastPt = bezier.point2;
}

void SPath_D2D::rQuadTo(THIS_ float dx1, float dy1, float dx2, float dy2)
{
    quadTo(m_lastPt.x + dx1, m_lastPt.y + dy1, m_lastPt.x + dx2, m_lastPt.y + dy2);
}

void SPath_D2D::conicTo(THIS_ float x1, float y1, float x2, float y2, float w)
{
    if (!m_bFigureOpen)
        return;

    D2D1_POINT_2F controlPoint = { x1, y1 }; // 控制点
    D2D1_POINT_2F endPoint = { x2, y2 };     // 结束点

    D2D1_POINT_2F diff = { controlPoint.x - m_lastPt.x, controlPoint.y - m_lastPt.y };
    endPoint.x = m_lastPt.x + diff.x * (1.0f - w);
    endPoint.y = m_lastPt.y + diff.y * (1.0f - w);

    // 添加贝塞尔曲线
    m_sink->AddBezier(D2D1::BezierSegment(controlPoint, controlPoint, endPoint));
}

void SPath_D2D::rConicTo(THIS_ float dx1, float dy1, float dx2, float dy2, float w)
{
    conicTo(m_lastPt.x + dx1, m_lastPt.y + dy1, m_lastPt.x + dx2, m_lastPt.y + dy2, 2);
}

void SPath_D2D::cubicTo(THIS_ float x1, float y1, float x2, float y2, float x3, float y3)
{
    if (!m_bFigureOpen)
        return;
    D2D1_BEZIER_SEGMENT bezier;
    bezier.point1.x = x1;
    bezier.point1.y = y1;
    bezier.point2.x = x2;
    bezier.point2.y = y2;
    bezier.point3.x = x3;
    bezier.point3.y = y3;
    m_sink->AddBezier(&bezier);
    m_lastPt = bezier.point3;
}

void SPath_D2D::rCubicTo(THIS_ float dx1, float dy1, float dx2, float dy2, float dx3, float dy3)
{
    cubicTo(m_lastPt.x + dx1, m_lastPt.y + dy1, m_lastPt.x + dx2, m_lastPt.y + dy2, m_lastPt.x + dx3, m_lastPt.y + dy3);
}

static inline double radians(double degrees)
{
    return degrees * M_PI / 180;
}

void SPath_D2D::close(THIS)
{
    if (m_bFigureOpen)
        endFigure(FALSE);
    m_sink->Close();
    m_sink = NULL;
}

void SPath_D2D::addRect(THIS_ const RECT *rect, Direction dir /*= kCW_Direction*/)
{
    addRect2(rect->left, rect->top, rect->right, rect->bottom, dir);
}

void SPath_D2D::addRect2(THIS_ float left, float top, float right, float bottom, Direction dir /* = kCW_Direction*/)
{
    if (!m_sink)
        return;
    D2D1_POINT_2F points[4] = { { right, top }, { right, bottom }, { left, bottom }, { left, top } };
    if (m_bFigureOpen && (m_lastPt.x != left || m_lastPt.y != top))
    {
        endFigure(FALSE);
    }
    if (!m_bFigureOpen)
    {
        beginFigure(left, top, TRUE);
    }
    m_sink->AddLine(points[0]);
    m_sink->AddLine(points[1]);
    m_sink->AddLine(points[2]);
    m_sink->AddLine(points[3]);
    m_lastPt = points[3];
}

void SPath_D2D::addOval(THIS_ const RECT *oval, Direction dir /*= kCW_Direction*/)
{
    addOval2(oval->left, oval->top, oval->right, oval->bottom, dir);
}

void SPath_D2D::addOval2(THIS_ float left, float top, float right, float bottom, Direction dir /*= kCW_Direction*/)
{
    if (!m_sink)
        return;
    D2D1_RECT_F r = { left, top, right, bottom };
    D2D1_POINT_2F ptTop = { r.left, r.top };
    ptTop.x += (r.right - r.left) / 2.;
    D2D1_POINT_2F ptBottom = { r.left, r.bottom };
    ptBottom.x += (r.right - r.left) / 2.;
    if (m_bFigureOpen && (m_lastPt.x != r.left || m_lastPt.y != r.top))
    {
        endFigure(FALSE);
    }
    if (!m_bFigureOpen)
    {
        beginFigure(ptTop.x, ptTop.y, TRUE);
    }
    D2D1_ARC_SEGMENT arc = D2D1::ArcSegment(ptBottom, D2D1::SizeF((r.right - r.left) / 2.f, (r.bottom - r.top) / 2.f), 180.f, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL);
    m_sink->AddArc(arc);
    arc.point = ptTop;
    m_sink->AddArc(arc);
    m_lastPt = ptTop;
}

void SPath_D2D::addCircle(THIS_ float x, float y, float radius, Direction dir /*= kCW_Direction*/)
{
    addOval2(x - radius, y - radius, x + radius, y + radius, dir);
}

void SPath_D2D::addArc(THIS_ const RECT *oval, float startAngle, float sweepAngle)
{
    addArc2(oval->left, oval->top, oval->right, oval->bottom, startAngle, sweepAngle);
}

D2D1_POINT_2F SPath_D2D::getArcStart(THIS_ float left, float top, float right, float bottom, float _startAngle, float sweepAngle)
{
    bool clockwise = sweepAngle > 0;
    double startAngle = radians(_startAngle);
    double endAngle = radians(_startAngle + sweepAngle);
    D2D1_RECT_F rc = { left, top, right, bottom };

    D2D1_POINT_2F center = { (right - left) / 2.0f, (bottom - top) / 2.0f };
    if (center.x != center.y)
    {
        startAngle = atan2(sin(startAngle) * center.x, cos(startAngle) * center.y);
        endAngle = atan2(sin(endAngle) * center.x, cos(endAngle) * center.y);
    }
    D2D1_POINT_2F start;
    start.x = rc.left + center.x + center.x * cos(startAngle);
    start.y = rc.top + center.y + center.y * sin(startAngle);
    return start;
}

void SPath_D2D::addArc2(THIS_ float left, float top, float right, float bottom, float _startAngle, float sweepAngle)
{
    bool clockwise = sweepAngle > 0;
    double startAngle = radians(_startAngle);
    double endAngle = radians(_startAngle + sweepAngle);
    D2D1_RECT_F rc = { left, top, right, bottom };

    D2D1_POINT_2F center = { (right - left) / 2.0f, (bottom - top) / 2.0f };
    if (center.x != center.y)
    {
        startAngle = atan2(sin(startAngle) * center.x, cos(startAngle) * center.y);
        endAngle = atan2(sin(endAngle) * center.x, cos(endAngle) * center.y);
    }
    D2D1_POINT_2F start;
    start.x = rc.left + center.x + center.x * cos(startAngle);
    start.y = rc.top + center.y + center.y * sin(startAngle);

    if (m_bFigureOpen && (m_lastPt.x != start.x || m_lastPt.y != start.y))
    {
        endFigure(FALSE);
    }
    if (!m_bFigureOpen)
    {
        beginFigure(start.x, start.y, TRUE);
    }

    double sweepangle = endAngle - startAngle;
    if (clockwise)
    {
        // sweepangle positive
        while (sweepangle < 0.0)
            sweepangle += 2 * M_PI;
        while (sweepangle > 2 * M_PI)
            sweepangle -= 2 * M_PI;
    }
    else
    {
        // sweepangle negative
        while (sweepangle > 0.0)
            sweepangle -= 2 * M_PI;
        while (sweepangle < -2 * M_PI)
            sweepangle += 2 * M_PI;
    }

    D2D1_POINT_2F endPoint;
    endPoint.x = rc.left + center.x + center.x * cos(endAngle);
    endPoint.y = rc.top + center.y + center.y * sin(endAngle);

    D2D1_ARC_SEGMENT arc;
    arc.size.width = (rc.right - rc.left) / 2;
    arc.size.height = (rc.bottom - rc.top) / 2;
    arc.rotationAngle = 0;
    arc.sweepDirection = clockwise ? D2D1_SWEEP_DIRECTION_CLOCKWISE : D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE;
    arc.point = endPoint;
    arc.arcSize = fabs(sweepangle) <= M_PI ? D2D1_ARC_SIZE_SMALL : D2D1_ARC_SIZE_LARGE;
    m_sink->AddArc(arc);
    m_lastPt = endPoint;
}

void SPath_D2D::addRoundRect(THIS_ const RECT *rect, float rx, float ry, Direction dir /* = kCW_Direction*/)
{
    addRoundRect2(rect->left, rect->top, rect->right, rect->bottom, rx, ry, dir);
}

void SPath_D2D::addRoundRect2(THIS_ float left, float top, float right, float bottom, float rx, float ry, Direction dir /* = kCW_Direction*/)
{
    if (!m_sink)
        return;

    if (rx == 0 && ry == 0)
        return addRect2(left, top, right, bottom, dir);

    if (m_bFigureOpen)
    {
        endFigure(FALSE);
    }
    beginFigure(right - rx, top, TRUE);
    addArc2(right - 2.0 * rx, top, right, top + 2.0 * ry, 270., 90.);
    addArc2(right - 2.0 * rx, bottom - 2.0 * ry, right, bottom, 0., 90.);
    addArc2(left, bottom - 2.0 * ry, left + 2.0 * rx, bottom, 90., 90.);
    addArc2(left, top, left + 2.0 * rx, top + 2.0 * ry, 180., 90.);
    lineTo(right - rx, top);
}

void SPath_D2D::addPoly(THIS_ const POINT pts[], int count, BOOL bClose)
{
    moveTo(pts[0].x, pts[0].y);
    for (int i = 1; i < count; i++)
    {
        D2D1_POINT_2F pt = toPointF(pts[i]);
        lineTo(pts[i].x, pts[i].y);
    }
    if (bClose)
    {
        lineTo(pts[0].x, pts[0].y);
    }
}

void SPath_D2D::offset(THIS_ float dx, float dy)
{
    // If figure is still open, close it first
    if (m_sink)
    {
        close();
    }

    // If geometry is empty, nothing to offset
    if (!m_geometry)
        return;

    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);

    // 检查是否已经是 TransformedGeometry
    ID2D1TransformedGeometry *tg = NULL;
    HRESULT hr = m_geometry->QueryInterface(IID_ID2D1TransformedGeometry, (void **)&tg);

    if (SUCCEEDED(hr) && tg)
    {
        // 如果已经是 TransformedGeometry，获取其源几何图形和变换矩阵
        SComPtr<ID2D1Geometry> sourceGeometry;
        tg->GetSourceGeometry(&sourceGeometry);

        D2D1_MATRIX_3X2_F transform;
        tg->GetTransform(&transform);

        // 计算新的变换矩阵（累积之前的变换）
        D2D1_MATRIX_3X2_F newTransform = transform * D2D1::Matrix3x2F::Translation(dx, dy);

        // 创建新的 TransformedGeometry，直接基于原始几何图形
        SComPtr<ID2D1TransformedGeometry> newTg;
        if (SUCCEEDED(fac->CreateTransformedGeometry(sourceGeometry, newTransform, &newTg)))
        {
            m_geometry = newTg;
        }
        tg->Release();
    }
    else
    {
        // 如果不是 TransformedGeometry，创建新的
        SComPtr<ID2D1TransformedGeometry> newTg;
        if (!SUCCEEDED(fac->CreateTransformedGeometry(m_geometry, Matrix3x2F::Translation(dx, dy), &newTg)))
            return;
        m_geometry = newTg;
    }
}

void SPath_D2D::transform(THIS_ const IxForm *form)
{
    if (m_sink)
        return;

    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    const float *matrix = form->fMat;
    Matrix3x2F xForm(matrix[kMScaleX], matrix[kMSkewY], matrix[kMSkewX], matrix[kMScaleY], matrix[kMTransX], matrix[kMTransY]);

    SComPtr<ID2D1TransformedGeometry> tg;
    if (!SUCCEEDED(fac->CreateTransformedGeometry(m_geometry, xForm, &tg)))
        return;
    m_geometry = tg;
}

BOOL SPath_D2D::getLastPt(THIS_ fPoint *lastPt) const
{
    lastPt->fX = m_lastPt.x;
    lastPt->fY = m_lastPt.y;
    return TRUE;
}

void SPath_D2D::addString(THIS_ LPCTSTR pszText, int nLen, float x, float y, const IFontS *pFont)
{
    if (!pFont || !pszText || nLen <= 0)
        return;

    SRenderFactory_D2D *pFactoryD2D = (SRenderFactory_D2D *)GetRenderFactory();
    ID2D1Factory *pD2DFac = pFactoryD2D->GetD2D1Factory();
    IDWriteFactory *pDWriteFac = pFactoryD2D->GetDWriteFactory();

    if (!pD2DFac || !pDWriteFac)
        return;

    // Get the text format from the font
    SFont_D2D *pFont2D = (SFont_D2D *)pFont;
    IDWriteTextFormat *pTextFormat = pFont2D->GetFont();
    if (!pTextFormat)
        return;

    // DirectWrite 只接受 UTF-16；Windows ANSI/MBCS 构建的 LPCTSTR 需先转宽串。
#if defined(_UNICODE)
    const WCHAR *pszW = pszText;
    const int nWLen = nLen;
#else
    const SStringW strW = S_CT2W(SStringT(pszText, nLen));
    const WCHAR *pszW = strW;
    const int nWLen = strW.GetLength();
#endif
    // Create text layout to get text metrics
    SComPtr<IDWriteTextLayout> pTextLayout;
    HRESULT hr = pDWriteFac->CreateTextLayout(pszW, nWLen, pTextFormat, 10000.0f, 10000.0f, &pTextLayout);
    if (FAILED(hr) || !pTextLayout)
        return;

    // Get text metrics to create bounding box
    DWRITE_TEXT_METRICS textMetrics;
    hr = pTextLayout->GetMetrics(&textMetrics);
    if (FAILED(hr))
        return;

    // Create a rectangular path geometry from text bounds
    SComPtr<ID2D1PathGeometry> pTextPath;
    hr = pD2DFac->CreatePathGeometry(&pTextPath);
    if (FAILED(hr) || !pTextPath)
        return;

    SComPtr<ID2D1GeometrySink> pTextSink;
    hr = pTextPath->Open(&pTextSink);
    if (FAILED(hr) || !pTextSink)
        return;

    // Create rectangle geometry for text bounds
    float width = textMetrics.width;
    float height = textMetrics.height;

    if (width > 0 && height > 0)
    {
        D2D1_POINT_2F pt1 = { 0, 0 };
        D2D1_POINT_2F pt2 = { width, 0 };
        D2D1_POINT_2F pt3 = { width, height };
        D2D1_POINT_2F pt4 = { 0, height };

        pTextSink->BeginFigure(pt1, D2D1_FIGURE_BEGIN_FILLED);
        pTextSink->AddLine(pt2);
        pTextSink->AddLine(pt3);
        pTextSink->AddLine(pt4);
        pTextSink->EndFigure(D2D1_FIGURE_END_CLOSED);
    }

    hr = pTextSink->Close();
    if (FAILED(hr))
        return;

    // Apply translation to position the text
    if (x != 0.0f || y != 0.0f)
    {
        SComPtr<ID2D1TransformedGeometry> tg;
        if (!SUCCEEDED(pD2DFac->CreateTransformedGeometry(pTextPath, Matrix3x2F::Translation(x, y), &tg)))
            return;
        pTextPath = tg;
    }

    // Combine with existing geometry
    if (m_bFigureOpen)
        endFigure(FALSE);

    if (!m_geometry || isEmpty())
    {
        m_geometry = pTextPath;
        if (!m_path)
            m_path = pTextPath;
    }
    else
    {
        // Combine current geometry with text geometry
        ID2D1Factory *fac = toD2DFac(GetRenderFactory());
        SComPtr<ID2D1PathGeometry> pCombined;
        hr = fac->CreatePathGeometry(&pCombined);
        if (FAILED(hr))
            return;

        SComPtr<ID2D1GeometrySink> pCombinedSink;
        hr = pCombined->Open(&pCombinedSink);
        if (FAILED(hr))
            return;

        hr = m_geometry->CombineWithGeometry(pTextPath, D2D1_COMBINE_MODE_UNION, NULL, D2D1_DEFAULT_FLATTENING_TOLERANCE, pCombinedSink);

        if (FAILED(hr))
            return;

        hr = pCombinedSink->Close();
        if (FAILED(hr))
            return;

        m_path = pCombined;
        m_geometry = pCombined;
    }
}

IPathS *SPath_D2D::clone(CTHIS) const
{
    if (!m_path)
        return NULL;

    // Create a new path object
    SPath_D2D *pNewPath = new SPath_D2D(m_pRenderFactory);
    if (!pNewPath)
        return NULL;

    // Clone the path geometry
    ID2D1Factory *fac = toD2DFac(m_pRenderFactory);
    SComPtr<ID2D1PathGeometry> pNewPathGeometry;
    HRESULT hr = fac->CreatePathGeometry(&pNewPathGeometry);
    if (FAILED(hr) || !pNewPathGeometry)
    {
        pNewPath->Release();
        return NULL;
    }

    // Open sink to write geometry
    SComPtr<ID2D1GeometrySink> pSink;
    hr = pNewPathGeometry->Open(&pSink);
    if (FAILED(hr) || !pSink)
    {
        pNewPath->Release();
        return NULL;
    }

    // Copy the source path geometry into the new path using Stream
    hr = m_path->Stream(pSink);
    if (FAILED(hr))
    {
        pSink->Close();
        pNewPath->Release();
        return NULL;
    }

    // Close the sink
    hr = pSink->Close();
    if (FAILED(hr))
    {
        pNewPath->Release();
        return NULL;
    }

    // Set the cloned path properties
    pNewPath->m_path = pNewPathGeometry;
    pNewPath->m_geometry = pNewPathGeometry;
    pNewPath->m_fillType = m_fillType;
    pNewPath->m_lastPt = m_lastPt;
    pNewPath->m_bFigureOpen = FALSE; // cloned path should have no open figures

    return (IPathS *)pNewPath;
}

BOOL SPath_D2D::beginFigure(THIS_ float x, float y, BOOL bFill)
{
    if (!m_sink)
        return FALSE;
    if (m_bFigureOpen)
        return FALSE;
    m_lastPt.x = x;
    m_lastPt.y = y;
    m_sink->BeginFigure(m_lastPt, bFill ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
    m_bFigureOpen = TRUE;
    return TRUE;
}

BOOL SPath_D2D::endFigure(THIS_ BOOL bClose)
{
    if (!m_bFigureOpen)
        return FALSE;
    m_sink->EndFigure(bClose ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
    m_bFigureOpen = FALSE;
    return TRUE;
}

float SPath_D2D::getLength(CTHIS) const
{
    float pathLength = 0;
    HRESULT hr = m_path->ComputeLength(NULL, &pathLength);
    return pathLength;
}

BOOL SPath_D2D::getPosTan(CTHIS_ float distance, fPoint *pos, fPoint *vec) const
{
#if USE_D2D1_1
    D2D1_POINT_DESCRIPTION pointDescription;
    SComPtr<ID2D1PathGeometry1> path2;
    m_path->QueryInterface(IID_ID2D1PathGeometry1, (void **)&path2);
    if (!path2)
        return FALSE;
    // Call ComputePointAndSegmentAtLength with NULL transform on the original path
    // This works because the geometric query is always on the original path geometry
    HRESULT hr = path2->ComputePointAndSegmentAtLength(distance, 0, NULL, D2D1_DEFAULT_FLATTENING_TOLERANCE, &pointDescription);
    if (!SUCCEEDED(hr))
        return FALSE;
    pos->fX = pointDescription.point.x;
    pos->fY = pointDescription.point.y;

    vec->fX = pointDescription.unitTangentVector.x;
    vec->fY = pointDescription.unitTangentVector.y;
    return TRUE;
#else
    return FALSE;
#endif // USE_D2D1_1
}

BOOL SPath_D2D::hitTest(CTHIS_ float x, float y) const
{
    BOOL result = FALSE;
    D2D1_POINT_2F pt = { x, y };
    // Use m_geometry to account for any transformations applied to the path
    if (m_geometry)
    {
        m_geometry->FillContainsPoint(pt, NULL, &result);
    }
    else if (m_path)
    {
        m_path->FillContainsPoint(pt, NULL, &result);
    }
    return result;
}

BOOL SPath_D2D::hitTestStroke(CTHIS_ float x, float y, float strokeSize) const
{
    BOOL result = FALSE;
    D2D1_POINT_2F pt = { x, y };
    // Use m_geometry to account for any transformations applied to the path
    if (m_geometry)
    {
        m_geometry->StrokeContainsPoint(pt, strokeSize, NULL, NULL, D2D1_DEFAULT_FLATTENING_TOLERANCE, &result);
    }
    else if (m_path)
    {
        m_path->StrokeContainsPoint(pt, strokeSize, NULL, NULL, D2D1_DEFAULT_FLATTENING_TOLERANCE, &result);
    }
    return result;
}

BOOL SPath_D2D::op(CTHIS_ const IPathS *other, PathOP op, IPathS *out) SCONST
{
    if (!other || !out)
        return FALSE;

    // 获取other路径的几何对象
    ID2D1Geometry *pOtherGeometry = ((SPath_D2D *)other)->GetPath();
    if (!pOtherGeometry)
        return FALSE;

    // 将out转换为SPath_D2D对象
    SPath_D2D *pOutPath = (SPath_D2D *)out;
    if (!pOutPath)
        return FALSE;

    // 创建几何操作工厂
    ID2D1Factory *pFactory = ((SRenderFactory_D2D *)GetRenderFactory())->GetD2D1Factory();
    if (!pFactory)
        return FALSE;

    // 创建新的几何对象
    SComPtr<ID2D1PathGeometry> pNewGeometry;
    HRESULT hr = pFactory->CreatePathGeometry(&pNewGeometry);
    if (FAILED(hr) || !pNewGeometry)
        return FALSE;

    // 创建几何汇聚器
    SComPtr<ID2D1GeometrySink> pSink;
    hr = pNewGeometry->Open(&pSink);
    if (FAILED(hr) || !pSink)
        return FALSE;

    // 将PathOP转换为D2D1_COMBINE_MODE
    D2D1_COMBINE_MODE combineMode;
    switch (op)
    {
    case kDifference_PathOp:
        combineMode = D2D1_COMBINE_MODE_EXCLUDE;
        break;
    case kIntersect_PathOp:
        combineMode = D2D1_COMBINE_MODE_INTERSECT;
        break;
    case kUnion_PathOp:
        combineMode = D2D1_COMBINE_MODE_UNION;
        break;
    case kXOR_PathOp:
        combineMode = D2D1_COMBINE_MODE_XOR;
        break;
    case kReverseDifference_PathOp:
        // D2D1不直接支持反向差集，需要交换操作数
        // 交换m_path和pOtherGeometry的角色
        hr = pOtherGeometry->CombineWithGeometry(m_path, D2D1_COMBINE_MODE_EXCLUDE, NULL, D2D1_DEFAULT_FLATTENING_TOLERANCE, pSink);
        break;
    default:
        combineMode = D2D1_COMBINE_MODE_UNION;
        break;
    }

    // 执行几何操作
    if (op != kReverseDifference_PathOp)
    {
        hr = m_path->CombineWithGeometry(pOtherGeometry, combineMode, NULL, D2D1_DEFAULT_FLATTENING_TOLERANCE, pSink);
    }

    if (FAILED(hr))
    {
        pSink.Release();
        return FALSE;
    }

    // 关闭汇聚器
    hr = pSink->Close();
    if (FAILED(hr))
    {
        pSink.Release();
        return FALSE;
    }

    // 更新输出路径的几何对象
    pOutPath->m_path = pNewGeometry;
    // 注意：这里假设SPath_D2D有适当的成员变量来存储新的几何对象

    return TRUE;
}
SNSEND

EXTERN_C BOOL Render_D2D_SCreateInstance(IObjRef **ppRenderFactory)
{
    return SOUI::RENDER_D2D::SCreateInstance(ppRenderFactory);
}
