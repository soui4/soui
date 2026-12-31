// render-gdi.cpp : Defines the exported functions for the DLL application.
//

#include "render-gdi.h"
#include <math.h>
#include <tchar.h>
#include <algorithm>
#include <vector>
#include "GradientFillHelper.h"

#include <src/nanosvg.h>

SNSBEGIN

//////////////////////////////////////////////////////////////////////////
// SRenderFactory_GDI
SRenderFactory_Gdi::SRenderFactory_Gdi()
{

    LOGFONT lf = { 0 };
    lf.lfHeight = 20;
    _tcscpy(lf.lfFaceName, _T("simsun"));
    CreateFont(&m_defFont, &lf);
}

SRenderFactory_Gdi::~SRenderFactory_Gdi()
{
    m_defFont = NULL;
}

BOOL SRenderFactory_Gdi::CreateRenderTarget(IRenderTarget **ppRenderTarget, int nWid, int nHei)
{
    *ppRenderTarget = new SRenderTarget_GDI(this, nWid, nHei);
    return TRUE;
}

BOOL SRenderFactory_Gdi::CreateRenderTarget2(THIS_ IRenderTarget **ppRenderTarget, HWND hWnd)
{
    // A host window that does not need translucency draws straight into its
    // own canvas.  IsOffscreen() then returns FALSE and SHostWnd::
    // UpdatePresenter() skips the memRT -> window BitBlt, saving one full
    // dirty-area copy per frame (plus the offscreen bitmap itself).
    *ppRenderTarget = new SRenderTarget_GDI(this, hWnd);
    return TRUE;
}

BOOL SRenderFactory_Gdi::CreateFont(IFontS **ppFont, const LOGFONT *lf)
{
    *ppFont = new SFont_GDI(this, lf);
    return TRUE;
}

BOOL SRenderFactory_Gdi::CreateBitmap(IBitmapS **ppBitmap)
{
    *ppBitmap = new SBitmap_GDI(this);
    return TRUE;
}

BOOL SRenderFactory_Gdi::CreateRegion(IRegionS **ppRgn)
{
    *ppRgn = new SRegion_GDI(this);
    return TRUE;
}

BOOL SRenderFactory_Gdi::CreatePath(IPathS **ppPath)
{
    *ppPath = new SPath_GDI(this);
    return TRUE;
}

BOOL SRenderFactory_Gdi::CreatePathEffect(REFGUID guidEffect, IPathEffect **ppPathEffect)
{
    return FALSE;
}

void SRenderFactory_Gdi::SetImgDecoderFactory(IImgDecoderFactory *pImgDecoderFac)
{
    m_imgDecoderFactory = pImgDecoderFac;
}

IImgDecoderFactory *SRenderFactory_Gdi::GetImgDecoderFactory()
{
    return m_imgDecoderFactory;
}

//////////////////////////////////////////////////////////////////////////

HPEN SPen_GDI::GetPen()
{
    return m_hPen;
}

void SPen_GDI::SetColor(THIS_ COLORREF cr)
{
    m_cr = cr;
    UpdatePen();
}

COLORREF SPen_GDI::GetColor(THIS) SCONST
{
    return m_cr;
}

void SPen_GDI::SetStyle(THIS_ int nStyle)
{
    m_style = nStyle;
    UpdatePen();
}

int SPen_GDI::GetStyle(THIS) SCONST
{
    return m_style;
}

void SPen_GDI::SetWidth(THIS_ int nWid)
{
    m_nWidth = nWid;
    UpdatePen();
}

int SPen_GDI::GetWidth(THIS) SCONST
{
    return m_nWidth;
}

SPen_GDI::SPen_GDI(IRenderFactory *pRenderFac, int iStyle /*=PS_SOLID*/, COLORREF cr /*=0*/, int cWidth /*=1*/)
    : TGdiRenderObjImpl<IPenS, OT_PEN>(pRenderFac)
    , m_nWidth(cWidth)
    , m_style(iStyle)
    , m_cr(cr)
    , m_hPen(NULL)
{
    UpdatePen();
}

SPen_GDI::~SPen_GDI()
{
    DeleteObject(m_hPen);
}

void SPen_GDI::UpdatePen()
{
    if (m_hPen)
    {
        DeleteObject(m_hPen);
        m_hPen = NULL;
    }
    m_hPen = ::CreatePen(m_style, m_nWidth, m_cr);
}

//////////////////////////////////////////////////////////////////////////

const LOGFONT *SFont_GDI::LogFont() SCONST
{
    return &m_lf;
}

LPCTSTR SFont_GDI::FamilyName() SCONST
{
    return m_lf.lfFaceName;
}

int SFont_GDI::TextSize() SCONST
{
    return m_lf.lfHeight;
}

BOOL SFont_GDI::IsBold() SCONST
{
    return m_lf.lfWeight == FW_BOLD;
}

BOOL SFont_GDI::IsItalic() SCONST
{
    return m_lf.lfItalic;
}

BOOL SFont_GDI::IsUnderline() SCONST
{
    return m_lf.lfUnderline;
}

BOOL SFont_GDI::IsStrikeOut() SCONST
{
    return m_lf.lfStrikeOut;
}

BOOL SFont_GDI::UpdateFont(const LOGFONT *pLogFont)
{
    if (!m_hFont)
        return FALSE;
    DeleteObject(m_hFont);
    memcpy(&m_lf, pLogFont, sizeof(LOGFONT));
    m_hFont = CreateFontIndirect(&m_lf);
    return TRUE;
}

void SFont_GDI::SetProp(IXmlNode *pXmlNode)
{
}

SFont_GDI::SFont_GDI(IRenderFactory *pRenderFac, const LOGFONT *plf)
    : TGdiRenderObjImpl<IFontS, OT_FONT>(pRenderFac)
    , m_hFont(NULL)
{
    memcpy(&m_lf, plf, sizeof(LOGFONT));
    m_hFont = CreateFontIndirect(&m_lf);
}

SFont_GDI::~SFont_GDI()
{
    if (m_hFont)
        DeleteObject(m_hFont);
}

//////////////////////////////////////////////////////////////////////////

SBrush_GDI::SBrush_GDI(IRenderFactory *pRenderFac, HBITMAP hBmp, TileMode tileMode)
    : TGdiRenderObjImpl<IBrushS, OT_BRUSH>(pRenderFac)
    , m_brushType(Brush_Bitmap)
{
    m_hBrush = CreatePatternBrush2(hBmp, (TILEMODE)tileMode);
}

SBrush_GDI::SBrush_GDI(IRenderFactory *pRenderFac, COLORREF cr)
    : TGdiRenderObjImpl<IBrushS, OT_BRUSH>(pRenderFac)
    , m_cr(cr)
    , m_brushType(Brush_Color)
{
    m_hBrush = ::CreateSolidBrush(m_cr);
}

SBrush_GDI::SBrush_GDI(IRenderFactory *pRenderFac, const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha, TileMode tileMode)
    : TGdiRenderObjImpl<IBrushS, OT_BRUSH>(pRenderFac)
    , m_brushType(Brush_Shader)
{
    m_tileMode = tileMode;
    m_byAlpha = byAlpha;
    m_gradInfo = *info;
    m_arrGradItem.SetCount(nCount);
    memcpy(m_arrGradItem.GetData(), pGradients, sizeof(GradientItem) * nCount);
    m_hBrush = ::CreateGradientBrush((PGRADIENTITEM)pGradients, nCount, (PGRADIENTINFO)info, byAlpha, (TILEMODE)tileMode);
}

SBrush_GDI::~SBrush_GDI()
{
    if (m_hBrush)
        DeleteObject(m_hBrush);
}

//////////////////////////////////////////////////////////////////////////
//  SBitmap_GDI
HBITMAP SBitmap_GDI::CreateGDIBitmap(int nWid, int nHei, void **ppBits)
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

HRESULT SBitmap_GDI::Init(int nWid, int nHei, const LPVOID pBits /*=NULL*/)
{
    if (m_hBmp)
        DeleteObject(m_hBmp);
    LPVOID pBmpBits = NULL;
    m_hBmp = CreateGDIBitmap(nWid, nHei, &pBmpBits);
    if (m_hBmp)
    {
        if (UpdateDIBPixmap(m_hBmp, nWid, nHei, 32, nWid * 4, pBits))
            m_sz.cx = nWid, m_sz.cy = nHei;
    }
    return m_hBmp ? S_OK : E_OUTOFMEMORY;
}

HRESULT SBitmap_GDI::Init2(IImgFrame *pFrame)
{
    UINT nWid, nHei;
    pFrame->GetSize(&nWid, &nHei);
    if (m_hBmp)
        DeleteObject(m_hBmp);
    m_hBmp = CreateGDIBitmap(nWid, nHei, NULL);
    if (!m_hBmp)
        return E_OUTOFMEMORY;
    if (UpdateDIBPixmap(m_hBmp, nWid, nHei, 32, nWid * 4, pFrame->GetPixels()))
        m_sz.cx = nWid, m_sz.cy = nHei;
    return S_OK;
}

HRESULT SBitmap_GDI::LoadFromFile(LPCTSTR pszFileName)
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

HRESULT SBitmap_GDI::LoadFromMemory(const LPBYTE pBuf, size_t szLen)
{
    SAutoRefPtr<IImgX> imgDecoder;
    GetRenderFactory()->GetImgDecoderFactory()->CreateImgX(&imgDecoder);
    if (imgDecoder->LoadFromMemory(pBuf, szLen) == 0)
        return S_FALSE;
    return ImgFromDecoder(imgDecoder);
}

HRESULT SBitmap_GDI::ImgFromDecoder(IImgX *imgDecoder)
{
    IImgFrame *pFrame = imgDecoder->GetFrame(0);
    UINT nWid, nHei;
    pFrame->GetSize(&nWid, &nHei);
    m_sz.cx = nWid, m_sz.cy = nHei;

    if (m_hBmp)
        DeleteObject(m_hBmp);
    void *pBits = NULL;
    m_hBmp = CreateGDIBitmap(m_sz.cx, m_sz.cy, &pBits);

    if (!m_hBmp)
        return E_OUTOFMEMORY;
    UpdateDIBPixmap(m_hBmp, nWid, nHei, 32, nWid * 4, pFrame->GetPixels());
    return S_OK;
}

UINT SBitmap_GDI::Width() const
{
    return m_sz.cx;
}

UINT SBitmap_GDI::Height() const
{
    return m_sz.cy;
}

SIZE SBitmap_GDI::Size() const
{
    return m_sz;
}

LPVOID SBitmap_GDI::LockPixelBits()
{
    BITMAP bm;
    GetObject(m_hBmp, sizeof(bm), &bm);
    return bm.bmBits;
}

void SBitmap_GDI::UnlockPixelBits(LPVOID pBuf)
{
    MarkPixmapDirty(m_hBmp);
}

const LPVOID SBitmap_GDI::GetPixelBits() const
{
    BITMAP bm;
    GetObject(m_hBmp, sizeof(bm), &bm);
    return bm.bmBits;
}

HRESULT SBitmap_GDI::Clone(IBitmapS **ppClone) const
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

HRESULT SBitmap_GDI::Scale(IBitmapS **ppOutput, int nScale, FilterLevel filterLevel) SCONST
{
    int wid = MulDiv(Width(), nScale, 100);
    int hei = MulDiv(Height(), nScale, 100);
    return Scale2(ppOutput, wid, hei, filterLevel);
}

HRESULT SBitmap_GDI::Scale2(IBitmapS **pOutput, int nWid, int nHei, FilterLevel filterLevel) SCONST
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

HRESULT SBitmap_GDI::Save(LPCWSTR pszFileName, const LPVOID pFormat) SCONST
{
    LPBYTE pBits = (LPBYTE)GetPixelBits();
    return GetRenderFactory()->GetImgDecoderFactory()->SaveImage(pBits, Width(), Height(), pszFileName, pFormat);
}

HRESULT SBitmap_GDI::Save2(CTHIS_ LPCWSTR pszFileName, ImgFmt imgFmt) SCONST
{
    LPBYTE pBits = (LPBYTE)GetPixelBits();
    return GetRenderFactory()->GetImgDecoderFactory()->SaveImage2(pBits, Width(), Height(), pszFileName, imgFmt);
}

HBITMAP SBitmap_GDI::ToHBITMAP() const
{
    return (HBITMAP)RefGdiObj(m_hBmp);
}

//////////////////////////////////////////////////////////////////////////
//	SRegion_GDI
SRegion_GDI::SRegion_GDI(IRenderFactory *pRenderFac)
    : TGdiRenderObjImpl<IRegionS, OT_RGN>(pRenderFac)
{
    m_hRgn = ::CreateRectRgn(0, 0, 0, 0);
    m_hTmp = ::CreateRectRgn(0, 0, 0, 0);
    m_rcBox.left = m_rcBox.top = m_rcBox.right = m_rcBox.bottom = 0;
    m_bBoxValid = FALSE;
}

SRegion_GDI::~SRegion_GDI()
{
    DeleteObject(m_hRgn);
    DeleteObject(m_hTmp);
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
void SRegion_GDI::CombineRect(LPCRECT lprect, int nCombineMode)
{
    ::SetRectRgn(m_hTmp, lprect->left, lprect->top, lprect->right, lprect->bottom);
    _CombineRgn(m_hTmp, nCombineMode);
}

void SRegion_GDI::CombinePolygon(const POINT *pts, int count, int nPolygonMode, int nCombineMode)
{
    HRGN hRgn = ::CreatePolygonRgn(pts, count, nPolygonMode);
    _CombineRgn(hRgn, nCombineMode);
    DeleteObject(hRgn);
}

void SRegion_GDI::CombineRgn(const IRegionS *pRgnSrc, int nCombineMode)
{
    const SRegion_GDI *pRgnSrcGdi = (const SRegion_GDI *)pRgnSrc;
    HRGN hRgn = pRgnSrcGdi->GetRegion();
    _CombineRgn(hRgn, nCombineMode);
}

void SRegion_GDI::_CombineRgn(HRGN hRgn, int nCombineMode)
{
    m_bBoxValid = FALSE;
    if (nCombineMode == RGN_DIFF)
    {
        ::CombineRgn(m_hRgn, m_hRgn, hRgn, RGN_DIFF);
    }
    else
    {
        ::CombineRgn(m_hRgn, hRgn, m_hRgn, nCombineMode);
    }
}

BOOL SRegion_GDI::PtInRegion(POINT pt) const
{
    return ::PtInRegion(m_hRgn, pt.x, pt.y);
}

BOOL SRegion_GDI::RectInRegion(LPCRECT lprect) const
{
    SASSERT(lprect);
    return ::RectInRegion(m_hRgn, lprect);
}

void SRegion_GDI::GetRgnBox(LPRECT lprect) const
{
    SASSERT(lprect);
    if (!m_bBoxValid)
    {
        ::GetRgnBox(m_hRgn, &m_rcBox);
        m_bBoxValid = TRUE;
    }
    *lprect = m_rcBox;
}

BOOL SRegion_GDI::IsEmpty() const
{
    RECT rcBox;
    GetRgnBox(&rcBox);
    return (rcBox.left == rcBox.right) || (rcBox.top == rcBox.bottom);
}

void SRegion_GDI::Offset(POINT pt)
{
    if(m_bBoxValid){
        ::OffsetRect(&m_rcBox,pt.x,pt.y);
    }
    ::OffsetRgn(m_hRgn, pt.x, pt.y);
}

HRGN SRegion_GDI::GetRegion() const
{
    return m_hRgn;
}

void SRegion_GDI::Clear()
{
    m_bBoxValid = FALSE;
    ::SetRectRgn(m_hRgn, 0, 0, 0, 0);
}

void SRegion_GDI::CombineRoundRect(LPCRECT lprect, POINT ptRadius, int nCombineMode)
{
    HRGN hRgn = ::CreateRoundRectRgn(lprect->left, lprect->top, lprect->right, lprect->bottom, ptRadius.x * 2, ptRadius.y * 2);
    m_bBoxValid = FALSE;
    ::CombineRgn(m_hRgn, hRgn, NULL, nCombineMode);
    DeleteObject(hRgn);
}

void SRegion_GDI::CombineEllipse(LPCRECT lprect, int nCombineMode)
{
    HRGN hRgn = ::CreateEllipticRgnIndirect(lprect);
    m_bBoxValid = FALSE;
    ::CombineRgn(m_hRgn, hRgn, NULL, nCombineMode);
    DeleteObject(hRgn);
}

//////////////////////////////////////////////////////////////////////////
//	SRenderTarget_GDI
//////////////////////////////////////////////////////////////////////////


// Select one of the target's own render objects into a raw HDC, returning the
// object that was selected before it.  Mirrors SRenderTarget_GDI::SelectObject()
// without touching its m_cur* bookkeeping: this is used to install/remove the
// defaults around a borrowed window canvas.
static HGDIOBJ SelectRenderObj(HDC hdc, IRenderObj *pObj)
{
    if (!hdc || !pObj)
        return NULL;
    switch (pObj->ObjectType())
    {
    case OT_PEN:
        return ::SelectObject(hdc, static_cast<SPen_GDI *>(pObj)->GetPen());
    case OT_BRUSH:
        return ::SelectObject(hdc, static_cast<SBrush_GDI *>(pObj)->GetBrush());
    case OT_FONT:
        return ::SelectObject(hdc, static_cast<SFont_GDI *>(pObj)->GetFont());
    case OT_BITMAP:
        return ::SelectObject(hdc, static_cast<SBitmap_GDI *>(pObj)->GetBitmap());
    default:
        break;
    }
    return NULL;
}

SRenderTarget_GDI::SRenderTarget_GDI(IRenderFactory *pRenderFactory, int nWid, int nHei)
    : m_hdc(NULL)
    , m_hWnd(0)
    , m_nDcLevels(0)
    , m_hOldPen(NULL)
    , m_hOldBrush(NULL)
    , m_hOldFont(NULL)
    , m_nOldBkMode(0)
    , m_nOldGraphicsMode(0)
    , m_curColor(0xFF000000) // 默认黑色
{
    m_pRenderFactory = pRenderFactory;

    HDC hdc = ::GetDC(0);
    m_hdc = CreateCompatibleDC(hdc);
    ::ReleaseDC(0, hdc);
    ::SetBkMode(m_hdc, TRANSPARENT);
    ::SetGraphicsMode(m_hdc, GM_ADVANCED);
    CreatePen(PS_SOLID, SColor(0, 0, 0).toCOLORREF(), 1, &m_defPen);
    SelectObject(m_defPen, NULL);

    CreateSolidColorBrush(SColor(0, 0, 0).toCOLORREF(), &m_defBrush);
    SelectObject(m_defBrush, NULL);

    m_defFont = pRenderFactory->GetDefFont();
    SelectObject(m_defFont, NULL);

    pRenderFactory->CreateBitmap(&m_defBmp);
    m_defBmp->Init(nWid, nHei, NULL);
    SelectObject(m_defBmp, NULL);
}

SRenderTarget_GDI::SRenderTarget_GDI(IRenderFactory *pRenderFactory, HWND hWnd)
    : m_hdc(NULL)
    , m_hWnd(hWnd)
    , m_nDcLevels(0)
    , m_hOldPen(NULL)
    , m_hOldBrush(NULL)
    , m_hOldFont(NULL)
    , m_nOldBkMode(0)
    , m_nOldGraphicsMode(0)
    , m_curColor(0xFF000000)
{
    m_pRenderFactory = pRenderFactory;

    // No DC here.  The canvas is only borrowed while a frame draws
    // (BeginDraw .. EndDraw) and nothing reads the DC outside that bracket, so
    // an eager GetDC/ReleaseDC pair would buy nothing -- worse, on this port
    // ReleaseDC() owns the canvas commit, so it would present an unpainted
    // canvas during InitFromXml.
    //
    // Also never CreateCompatibleDC and never select a bitmap into the window
    // DC: selecting one rebinds hdc->cairo to a fresh surface (gdi.cpp
    // OBJ_BITMAP branch) and detaches us from the canvas commitCanvas() /
    // blitCanvas() actually present.  m_defBmp / m_curBmp stay empty.
    CreatePen(PS_SOLID, SColor(0, 0, 0).toCOLORREF(), 1, &m_defPen);
    CreateSolidColorBrush(SColor(0, 0, 0).toCOLORREF(), &m_defBrush);
    m_defFont = pRenderFactory->GetDefFont();
}

void SRenderTarget_GDI::AttachWindowDC()
{
    if (!m_hWnd)
        return;
    HDC hdc = ::GetDC(m_hWnd);
    if (!hdc)
        return;
    m_hdc = hdc;
    // Nested acquire: an outer level already installed the defaults, and the
    // DC state it saved is what this level's ReleaseDC() will restore.
    if (m_nDcLevels++ > 0)
        return;

    // Remember what the canvas looked like, so DetachWindowDC() can hand it
    // back untouched.  This is deliberately explicit rather than delegating to
    // the port's SaveDC/RestoreDC: that path only restores the object slots
    // when SaveDC() succeeded, and a DC without a backing surface reports
    // failure -- the objects would then stay selected in the window DC (and
    // dangle as soon as this target is destroyed).
    m_hOldPen = SelectRenderObj(hdc, m_defPen);
    m_hOldBrush = SelectRenderObj(hdc, m_defBrush);
    m_hOldFont = SelectRenderObj(hdc, m_defFont);
    m_nOldBkMode = ::SetBkMode(hdc, TRANSPARENT);
    m_nOldGraphicsMode = ::SetGraphicsMode(hdc, GM_ADVANCED);

    // Keep the bookkeeping in sync with what is really selected, otherwise
    // SetCurrentObject() would skip re-installing the defaults next frame.
    m_curPen = static_cast<SPen_GDI *>((IPenS *)m_defPen);
    m_curBrush = static_cast<SBrush_GDI *>((IBrushS *)m_defBrush);
    m_curFont = static_cast<SFont_GDI *>((IFontS *)m_defFont);
}

void SRenderTarget_GDI::DetachWindowDC()
{
    if (!m_hWnd || m_nDcLevels <= 0)
        return;
    HDC hdc = m_hdc;
    const bool bOutermost = (--m_nDcLevels == 0);

    if (bOutermost)
    {
        // Put the canvas' own objects and modes back before it is released.
        if (hdc)
        {
            if (m_hOldFont)
                ::SelectObject(hdc, m_hOldFont);
            if (m_hOldBrush)
                ::SelectObject(hdc, m_hOldBrush);
            if (m_hOldPen)
                ::SelectObject(hdc, m_hOldPen);
            if (m_nOldBkMode)
                ::SetBkMode(hdc, m_nOldBkMode);
            if (m_nOldGraphicsMode)
                ::SetGraphicsMode(hdc, m_nOldGraphicsMode);
        }
        m_hOldPen = m_hOldBrush = m_hOldFont = NULL;
        m_nOldBkMode = m_nOldGraphicsMode = 0;
        // Nothing of ours is selected any more; make SetCurrentObject() reload
        // the defaults instead of trusting the stale m_cur* pointers.
        m_curPen = NULL;
        m_curBrush = NULL;
        m_curFont = NULL;
    }
    if (hdc)
        ::ReleaseDC(m_hWnd, hdc);
    // m_hdc is deliberately kept: releasing only pops the state layer, while
    // the canvas object itself belongs to the window.  Resize() clears it when
    // the port swaps in a fresh _SDC, and AttachWindowDC() re-reads either way.
}

SRenderTarget_GDI::~SRenderTarget_GDI()
{
    // An attached target borrows the window's DC; the window owns and frees it.
    if (!m_hWnd)
    {
        DeleteDC(m_hdc);
        return;
    }
    // Never leave a GetDC() level behind: the port commits the canvas when the
    // outermost level closes, so a leaked level would freeze the window.
    while (m_nDcLevels > 0)
        DetachWindowDC();
}

HRESULT SRenderTarget_GDI::CreatePen(int iStyle, COLORREF cr, int cWidth, IPenS **ppPen)
{
    *ppPen = new SPen_GDI(m_pRenderFactory, iStyle, cr, cWidth);
    return S_OK;
}

HRESULT SRenderTarget_GDI::CreateSolidColorBrush(COLORREF cr, IBrushS **ppBrush)
{
    *ppBrush = new SBrush_GDI(m_pRenderFactory, cr);
    return S_OK;
}

HRESULT SRenderTarget_GDI::CreateBitmapBrush(IBitmapS *pBmp, TileMode xtm, TileMode ytm, IBrushS **ppBrush)
{
    SBitmap_GDI *pBmpGdi = (SBitmap_GDI *)pBmp;
    (xtm), (ytm);
    *ppBrush = new SBrush_GDI(m_pRenderFactory, pBmpGdi->GetBitmap(), xtm);
    return S_OK;
}

HRESULT SRenderTarget_GDI::CreateGradientBrush(THIS_ const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha, TileMode tileMode, IBrushS **ppBrush)
{
    if (info->type == sweep)
        return E_NOTIMPL;
    *ppBrush = new SBrush_GDI(m_pRenderFactory, pGradients, nCount, info, byAlpha, tileMode);
    return S_OK;
}

HRESULT SRenderTarget_GDI::Resize(SIZE sz)
{
    if (m_hWnd)
    {
        // The canvas itself is resized by the port (the WM_SIZE handler swaps
        // wndObj->hdc for a new _SDC before SHostWnd::OnSize runs), so all we
        // owe is to drop the now-stale pointer: AttachWindowDC() re-reads it at
        // the next frame.  Do not open a GetDC/ReleaseDC pair just to refresh
        // it -- closing that pair would present a canvas nothing has painted.
        if (m_nDcLevels == 0)
            m_hdc = NULL;
        return S_OK;
    }
    HBITMAP hBmp = CreateCompatibleBitmap(m_hdc, 0, 0);
    ::SelectObject(m_hdc, hBmp);
    m_curBmp->Init(sz.cx, sz.cy, NULL);
    ::SelectObject(m_hdc, m_curBmp->GetBitmap());
    ::DeleteObject(hBmp);
    return S_OK;
}

HRESULT SRenderTarget_GDI::PushClipRect(LPCRECT pRect, UINT mode /*=RGN_AND*/)
{
    HRGN hRgn = ::CreateRectRgnIndirect(pRect);
    ::SaveDC(m_hdc);
    ::ExtSelectClipRgn(m_hdc, hRgn, mode);
    ::DeleteObject(hRgn);
    return S_OK;
}

HRESULT SRenderTarget_GDI::PopClip()
{
    ::RestoreDC(m_hdc, -1);
    return S_OK;
}

HRESULT SRenderTarget_GDI::ExcludeClipRect(LPCRECT pRc)
{
    ::ExcludeClipRect(m_hdc, pRc->left, pRc->top, pRc->right, pRc->bottom);
    return S_OK;
}

HRESULT SRenderTarget_GDI::SaveClip(int *pnState)
{
    int nState = ::SaveDC(m_hdc);
    if (pnState)
        *pnState = nState;
    return S_OK;
}

HRESULT SRenderTarget_GDI::RestoreClip(int nState /*=-1*/)
{
    ::RestoreDC(m_hdc, nState);
    return S_OK;
}

HRESULT SRenderTarget_GDI::PushClipRegion(IRegionS *pRegion, UINT mode /*=RGN_AND*/)
{
    SRegion_GDI *pRgnGDI = (SRegion_GDI *)pRegion;
    ::SaveDC(m_hdc);
    ::ExtSelectClipRgn(m_hdc, pRgnGDI->GetRegion(), mode);
    return S_OK;
}

HRESULT SRenderTarget_GDI::GetClipRegion(IRegionS **ppRegion)
{
    SRegion_GDI *pRgn = new SRegion_GDI(m_pRenderFactory);
    ::GetClipRgn(m_hdc, pRgn->GetRegion());
    *ppRegion = pRgn;
    return S_OK;
}

HRESULT SRenderTarget_GDI::GetClipBox(LPRECT prc)
{
    ::GetClipBox(m_hdc, prc);
    return S_OK;
}

HRESULT SRenderTarget_GDI::BitBlt(LPCRECT pRcDest, IRenderTarget *pRTSour, int xSrc, int ySrc, DWORD dwRop /*=SRCCOPY*/)
{
    switch (dwRop)
    {
    case kSrcCopy:
    case kDstInvert:
    case kSrcInvert:
    case kSrcAnd:
        break;
    default:
        return E_INVALIDARG;
    }
    SRenderTarget_GDI *pRTSrc_GDI = (SRenderTarget_GDI *)pRTSour;

    ::BitBlt(m_hdc, pRcDest->left, pRcDest->top, pRcDest->right - pRcDest->left, pRcDest->bottom - pRcDest->top, pRTSrc_GDI->m_hdc, xSrc, ySrc, dwRop);
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawTextA(LPCSTR pszText, int cchLen, LPRECT pRc, UINT uFormat)
{
    if (!pszText)
        return E_INVALIDARG;
    if (uFormat & DT_CALCRECT)
    {
        int nRet = ::DrawTextA(m_hdc, pszText, cchLen, pRc, uFormat);
        if (!nRet)
        {
            pRc->right = pRc->left;
            pRc->bottom = pRc->top;
        }
        return S_OK;
    }

    if (cchLen == 0)
        return S_OK;

    ::DrawTextA(m_hdc, pszText, cchLen, pRc, uFormat);
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawTextW(LPCWSTR pszText, int cchLen, LPRECT pRc, UINT uFormat)
{
    if (!pszText)
        return E_INVALIDARG;
    if (uFormat & DT_CALCRECT)
    {
        int nRet = ::DrawTextW(m_hdc, pszText, cchLen, pRc, uFormat);
        if (!nRet)
        {
            pRc->right = pRc->left;
            pRc->bottom = pRc->top;
        }
        return S_OK;
    }

    if (cchLen == 0)
        return S_OK;

    ::DrawTextW(m_hdc, pszText, cchLen, pRc, uFormat);
    return S_OK;
}

// 返回 pszText[index] 起始的一个 Unicode 字符占用的 UTF-8 字节数（A 版输入约定）。
static int GdiTCharSpanA(const char *pszText, int index, int len)
{
    const unsigned char lead = (unsigned char)pszText[index];
    if (lead < 0x80)
        return 1;
    int span = 1;
    if ((lead & 0xE0) == 0xC0)
        span = 2;
    else if ((lead & 0xF0) == 0xE0)
        span = 3;
    else if ((lead & 0xF8) == 0xF0)
        span = 4;
    return index + span <= len ? span : 1;
}

HRESULT SRenderTarget_GDI::MeasureTextA(LPCSTR pszText, int cchLen, SIZE *psz)
{
    return MeasureTextExA(pszText, cchLen, NULL, psz, NULL);
}

HRESULT SRenderTarget_GDI::MeasureTextW(LPCWSTR pszText, int cchLen, SIZE *psz)
{
    return MeasureTextExW(pszText, cchLen, NULL, psz, NULL);
}

HRESULT SRenderTarget_GDI::MeasureTextExA(LPCSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount)
{
    if (pCharCount)
        *pCharCount = 0;
    if (cchLen < 0)
        cchLen = (int)strlen(pszText);
    if (cchLen <= 0)
    {
        // 空串只取当前字体的行高，与 GetTextExtentPoint32 的原始测量口径一致
        if (psz)
            ::GetTextExtentPoint32A(m_hdc, "", 0, psz);
        return S_OK;
    }
    if (!pDx)
    {
        if (psz)
            ::GetTextExtentPoint32A(m_hdc, pszText, cchLen, psz);
        if (pCharCount)
        {
            int nChars = 0;
            for (int i = 0; i < cchLen;)
            {
                int span = GdiTCharSpanA(pszText, i, cchLen);
                if (span < 1 || i + span > cchLen)
                    span = 1;
                i += span;
                ++nChars;
            }
            *pCharCount = nChars;
        }
        return S_OK;
    }
    SIZE sz = { 0, 0 };
    // nMaxExtent 取足够大，确保所有字符的累计宽度都写入 pDx
    if (!::GetTextExtentExPointA(m_hdc, pszText, cchLen, 0x7FFFFFFF, NULL, pDx, &sz))
        return E_FAIL;
    // lpDx 按 UTF-8 字节索引，这里就地压缩为每个 Unicode 字符一项：只保留该字符
    // 最后一个字节的累计结束位置（多字节序列的中间字节丢弃）。
    int nChars = 0;
    for (int i = 0; i < cchLen;)
    {
        int span = GdiTCharSpanA(pszText, i, cchLen);
        if (span < 1 || i + span > cchLen)
            span = 1;
        pDx[nChars++] = pDx[i + span - 1];
        i += span;
    }
    if (pCharCount)
        *pCharCount = nChars;
    if (psz)
        *psz = sz;
    return S_OK;
}

HRESULT SRenderTarget_GDI::MeasureTextExW(LPCWSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount)
{
    if (pCharCount)
        *pCharCount = 0;
    if (cchLen < 0)
        cchLen = (int)wcslen(pszText);
    if (cchLen <= 0)
    {
        if (psz)
            ::GetTextExtentPoint32A(m_hdc, "", 0, psz);
        return S_OK;
    }
    // POSIX 的 WCHAR 是 UTF-32，而本后端的 A 版按 UTF-8 测量；转成 UTF-8 后
    // 复用 A 版，保证 W 版与 A 版及实际绘制的度量口径一致。
    const SStringA u8 = S_CW2A(SStringW(pszText, cchLen), CP_UTF8);
    const int nBytes = u8.GetLength();
    if (nBytes <= 0)
    {
        if (psz)
            ::GetTextExtentPoint32A(m_hdc, "", 0, psz);
        return S_OK;
    }
    if (!pDx)
        return MeasureTextExA(u8, nBytes, NULL, psz, pCharCount);
    std::vector<int> tmp((size_t)nBytes, 0);
    int nChars = 0;
    HRESULT hr = MeasureTextExA(u8, nBytes, &tmp[0], psz, &nChars);
    if (FAILED(hr))
        return hr;
    for (int i = 0; i < nChars; ++i)
        pDx[i] = tmp[(size_t)i];
    if (pCharCount)
        *pCharCount = nChars;
    return S_OK;
}

HRESULT SRenderTarget_GDI::GetFontMetrics(TEXTMETRIC *ptm)
{
    ::GetTextMetrics(m_hdc, ptm);
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawRectangle(LPCRECT pRect)
{
    if (!m_curPen)
        return E_INVALIDARG;

    RECT rcBuf = *pRect;
    if (m_curPen->GetWidth() == 1)
    {
        rcBuf.right--;
        rcBuf.bottom--;
    }
    else
    {
        ::InflateRect(&rcBuf, -m_curPen->GetWidth() / 2, -m_curPen->GetWidth() / 2);
    }
    HGDIOBJ oldBr = ::SelectObject(m_hdc, GetStockObject(NULL_BRUSH));
    ::Rectangle(m_hdc, rcBuf.left, rcBuf.top, rcBuf.right, rcBuf.bottom);
    ::SelectObject(m_hdc, oldBr);
    return S_OK;
}

HRESULT SRenderTarget_GDI::FillRectangle(LPCRECT pRect)
{
    BYTE byAlpha = 0xFF;
    if (m_curBrush->GetBrushType() == Brush_Color)
        byAlpha = GetAValue(m_curBrush->GetColor());

    HGDIOBJ oldPen = ::SelectObject(m_hdc, GetStockObject(NULL_PEN));
    ::Rectangle(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom);
    ::SelectObject(m_hdc, oldPen);
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawRoundRect(LPCRECT pRect, POINT pt)
{
    HGDIOBJ oldBr = ::SelectObject(m_hdc, GetStockObject(NULL_BRUSH));
    ::RoundRect(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom, pt.x * 2, pt.y * 2);
    ::SelectObject(m_hdc, oldBr);
    return S_OK;
}

HRESULT SRenderTarget_GDI::FillRoundRect(LPCRECT pRect, POINT pt)
{
    BYTE byAlpha = 0xFF;
    if (m_curBrush->GetBrushType() == Brush_Color)
        byAlpha = GetAValue(m_curBrush->GetColor());
    HGDIOBJ oldPen = ::SelectObject(m_hdc, GetStockObject(NULL_PEN));
    ::RoundRect(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom, pt.x * 2, pt.y * 2);
    ::SelectObject(m_hdc, oldPen);
    return S_OK;
}

HRESULT SRenderTarget_GDI::FillSolidRoundRect(LPCRECT pRect, POINT pt, COLORREF cr)
{
    HBRUSH br = ::CreateSolidBrush(cr);
    HGDIOBJ oldObj = ::SelectObject(m_hdc, br);
    HGDIOBJ oldPen = ::SelectObject(m_hdc, GetStockObject(NULL_PEN));
    ::RoundRect(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom, pt.x * 2, pt.y * 2);
    ::SelectObject(m_hdc, oldPen);
    ::SelectObject(m_hdc, oldObj);
    ::DeleteObject(br);
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawLines(LPPOINT pPt, size_t nCount)
{
    ::Polyline(m_hdc, pPt, (int)nCount);
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawPolygon(LPPOINT pPt, size_t nCount)
{
    if (!pPt || nCount < 3)
        return E_INVALIDARG;

    RECT rc = { 100000, 100000, 0, 0 };
    for (size_t i = 0; i < nCount; i++)
    {
        if (pPt[i].x < rc.left)
            rc.left = pPt[i].x;
        if (pPt[i].x > rc.right)
            rc.right = pPt[i].x;
        if (pPt[i].y < rc.top)
            rc.top = pPt[i].y;
        if (pPt[i].y > rc.bottom)
            rc.bottom = pPt[i].y;
    }
    rc.left -= 1;
    rc.top -= 1;
    int nPenWidth = 1;
    if (m_curPen)
        nPenWidth = m_curPen->GetWidth();
    rc.bottom += nPenWidth;
    rc.right += nPenWidth;

    // Select null brush to draw outline only
    HBRUSH hOldBrush = (HBRUSH)::SelectObject(m_hdc, ::GetStockObject(NULL_BRUSH));
    ::Polygon(m_hdc, pPt, (int)nCount);
    ::SelectObject(m_hdc, hOldBrush);

    return S_OK;
}

HRESULT SRenderTarget_GDI::FillPolygon(LPPOINT pPt, size_t nCount)
{
    if (!pPt || nCount < 3)
        return E_INVALIDARG;

    RECT rc = { 100000, 100000, 0, 0 };
    for (size_t i = 0; i < nCount; i++)
    {
        if (pPt[i].x < rc.left)
            rc.left = pPt[i].x;
        if (pPt[i].x > rc.right)
            rc.right = pPt[i].x;
        if (pPt[i].y < rc.top)
            rc.top = pPt[i].y;
        if (pPt[i].y > rc.bottom)
            rc.bottom = pPt[i].y;
    }
    rc.left -= 1;
    rc.top -= 1;
    rc.bottom += 1;
    rc.right += 1;

    // Select null pen to fill without outline
    HPEN hOldPen = (HPEN)::SelectObject(m_hdc, ::GetStockObject(NULL_PEN));
    ::Polygon(m_hdc, pPt, (int)nCount);
    ::SelectObject(m_hdc, hOldPen);

    return S_OK;
}

HRESULT SRenderTarget_GDI::MoveToEx(POINT pt, LPPOINT lpPointRet)
{
    if (lpPointRet)
    {
        ::GetCurrentPositionEx(m_hdc, lpPointRet);
    }
    ::MoveToEx(m_hdc, pt.x, pt.y, NULL);
    return S_OK;
}
HRESULT SRenderTarget_GDI::LineTo(POINT pt)
{
    ::LineTo(m_hdc, pt.x, pt.y);
    return S_OK;
}

HRESULT SRenderTarget_GDI::GetCurrentPositionEx(LPPOINT lpPoint)
{
    ::GetCurrentPositionEx(m_hdc, lpPoint);
    return S_OK;
}

HRESULT SRenderTarget_GDI::TextOutA(int x, int y, LPCSTR lpszString, int nCount)
{
    if (!lpszString)
        return E_INVALIDARG;
    if (nCount < 0)
        nCount = (int)strlen(lpszString);
    SIZE sz;
    MeasureTextA(lpszString, nCount, &sz);
    int escape = m_curFont->LogFont()->lfEscapement;
    if (escape != 0)
    {
        // calc bound rect
        RECT rc;
        if (escape == 900)
        {
            RECT rc2 = { x, y - sz.cx, x + sz.cy, y };
            rc = rc2;
        }
        else if (escape == 1800)
        {
            RECT rc2 = { x - sz.cx, y - sz.cy, x, y };
            rc = rc2;
        }
        else if (escape == 2700)
        {
            RECT rc2 = { x - sz.cy, y, x, y + sz.cx };
            rc = rc2;
        }
        else
        {
            RECT rc2 = { 0, 0, 0, 0 };
            if (m_curBmp)
            {
                rc2.right = (LONG)m_curBmp->Width();
                rc2.bottom = (LONG)m_curBmp->Height();
            }
            else if (m_hWnd)
            {
                ::GetClientRect(m_hWnd, &rc2);
            }
            rc = rc2;
        }
        ::TextOutA(m_hdc, x, y, lpszString, nCount);
    }
    else
    {
        RECT rc = { x, y, x + sz.cx, y + sz.cy };
        ::TextOutA(m_hdc, x, y, lpszString, nCount);
    }
    return S_OK;
}

HRESULT SRenderTarget_GDI::TextOutW(int x, int y, LPCWSTR lpszString, int nCount)
{
    if (!lpszString)
        return E_INVALIDARG;
    if (nCount < 0)
        nCount = (int)wcslen(lpszString);
    SIZE sz;
    MeasureTextW(lpszString, nCount, &sz);
    int escape = m_curFont->LogFont()->lfEscapement;
    if (escape != 0)
    {
        // calc bound rect
        RECT rc;
        if (escape == 900)
        {
            RECT rc2 = { x, y - sz.cx, x + sz.cy, y };
            rc = rc2;
        }
        else if (escape == 1800)
        {
            RECT rc2 = { x - sz.cx, y - sz.cy, x, y };
            rc = rc2;
        }
        else if (escape == 2700)
        {
            RECT rc2 = { x - sz.cy, y, x, y + sz.cx };
            rc = rc2;
        }
        else
        {
            RECT rc2 = { 0, 0, 0, 0 };
            if (m_curBmp)
            {
                rc2.right = (LONG)m_curBmp->Width();
                rc2.bottom = (LONG)m_curBmp->Height();
            }
            else if (m_hWnd)
            {
                ::GetClientRect(m_hWnd, &rc2);
            }
            rc = rc2;
        }
        ::TextOutW(m_hdc, x, y, lpszString, nCount);
    }
    else
    {
        RECT rc = { x, y, x + sz.cx, y + sz.cy };
        ::TextOutW(m_hdc, x, y, lpszString, nCount);
    }
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawIconEx(int xLeft, int yTop, HICON hIcon, int cxWidth, int cyWidth, UINT diFlags)
{
    ::DrawIconEx(m_hdc, xLeft, yTop, hIcon, cxWidth, cyWidth, 0, NULL, diFlags);
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawBitmap(LPCRECT pRcDest, const IBitmapS *pBitmap, int xSrc, int ySrc, BYTE byAlpha /*=0xFF*/)
{
    SBitmap_GDI *pBmp = (SBitmap_GDI *)pBitmap;
    HBITMAP bmp = pBmp->GetBitmap();
    HDC hmemdc = CreateCompatibleDC(m_hdc);
    ::SelectObject(hmemdc, bmp);
    SIZE szBmp = pBmp->Size();

    BLENDFUNCTION bf = { AC_SRC_OVER, 0, byAlpha, AC_SRC_ALPHA };
    int nWid = (std::min)(pRcDest->right - pRcDest->left, szBmp.cx);
    int nHei = (std::min)(pRcDest->bottom - pRcDest->top, szBmp.cy);

    BOOL bOK = ::AlphaBlend(m_hdc, pRcDest->left, pRcDest->top, nWid, nHei, hmemdc, xSrc, ySrc, nWid, nHei, bf);
    DeleteDC(hmemdc);

    return bOK ? S_OK : E_FAIL;
}

HRESULT SRenderTarget_GDI::AlphaBlend(LPCRECT pRcDest, IRenderTarget *pRTSrc, LPCRECT pRcSrc, BYTE byAlpha)
{
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, byAlpha, AC_SRC_ALPHA };
    SRenderTarget_GDI *pRTGdiSrc = (SRenderTarget_GDI *)pRTSrc;
    BOOL bOK = ::AlphaBlend(m_hdc, pRcDest->left, pRcDest->top, pRcDest->right - pRcDest->left, pRcDest->bottom - pRcDest->top, pRTGdiSrc->m_hdc, pRcSrc->left, pRcSrc->top, pRcSrc->right - pRcSrc->left, pRcSrc->bottom - pRcSrc->top, bf);
    return bOK ? S_OK : E_FAIL;
}

HRESULT SRenderTarget_GDI::DrawBitmapEx(LPCRECT pRcDest, const IBitmapS *pBitmap, LPCRECT pRcSrc, UINT expendMode, BYTE byAlpha /*=0xFF*/)
{
    SBitmap_GDI *pBmp = (SBitmap_GDI *)pBitmap;
    HBITMAP bmp = pBmp->GetBitmap();
    return ::DrawBitmapEx(m_hdc, pRcDest, bmp, pRcSrc, expendMode, byAlpha) ? S_OK : S_FALSE;
}

HRESULT SRenderTarget_GDI::DrawBitmap9Patch(LPCRECT pRcDest, const IBitmapS *pBitmap, LPCRECT pRcSrc, LPCRECT pRcSourMargin, UINT expendMode, BYTE byAlpha /*=0xFF*/)
{
    SBitmap_GDI *pBmp = (SBitmap_GDI *)pBitmap;
    HBITMAP bmp = pBmp->GetBitmap();
    return ::DrawBitmap9Patch(m_hdc, pRcDest, bmp, pRcSrc, pRcSourMargin, expendMode, byAlpha) ? S_OK : S_FALSE;
}

IRenderObj *SRenderTarget_GDI::GetCurrentObject(OBJTYPE uType)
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

HRESULT SRenderTarget_GDI::SelectDefaultObject(OBJTYPE objType, IRenderObj **ppOldObj)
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

HRESULT SRenderTarget_GDI::SelectObject(IRenderObj *pObj, IRenderObj **ppOldObj /*= NULL*/)
{
    SAutoRefPtr<IRenderObj> pRet;
    switch (pObj->ObjectType())
    {
    case OT_BITMAP:
        // A window-attached RT must never rebind the HDC to another bitmap:
        // that would swap out the very canvas commitCanvas() presents.
        if (m_hWnd)
            return S_FALSE;
        pRet = m_curBmp;
        m_curBmp = (SBitmap_GDI *)pObj;
        ::SelectObject(m_hdc, m_curBmp->GetBitmap());
        break;
    case OT_PEN:
        pRet = m_curPen;
        m_curPen = (SPen_GDI *)pObj;
        ::SelectObject(m_hdc, m_curPen->GetPen());
        break;
    case OT_BRUSH:
        pRet = m_curBrush;
        m_curBrush = (SBrush_GDI *)pObj;
        ::SelectObject(m_hdc, m_curBrush->GetBrush());
        break;
    case OT_FONT:
        pRet = m_curFont;
        m_curFont = (SFont_GDI *)pObj;
        ::SelectObject(m_hdc, m_curFont->GetFont());
        break;
    }
    if (pRet && ppOldObj)
    { // 由调用者调用Release释放该RenderObj
        pRet->AddRef();
        *ppOldObj = pRet;
    }
    return S_OK;
}

HRESULT SRenderTarget_GDI::OffsetViewportOrg(int xOff, int yOff, LPPOINT lpPoint)
{
    ::OffsetViewportOrgEx(m_hdc, xOff, yOff, lpPoint);
    return S_OK;
}

HRESULT SRenderTarget_GDI::GetViewportOrg(LPPOINT lpPoint)
{
    ::GetViewportOrgEx(m_hdc, lpPoint);
    return S_OK;
}

HRESULT SRenderTarget_GDI::SetViewportOrg(POINT pt)
{
    ::SetViewportOrgEx(m_hdc, pt.x, pt.y, NULL);
    return S_OK;
}

HDC SRenderTarget_GDI::GetDC(UINT uFlag)
{
    // Every caller pairs this with ReleaseDC(), which closes one level.  On an
    // attached target that is a nested level on the window canvas.
    // OnHostPresent() (WM_PRINT / uFlag != 0) comes through here without a
    // BeginDraw(), so this also refreshes a canvas that went stale on WM_SIZE.
    (void)uFlag;
    AttachWindowDC();
    return m_hdc;
}

void SRenderTarget_GDI::ReleaseDC(HDC hdc, LPCRECT pRc)
{
    (void)hdc;
    (void)pRc;
    DetachWindowDC();
}

HRESULT SRenderTarget_GDI::DrawGradientRect(THIS_ LPCRECT pRect, BOOL bVert, POINT ptRoundCorner, const GradientItem *pGradients, int nCount, BYTE byAlpha)
{
    GradientInfo info;
    info.type = linear;
    info.angle = bVert ? 90.0f : 0.0f;
    return DrawGradientRectEx(pRect, ptRoundCorner, pGradients, nCount, &info, byAlpha);
}

HRESULT SRenderTarget_GDI::DrawGradientRectEx(THIS_ LPCRECT pRect, POINT ptRoundCorner, const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha)
{
    HBRUSH hbr = ::CreateGradientBrush((const GRADIENTITEM *)pGradients, nCount, (const GRADIENTINFO *)info, byAlpha, kTileMode_Repeat);
    if (!hbr)
        return E_INVALIDARG;
    if (ptRoundCorner.x == 0 && ptRoundCorner.y == 0)
        ::FillRect(m_hdc, pRect, hbr);
    else
    {
        HPEN hOldPen = (HPEN)::SelectObject(m_hdc, GetStockObject(NULL_PEN));
        HBRUSH hOldBr = (HBRUSH)::SelectObject(m_hdc, hbr);
        ::RoundRect(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom, ptRoundCorner.x, ptRoundCorner.y);
        ::SelectObject(m_hdc, hOldBr);
        ::SelectObject(m_hdc, hOldPen);
    }
    DeleteObject(hbr);
    return S_OK;
}

// 通过一个内存位图来填充位置的alpha值
HRESULT SRenderTarget_GDI::FillSolidRect(LPCRECT pRect, COLORREF cr)
{
    HBRUSH br = ::CreateSolidBrush(cr);
    ::FillRect(m_hdc, pRect, br);
    ::DeleteObject(br);
    return S_OK;
}

HRESULT SRenderTarget_GDI::ClearRect(LPCRECT pRect, COLORREF cr)
{
    ::ClearRect(m_hdc, pRect, cr);
    return S_OK;
}

HRESULT SRenderTarget_GDI::InvertRect(LPCRECT pRect)
{
    return ::InvertRect(m_hdc, pRect) ? S_OK : E_UNEXPECTED;
}

HRESULT SRenderTarget_GDI::DrawEllipse(LPCRECT pRect)
{
    if (!m_curPen)
        return E_INVALIDARG;
    RECT rcBuf = *pRect;
    ::InflateRect(&rcBuf, m_curPen->GetWidth() / 2, m_curPen->GetWidth() / 2);
    ::SelectObject(m_hdc, (HBRUSH)GetStockObject(NULL_BRUSH));
    ::Ellipse(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom);
    return S_OK;
}

HRESULT SRenderTarget_GDI::FillEllipse(LPCRECT pRect)
{
    BYTE byAlpha = 0xFF;
    if (m_curBrush->GetBrushType() == Brush_Color)
        byAlpha = GetAValue(m_curBrush->GetColor());
    HGDIOBJ oldPen = ::SelectObject(m_hdc, GetStockObject(NULL_PEN));
    ::Ellipse(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom);
    ::SelectObject(m_hdc, oldPen);
    return S_OK;
}

HRESULT SRenderTarget_GDI::FillSolidEllipse(LPCRECT pRect, COLORREF cr)
{
    HBRUSH br = ::CreateSolidBrush(cr);
    HGDIOBJ oldObj = ::SelectObject(m_hdc, br);
    HGDIOBJ oldPen = ::SelectObject(m_hdc, GetStockObject(NULL_PEN));
    ::Ellipse(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom);
    ::SelectObject(m_hdc, oldPen);
    ::SelectObject(m_hdc, oldObj);
    ::DeleteObject(br);
    return S_OK;
}

const float PI = 3.1415926f;

HRESULT SRenderTarget_GDI::DrawArc(LPCRECT pRect, float startAngle, float sweepAngle, BOOL useCenter)
{
    if (!m_curPen)
        return E_INVALIDARG;

    RECT rcBuf = *pRect;
    ::InflateRect(&rcBuf, m_curPen->GetWidth() / 2, m_curPen->GetWidth() / 2);

    HGDIOBJ oldBr = ::SelectObject(m_hdc, GetStockObject(NULL_BRUSH));
    POINT ptCenter = { (pRect->left + pRect->right) / 2, (pRect->top + pRect->bottom) / 2 };
    int a = ptCenter.x - pRect->left, b = ptCenter.y - pRect->top;
    POINT pt1, pt2;
    float startAngle2 = startAngle * PI / 180.0f;
    float endAngle2 = (startAngle + sweepAngle) * PI / 180.0f;
    pt1.x = ptCenter.x + (int)(a * cos(startAngle2));
    pt1.y = ptCenter.y + (int)(b * sin(startAngle2));
    pt2.x = ptCenter.x + (int)(a * cos(endAngle2));
    pt2.y = ptCenter.y + (int)(b * sin(endAngle2));
    if (useCenter)
        ::Pie(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom, pt2.x, pt2.y, pt1.x, pt1.y);
    else
        ::Arc(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom, pt2.x, pt2.y, pt1.x, pt1.y);
    ::SelectObject(m_hdc, oldBr);
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawArc2(LPCRECT pRect, float startAngle, float sweepAngle, int width)
{
    if (!m_curPen)
        return E_INVALIDARG;
    RECT rcBuf = *pRect;
    ::InflateRect(&rcBuf, width / 2, width / 2);
    HPEN hPen = ::CreatePen(m_curPen->GetStyle(), width, m_curPen->GetColor());
    HGDIOBJ oldPen = ::SelectObject(m_hdc, hPen);
    HGDIOBJ oldBr = ::SelectObject(m_hdc, GetStockObject(NULL_BRUSH));
    POINT ptCenter = { (pRect->left + pRect->right) / 2, (pRect->top + pRect->bottom) / 2 };
    int a = ptCenter.x - pRect->left, b = ptCenter.y - pRect->top;
    POINT pt1, pt2;
    float startAngle2 = startAngle * PI / 180.0f;
    float endAngle2 = (startAngle + sweepAngle) * PI / 180.0f;
    pt1.x = ptCenter.x + (int)(a * cos(startAngle2));
    pt1.y = ptCenter.y + (int)(b * sin(startAngle2));
    pt2.x = ptCenter.x + (int)(a * cos(endAngle2));
    pt2.y = ptCenter.y + (int)(b * sin(endAngle2));
    ::Arc(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom, pt2.x, pt2.y, pt1.x, pt1.y);
    ::SelectObject(m_hdc, oldBr);
    ::SelectObject(m_hdc, oldPen);
    return S_OK;
}

HRESULT SRenderTarget_GDI::FillArc(LPCRECT pRect, float startAngle, float sweepAngle)
{
    BYTE byAlpha = 0xFF;
    if (m_curBrush->GetBrushType() == Brush_Color)
        byAlpha = GetAValue(m_curBrush->GetColor());

    HGDIOBJ oldPen = ::SelectObject(m_hdc, GetStockObject(NULL_PEN));
    POINT ptCenter = { (pRect->left + pRect->right) / 2, (pRect->top + pRect->bottom) / 2 };
    int a = ptCenter.x - pRect->left, b = ptCenter.y - pRect->top;
    POINT pt1, pt2;
    float startAngle2 = startAngle * PI / 180.0f;
    float endAngle2 = (startAngle + sweepAngle) * PI / 180.0f;
    pt1.x = ptCenter.x + (int)(a * cos(startAngle2));
    pt1.y = ptCenter.y + (int)(b * sin(startAngle2));
    pt2.x = ptCenter.x + (int)(a * cos(endAngle2));
    pt2.y = ptCenter.y + (int)(b * sin(endAngle2));
    ::Pie(m_hdc, pRect->left, pRect->top, pRect->right, pRect->bottom, pt2.x, pt2.y, pt1.x, pt1.y);
    ::SelectObject(m_hdc, oldPen);
    return S_OK;
}

HRESULT SRenderTarget_GDI::SetTransform(const float matrix[9], float oldMatrix[9])
{
    XFORM xForm = { matrix[kMScaleX], matrix[kMSkewY], matrix[kMSkewX], matrix[kMScaleY], matrix[kMTransX], matrix[kMTransY] };
    if (oldMatrix)
    {
        GetTransform(oldMatrix);
    }
    return ::SetWorldTransform(m_hdc, &xForm) ? S_OK : E_FAIL;
}

HRESULT SRenderTarget_GDI::GetTransform(float matrix[9]) const
{
    SASSERT(matrix);
    XFORM xForm;
    if (!::GetWorldTransform(m_hdc, &xForm))
        return E_FAIL;

    matrix[kMScaleX] = xForm.eM11;
    matrix[kMSkewX] = xForm.eM21;
    matrix[kMTransX] = xForm.eDx;
    matrix[kMSkewY] = xForm.eM12;
    matrix[kMScaleY] = xForm.eM22;
    matrix[kMTransY] = xForm.eDy;

    matrix[kMPersp0] = 0.0f;
    matrix[kMPersp1] = 0.0f;
    matrix[kMPersp2] = 1.0f;
    return S_OK;
}

COLORREF SRenderTarget_GDI::GetPixel(int x, int y)
{
    if (!m_curBmp)
    {
        // Window-attached target: read through the DC so cairo applies the
        // current viewport origin / world transform for us.
        return (m_hWnd && m_hdc) ? ::GetPixel(m_hdc, x, y) : CR_INVALID;
    }
    const COLORREF *pBits = (const COLORREF *)m_curBmp->GetPixelBits();
    POINT pt;
    GetViewportOrg(&pt);
    x += pt.x;
    y += pt.y;
    if (x < 0 || x >= (int)m_curBmp->Width() || y < 0 || y >= (int)m_curBmp->Height())
        return CR_INVALID;

    return pBits[y * m_curBmp->Width() + x];
}

COLORREF SRenderTarget_GDI::SetPixel(int x, int y, COLORREF cr)
{
    if (!m_curBmp)
    {
        if (!m_hWnd || !m_hdc)
            return CR_INVALID;
        const COLORREF crRet = ::GetPixel(m_hdc, x, y);
        ::SetPixel(m_hdc, x, y, cr);
        return crRet;
    }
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

HRESULT SRenderTarget_GDI::DrawGradientPath(THIS_ const IPathS *path, const GradientItem *pGradients, int nCount, const GradientInfo *info, BYTE byAlpha, LPCRECT pRcBox)
{
    if (!path || !pGradients || nCount < 2)
        return E_INVALIDARG;

    const SPath_GDI *pGdiPath = static_cast<const SPath_GDI *>(path);
    (void)pRcBox; // 渐变的作用范围由描边路径的外接矩形给出（见 StrokePath）

    // 语义与 render-skia 一致：渐变是画笔的填充，路径按当前画笔宽度描边，
    // 而不是填充路径本身。SSpeedMeter 的彩色圆弧正是靠线宽描出环带。
    HBRUSH hBr = ::CreateGradientBrush((const GRADIENTITEM *)pGradients, nCount,
                                      (const GRADIENTINFO *)info, byAlpha, kTileMode_Clamp);
    if (!hBr)
        return E_INVALIDARG;

    LOGBRUSH lb = { 0 };
    lb.lbStyle = BS_BRUSH; // swinx 扩展：lbHatch 直接放画刷句柄，用于渐变描边
    lb.lbHatch = (LONG_PTR)hBr;
    int nWidth = m_curPen ? m_curPen->GetWidth() : 1;
    DWORD dwStyle = m_curPen ? (DWORD)m_curPen->GetStyle()
                             : (DWORD)(PS_SOLID | PS_GEOMETRIC | PS_ENDCAP_ROUND);
    dwStyle = (dwStyle & ~PS_TYPE_MASK) | PS_GEOMETRIC;
    if ((dwStyle & PS_STYLE_MASK) == 0)
        dwStyle |= PS_SOLID;
    HPEN hPen = ::ExtCreatePen(dwStyle, nWidth, &lb, 0, NULL);
    if (!hPen)
    {
        DeleteObject(hBr);
        return E_INVALIDARG;
    }

    HGDIOBJ hOldPen = ::SelectObject(m_hdc, hPen);
    pGdiPath->ExecuteCommands(m_hdc); // 内部 BeginPath...EndPath
    ::StrokePath(m_hdc);
    ::SelectObject(m_hdc, hOldPen);
    DeleteObject(hPen);
    DeleteObject(hBr);
    return S_OK;
}

HRESULT SRenderTarget_GDI::CreateRegion(IRegionS **ppRegion)
{
    return m_pRenderFactory->CreateRegion(ppRegion) ? S_OK : E_OUTOFMEMORY;
}

HRESULT SRenderTarget_GDI::PushClipPath(const IPathS *path, UINT mode, BOOL doAntiAlias /*= false*/)
{
    if (!path)
        return E_INVALIDARG;

    const SPath_GDI *pGdiPath = static_cast<const SPath_GDI *>(path);
    HRGN hRgn = pGdiPath->CreateRegionFromCommands();
    if (!hRgn)
        return E_FAIL;

    // Convert path to region and use existing region clipping
    SAutoRefPtr<IRegionS> pRegion;
    if (SUCCEEDED(CreateRegion(&pRegion)))
    {
        SRegion_GDI *pGdiRegion = static_cast<SRegion_GDI *>(pRegion.Get());
        pGdiRegion->_CombineRgn(hRgn, RGN_COPY);
        HRESULT hr = PushClipRegion(pRegion, mode);
        DeleteObject(hRgn);
        return hr;
    }

    DeleteObject(hRgn);
    return S_OK;
}

HRESULT SRenderTarget_GDI::DrawPath(const IPathS *path, IPathEffect *pathEffect)
{
    if (!path)
        return E_INVALIDARG;
    const SPath_GDI *pGdiPath = static_cast<const SPath_GDI *>(path);
    RECT rcBox;
    pGdiPath->getBounds(&rcBox);
    // Execute path commands on current HDC and stroke
    pGdiPath->ExecuteCommands(m_hdc);
    ::StrokePath(m_hdc);
    return S_OK;
}

HRESULT SRenderTarget_GDI::FillPath(const IPathS *path)
{
    if (!path)
        return E_INVALIDARG;

    const SPath_GDI *pGdiPath = static_cast<const SPath_GDI *>(path);
    RECT rcBox;
    pGdiPath->getBounds(&rcBox);
    // Execute path commands on current HDC and fill
    pGdiPath->ExecuteCommands(m_hdc);
    ::FillPath(m_hdc);
    return S_OK;
}

HRESULT SRenderTarget_GDI::SetXfermode(int mode, int *pOldMode)
{
    switch (mode)
    {
    case kClear_Mode:
        mode = R2_EXT_CLEAR;
        break;
    case kSrc_Mode:
        mode = R2_EXT_SOURCE;
        break;
    case kDst_Mode:
        mode = R2_EXT_DEST;
        break;
    case kSrcIn_Mode:
        mode = R2_EXT_IN;
        break;
    case kDstIn_Mode:
        mode = R2_EXT_DEST_IN;
        break;
    case kSrcOut_Mode:
        mode = R2_EXT_OUT;
        break;
    case kDstOut_Mode:
        mode = R2_EXT_DEST_OUT;
        break;
    case kSrcOver_Mode:
        mode = R2_EXT_OVER;
        break;
    case kDstOver_Mode:
        mode = R2_EXT_DEST_OVER;
        break;
    case kSrcATop_Mode:
        mode = R2_EXT_ATOP;
        break;
    case kDstATop_Mode:
        mode = R2_EXT_DEST_ATOP;
        break;
    case kXor_Mode:
        mode = R2_EXT_XOR;
        break;
    case kPlus_Mode:
        mode = R2_EXT_ADD;
        break;
    }
    int nOldMode = ::SetROP2(m_hdc, mode);
    if (pOldMode)
    { // todo:hjx oldMode was not been converted.
        *pOldMode = nOldMode;
    }
    return S_OK;
}

BOOL SRenderTarget_GDI::SetAntiAlias(BOOL bAntiAlias)
{
    Antialias mode = ::SetAntialiasMode(m_hdc, bAntiAlias ? ANTIALIAS_GOOD : ANTIALIAS_DEFAULT);
    return mode != ANTIALIAS_DEFAULT;
}

BOOL SRenderTarget_GDI::GetAntiAlias() SCONST
{
    return ::GetAntialiasMode(m_hdc) != ANTIALIAS_DEFAULT;
}

COLORREF SRenderTarget_GDI::GetTextColor()
{
    return m_curColor.toCOLORREF();
}

COLORREF SRenderTarget_GDI::SetTextColor(COLORREF color)
{
    COLORREF crOld = m_curColor.toCOLORREF();
    m_curColor.setRGB(color);
    ::SetTextColor(m_hdc, color);
    return crOld;
}

#ifdef SOUI_ENABLE_SVG

static bool nsvgIntersectsSrcRect(float left, float top, float right, float bottom, LPCRECT prcSrc)
{
    if (!prcSrc)
        return true;

    return right > (float)prcSrc->left && left < (float)prcSrc->right && bottom > (float)prcSrc->top && top < (float)prcSrc->bottom;
}

// 判断形状是否与源矩形相交（用于优化）
static bool nsvgShapeIntersectsSrcRect(const NSVGshape *shape, LPCRECT prcSrc)
{
    if (!shape)
        return false;

    float inflate = 0.0f;
    if (shape->stroke.type != NSVG_PAINT_NONE && shape->strokeWidth > 0)
        inflate = shape->strokeWidth * 0.5f + 1.0f;

    return nsvgIntersectsSrcRect(shape->bounds[0] - inflate, shape->bounds[1] - inflate, shape->bounds[2] + inflate, shape->bounds[3] + inflate, prcSrc);
}

// 判断文本是否与源矩形相交
static bool nsvgTextIntersectsSrcRect(const NSVGtext *text, float left, float top, float right, float bottom, const XFORM *textMatrix, LPCRECT prcSrc)
{
    if (!text || !prcSrc)
        return true;

    float pts[4][2] = {
        {left, top},
        {right, top},
        {right, bottom},
        {left, bottom}
    };

    float minX = pts[0][0];
    float minY = pts[0][1];
    float maxX = minX;
    float maxY = minY;

    if (textMatrix)
    {
        for (int i = 0; i < 4; ++i)
        {
            float x = pts[i][0];
            float y = pts[i][1];
            pts[i][0] = x * textMatrix->eM11 + y * textMatrix->eM21 + textMatrix->eDx;
            pts[i][1] = x * textMatrix->eM12 + y * textMatrix->eM22 + textMatrix->eDy;

            minX = smin(minX, pts[i][0]);
            minY = smin(minY, pts[i][1]);
            maxX = smax(maxX, pts[i][0]);
            maxY = smax(maxY, pts[i][1]);
        }
    }
    else
    {
        for (int i = 1; i < 4; ++i)
        {
            minX = smin(minX, pts[i][0]);
            minY = smin(minY, pts[i][1]);
            maxX = smax(maxX, pts[i][0]);
            maxY = smax(maxY, pts[i][1]);
        }

        minX += text->x;
        minY += text->y;
        maxX += text->x;
        maxY += text->y;
    }

    return nsvgIntersectsSrcRect(minX, minY, maxX, maxY, prcSrc);
}


static COLORREF nsvgPaintToCOLORREF(const NSVGpaint *paint, BYTE byAlpha)
{
    if (paint->type == NSVG_PAINT_LINEAR_GRADIENT || paint->type == NSVG_PAINT_RADIAL_GRADIENT)
    {
        return 0;
    }else{
        if(byAlpha == 0xff)
            return paint->color;
        BYTE a = GetAValue(paint->color) * (byAlpha / 255.0f);
        return paint->color & 0x00ffffff | (a << 24);
    }
}

static void buildShapePath2(HDC hdc, const NSVGpath *path)
{
    // 移动到第一个点
    ::MoveToEx(hdc, (int)path->pts[0], (int)path->pts[1], NULL);
    // 添加三次贝塞尔曲线段
    // nanoSVG 中 pts 按 2 个值一组，每 4 个点（8 个浮点数）构成一个三次贝塞尔曲线段
    // 但代码中循环步长是 3（因为每个曲线段需要 3 个额外点，起点已存在）
    for (int i = 0; i < path->npts - 1; i += 3)
    {
        POINT pts[3];
        pts[0].x = (int)path->pts[i * 2 + 2];
        pts[0].y = (int)path->pts[i * 2 + 3];
        pts[1].x = (int)path->pts[i * 2 + 4];
        pts[1].y = (int)path->pts[i * 2 + 5];
        pts[2].x = (int)path->pts[i * 2 + 6];
        pts[2].y = (int)path->pts[i * 2 + 7];
        PolyBezierTo(hdc, pts, 3);
    }
    if (path->closed)
    {
        CloseFigure(hdc);
    }
}

static void buildShapePath(HDC hdc, const NSVGpath *path)
{
    // 开始路径
    BeginPath(hdc);
    buildShapePath2(hdc, path);
    EndPath(hdc);
}

static BOOL GetPathBounds(HDC hdc, LPRECT pRect)
{
    int nSize = GetPath(hdc, NULL, NULL, 0);
    if (nSize == -1 || nSize == 0)
        return FALSE;
    
    POINT* pPoints = new POINT[nSize];
    BYTE* pTypes = new BYTE[nSize];
    
    if (GetPath(hdc, pPoints, pTypes, nSize) == -1)
    {
        delete[] pPoints;
        delete[] pTypes;
        return FALSE;
    }
    
    if (nSize > 0)
    {
        pRect->left = pRect->right = pPoints[0].x;
        pRect->top = pRect->bottom = pPoints[0].y;
        
        for (int i = 1; i < nSize; i++)
        {
            if (pPoints[i].x < pRect->left) pRect->left = pPoints[i].x;
            if (pPoints[i].x > pRect->right) pRect->right = pPoints[i].x;
            if (pPoints[i].y < pRect->top) pRect->top = pPoints[i].y;
            if (pPoints[i].y > pRect->bottom) pRect->bottom = pPoints[i].y;
        }
    }
    
    delete[] pPoints;
    delete[] pTypes;
    return TRUE;
}

static COLORREF nsvgColorToCOLORREF(unsigned int color, BYTE byAlpha)
{
    if (byAlpha == 0xff)
        return color;
    BYTE a = GetAValue(color) * (byAlpha / 255.0f);
    return (color & 0x00ffffff) | (a << 24);
}

static void renderNSVGshape(HDC hdc, const NSVGimage *image, const NSVGshape *shape, BYTE byAlpha, LPCRECT prcSrc)
{
    if (!(shape->flags & NSVG_FLAGS_VISIBLE))
        return;
    if (!nsvgShapeIntersectsSrcRect(shape, prcSrc))
        return;

    // Save the device context state
    int state = SaveDC(hdc);
    // 计算形状的最终透明度
    float opacity = shape->opacity * (byAlpha / 255.0f);
    BYTE shapeAlpha = (BYTE)(opacity * 255.0f + 0.5f);
    if (shapeAlpha == 0)
    {
        RestoreDC(hdc, state);
        return;
    }

    // Check if the shape has a clipPath
    if (image && shape->clipPath[0] != '\0')
    {
        NSVGclipPathData* clipPath = nsvgFindClipPath(image, shape->clipPath);
        if (clipPath && clipPath->paths)
        {
            BeginPath(hdc);
            // Apply clip paths
            for (const NSVGpath* clipPathItem = clipPath->paths; clipPathItem != NULL; clipPathItem = clipPathItem->next)
            {
                buildShapePath2(hdc, clipPathItem);
            }
            EndPath(hdc);
            SelectClipPath(hdc, RGN_AND);
        }
    }

    // 设置填充模式
    int fillMode = (shape->fillRule == NSVG_FILLRULE_EVENODD) ? ALTERNATE : WINDING;
    SetPolyFillMode(hdc, fillMode);

    // 构建合并填充路径
    bool hasFill = (shape->fill.type != NSVG_PAINT_NONE);
    bool fillPathBuilt = false;
    if (hasFill)
    {
        BeginPath(hdc);
        for (NSVGpath *path = shape->paths; path != NULL; path = path->next)
        {
            if (path->npts < 2)
                continue;
            buildShapePath2(hdc, path);
        }
        EndPath(hdc);
        fillPathBuilt = true;
    }

    // 按 paintOrder 顺序绘制填充和描边
    bool fillDrawn = false;
    unsigned char paintOrder = shape->paintOrder;
    for (int j = 0; j < 3; ++j)
    {
        unsigned char order = (paintOrder >> (2 * j)) & 0x03;
        if (order == NSVG_PAINT_FILL && hasFill)
        {
            if (fillDrawn || !fillPathBuilt)
                continue;
            if (shape->fill.type == NSVG_PAINT_COLOR)
            {
                COLORREF fillColor = nsvgPaintToCOLORREF(&shape->fill, shapeAlpha);
                HBRUSH hBrush = CreateSolidBrush(fillColor);
                HGDIOBJ oldBrush = ::SelectObject(hdc, hBrush);
                ::FillPath(hdc);
                ::SelectObject(hdc, oldBrush);
                DeleteObject(hBrush);
                fillDrawn = true;
            }
            else if (shape->fill.type == NSVG_PAINT_LINEAR_GRADIENT || shape->fill.type == NSVG_PAINT_RADIAL_GRADIENT)
            {
                NSVGgradient *grad = shape->fill.gradient;
                if (grad && grad->nstops > 0)
                {
                    /* GetPathBounds 拿不到路径点时返回 FALSE 且不写 rcBounds：下面要拿
                     * 它算 width/height 和 radial.centerX = cx/width，未初始化的栈内容
                     * 会变成 inf/NaN 喂进 cairo_pattern_create_radial。空路径本来也
                     * FillPath 不出东西，跳过这个 paint order 条目。
                     * 注意这条防御目前在本演示的资源下走不到（实测 fill/stroke 渐变分支
                     * 进了、GetPathBounds 全部成功），它是把 UB 挡在门口，不是某次崩溃
                     * 已被证实的修复。 */
                    RECT rcBounds = {0};
                    if (!GetPathBounds(hdc, &rcBounds) || rcBounds.right <= rcBounds.left
                        || rcBounds.bottom <= rcBounds.top)
                        continue;
                    float width = rcBounds.right - rcBounds.left;
                    float height = rcBounds.bottom - rcBounds.top;

                    int nstops = grad->nstops > 8 ? 8 : grad->nstops;
                    
                    // Create gradient items
                    std::vector<GRADIENTITEM> gradientItems(nstops);
                    for (int i = 0; i < nstops; i++)
                    {
                        gradientItems[i].cr = nsvgColorToCOLORREF(grad->stops[i].color, shapeAlpha);
                        gradientItems[i].pos = grad->stops[i].offset;
                    }
                    
                    // Create gradient info
                    GRADIENTINFO gradInfo;
                    if (shape->fill.type == NSVG_PAINT_LINEAR_GRADIENT)
                    {
                        gradInfo.type = grad_linear;
                        float x1 = nsvgConvertToPixels(grad->linear.x1, rcBounds.left, width, 0);
                        float y1 = nsvgConvertToPixels(grad->linear.y1, rcBounds.top, height, 0);
                        float x2 = nsvgConvertToPixels(grad->linear.x2, rcBounds.left, width, 0);
                        float y2 = nsvgConvertToPixels(grad->linear.y2, rcBounds.top, height, 0);
                        float dx = x2 - x1;
                        float dy = y2 - y1;
                        if(fabs(dy) < 1e-6f)
                            gradInfo.angle = 0.0f;
                        else if(fabs(dx) < 1e-6f)
                            gradInfo.angle = 90.0f;
                        else
                            gradInfo.angle = atan2f(dy, dx) * 180.0f / M_PI;
                    }
                    else
                    {
                        gradInfo.type = grad_radial;
                        float cx = nsvgConvertToPixels(grad->radial.cx, 0, width, 0);
                        float cy = nsvgConvertToPixels(grad->radial.cy, 0, height, 0);
                        float radius = nsvgConvertToPixels(grad->radial.r, 0, (width + height)/2, 25);            

                        gradInfo.radial.centerX = cx/width;
                        gradInfo.radial.centerY = cy/height;
                        gradInfo.radial.radius = radius;
                    }
                    
                    // Create gradient brush
                    HBRUSH hGradientBrush = CreateGradientBrush(&gradientItems[0], nstops, &gradInfo, shapeAlpha, (TILEMODE)grad->spread);
                    if (hGradientBrush)
                    {
                        HGDIOBJ oldBrush = ::SelectObject(hdc, hGradientBrush);
                        ::FillPath(hdc);
                        ::SelectObject(hdc, oldBrush);
                        DeleteObject(hGradientBrush);
                        fillDrawn = true;
                    }
                }
            }
        }
        else if (order == NSVG_PAINT_STROKE && shape->stroke.type != NSVG_PAINT_NONE && shape->strokeWidth > 0)
        {
            for (NSVGpath *path = shape->paths; path != NULL; path = path->next)
            {
                if (path->npts < 2)
                    continue;
                buildShapePath(hdc, path);
                
                LOGBRUSH lb;
                lb.lbStyle = BS_SOLID;
                lb.lbHatch = 0;

                // Handle stroke with gradient support
                HBRUSH hStrokeBrush = NULL;
                
                if (shape->stroke.type == NSVG_PAINT_COLOR)
                {
                    lb.lbColor = nsvgPaintToCOLORREF(&shape->stroke, shapeAlpha);
                }
                else if (shape->stroke.type == NSVG_PAINT_LINEAR_GRADIENT || shape->stroke.type == NSVG_PAINT_RADIAL_GRADIENT)
                {
                    NSVGgradient *grad = shape->stroke.gradient;
                    if (grad && grad->nstops > 0)
                    {
                        /* 同上：空路径不给出边界，跳过这条路径的描边（本来也画不出东西）。 */
                        RECT rcBounds={0};
                        if (!GetPathBounds(hdc, &rcBounds) || rcBounds.right <= rcBounds.left
                            || rcBounds.bottom <= rcBounds.top)
                            continue;
                        float width = rcBounds.right - rcBounds.left;
                        float height = rcBounds.bottom - rcBounds.top;

                        int nstops = grad->nstops > 8 ? 8 : grad->nstops;
                        
                        // Create gradient items
                        std::vector<GRADIENTITEM> gradientItems(nstops);
                        for (int i = 0; i < nstops; i++)
                        {
                            gradientItems[i].cr = nsvgColorToCOLORREF(grad->stops[i].color, shapeAlpha);
                            gradientItems[i].pos = grad->stops[i].offset;
                        }
                        
                        // Create gradient info
                        GRADIENTINFO gradInfo;
                        if (shape->stroke.type == NSVG_PAINT_LINEAR_GRADIENT)
                        {
                            gradInfo.type = grad_linear;
                            float x1 = nsvgConvertToPixels(grad->linear.x1, rcBounds.left, width, 0);
                            float y1 = nsvgConvertToPixels(grad->linear.y1, rcBounds.top, height, 0);
                            float x2 = nsvgConvertToPixels(grad->linear.x2, rcBounds.left, width, 0);
                            float y2 = nsvgConvertToPixels(grad->linear.y2, rcBounds.top, height, 0);
                            float dx = x2 - x1;
                            float dy = y2 - y1;
                            if(fabs(dy) < 1e-6f)
                                gradInfo.angle = 0.0f;
                            else if(fabs(dx) < 1e-6f)
                                gradInfo.angle = 90.0f;
                            else
                                gradInfo.angle = atan2f(dy, dx) * 180.0f / M_PI;
                        }
                        else
                        {
                            gradInfo.type = grad_radial;
                            float cx = nsvgConvertToPixels(grad->radial.cx, 0, width, 0);
                            float cy = nsvgConvertToPixels(grad->radial.cy, 0, height, 0);
                            float radius = nsvgConvertToPixels(grad->radial.r, 0, (width + height)/2, 25);

                            gradInfo.radial.centerX = cx/width;
                            gradInfo.radial.centerY = cy/height;
                            gradInfo.radial.radius = radius;
                        }
                        
                        // Create gradient brush
                        hStrokeBrush = CreateGradientBrush(&gradientItems[0], nstops, &gradInfo, shapeAlpha, (TILEMODE)grad->spread);
                        if (hStrokeBrush)
                        {
                            lb.lbStyle = BS_BRUSH;
                            lb.lbHatch = (LONG_PTR)hStrokeBrush;
                        }
                    }
                }
                
                // If gradient brush creation failed or it's a solid color, use solid brush
                if (!hStrokeBrush && shape->stroke.type == NSVG_PAINT_COLOR)
                {
                    lb.lbColor = nsvgPaintToCOLORREF(&shape->stroke, shapeAlpha);
                }

                int capStyle = PS_ENDCAP_FLAT;
                switch (shape->strokeLineCap)
                {
                case NSVG_CAP_BUTT:
                    capStyle = PS_ENDCAP_FLAT;
                    break;
                case NSVG_CAP_ROUND:
                    capStyle = PS_ENDCAP_ROUND;
                    break;
                case NSVG_CAP_SQUARE:
                    capStyle = PS_ENDCAP_SQUARE;
                    break;
                }

                int joinStyle = PS_JOIN_MITER;
                switch (shape->strokeLineJoin)
                {
                case NSVG_JOIN_MITER:
                    joinStyle = PS_JOIN_MITER;
                    break;
                case NSVG_JOIN_ROUND:
                    joinStyle = PS_JOIN_ROUND;
                    break;
                case NSVG_JOIN_BEVEL:
                    joinStyle = PS_JOIN_BEVEL;
                    break;
                }

                DWORD penStyle = PS_GEOMETRIC | joinStyle | capStyle;
                if (shape->strokeDashCount > 0)
                {
                    penStyle |= PS_USERSTYLE;
                }
                else
                {
                    penStyle |= PS_SOLID;
                }
                DWORD dashArray[8] = {0};
                for (int i = 0; i < shape->strokeDashCount; i++)
                {
                    dashArray[i] = (DWORD)(shape->strokeDashArray[i]);
                }
                HPEN hPen = ExtCreatePen(penStyle, (int)shape->strokeWidth, &lb,
                    shape->strokeDashCount,
                    dashArray);
                HGDIOBJ oldPen = ::SelectObject(hdc, hPen);
                StrokePath(hdc);
                ::SelectObject(hdc, oldPen);
                DeleteObject(hPen);
                if (hStrokeBrush)
                    DeleteObject(hStrokeBrush);
            }
        }
    }

    // Restore the device context state if a clipPath was applied
    RestoreDC(hdc, state);
}

static void renderNSVGtext(HDC hdc, const NSVGtext *text, BYTE byAlpha, LPCRECT prcSrc)
{
    if (!text || text->text[0] == '\0')
        return;

    float opacity = text->opacity * (byAlpha / 255.0f);
    BYTE textAlpha = (BYTE)(opacity * 255.0f + 0.5f);
    if (textAlpha == 0)
        return;

    // 获取文本颜色（RGB）
    COLORREF textColor = (text->fillColor);
    COLORREF crOld = ::SetTextColor(hdc, textColor);
    // 创建字体
    LOGFONT lf = { 0 };
    lf.lfHeight = (int)(text->fontSize);
    // 字体名称：UTF-8 转 ANSI
    char szFace[LF_FACESIZE] = { 0 };
    if (text->fontFamily[0])
    {
        // 简单拷贝，可能需要更复杂的转换
        strncpy(szFace, text->fontFamily, LF_FACESIZE - 1);
    }
    else
    {
        strcpy(szFace, "Arial");
    }
#ifdef _UNICODE
    // szFace 是 UTF-8 窄字符，lfFaceName 在 UNICODE 下是 wchar_t[]，必须做编码转换。
    MultiByteToWideChar(CP_UTF8, 0, szFace, -1, lf.lfFaceName, LF_FACESIZE);
#else
    strncpy(lf.lfFaceName, szFace, LF_FACESIZE - 1);
#endif
    if (text->fontWeight >= 7)
        lf.lfWeight = FW_BOLD;
    if (text->fontStyle == 1 || text->fontStyle == 2)
        lf.lfItalic = TRUE;
    HFONT hFont = CreateFontIndirect(&lf);
    HGDIOBJ oldFont = ::SelectObject(hdc, hFont);

    // 计算文本宽度，用于对齐
    int len = (int)strlen(text->text);
    float textLeft = 0.0f;
    float textTop = 0.0f;
    float textRight = 0.0f;
    float textBottom = 0.0f;
    
    if (len > 0)
    {
        SIZE sz;
        GetTextExtentPoint32A(hdc, text->text, len, &sz);
        textRight = (float)sz.cx;
        textBottom = (float)sz.cy;
        
        // 根据锚点调整 x
        if (text->anchor == NSVG_ANCHOR_MIDDLE)
        {
            textLeft = -sz.cx / 2.0f;
            textRight = sz.cx / 2.0f;
        }
        else if (text->anchor == NSVG_ANCHOR_END)
        {
            textLeft = -(float)sz.cx;
            textRight = 0.0f;
        }
        
        // 文本基线调整：使用 GetTextMetrics 获取 ascent
        TEXTMETRIC tm;
        GetTextMetrics(hdc, &tm);
        float baseline = (float)tm.tmAscent;
        textTop = -baseline;
        textBottom = textBottom - baseline;
    }

    // 检查文本是否与源矩形相交
    // nanosvg xform 语义 (行向量约定, 见 nsvg__xformPoint):
    //   dx = x*xform[0] + y*xform[2] + xform[4]
    //   dy = x*xform[1] + y*xform[3] + xform[5]
    // 即 a=xform[0], b=xform[1], c=xform[2], d=xform[3], tx=xform[4], ty=xform[5]
    // Windows XFORM (列向量约定, MSDN):
    //   x' = eM11*x + eM21*y + eDx
    //   y' = eM12*x + eM22*y + eDy
    // 因此: eM11=a, eM12=b, eM21=c, eM22=d, eDx=tx, eDy=ty.
    XFORM textXForm;
    textXForm.eM11 = text->xform[0];
    textXForm.eM12 = text->xform[1];
    textXForm.eM21 = text->xform[2];
    textXForm.eM22 = text->xform[3];
    textXForm.eDx = text->xform[4];
    textXForm.eDy = text->xform[5];
    
    bool hasTransform = (textXForm.eM11 != 1.0f || textXForm.eM12 != 0.0f || 
                       textXForm.eM21 != 0.0f || textXForm.eM22 != 1.0f ||
                       textXForm.eDx != 0.0f || textXForm.eDy != 0.0f);
    
    if (!nsvgTextIntersectsSrcRect(text, textLeft, textTop, textRight, textBottom, hasTransform ? &textXForm : NULL, prcSrc))
        return;

    // 保存当前变换矩阵
    XFORM oldXForm;
    GetWorldTransform(hdc, &oldXForm);

    // 应用文本的变换矩阵。
    ModifyWorldTransform(hdc, &textXForm, MWT_LEFTMULTIPLY);

    // 计算文本位置
    int x = 0;
    int y = 0;
    if (len > 0)
    {
        SIZE sz;
        GetTextExtentPoint32A(hdc, text->text, len, &sz);
        x = 0;
        y = 0;
        // 根据锚点调整 x
        if (text->anchor == NSVG_ANCHOR_MIDDLE)
        {
            x -= sz.cx / 2;
        }
        else if (text->anchor == NSVG_ANCHOR_END)
        {
            x -= sz.cx;
        }
        // 文本基线调整：使用 GetTextMetrics 获取 ascent
        TEXTMETRIC tm;
        GetTextMetrics(hdc, &tm);
        y -= tm.tmAscent;
        ::TextOutA(hdc, x, y, text->text, len);
    }

    // 恢复原始变换矩阵
    SetWorldTransform(hdc, &oldXForm);

    ::SetTextColor(hdc, crOld);
    ::SelectObject(hdc, oldFont);
    DeleteObject(hFont);
}

HRESULT SRenderTarget_GDI::DrawSVG(ISvgObj *pSvgObj, LPCRECT pRect, LPCRECT prcSrc, BYTE byAlpha)
{

    if (!pSvgObj || !pRect)
        return E_INVALIDARG;
    if (!m_hdc)
        return E_FAIL;
    NSVGimage *pSvg = (NSVGimage *)pSvgObj->GetPtr();
    if (!pSvg)
        return E_INVALIDARG;

    int nWid = pRect->right - pRect->left;
    int nHei = pRect->bottom - pRect->top;
    if (nWid <= 0 || nHei <= 0)
        return E_INVALIDARG;

    // 计算源矩形和目标矩形的映射变换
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

    float scaleX = nWid / srcWidth;
    float scaleY = nHei / srcHeight;
    float tx = (float)pRect->left;
    float ty = (float)pRect->top;

    HDC hdc = m_hdc;
    int state = SaveDC(hdc);
    ::IntersectClipRect(hdc, pRect->left, pRect->top, pRect->right, pRect->bottom);
    // 设置高级图形模式，以便使用世界变换
    SetGraphicsMode(hdc, GM_ADVANCED);
    SetBkMode(hdc, TRANSPARENT);
    XFORM oldTransform;
    GetWorldTransform(m_hdc, &oldTransform);

    // Convert D2D matrix transformation to simple formula:
    // globalTransform = Translation(-srcX, -srcY) * Scale(scaleX, scaleY) * Translation(tx, ty) * oldTransformMatrix
    // Matrix multiplication: M' = T(tx,ty) * S(sx,sy) * T(-srcX,-srcY) * M
    // Step 1: T(-srcX, -srcY) * M
    //         [ eM11 eM12 0 ]   [ 1  0  0 ]   [ eM11        eM12        0 ]
    //         [ eM21 eM22 0 ] * [ 0  1  0 ] = [ eM21        eM22        0 ]
    //         [ eDx  eDy  1 ]   [ -sx -sy 1 ]   [ eDx-eM11*sx eDy-eM12*sy 1 ]
    //
    // Step 2: S(sx, sy) * result1
    //         [ 1  0  0 ]   [ eM11        eM12        0 ]   [ eM11*sx           eM12*sy           0 ]
    //         [ 0  1  0 ] * [ eM21        eM22        0 ] = [ eM21*sx           eM22*sy           0 ]
    //         [ 0  0  1 ]   [ eDx-eM11*sx eDy-eM12*sy 1 ]   [ eDx-eM11*sx+eDy*0 eDy-eM12*sy+eDy*0 1 ]
    //         Wait, scale matrix is:
    //         [ sx 0  0 ]
    //         [ 0  sy 0 ]
    //         [ 0  0  1 ]
    //         So: [ sx*eM11  sy*eM12  0 ]
    //             [ sx*eM21  sy*eM22  0 ]
    //             [ sx*(eDx-eM11*srcX) sy*(eDy-eM12*srcY) 1 ]
    //
    // Step 3: T(tx, ty) * result2
    //         [ 1 0 0 ]   [ sx*eM11  sy*eM12  0 ]   [ sx*eM11              sy*eM12              0 ]
    //         [ 0 1 0 ] * [ sx*eM21  sy*eM22  0 ] = [ sx*eM21              sy*eM22              0 ]
    //         [ tx ty 1 ] [ sx*(eDx-eM11*srcX) ... 1 ] [ tx*sx*eM11+ty*sx*eM21+sx*(eDx-eM11*srcX) tx*sy*eM12+ty*sy*eM22+sy*(eDy-eM12*srcY) 1 ]
    //
    // Simplified final formula:
    XFORM newTransform;
    // After full derivation:
    newTransform.eM11 = oldTransform.eM11 * scaleX;
    newTransform.eM12 = oldTransform.eM12 * scaleY;
    newTransform.eM21 = oldTransform.eM21 * scaleX;
    newTransform.eM22 = oldTransform.eM22 * scaleY;
    newTransform.eDx = oldTransform.eDx + oldTransform.eM11 * (tx - srcX * scaleX) + oldTransform.eM21 * (ty - srcY * scaleY);
    newTransform.eDy = oldTransform.eDy + oldTransform.eM12 * (tx - srcX * scaleX) + oldTransform.eM22 * (ty - srcY * scaleY);
    SetWorldTransform(hdc, &newTransform);

    // 遍历所有形状
    for (NSVGshape *shape = pSvg->shapes; shape != NULL; shape = shape->next)
    {
        renderNSVGshape(hdc, pSvg, shape, byAlpha, prcSrc);
    }

    // 渲染文本（简化版，使用 DrawText）
    for (NSVGtext *text = pSvg->texts; text != NULL; text = text->next)
    {
        renderNSVGtext(hdc, text, byAlpha, prcSrc);
    }
    RestoreDC(hdc,state);
    return S_OK;
}

#else
HRESULT SRenderTarget_GDI::DrawSVG(ISvgObj *pSvg, LPCRECT pRect, LPCRECT prcSrc, BYTE byAlpha)
{
    (void)pSvg;
    (void)pRect;
    (void)prcSrc;
    (void)byAlpha;
    return E_NOTIMPL;
}
#endif // SOUI_ENABLE_SVG
//////////////////////////////////////////////////////////////////////////
//  SPath_GDI
//////////////////////////////////////////////////////////////////////////
SPath_GDI::SPath_GDI(IRenderFactory *pRenderFac)
    : TGdiRenderObjImpl<IPathS, OT_PATH>(pRenderFac)
    , m_fillType(kWinding_FillType)
    , m_bBoundsValid(FALSE)
    , m_bHasLastPoint(FALSE)
{
    SetRect(&m_bounds, 0, 0, 0, 0);
    m_lastPoint.fX = m_lastPoint.fY = 0.0f;
}

SPath_GDI::~SPath_GDI()
{
    // Commands will be automatically cleaned up by SArray destructor
}

FillType SPath_GDI::getFillType() const
{
    return m_fillType;
}

void SPath_GDI::setFillType(FillType ft)
{
    m_fillType = ft;
}

void SPath_GDI::reset()
{
    m_commands.RemoveAll();
    m_bHasLastPoint = FALSE;
    m_bBoundsValid = FALSE;
    SetRect(&m_bounds, 0, 0, 0, 0);
}

BOOL SPath_GDI::isEmpty() const
{
    return m_commands.GetCount() == 0;
}

void SPath_GDI::getBounds(LPRECT prc) const
{
    if (!m_bBoundsValid)
    {
        const_cast<SPath_GDI *>(this)->UpdateBounds();
    }
    *prc = m_bounds;
}

void SPath_GDI::moveTo(float x, float y)
{
    PathCommand cmd;
    cmd.type = PATH_CMD_MOVETO;
    cmd.data.moveTo.x = x;
    cmd.data.moveTo.y = y;
    AddCommand(cmd);

    m_lastPoint.fX = x;
    m_lastPoint.fY = y;
    m_bHasLastPoint = TRUE;
    m_bBoundsValid = FALSE;
}

void SPath_GDI::rMoveTo(float dx, float dy)
{
    if (m_bHasLastPoint)
    {
        moveTo(m_lastPoint.fX + dx, m_lastPoint.fY + dy);
    }
    else
    {
        moveTo(dx, dy);
    }
}

void SPath_GDI::lineTo(float x, float y)
{
    PathCommand cmd;
    cmd.type = PATH_CMD_LINETO;
    cmd.data.lineTo.x = x;
    cmd.data.lineTo.y = y;
    AddCommand(cmd);

    m_lastPoint.fX = x;
    m_lastPoint.fY = y;
    m_bHasLastPoint = TRUE;
    m_bBoundsValid = FALSE;
}

void SPath_GDI::rLineTo(float dx, float dy)
{
    if (m_bHasLastPoint)
    {
        lineTo(m_lastPoint.fX + dx, m_lastPoint.fY + dy);
    }
    else
    {
        lineTo(dx, dy);
    }
}

void SPath_GDI::quadTo(float x1, float y1, float x2, float y2)
{
    // GDI doesn't have native quadratic Bezier support, so we approximate with cubic
    // Convert quadratic to cubic Bezier
    if (!m_bHasLastPoint)
        return;

    float x0 = m_lastPoint.fX;
    float y0 = m_lastPoint.fY;

    // Cubic control points for quadratic approximation
    float cx1 = x0 + 2.0f / 3.0f * (x1 - x0);
    float cy1 = y0 + 2.0f / 3.0f * (y1 - y0);
    float cx2 = x2 + 2.0f / 3.0f * (x1 - x2);
    float cy2 = y2 + 2.0f / 3.0f * (y1 - y2);

    cubicTo(cx1, cy1, cx2, cy2, x2, y2);
}

void SPath_GDI::rQuadTo(float dx1, float dy1, float dx2, float dy2)
{
    if (m_bHasLastPoint)
    {
        quadTo(m_lastPoint.fX + dx1, m_lastPoint.fY + dy1, m_lastPoint.fX + dx2, m_lastPoint.fY + dy2);
    }
}

void SPath_GDI::conicTo(float x1, float y1, float x2, float y2, float w)
{
    // GDI doesn't support conic curves, approximate with quadratic
    quadTo(x1, y1, x2, y2);
}

void SPath_GDI::rConicTo(float dx1, float dy1, float dx2, float dy2, float w)
{
    if (m_bHasLastPoint)
    {
        conicTo(m_lastPoint.fX + dx1, m_lastPoint.fY + dy1, m_lastPoint.fX + dx2, m_lastPoint.fY + dy2, w);
    }
}

void SPath_GDI::cubicTo(float x1, float y1, float x2, float y2, float x3, float y3)
{
    if (!m_bHasLastPoint)
        return;

    PathCommand cmd;
    cmd.type = PATH_CMD_CUBICTO;
    cmd.data.cubicTo.x1 = x1;
    cmd.data.cubicTo.y1 = y1;
    cmd.data.cubicTo.x2 = x2;
    cmd.data.cubicTo.y2 = y2;
    cmd.data.cubicTo.x3 = x3;
    cmd.data.cubicTo.y3 = y3;
    AddCommand(cmd);

    m_lastPoint.fX = x3;
    m_lastPoint.fY = y3;
    m_bBoundsValid = FALSE;
}

void SPath_GDI::rCubicTo(float x1, float y1, float x2, float y2, float x3, float y3)
{
    if (m_bHasLastPoint)
    {
        cubicTo(m_lastPoint.fX + x1, m_lastPoint.fY + y1, m_lastPoint.fX + x2, m_lastPoint.fY + y2, m_lastPoint.fX + x3, m_lastPoint.fY + y3);
    }
}

void SPath_GDI::addRect(const RECT *rect, Direction dir)
{
    addRect2((float)rect->left, (float)rect->top, (float)rect->right, (float)rect->bottom, dir);
}

void SPath_GDI::addRect2(float left, float top, float right, float bottom, Direction dir)
{
    PathCommand cmd;
    cmd.type = PATH_CMD_ADDRECT;
    cmd.data.addRect.left = left;
    cmd.data.addRect.top = top;
    cmd.data.addRect.right = right;
    cmd.data.addRect.bottom = bottom;
    cmd.data.addRect.dir = dir;
    AddCommand(cmd);

    m_bBoundsValid = FALSE;
}

void SPath_GDI::addOval(const RECT *oval, Direction dir)
{
    addOval2((float)oval->left, (float)oval->top, (float)oval->right, (float)oval->bottom, dir);
}

void SPath_GDI::addOval2(float left, float top, float right, float bottom, Direction dir)
{
    PathCommand cmd;
    cmd.type = PATH_CMD_ADDOVAL;
    cmd.data.addOval.left = left;
    cmd.data.addOval.top = top;
    cmd.data.addOval.right = right;
    cmd.data.addOval.bottom = bottom;
    cmd.data.addOval.dir = dir;
    AddCommand(cmd);

    // Update last point to bottom of ellipse
    m_lastPoint.fX = (left + right) / 2.0f;
    m_lastPoint.fY = bottom;
    m_bHasLastPoint = TRUE;
    m_bBoundsValid = FALSE;
}

void SPath_GDI::addCircle(float x, float y, float radius, Direction dir)
{
    addOval2(x - radius, y - radius, x + radius, y + radius, dir);
}

void SPath_GDI::addArc(const RECT *oval, float startAngle, float sweepAngle)
{
    addArc2((float)oval->left, (float)oval->top, (float)oval->right, (float)oval->bottom, startAngle, sweepAngle);
}

void SPath_GDI::addArc2(float left, float top, float right, float bottom, float startAngle, float sweepAngle)
{
    PathCommand cmd;
    cmd.type = PATH_CMD_ADDARC;
    cmd.data.addArc.left = left;
    cmd.data.addArc.top = top;
    cmd.data.addArc.right = right;
    cmd.data.addArc.bottom = bottom;
    cmd.data.addArc.startAngle = startAngle;
    cmd.data.addArc.sweepAngle = sweepAngle;
    AddCommand(cmd);

    // Calculate end point for last point tracking
    float centerX = (left + right) / 2.0f;
    float centerY = (top + bottom) / 2.0f;
    float radiusX = (right - left) / 2.0f;
    float radiusY = (bottom - top) / 2.0f;
    float endRad = (startAngle + sweepAngle) * 3.14159f / 180.0f;

    m_lastPoint.fX = centerX + radiusX * cos(endRad);
    m_lastPoint.fY = centerY - radiusY * sin(endRad);
    m_bHasLastPoint = TRUE;
    m_bBoundsValid = FALSE;
}

void SPath_GDI::addRoundRect(const RECT *rect, float rx, float ry, Direction dir)
{
    addRoundRect2((float)rect->left, (float)rect->top, (float)rect->right, (float)rect->bottom, rx, ry, dir);
}

void SPath_GDI::addRoundRect2(float left, float top, float right, float bottom, float rx, float ry, Direction dir)
{
    PathCommand cmd;
    cmd.type = PATH_CMD_ADDROUNDRECT;
    cmd.data.addRoundRect.left = left;
    cmd.data.addRoundRect.top = top;
    cmd.data.addRoundRect.right = right;
    cmd.data.addRoundRect.bottom = bottom;
    cmd.data.addRoundRect.rx = rx;
    cmd.data.addRoundRect.ry = ry;
    cmd.data.addRoundRect.dir = dir;
    AddCommand(cmd);

    // Update last point
    m_lastPoint.fX = left;
    m_lastPoint.fY = top;
    m_bHasLastPoint = TRUE;
    m_bBoundsValid = FALSE;
}

void SPath_GDI::addPoly(const POINT pts[], int count, BOOL close)
{
    if (count < 2)
        return;

    PathCommand cmd;
    cmd.type = PATH_CMD_ADDPOLY;
    cmd.addPoly.reset(new PathCommand::AddPolyData());
    cmd.addPoly->close = close;
    for (int i = 0; i < count; i++)
    {
        cmd.addPoly->points.Add(pts[i]);
    }
    AddCommand(cmd);

    m_lastPoint.fX = (float)pts[count - 1].x;
    m_lastPoint.fY = (float)pts[count - 1].y;
    m_bHasLastPoint = TRUE;
    m_bBoundsValid = FALSE;
}

void SPath_GDI::offset(float dx, float dy)
{
    for (UINT i = 0; i < m_commands.GetCount(); i++)
    {
        PathCommand &cmd = m_commands[i];

        switch (cmd.type)
        {
        case PATH_CMD_MOVETO:
            cmd.data.moveTo.x += dx;
            cmd.data.moveTo.y += dy;
            break;

        case PATH_CMD_LINETO:
            cmd.data.lineTo.x += dx;
            cmd.data.lineTo.y += dy;
            break;

        case PATH_CMD_QUADTO:
            cmd.data.quadTo.x1 += dx;
            cmd.data.quadTo.y1 += dy;
            cmd.data.quadTo.x2 += dx;
            cmd.data.quadTo.y2 += dy;
            break;

        case PATH_CMD_CUBICTO:
            cmd.data.cubicTo.x1 += dx;
            cmd.data.cubicTo.y1 += dy;
            cmd.data.cubicTo.x2 += dx;
            cmd.data.cubicTo.y2 += dy;
            cmd.data.cubicTo.x3 += dx;
            cmd.data.cubicTo.y3 += dy;
            break;

        case PATH_CMD_ADDRECT:
            cmd.data.addRect.left += dx;
            cmd.data.addRect.top += dy;
            cmd.data.addRect.right += dx;
            cmd.data.addRect.bottom += dy;
            break;

        case PATH_CMD_ADDOVAL:
            cmd.data.addOval.left += dx;
            cmd.data.addOval.top += dy;
            cmd.data.addOval.right += dx;
            cmd.data.addOval.bottom += dy;
            break;

        case PATH_CMD_ADDCIRCLE:
            cmd.data.addCircle.x += dx;
            cmd.data.addCircle.y += dy;
            break;

        case PATH_CMD_ADDARC:
            cmd.data.addArc.left += dx;
            cmd.data.addArc.top += dy;
            cmd.data.addArc.right += dx;
            cmd.data.addArc.bottom += dy;
            break;

        case PATH_CMD_ADDROUNDRECT:
            cmd.data.addRoundRect.left += dx;
            cmd.data.addRoundRect.top += dy;
            cmd.data.addRoundRect.right += dx;
            cmd.data.addRoundRect.bottom += dy;
            break;

        case PATH_CMD_ADDPOLY:
            if (cmd.addPoly)
            {
                for (int j = 0; j < cmd.addPoly->points.GetCount(); j++)
                {
                    cmd.addPoly->points[j].x += (LONG)dx;
                    cmd.addPoly->points[j].y += (LONG)dy;
                }
            }
            break;

        case PATH_CMD_ADDSTRING:
            if (cmd.addString)
            {
                cmd.addString->stringX += dx;
                cmd.addString->stringY += dy;
            }
            break;

        case PATH_CMD_BEGINFIGURE:
            cmd.data.beginFigure.x += dx;
            cmd.data.beginFigure.y += dy;
            break;

        // 其他命令类型不需要处理坐标偏移
        case PATH_CMD_RESET:
        case PATH_CMD_TRANSFORM:
        case PATH_CMD_ENDFIGURE:
        case PATH_CMD_CLOSE:
        case PATH_CMD_UNKNOWN:
        default:
            break;
        }
    }

    // 更新最后点坐标
    if (m_bHasLastPoint)
    {
        m_lastPoint.fX += dx;
        m_lastPoint.fY += dy;
    }

    // 如果边界已计算，则也需要更新
    if (m_bBoundsValid)
    {
        OffsetRect(&m_bounds, (int)dx, (int)dy);
    }
}

void SPath_GDI::transform(const IxForm *matrix)
{
    if (!matrix)
        return;

    PathCommand cmd;
    cmd.type = PATH_CMD_TRANSFORM;
    for (int i = 0; i < 9; i++)
    {
        cmd.data.transform.matrix[i] = matrix->fMat[i];
    }
    AddCommand(cmd);

    m_bBoundsValid = FALSE;
}

BOOL SPath_GDI::getLastPt(fPoint *lastPt) const
{
    if (!m_bHasLastPoint)
        return FALSE;
    *lastPt = m_lastPoint;
    return TRUE;
}

void SPath_GDI::addString(LPCTSTR pszText, int nLen, float x, float y, const IFontS *pFont)
{
    if (!pszText || !pFont)
        return;

    PathCommand cmd;
    cmd.type = PATH_CMD_ADDSTRING;
    cmd.addString.reset(new PathCommand::AddStringData());
    cmd.addString->stringText = pszText;
    cmd.addString->stringX = x;
    cmd.addString->stringY = y;
    cmd.addString->stringFont = const_cast<IFontS *>(pFont);
    AddCommand(cmd);

    m_bBoundsValid = FALSE;
}

IPathS *SPath_GDI::clone() const
{
    SPath_GDI *pClone = new SPath_GDI(m_pRenderFactory);
    pClone->m_fillType = m_fillType;
    pClone->m_bounds = m_bounds;
    pClone->m_bBoundsValid = m_bBoundsValid;
    pClone->m_lastPoint = m_lastPoint;
    pClone->m_bHasLastPoint = m_bHasLastPoint;

    // Copy path data would require more complex implementation
    // For now, return empty clone
    return pClone;
}

BOOL SPath_GDI::beginFigure(float x, float y, BOOL bFill)
{
    PathCommand cmd;
    cmd.type = PATH_CMD_BEGINFIGURE;
    cmd.data.beginFigure.x = x;
    cmd.data.beginFigure.y = y;
    cmd.data.beginFigure.bFill = bFill;
    AddCommand(cmd);

    moveTo(x, y);
    return TRUE;
}

BOOL SPath_GDI::endFigure(BOOL bClose)
{
    PathCommand cmd;
    cmd.type = PATH_CMD_ENDFIGURE;
    cmd.data.endFigure.bClose = bClose;
    AddCommand(cmd);

    return TRUE;
}

float SPath_GDI::getLength() const
{
    // GDI doesn't provide direct path length calculation
    // This would require complex implementation
    return 0.0f;
}

BOOL SPath_GDI::getPosTan(float distance, fPoint *pos, fPoint *vec) const
{
    // GDI doesn't provide direct path position/tangent calculation
    return FALSE;
}

void SPath_GDI::close()
{
    PathCommand cmd;
    cmd.type = PATH_CMD_CLOSE;
    AddCommand(cmd);
}

BOOL SPath_GDI::hitTest(float x, float y) const
{
    HRGN hRgn = CreateRegionFromCommands();
    if (!hRgn)
        return FALSE;

    BOOL bHit = PtInRegion(hRgn, (int)x, (int)y);
    DeleteObject(hRgn);
    return bHit;
}

BOOL SPath_GDI::hitTestStroke(float x, float y, float strokeSize) const
{
    // For stroke hit testing, we'd need to widen the path
    // Simplified implementation using region
    return hitTest(x, y);
}

// Protected helper methods
void SPath_GDI::AddCommand(const PathCommand &cmd)
{
    m_commands.Add(cmd);
}

void SPath_GDI::ExecuteCommands(HDC hdc) const
{
    if (!hdc)
        return;

    // Set fill mode based on current fill type
    int fillMode = (m_fillType == kWinding_FillType) ? WINDING : ALTERNATE;
    SetPolyFillMode(hdc, fillMode);

    ::BeginPath(hdc);

    for (int i = 0; i < m_commands.GetCount(); i++)
    {
        const PathCommand &cmd = m_commands[i];

        switch (cmd.type)
        {
        case PATH_CMD_RESET:
            ::AbortPath(hdc);
            ::BeginPath(hdc);
            break;

        case PATH_CMD_MOVETO:
            ::MoveToEx(hdc, (int)cmd.data.moveTo.x, (int)cmd.data.moveTo.y, NULL);
            break;

        case PATH_CMD_LINETO:
            ::LineTo(hdc, (int)cmd.data.lineTo.x, (int)cmd.data.lineTo.y);
            break;

        case PATH_CMD_QUADTO:
        {
            // Convert quadratic to cubic Bezier
            POINT currentPos;
            GetCurrentPositionEx(hdc, &currentPos);

            float x0 = (float)currentPos.x;
            float y0 = (float)currentPos.y;
            float x1 = cmd.data.quadTo.x1;
            float y1 = cmd.data.quadTo.y1;
            float x2 = cmd.data.quadTo.x2;
            float y2 = cmd.data.quadTo.y2;

            // Cubic control points for quadratic approximation
            float cx1 = x0 + 2.0f / 3.0f * (x1 - x0);
            float cy1 = y0 + 2.0f / 3.0f * (y1 - y0);
            float cx2 = x2 + 2.0f / 3.0f * (x1 - x2);
            float cy2 = y2 + 2.0f / 3.0f * (y1 - y2);

            POINT pts[3];
            pts[0].x = (LONG)cx1;
            pts[0].y = (LONG)cy1;
            pts[1].x = (LONG)cx2;
            pts[1].y = (LONG)cy2;
            pts[2].x = (LONG)x2;
            pts[2].y = (LONG)y2;
            ::PolyBezierTo(hdc, pts, 3);
        }
        break;

        case PATH_CMD_CUBICTO:
        {
            POINT pts[3];
            pts[0].x = (LONG)cmd.data.cubicTo.x1;
            pts[0].y = (LONG)cmd.data.cubicTo.y1;
            pts[1].x = (LONG)cmd.data.cubicTo.x2;
            pts[1].y = (LONG)cmd.data.cubicTo.y2;
            pts[2].x = (LONG)cmd.data.cubicTo.x3;
            pts[2].y = (LONG)cmd.data.cubicTo.y3;
            ::PolyBezierTo(hdc, pts, 3);
        }
        break;

        case PATH_CMD_ADDRECT:
        {
            float left = cmd.data.addRect.left;
            float top = cmd.data.addRect.top;
            float right = cmd.data.addRect.right;
            float bottom = cmd.data.addRect.bottom;
            Direction dir = cmd.data.addRect.dir;

            if (dir == kCW_Direction)
            {
                ::MoveToEx(hdc, (int)left, (int)top, NULL);
                ::LineTo(hdc, (int)right, (int)top);
                ::LineTo(hdc, (int)right, (int)bottom);
                ::LineTo(hdc, (int)left, (int)bottom);
                ::LineTo(hdc, (int)left, (int)top);
            }
            else
            {
                ::MoveToEx(hdc, (int)left, (int)top, NULL);
                ::LineTo(hdc, (int)left, (int)bottom);
                ::LineTo(hdc, (int)right, (int)bottom);
                ::LineTo(hdc, (int)right, (int)top);
                ::LineTo(hdc, (int)left, (int)top);
            }
        }
        break;

        case PATH_CMD_ADDOVAL:
            ::Ellipse(hdc, (int)cmd.data.addOval.left, (int)cmd.data.addOval.top, (int)cmd.data.addOval.right, (int)cmd.data.addOval.bottom);
            break;

        case PATH_CMD_ADDCIRCLE:
        {
            float x = cmd.data.addCircle.x;
            float y = cmd.data.addCircle.y;
            float r = cmd.data.addCircle.radius;
            ::Ellipse(hdc, (int)(x - r), (int)(y - r), (int)(x + r), (int)(y + r));
        }
        break;

        case PATH_CMD_ADDARC:
        {
            float left = cmd.data.addArc.left;
            float top = cmd.data.addArc.top;
            float right = cmd.data.addArc.right;
            float bottom = cmd.data.addArc.bottom;
            float startAngle = cmd.data.addArc.startAngle;
            float sweepAngle = cmd.data.addArc.sweepAngle;

            // Convert angles and calculate points
            float centerX = (left + right) / 2.0f;
            float centerY = (top + bottom) / 2.0f;
            float radiusX = (right - left) / 2.0f;
            float radiusY = (bottom - top) / 2.0f;

            float startRad = startAngle * 3.14159f / 180.0f;
            float endRad = (startAngle + sweepAngle) * 3.14159f / 180.0f;

            // 角度按屏幕坐标换算（y 向下、3 点钟为 0、顺时针为正），与 Skia 的
            // addArc 一致。GDI 的 Arc 从起点逆时针画到终点，所以要把终点当起点
            // 传进去，逆时针从 end 走到 start 正好覆盖 [startAngle, +sweep]。
            // 写成 y 向上再加不交换参数，会把圆弧镜像到另一边（SpeedMeter 的
            // 缺口从下方跑到上方）。
            int xStart = (int)(centerX + radiusX * cos(startRad));
            int yStart = (int)(centerY + radiusY * sin(startRad));
            int xEnd = (int)(centerX + radiusX * cos(endRad));
            int yEnd = (int)(centerY + radiusY * sin(endRad));

            ::Arc(hdc, (int)left, (int)top, (int)right, (int)bottom, xEnd, yEnd, xStart, yStart);
        }
        break;

        case PATH_CMD_ADDROUNDRECT:
            ::RoundRect(hdc, (int)cmd.data.addRoundRect.left, (int)cmd.data.addRoundRect.top, (int)cmd.data.addRoundRect.right, (int)cmd.data.addRoundRect.bottom, (int)(cmd.data.addRoundRect.rx * 2), (int)(cmd.data.addRoundRect.ry * 2));
            break;

        case PATH_CMD_ADDPOLY:
            if (cmd.addPoly && cmd.addPoly->points.GetCount() >= 2)
            {
                ::MoveToEx(hdc, cmd.addPoly->points[0].x, cmd.addPoly->points[0].y, NULL);
                for (int j = 1; j < cmd.addPoly->points.GetCount(); j++)
                {
                    ::LineTo(hdc, cmd.addPoly->points[j].x, cmd.addPoly->points[j].y);
                }
                if (cmd.addPoly->close)
                {
                    ::LineTo(hdc, cmd.addPoly->points[0].x, cmd.addPoly->points[0].y);
                }
            }
            break;

        case PATH_CMD_ADDSTRING:
            if (cmd.addString && !cmd.addString->stringText.IsEmpty() && cmd.addString->stringFont)
            {
                const SFont_GDI *pGdiFont = static_cast<const SFont_GDI *>((IFontS *)cmd.addString->stringFont);
                HFONT hOldFont = (HFONT)SelectObject(hdc, pGdiFont->GetFont());

                TextOut(hdc, (int)cmd.addString->stringX, (int)cmd.addString->stringY, cmd.addString->stringText, cmd.addString->stringText.GetLength());

                SelectObject(hdc, hOldFont);
            }
            break;

        case PATH_CMD_TRANSFORM:
        {
            XFORM xform;
            xform.eM11 = cmd.data.transform.matrix[0]; // scaleX
            xform.eM12 = cmd.data.transform.matrix[1]; // skewY
            xform.eM21 = cmd.data.transform.matrix[3]; // skewX
            xform.eM22 = cmd.data.transform.matrix[4]; // scaleY
            xform.eDx = cmd.data.transform.matrix[6];  // translateX
            xform.eDy = cmd.data.transform.matrix[7];  // translateY;

            SetGraphicsMode(hdc, GM_ADVANCED);
            SetWorldTransform(hdc, &xform);
        }
        break;

        case PATH_CMD_BEGINFIGURE:
            // Begin figure is handled by the path system automatically
            break;

        case PATH_CMD_ENDFIGURE:
            if (cmd.data.endFigure.bClose)
            {
                ::CloseFigure(hdc);
            }
            break;

        case PATH_CMD_CLOSE:
            ::CloseFigure(hdc);
            break;
        }
    }

    ::EndPath(hdc);
}

HRGN SPath_GDI::CreateRegionFromCommands() const
{
    // Create a temporary memory DC to execute commands and create region
    HDC hMemDC = CreateCompatibleDC(NULL);
    if (!hMemDC)
        return NULL;

    ExecuteCommands(hMemDC);
    HRGN hRgn = ::PathToRegion(hMemDC);

    DeleteDC(hMemDC);
    return hRgn;
}

void SPath_GDI::UpdateBounds()
{
    HRGN hRgn = CreateRegionFromCommands();
    if (hRgn)
    {
        GetRgnBox(hRgn, &m_bounds);
        DeleteObject(hRgn);
    }
    else
    {
        SetRect(&m_bounds, 0, 0, 0, 0);
    }

    m_bBoundsValid = TRUE;
}

BOOL SPath_GDI::op(const IPathS *other, PathOP op, IPathS *out) const
{
    return FALSE;
}

namespace RENDER_GDI
{
SOUI_COM_C BOOL SOUI_COM_API SCreateInstance(IObjRef **ppRenderFactory)
{
    *ppRenderFactory = new SRenderFactory_Gdi();
    return TRUE;
}
} // namespace RENDER_GDI
SNSEND

EXTERN_C BOOL Render_Gdi_SCreateInstance(IObjRef **ppRenderFactory)
{
    SNS::SRenderFactory_Gdi *p = new SNS::SRenderFactory_Gdi();
    *ppRenderFactory = p;
    return TRUE;
}
