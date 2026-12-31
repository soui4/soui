#ifndef __SRENDER_CAPI_H__
#define __SRENDER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SRender-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SRender Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ISvgObj C API Macros */
#define ISvgObj_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ISvgObj_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ISvgObj_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ISvgObj_Load(This, strSvg) \
    ((This)->lpVtbl->Load(This, strSvg))

#define ISvgObj_Free(This) \
    ((This)->lpVtbl->Free(This))

#define ISvgObj_GetPtr(This) \
    ((This)->lpVtbl->GetPtr(This))

#define ISvgObj_GetWidth(This) \
    ((This)->lpVtbl->GetWidth(This))

#define ISvgObj_GetHeight(This) \
    ((This)->lpVtbl->GetHeight(This))

#define ISvgObj_Size(This) \
    ((This)->lpVtbl->Size(This))

/** IRenderObj C API Macros */
#define IRenderObj_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IRenderObj_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IRenderObj_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IRenderObj_GetRenderFactory(This) \
    ((This)->lpVtbl->GetRenderFactory(This))

#define IRenderObj_ObjectType(This) \
    ((This)->lpVtbl->ObjectType(This))

/** IBrushS C API Macros */
#define IBrushS_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IBrushS_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IBrushS_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IBrushS_GetRenderFactory(This) \
    ((This)->lpVtbl->GetRenderFactory(This))

#define IBrushS_ObjectType(This) \
    ((This)->lpVtbl->ObjectType(This))

#define IBrushS_GetBrushType(This) \
    ((This)->lpVtbl->GetBrushType(This))

/** IPenS C API Macros */
#define IPenS_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IPenS_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IPenS_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IPenS_GetRenderFactory(This) \
    ((This)->lpVtbl->GetRenderFactory(This))

#define IPenS_ObjectType(This) \
    ((This)->lpVtbl->ObjectType(This))

#define IPenS_GetWidth(This) \
    ((This)->lpVtbl->GetWidth(This))

#define IPenS_SetWidth(This, nWid) \
    ((This)->lpVtbl->SetWidth(This, nWid))

#define IPenS_GetStyle(This) \
    ((This)->lpVtbl->GetStyle(This))

#define IPenS_SetStyle(This, nStyle) \
    ((This)->lpVtbl->SetStyle(This, nStyle))

#define IPenS_GetColor(This) \
    ((This)->lpVtbl->GetColor(This))

#define IPenS_SetColor(This, cr) \
    ((This)->lpVtbl->SetColor(This, cr))

/** IBitmapS C API Macros */
#define IBitmapS_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IBitmapS_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IBitmapS_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IBitmapS_GetRenderFactory(This) \
    ((This)->lpVtbl->GetRenderFactory(This))

#define IBitmapS_ObjectType(This) \
    ((This)->lpVtbl->ObjectType(This))

#define IBitmapS_Init(This, nWid, nHei, pBits) \
    ((This)->lpVtbl->Init(This, nWid, nHei, pBits))

#define IBitmapS_Init2(This, pImgFrame) \
    ((This)->lpVtbl->Init2(This, pImgFrame))

#define IBitmapS_LoadFromFile(This, pszFileName) \
    ((This)->lpVtbl->LoadFromFile(This, pszFileName))

#define IBitmapS_LoadFromMemory(This, pBuf, szLen) \
    ((This)->lpVtbl->LoadFromMemory(This, pBuf, szLen))

#define IBitmapS_Width(This) \
    ((This)->lpVtbl->Width(This))

#define IBitmapS_Height(This) \
    ((This)->lpVtbl->Height(This))

#define IBitmapS_Size(This) \
    ((This)->lpVtbl->Size(This))

#define IBitmapS_LockPixelBits(This) \
    ((This)->lpVtbl->LockPixelBits(This))

#define IBitmapS_UnlockPixelBits(This, pBuf) \
    ((This)->lpVtbl->UnlockPixelBits(This, pBuf))

#define IBitmapS_GetPixelBits(This) \
    ((This)->lpVtbl->GetPixelBits(This))

#define IBitmapS_Clone(This, ppClone) \
    ((This)->lpVtbl->Clone(This, ppClone))

#define IBitmapS_Scale(This, pOutput, nScale, filterLevel) \
    ((This)->lpVtbl->Scale(This, pOutput, nScale, filterLevel))

#define IBitmapS_Scale2(This, pOutput, nWid, nHei, filterLevel) \
    ((This)->lpVtbl->Scale2(This, pOutput, nWid, nHei, filterLevel))

#define IBitmapS_Save(This, pszFileName, pFormat) \
    ((This)->lpVtbl->Save(This, pszFileName, pFormat))

#define IBitmapS_Save2(This, pszFileName, imgFmt) \
    ((This)->lpVtbl->Save2(This, pszFileName, imgFmt))

#define IBitmapS_ToHBITMAP(This) \
    ((This)->lpVtbl->ToHBITMAP(This))

/** IFontS C API Macros */
#define IFontS_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IFontS_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IFontS_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IFontS_GetRenderFactory(This) \
    ((This)->lpVtbl->GetRenderFactory(This))

#define IFontS_ObjectType(This) \
    ((This)->lpVtbl->ObjectType(This))

#define IFontS_LogFont(This) \
    ((This)->lpVtbl->LogFont(This))

#define IFontS_FamilyName(This) \
    ((This)->lpVtbl->FamilyName(This))

#define IFontS_TextSize(This) \
    ((This)->lpVtbl->TextSize(This))

#define IFontS_IsBold(This) \
    ((This)->lpVtbl->IsBold(This))

#define IFontS_IsUnderline(This) \
    ((This)->lpVtbl->IsUnderline(This))

#define IFontS_IsItalic(This) \
    ((This)->lpVtbl->IsItalic(This))

#define IFontS_IsStrikeOut(This) \
    ((This)->lpVtbl->IsStrikeOut(This))

#define IFontS_UpdateFont(This, pLogFont) \
    ((This)->lpVtbl->UpdateFont(This, pLogFont))

#define IFontS_SetProp(This, pXmlNode) \
    ((This)->lpVtbl->SetProp(This, pXmlNode))

/** IRegionS C API Macros */
#define IRegionS_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IRegionS_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IRegionS_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IRegionS_GetRenderFactory(This) \
    ((This)->lpVtbl->GetRenderFactory(This))

#define IRegionS_ObjectType(This) \
    ((This)->lpVtbl->ObjectType(This))

#define IRegionS_CombineRect(This, lprect, nCombineMode) \
    ((This)->lpVtbl->CombineRect(This, lprect, nCombineMode))

#define IRegionS_CombineRgn(This, pRgnSrc, nCombineMode) \
    ((This)->lpVtbl->CombineRgn(This, pRgnSrc, nCombineMode))

#define IRegionS_CombineRoundRect(This, lprect, ptConner, nCombineMode) \
    ((This)->lpVtbl->CombineRoundRect(This, lprect, ptConner, nCombineMode))

#define IRegionS_CombineEllipse(This, lprect, nCombineMode) \
    ((This)->lpVtbl->CombineEllipse(This, lprect, nCombineMode))

#define IRegionS_CombinePolygon(This, pts, count, nPolygonMode, nCombineMode) \
    ((This)->lpVtbl->CombinePolygon(This, pts, count, nPolygonMode, nCombineMode))

#define IRegionS_PtInRegion(This, pt) \
    ((This)->lpVtbl->PtInRegion(This, pt))

#define IRegionS_RectInRegion(This, lprect) \
    ((This)->lpVtbl->RectInRegion(This, lprect))

#define IRegionS_GetRgnBox(This, lprect) \
    ((This)->lpVtbl->GetRgnBox(This, lprect))

#define IRegionS_IsEmpty(This) \
    ((This)->lpVtbl->IsEmpty(This))

#define IRegionS_Offset(This, pt) \
    ((This)->lpVtbl->Offset(This, pt))

#define IRegionS_Clear(This) \
    ((This)->lpVtbl->Clear(This))

/** IPathS C API Macros */
#define IPathS_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IPathS_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IPathS_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IPathS_GetRenderFactory(This) \
    ((This)->lpVtbl->GetRenderFactory(This))

#define IPathS_ObjectType(This) \
    ((This)->lpVtbl->ObjectType(This))

#define IPathS_getFillType(This) \
    ((This)->lpVtbl->getFillType(This))

#define IPathS_setFillType(This, ft) \
    ((This)->lpVtbl->setFillType(This, ft))

#define IPathS_reset(This) \
    ((This)->lpVtbl->reset(This))

#define IPathS_isEmpty(This) \
    ((This)->lpVtbl->isEmpty(This))

#define IPathS_getBounds(This, prc) \
    ((This)->lpVtbl->getBounds(This, prc))

#define IPathS_moveTo(This, x, y) \
    ((This)->lpVtbl->moveTo(This, x, y))

#define IPathS_rMoveTo(This, dx, dy) \
    ((This)->lpVtbl->rMoveTo(This, dx, dy))

#define IPathS_lineTo(This, x, y) \
    ((This)->lpVtbl->lineTo(This, x, y))

#define IPathS_rLineTo(This, dx, dy) \
    ((This)->lpVtbl->rLineTo(This, dx, dy))

#define IPathS_quadTo(This, x1, y1, x2, y2) \
    ((This)->lpVtbl->quadTo(This, x1, y1, x2, y2))

#define IPathS_rQuadTo(This, dx1, dy1, dx2, dy2) \
    ((This)->lpVtbl->rQuadTo(This, dx1, dy1, dx2, dy2))

#define IPathS_conicTo(This, x1, y1, x2, y2, w) \
    ((This)->lpVtbl->conicTo(This, x1, y1, x2, y2, w))

#define IPathS_rConicTo(This, dx1, dy1, dx2, dy2, w) \
    ((This)->lpVtbl->rConicTo(This, dx1, dy1, dx2, dy2, w))

#define IPathS_cubicTo(This, x1, y1, x2, y2, x3, y3) \
    ((This)->lpVtbl->cubicTo(This, x1, y1, x2, y2, x3, y3))

#define IPathS_rCubicTo(This, x1, y1, x2, y2, x3, y3) \
    ((This)->lpVtbl->rCubicTo(This, x1, y1, x2, y2, x3, y3))

#define IPathS_addRect(This, rect, dir) \
    ((This)->lpVtbl->addRect(This, rect, dir))

#define IPathS_addRect2(This, left, top, right, bottom, dir) \
    ((This)->lpVtbl->addRect2(This, left, top, right, bottom, dir))

#define IPathS_addOval(This, oval, dir) \
    ((This)->lpVtbl->addOval(This, oval, dir))

#define IPathS_addOval2(This, left, top, right, bottom, dir) \
    ((This)->lpVtbl->addOval2(This, left, top, right, bottom, dir))

#define IPathS_addCircle(This, x, y, radius, dir) \
    ((This)->lpVtbl->addCircle(This, x, y, radius, dir))

#define IPathS_addArc(This, oval, startAngle, sweepAngle) \
    ((This)->lpVtbl->addArc(This, oval, startAngle, sweepAngle))

#define IPathS_addArc2(This, left, top, right, bottom, startAngle, sweepAngle) \
    ((This)->lpVtbl->addArc2(This, left, top, right, bottom, startAngle, sweepAngle))

#define IPathS_addRoundRect(This, rect, rx, ry, dir) \
    ((This)->lpVtbl->addRoundRect(This, rect, rx, ry, dir))

#define IPathS_addRoundRect2(This, left, top, right, bottom, rx, ry, dir) \
    ((This)->lpVtbl->addRoundRect2(This, left, top, right, bottom, rx, ry, dir))

#define IPathS_addPoly(This, pts, count, close) \
    ((This)->lpVtbl->addPoly(This, pts, count, close))

#define IPathS_offset(This, dx, dy) \
    ((This)->lpVtbl->offset(This, dx, dy))

#define IPathS_transform(This, matrix) \
    ((This)->lpVtbl->transform(This, matrix))

#define IPathS_getLastPt(This, lastPt) \
    ((This)->lpVtbl->getLastPt(This, lastPt))

#define IPathS_addString(This, pszText, nLen, x, y, pFont) \
    ((This)->lpVtbl->addString(This, pszText, nLen, x, y, pFont))

#define IPathS_clone(This) \
    ((This)->lpVtbl->clone(This))

#define IPathS_beginFigure(This, x, y, bFill) \
    ((This)->lpVtbl->beginFigure(This, x, y, bFill))

#define IPathS_endFigure(This, bClose) \
    ((This)->lpVtbl->endFigure(This, bClose))

#define IPathS_getLength(This) \
    ((This)->lpVtbl->getLength(This))

#define IPathS_getPosTan(This, distance, pos, vec) \
    ((This)->lpVtbl->getPosTan(This, distance, pos, vec))

#define IPathS_close(This) \
    ((This)->lpVtbl->close(This))

#define IPathS_hitTest(This, x, y) \
    ((This)->lpVtbl->hitTest(This, x, y))

#define IPathS_hitTestStroke(This, x, y, strokeSize) \
    ((This)->lpVtbl->hitTestStroke(This, x, y, strokeSize))

#define IPathS_op(This, other, op, out) \
    ((This)->lpVtbl->op(This, other, op, out))

/** IRenderTarget C API Macros */
#define IRenderTarget_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IRenderTarget_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IRenderTarget_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IRenderTarget_BeginDraw(This) \
    ((This)->lpVtbl->BeginDraw(This))

#define IRenderTarget_EndDraw(This) \
    ((This)->lpVtbl->EndDraw(This))

#define IRenderTarget_IsOffscreen(This) \
    ((This)->lpVtbl->IsOffscreen(This))

#define IRenderTarget_CreatePen(This, iStyle, cr, cWidth, ppPen) \
    ((This)->lpVtbl->CreatePen(This, iStyle, cr, cWidth, ppPen))

#define IRenderTarget_CreateSolidColorBrush(This, cr, ppBrush) \
    ((This)->lpVtbl->CreateSolidColorBrush(This, cr, ppBrush))

#define IRenderTarget_CreateBitmapBrush(This, pBmp, xtm, ytm, ppBrush) \
    ((This)->lpVtbl->CreateBitmapBrush(This, pBmp, xtm, ytm, ppBrush))

#define IRenderTarget_CreateGradientBrush(This, pGradients, nCount, info, byAlpha, tileMode, ppBrush) \
    ((This)->lpVtbl->CreateGradientBrush(This, pGradients, nCount, info, byAlpha, tileMode, ppBrush))

#define IRenderTarget_CreateRegion(This, ppRegion) \
    ((This)->lpVtbl->CreateRegion(This, ppRegion))

#define IRenderTarget_Resize(This, sz) \
    ((This)->lpVtbl->Resize(This, sz))

#define IRenderTarget_OffsetViewportOrg(This, xOff, yOff, lpPoint) \
    ((This)->lpVtbl->OffsetViewportOrg(This, xOff, yOff, lpPoint))

#define IRenderTarget_GetViewportOrg(This, lpPoint) \
    ((This)->lpVtbl->GetViewportOrg(This, lpPoint))

#define IRenderTarget_SetViewportOrg(This, pt) \
    ((This)->lpVtbl->SetViewportOrg(This, pt))

#define IRenderTarget_PushClipRect(This, pRect, mode) \
    ((This)->lpVtbl->PushClipRect(This, pRect, mode))

#define IRenderTarget_PushClipRegion(This, pRegion, mode) \
    ((This)->lpVtbl->PushClipRegion(This, pRegion, mode))

#define IRenderTarget_PopClip(This) \
    ((This)->lpVtbl->PopClip(This))

#define IRenderTarget_ExcludeClipRect(This, pRc) \
    ((This)->lpVtbl->ExcludeClipRect(This, pRc))

#define IRenderTarget_SaveClip(This, pnState) \
    ((This)->lpVtbl->SaveClip(This, pnState))

#define IRenderTarget_RestoreClip(This, nState) \
    ((This)->lpVtbl->RestoreClip(This, nState))

#define IRenderTarget_GetClipRegion(This, ppRegion) \
    ((This)->lpVtbl->GetClipRegion(This, ppRegion))

#define IRenderTarget_GetClipBox(This, prc) \
    ((This)->lpVtbl->GetClipBox(This, prc))

#define IRenderTarget_DrawTextA(This, pszText, cchLen, pRc, uFormat) \
    ((This)->lpVtbl->DrawTextA(This, pszText, cchLen, pRc, uFormat))

#define IRenderTarget_DrawTextW(This, pszText, cchLen, pRc, uFormat) \
    ((This)->lpVtbl->DrawTextW(This, pszText, cchLen, pRc, uFormat))

#define IRenderTarget_MeasureTextA(This, pszText, cchLen, psz) \
    ((This)->lpVtbl->MeasureTextA(This, pszText, cchLen, psz))

#define IRenderTarget_MeasureTextW(This, pszText, cchLen, psz) \
    ((This)->lpVtbl->MeasureTextW(This, pszText, cchLen, psz))

#define IRenderTarget_GetFontMetrics(This, ptm) \
    ((This)->lpVtbl->GetFontMetrics(This, ptm))

#define IRenderTarget_TextOutA(This, x, y, lpszString, nCount) \
    ((This)->lpVtbl->TextOutA(This, x, y, lpszString, nCount))

#define IRenderTarget_TextOutW(This, x, y, lpszString, nCount) \
    ((This)->lpVtbl->TextOutW(This, x, y, lpszString, nCount))

// 旧代码按 TCHAR 选择 W/A 版（C API 自身没有系统的 TCHAR 宏，需要显式提供）。
#if defined(UNICODE) || defined(_UNICODE)
#define IRenderTarget_DrawText IRenderTarget_DrawTextW
#define IRenderTarget_TextOut IRenderTarget_TextOutW
#else
#define IRenderTarget_DrawText IRenderTarget_DrawTextA
#define IRenderTarget_TextOut IRenderTarget_TextOutA
#endif

#define IRenderTarget_DrawRectangle(This, pRect) \
    ((This)->lpVtbl->DrawRectangle(This, pRect))

#define IRenderTarget_FillRectangle(This, pRect) \
    ((This)->lpVtbl->FillRectangle(This, pRect))

#define IRenderTarget_FillSolidRect(This, pRect, cr) \
    ((This)->lpVtbl->FillSolidRect(This, pRect, cr))

#define IRenderTarget_DrawRoundRect(This, pRect, pt) \
    ((This)->lpVtbl->DrawRoundRect(This, pRect, pt))

#define IRenderTarget_FillRoundRect(This, pRect, pt) \
    ((This)->lpVtbl->FillRoundRect(This, pRect, pt))

#define IRenderTarget_FillSolidRoundRect(This, pRect, pt, cr) \
    ((This)->lpVtbl->FillSolidRoundRect(This, pRect, pt, cr))

#define IRenderTarget_ClearRect(This, pRect, cr) \
    ((This)->lpVtbl->ClearRect(This, pRect, cr))

#define IRenderTarget_InvertRect(This, pRect) \
    ((This)->lpVtbl->InvertRect(This, pRect))

#define IRenderTarget_DrawEllipse(This, pRect) \
    ((This)->lpVtbl->DrawEllipse(This, pRect))

#define IRenderTarget_FillEllipse(This, pRect) \
    ((This)->lpVtbl->FillEllipse(This, pRect))

#define IRenderTarget_FillSolidEllipse(This, pRect, cr) \
    ((This)->lpVtbl->FillSolidEllipse(This, pRect, cr))

#define IRenderTarget_DrawArc(This, pRect, startAngle, sweepAngle, useCenter) \
    ((This)->lpVtbl->DrawArc(This, pRect, startAngle, sweepAngle, useCenter))

#define IRenderTarget_DrawArc2(This, pRect, startAngle, sweepAngle, width) \
    ((This)->lpVtbl->DrawArc2(This, pRect, startAngle, sweepAngle, width))

#define IRenderTarget_FillArc(This, pRect, startAngle, sweepAngle) \
    ((This)->lpVtbl->FillArc(This, pRect, startAngle, sweepAngle))

#define IRenderTarget_DrawLines(This, pPt, nCount) \
    ((This)->lpVtbl->DrawLines(This, pPt, nCount))

#define IRenderTarget_DrawLine(This, pt1, pt2) \
    ((This)->lpVtbl->DrawLine(This, pt1, pt2))

#define IRenderTarget_MoveToEx(This, pt, lpPoint) \
    ((This)->lpVtbl->MoveToEx(This, pt, lpPoint))

#define IRenderTarget_LineTo(This, pt) \
    ((This)->lpVtbl->LineTo(This, pt))

#define IRenderTarget_GetCurrentPositionEx(This, lpPoint) \
    ((This)->lpVtbl->GetCurrentPositionEx(This, lpPoint))

#define IRenderTarget_DrawPolygon(This, pPt, nCount) \
    ((This)->lpVtbl->DrawPolygon(This, pPt, nCount))

#define IRenderTarget_FillPolygon(This, pPt, nCount) \
    ((This)->lpVtbl->FillPolygon(This, pPt, nCount))

#define IRenderTarget_DrawGradientRect(This, pRect, bVert, ptRoundCorner, pGradients, nCount, byAlpha) \
    ((This)->lpVtbl->DrawGradientRect(This, pRect, bVert, ptRoundCorner, pGradients, nCount, byAlpha))

#define IRenderTarget_DrawGradientRectEx(This, pRect, ptRoundCorner, pGradients, nCount, info, byAlpha) \
    ((This)->lpVtbl->DrawGradientRectEx(This, pRect, ptRoundCorner, pGradients, nCount, info, byAlpha))

#define IRenderTarget_DrawGradientPath(This, path, pGradients, nCount, info, byAlpha, pRcBox) \
    ((This)->lpVtbl->DrawGradientPath(This, path, pGradients, nCount, info, byAlpha, pRcBox))

#define IRenderTarget_DrawIconEx(This, xLeft, yTop, hIcon, cxWidth, cyWidth, diFlags) \
    ((This)->lpVtbl->DrawIconEx(This, xLeft, yTop, hIcon, cxWidth, cyWidth, diFlags))

#define IRenderTarget_DrawBitmap(This, pRcDest, pBitmap, xSrc, ySrc, byAlpha) \
    ((This)->lpVtbl->DrawBitmap(This, pRcDest, pBitmap, xSrc, ySrc, byAlpha))

#define IRenderTarget_DrawBitmapEx(This, pRcDest, pBitmap, pRcSrc, expendMode, byAlpha) \
    ((This)->lpVtbl->DrawBitmapEx(This, pRcDest, pBitmap, pRcSrc, expendMode, byAlpha))

#define IRenderTarget_DrawBitmap9Patch(This, pRcDest, pBitmap, pRcSrc, pRcSourMargin, expendMode, byAlpha) \
    ((This)->lpVtbl->DrawBitmap9Patch(This, pRcDest, pBitmap, pRcSrc, pRcSourMargin, expendMode, byAlpha))

#define IRenderTarget_BitBlt(This, pRcDest, pRTSour, xSrc, ySrc, dwRop) \
    ((This)->lpVtbl->BitBlt(This, pRcDest, pRTSour, xSrc, ySrc, dwRop))

#define IRenderTarget_AlphaBlend(This, pRcDest, pRTSrc, pRcSrc, byAlpha) \
    ((This)->lpVtbl->AlphaBlend(This, pRcDest, pRTSrc, pRcSrc, byAlpha))

#define IRenderTarget_GetCurrentObject(This, uType) \
    ((This)->lpVtbl->GetCurrentObject(This, uType))

#define IRenderTarget_SelectDefaultObject(This, objType, pOldObj) \
    ((This)->lpVtbl->SelectDefaultObject(This, objType, pOldObj))

#define IRenderTarget_SelectObject(This, pObj, pOldObj) \
    ((This)->lpVtbl->SelectObject(This, pObj, pOldObj))

#define IRenderTarget_GetTextColor(This) \
    ((This)->lpVtbl->GetTextColor(This))

#define IRenderTarget_SetTextColor(This, color) \
    ((This)->lpVtbl->SetTextColor(This, color))

#define IRenderTarget_SetMaskFilter(This, pMaskFilter) \
    ((This)->lpVtbl->SetMaskFilter(This, pMaskFilter))

#define IRenderTarget_GetMaskFilter(This) \
    ((This)->lpVtbl->GetMaskFilter(This))

#define IRenderTarget_GetDC(This, uFlag) \
    ((This)->lpVtbl->GetDC(This, uFlag))

#define IRenderTarget_ReleaseDC(This, hdc, pRc) \
    ((This)->lpVtbl->ReleaseDC(This, hdc, pRc))

#define IRenderTarget_SetTransform(This, matrix, oldMatrix) \
    ((This)->lpVtbl->SetTransform(This, matrix, oldMatrix))

#define IRenderTarget_GetTransform(This, matrix) \
    ((This)->lpVtbl->GetTransform(This, matrix))

#define IRenderTarget_GetPixel(This, x, y) \
    ((This)->lpVtbl->GetPixel(This, x, y))

#define IRenderTarget_SetPixel(This, x, y, cr) \
    ((This)->lpVtbl->SetPixel(This, x, y, cr))

#define IRenderTarget_PushClipPath(This, path, mode, doAntiAlias) \
    ((This)->lpVtbl->PushClipPath(This, path, mode, doAntiAlias))

#define IRenderTarget_DrawPath(This, path, pathEffect) \
    ((This)->lpVtbl->DrawPath(This, path, pathEffect))

#define IRenderTarget_FillPath(This, path) \
    ((This)->lpVtbl->FillPath(This, path))

#define IRenderTarget_SetXfermode(This, mode, pOldMode) \
    ((This)->lpVtbl->SetXfermode(This, mode, pOldMode))

#define IRenderTarget_SetAntiAlias(This, bAntiAlias) \
    ((This)->lpVtbl->SetAntiAlias(This, bAntiAlias))

#define IRenderTarget_GetAntiAlias(This) \
    ((This)->lpVtbl->GetAntiAlias(This))

#define IRenderTarget_SetImageFilter(This, pImageEffect) \
    ((This)->lpVtbl->SetImageFilter(This, pImageEffect))

#define IRenderTarget_GetImageFilter(This) \
    ((This)->lpVtbl->GetImageFilter(This))

#define IRenderTarget_DrawSVG(This, pSvg, pRect, prcSrc, byAlpha) \
    ((This)->lpVtbl->DrawSVG(This, pSvg, pRect, prcSrc, byAlpha))

#define IRenderTarget_MeasureTextExA(This, pszText, cchLen, pDx, psz, pCharCount) \
    ((This)->lpVtbl->MeasureTextExA(This, pszText, cchLen, pDx, psz, pCharCount))

#define IRenderTarget_MeasureTextExW(This, pszText, cchLen, pDx, psz, pCharCount) \
    ((This)->lpVtbl->MeasureTextExW(This, pszText, cchLen, pDx, psz, pCharCount))

/** IRenderFactory C API Macros */
#define IRenderFactory_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IRenderFactory_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IRenderFactory_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IRenderFactory_GetImgDecoderFactory(This) \
    ((This)->lpVtbl->GetImgDecoderFactory(This))

#define IRenderFactory_SetImgDecoderFactory(This, pImgDecoderFac) \
    ((This)->lpVtbl->SetImgDecoderFactory(This, pImgDecoderFac))

#define IRenderFactory_CreateRenderTarget(This, ppRenderTarget, nWid, nHei) \
    ((This)->lpVtbl->CreateRenderTarget(This, ppRenderTarget, nWid, nHei))

#define IRenderFactory_CreateRenderTarget2(This, ppRenderTarget, hWnd) \
    ((This)->lpVtbl->CreateRenderTarget2(This, ppRenderTarget, hWnd))

#define IRenderFactory_CreateFont(This, ppFont, lf) \
    ((This)->lpVtbl->CreateFont(This, ppFont, lf))

#define IRenderFactory_CreateBitmap(This, ppBitmap) \
    ((This)->lpVtbl->CreateBitmap(This, ppBitmap))

#define IRenderFactory_CreateRegion(This, ppRgn) \
    ((This)->lpVtbl->CreateRegion(This, ppRgn))

#define IRenderFactory_CreatePath(This, ppPath) \
    ((This)->lpVtbl->CreatePath(This, ppPath))

#define IRenderFactory_CreatePathEffect(This, guidEffect, ppPathEffect) \
    ((This)->lpVtbl->CreatePathEffect(This, guidEffect, ppPathEffect))

#define IRenderFactory_CreateMaskFilter(This, guidEffect, ppMaskFilter) \
    ((This)->lpVtbl->CreateMaskFilter(This, guidEffect, ppMaskFilter))

#define IRenderFactory_CreateImageFilter(This, guidEffect, ppImageFilter) \
    ((This)->lpVtbl->CreateImageFilter(This, guidEffect, ppImageFilter))

#define IRenderFactory_GetDefFont(This) \
    ((This)->lpVtbl->GetDefFont(This))


#define IRenderFactory_Name(This) \
    ((This)->lpVtbl->Name(This))
    
#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IBitmapS ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IBitmapS_AddRef(soui_IBitmapS *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IBitmapS_Release(soui_IBitmapS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IBitmapS_OnFinalRelease(soui_IBitmapS *self);
SOUI_CAPI soui_IRenderFactory * SOUI_CAPI_CALL soui_IBitmapS_GetRenderFactory(soui_IBitmapS *self);
SOUI_CAPI soui_OBJTYPE SOUI_CAPI_CALL soui_IBitmapS_ObjectType(soui_IBitmapS *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IBitmapS_Init(soui_IBitmapS *self, soui_int32 nWid, soui_int32 nHei, const void * pBits);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IBitmapS_Init2(soui_IBitmapS *self, soui_IImgFrame * pImgFrame);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IBitmapS_LoadFromFile(soui_IBitmapS *self, const char * pszFileName);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IBitmapS_LoadFromMemory(soui_IBitmapS *self, const soui_uint8 * pBuf, soui_size_t szLen);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IBitmapS_Width(soui_IBitmapS *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IBitmapS_Height(soui_IBitmapS *self);
SOUI_CAPI soui_size SOUI_CAPI_CALL soui_IBitmapS_Size(soui_IBitmapS *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IBitmapS_LockPixelBits(soui_IBitmapS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IBitmapS_UnlockPixelBits(soui_IBitmapS *self, void * pBuf);
SOUI_CAPI const void * SOUI_CAPI_CALL soui_IBitmapS_GetPixelBits(soui_IBitmapS *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IBitmapS_Clone(soui_IBitmapS *self, soui_IBitmapS ** ppClone);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IBitmapS_Scale(soui_IBitmapS *self, soui_IBitmapS ** pOutput, soui_int32 nScale, soui_FilterLevel filterLevel);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IBitmapS_Scale2(soui_IBitmapS *self, soui_IBitmapS ** pOutput, soui_int32 nWid, soui_int32 nHei, soui_FilterLevel filterLevel);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IBitmapS_Save(soui_IBitmapS *self, const char * pszFileName, const void * pFormat);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IBitmapS_Save2(soui_IBitmapS *self, const char * pszFileName, soui_ImgFmt imgFmt);
SOUI_CAPI soui_hbitmap SOUI_CAPI_CALL soui_IBitmapS_ToHBITMAP(soui_IBitmapS *self);

/* ===== IBlurImageFilter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IBlurImageFilter_AddRef(soui_IBlurImageFilter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IBlurImageFilter_Release(soui_IBlurImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IBlurImageFilter_OnFinalRelease(soui_IBlurImageFilter *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IBlurImageFilter_GetPtr(soui_IBlurImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IBlurImageFilter_Init(soui_IBlurImageFilter *self, float sigmaX, float sigmaY, soui_IImageFilter * input);

/* ===== IBrushS ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IBrushS_AddRef(soui_IBrushS *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IBrushS_Release(soui_IBrushS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IBrushS_OnFinalRelease(soui_IBrushS *self);
SOUI_CAPI soui_IRenderFactory * SOUI_CAPI_CALL soui_IBrushS_GetRenderFactory(soui_IBrushS *self);
SOUI_CAPI soui_OBJTYPE SOUI_CAPI_CALL soui_IBrushS_ObjectType(soui_IBrushS *self);
SOUI_CAPI soui_BrushType SOUI_CAPI_CALL soui_IBrushS_GetBrushType(soui_IBrushS *self);

/* ===== IComposeImageFilter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComposeImageFilter_AddRef(soui_IComposeImageFilter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComposeImageFilter_Release(soui_IComposeImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComposeImageFilter_OnFinalRelease(soui_IComposeImageFilter *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IComposeImageFilter_GetPtr(soui_IComposeImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComposeImageFilter_Init(soui_IComposeImageFilter *self, soui_IImageFilter * outer, soui_IImageFilter * inner);

/* ===== IDropShadowImageFilter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IDropShadowImageFilter_AddRef(soui_IDropShadowImageFilter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IDropShadowImageFilter_Release(soui_IDropShadowImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDropShadowImageFilter_OnFinalRelease(soui_IDropShadowImageFilter *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IDropShadowImageFilter_GetPtr(soui_IDropShadowImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDropShadowImageFilter_Init(soui_IDropShadowImageFilter *self, float dx, float dy, float sigmaX, float sigmaY, soui_uint32 color, soui_IImageFilter * input);

/* ===== IFontS ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IFontS_AddRef(soui_IFontS *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IFontS_Release(soui_IFontS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IFontS_OnFinalRelease(soui_IFontS *self);
SOUI_CAPI soui_IRenderFactory * SOUI_CAPI_CALL soui_IFontS_GetRenderFactory(soui_IFontS *self);
SOUI_CAPI soui_OBJTYPE SOUI_CAPI_CALL soui_IFontS_ObjectType(soui_IFontS *self);
SOUI_CAPI const void * SOUI_CAPI_CALL soui_IFontS_LogFont(soui_IFontS *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IFontS_FamilyName(soui_IFontS *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IFontS_TextSize(soui_IFontS *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IFontS_IsBold(soui_IFontS *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IFontS_IsUnderline(soui_IFontS *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IFontS_IsItalic(soui_IFontS *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IFontS_IsStrikeOut(soui_IFontS *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IFontS_UpdateFont(soui_IFontS *self, const void * pLogFont);
SOUI_CAPI void SOUI_CAPI_CALL soui_IFontS_SetProp(soui_IFontS *self, soui_IXmlNode * pXmlNode);

/* ===== IImageFilter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImageFilter_AddRef(soui_IImageFilter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImageFilter_Release(soui_IImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IImageFilter_OnFinalRelease(soui_IImageFilter *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IImageFilter_GetPtr(soui_IImageFilter *self);

/* ===== IMaskFilter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMaskFilter_AddRef(soui_IMaskFilter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMaskFilter_Release(soui_IMaskFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMaskFilter_OnFinalRelease(soui_IMaskFilter *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IMaskFilter_GetPtr(soui_IMaskFilter *self);

/* ===== IMaskFilterBlur ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMaskFilterBlur_AddRef(soui_IMaskFilterBlur *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMaskFilterBlur_Release(soui_IMaskFilterBlur *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMaskFilterBlur_OnFinalRelease(soui_IMaskFilterBlur *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IMaskFilterBlur_GetPtr(soui_IMaskFilterBlur *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMaskFilterBlur_Init(soui_IMaskFilterBlur *self, float fRadius, soui_BlurStyle eStyle, soui_BlurFlags eFlags);

/* ===== IMaskFilterEmboss ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMaskFilterEmboss_AddRef(soui_IMaskFilterEmboss *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMaskFilterEmboss_Release(soui_IMaskFilterEmboss *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMaskFilterEmboss_OnFinalRelease(soui_IMaskFilterEmboss *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IMaskFilterEmboss_GetPtr(soui_IMaskFilterEmboss *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMaskFilterEmboss_Init(soui_IMaskFilterEmboss *self, float blurSigma, float * direction, float ambient, float specular);

/* ===== IMergeImageFilter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMergeImageFilter_AddRef(soui_IMergeImageFilter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMergeImageFilter_Release(soui_IMergeImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMergeImageFilter_OnFinalRelease(soui_IMergeImageFilter *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IMergeImageFilter_GetPtr(soui_IMergeImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMergeImageFilter_Init(soui_IMergeImageFilter *self, soui_IImageFilter ** filters, soui_int32 count);

/* ===== IOffsetImageFilter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IOffsetImageFilter_AddRef(soui_IOffsetImageFilter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IOffsetImageFilter_Release(soui_IOffsetImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IOffsetImageFilter_OnFinalRelease(soui_IOffsetImageFilter *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IOffsetImageFilter_GetPtr(soui_IOffsetImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IOffsetImageFilter_Init(soui_IOffsetImageFilter *self, float dx, float dy, soui_IImageFilter * input);

/* ===== IPathS ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPathS_AddRef(soui_IPathS *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPathS_Release(soui_IPathS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_OnFinalRelease(soui_IPathS *self);
SOUI_CAPI soui_IRenderFactory * SOUI_CAPI_CALL soui_IPathS_GetRenderFactory(soui_IPathS *self);
SOUI_CAPI soui_OBJTYPE SOUI_CAPI_CALL soui_IPathS_ObjectType(soui_IPathS *self);
SOUI_CAPI soui_FillType SOUI_CAPI_CALL soui_IPathS_getFillType(soui_IPathS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_setFillType(soui_IPathS *self, soui_FillType ft);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_reset(soui_IPathS *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPathS_isEmpty(soui_IPathS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_getBounds(soui_IPathS *self, soui_rect * prc);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_moveTo(soui_IPathS *self, float x, float y);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_rMoveTo(soui_IPathS *self, float dx, float dy);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_lineTo(soui_IPathS *self, float x, float y);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_rLineTo(soui_IPathS *self, float dx, float dy);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_quadTo(soui_IPathS *self, float x1, float y1, float x2, float y2);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_rQuadTo(soui_IPathS *self, float dx1, float dy1, float dx2, float dy2);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_conicTo(soui_IPathS *self, float x1, float y1, float x2, float y2, float w);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_rConicTo(soui_IPathS *self, float dx1, float dy1, float dx2, float dy2, float w);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_cubicTo(soui_IPathS *self, float x1, float y1, float x2, float y2, float x3, float y3);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_rCubicTo(soui_IPathS *self, float x1, float y1, float x2, float y2, float x3, float y3);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addRect(soui_IPathS *self, const soui_rect * rect, soui_Direction dir);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addRect2(soui_IPathS *self, float left, float top, float right, float bottom, soui_Direction dir);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addOval(soui_IPathS *self, const soui_rect * oval, soui_Direction dir);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addOval2(soui_IPathS *self, float left, float top, float right, float bottom, soui_Direction dir);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addCircle(soui_IPathS *self, float x, float y, float radius, soui_Direction dir);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addArc(soui_IPathS *self, const soui_rect * oval, float startAngle, float sweepAngle);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addArc2(soui_IPathS *self, float left, float top, float right, float bottom, float startAngle, float sweepAngle);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addRoundRect(soui_IPathS *self, const soui_rect * rect, float rx, float ry, soui_Direction dir);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addRoundRect2(soui_IPathS *self, float left, float top, float right, float bottom, float rx, float ry, soui_Direction dir);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addPoly(soui_IPathS *self, const soui_point * pts, soui_int32 count, soui_bool close);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_offset(soui_IPathS *self, float dx, float dy);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_transform(soui_IPathS *self, const void * matrix);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPathS_getLastPt(soui_IPathS *self, soui_fpoint * lastPt);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_addString(soui_IPathS *self, const char * pszText, soui_int32 nLen, float x, float y, const soui_IFontS * pFont);
SOUI_CAPI soui_IPathS * SOUI_CAPI_CALL soui_IPathS_clone(soui_IPathS *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPathS_beginFigure(soui_IPathS *self, float x, float y, soui_bool bFill);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPathS_endFigure(soui_IPathS *self, soui_bool bClose);
SOUI_CAPI float SOUI_CAPI_CALL soui_IPathS_getLength(soui_IPathS *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPathS_getPosTan(soui_IPathS *self, float distance, soui_fpoint * pos, soui_fpoint * vec);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathS_close(soui_IPathS *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPathS_hitTest(soui_IPathS *self, float x, float y);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPathS_hitTestStroke(soui_IPathS *self, float x, float y, float strokeSize);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPathS_op(soui_IPathS *self, const soui_IPathS * other, soui_PathOP op, soui_IPathS * out);

/* ===== IPenS ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPenS_AddRef(soui_IPenS *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPenS_Release(soui_IPenS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPenS_OnFinalRelease(soui_IPenS *self);
SOUI_CAPI soui_IRenderFactory * SOUI_CAPI_CALL soui_IPenS_GetRenderFactory(soui_IPenS *self);
SOUI_CAPI soui_OBJTYPE SOUI_CAPI_CALL soui_IPenS_ObjectType(soui_IPenS *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPenS_GetWidth(soui_IPenS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPenS_SetWidth(soui_IPenS *self, soui_int32 nWid);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPenS_GetStyle(soui_IPenS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPenS_SetStyle(soui_IPenS *self, soui_int32 nStyle);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IPenS_GetColor(soui_IPenS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPenS_SetColor(soui_IPenS *self, soui_uint32 cr);

/* ===== IRegionS ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRegionS_AddRef(soui_IRegionS *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRegionS_Release(soui_IRegionS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRegionS_OnFinalRelease(soui_IRegionS *self);
SOUI_CAPI soui_IRenderFactory * SOUI_CAPI_CALL soui_IRegionS_GetRenderFactory(soui_IRegionS *self);
SOUI_CAPI soui_OBJTYPE SOUI_CAPI_CALL soui_IRegionS_ObjectType(soui_IRegionS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRegionS_CombineRect(soui_IRegionS *self, const soui_rect * lprect, soui_int32 nCombineMode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRegionS_CombineRgn(soui_IRegionS *self, const soui_IRegionS * pRgnSrc, soui_int32 nCombineMode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRegionS_CombineRoundRect(soui_IRegionS *self, const soui_rect * lprect, soui_point ptConner, soui_int32 nCombineMode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRegionS_CombineEllipse(soui_IRegionS *self, const soui_rect * lprect, soui_int32 nCombineMode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRegionS_CombinePolygon(soui_IRegionS *self, const soui_point * pts, soui_int32 count, soui_int32 nPolygonMode, soui_int32 nCombineMode);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRegionS_PtInRegion(soui_IRegionS *self, soui_point pt);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRegionS_RectInRegion(soui_IRegionS *self, const soui_rect * lprect);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRegionS_GetRgnBox(soui_IRegionS *self, soui_rect * lprect);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRegionS_IsEmpty(soui_IRegionS *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRegionS_Offset(soui_IRegionS *self, soui_point pt);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRegionS_Clear(soui_IRegionS *self);

/* ===== IRenderFactory ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRenderFactory_AddRef(soui_IRenderFactory *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRenderFactory_Release(soui_IRenderFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRenderFactory_OnFinalRelease(soui_IRenderFactory *self);
SOUI_CAPI soui_IImgDecoderFactory * SOUI_CAPI_CALL soui_IRenderFactory_GetImgDecoderFactory(soui_IRenderFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRenderFactory_SetImgDecoderFactory(soui_IRenderFactory *self, soui_IImgDecoderFactory * pImgDecoderFac);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderFactory_CreateRenderTarget(soui_IRenderFactory *self, soui_IRenderTarget ** ppRenderTarget, soui_int32 nWid, soui_int32 nHei);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderFactory_CreateRenderTarget2(soui_IRenderFactory *self, soui_IRenderTarget ** ppRenderTarget, soui_hwnd hWnd);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderFactory_CreateFont(soui_IRenderFactory *self, soui_IFontS ** ppFont, const void * lf);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderFactory_CreateBitmap(soui_IRenderFactory *self, soui_IBitmapS ** ppBitmap);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderFactory_CreateRegion(soui_IRenderFactory *self, soui_IRegionS ** ppRgn);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderFactory_CreatePath(soui_IRenderFactory *self, soui_IPathS ** ppPath);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderFactory_CreatePathEffect(soui_IRenderFactory *self, const soui_guid * guidEffect, soui_IPathEffect ** ppPathEffect);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderFactory_CreateMaskFilter(soui_IRenderFactory *self, const soui_guid * guidEffect, soui_IMaskFilter ** ppMaskFilter);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderFactory_CreateImageFilter(soui_IRenderFactory *self, const soui_guid * guidEffect, soui_IImageFilter ** ppImageFilter);
SOUI_CAPI soui_IFontS * SOUI_CAPI_CALL soui_IRenderFactory_GetDefFont(soui_IRenderFactory *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IRenderFactory_Name(soui_IRenderFactory *self);

/* ===== IRenderObj ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRenderObj_AddRef(soui_IRenderObj *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRenderObj_Release(soui_IRenderObj *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRenderObj_OnFinalRelease(soui_IRenderObj *self);
SOUI_CAPI soui_IRenderFactory * SOUI_CAPI_CALL soui_IRenderObj_GetRenderFactory(soui_IRenderObj *self);
SOUI_CAPI soui_OBJTYPE SOUI_CAPI_CALL soui_IRenderObj_ObjectType(soui_IRenderObj *self);

/* ===== IRenderTarget ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRenderTarget_AddRef(soui_IRenderTarget *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRenderTarget_Release(soui_IRenderTarget *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRenderTarget_OnFinalRelease(soui_IRenderTarget *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRenderTarget_BeginDraw(soui_IRenderTarget *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRenderTarget_EndDraw(soui_IRenderTarget *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderTarget_IsOffscreen(soui_IRenderTarget *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_CreatePen(soui_IRenderTarget *self, soui_int32 iStyle, soui_uint32 cr, soui_int32 cWidth, soui_IPenS ** ppPen);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_CreateSolidColorBrush(soui_IRenderTarget *self, soui_uint32 cr, soui_IBrushS ** ppBrush);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_CreateBitmapBrush(soui_IRenderTarget *self, soui_IBitmapS * pBmp, soui_TileMode xtm, soui_TileMode ytm, soui_IBrushS ** ppBrush);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_CreateGradientBrush(soui_IRenderTarget *self, const void * pGradients, soui_int32 nCount, const void * info, soui_uint8 byAlpha, soui_TileMode tileMode, soui_IBrushS ** ppBrush);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_CreateRegion(soui_IRenderTarget *self, soui_IRegionS ** ppRegion);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_Resize(soui_IRenderTarget *self, soui_size sz);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_OffsetViewportOrg(soui_IRenderTarget *self, soui_int32 xOff, soui_int32 yOff, soui_point * lpPoint);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_GetViewportOrg(soui_IRenderTarget *self, soui_point * lpPoint);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_SetViewportOrg(soui_IRenderTarget *self, soui_point pt);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_PushClipRect(soui_IRenderTarget *self, const soui_rect * pRect, soui_uint32 mode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_PushClipRegion(soui_IRenderTarget *self, soui_IRegionS * pRegion, soui_uint32 mode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_PopClip(soui_IRenderTarget *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_ExcludeClipRect(soui_IRenderTarget *self, const soui_rect * pRc);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_SaveClip(soui_IRenderTarget *self, soui_int32 * pnState);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_RestoreClip(soui_IRenderTarget *self, soui_int32 nState);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_GetClipRegion(soui_IRenderTarget *self, soui_IRegionS ** ppRegion);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_GetClipBox(soui_IRenderTarget *self, soui_rect * prc);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawTextA(soui_IRenderTarget *self, const char * pszText, soui_int32 cchLen, soui_rect * pRc, soui_uint32 uFormat);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawTextW(soui_IRenderTarget *self, const char * pszText, soui_int32 cchLen, soui_rect * pRc, soui_uint32 uFormat);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_MeasureTextA(soui_IRenderTarget *self, const char * pszText, soui_int32 cchLen, soui_size * psz);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_MeasureTextW(soui_IRenderTarget *self, const char * pszText, soui_int32 cchLen, soui_size * psz);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_GetFontMetrics(soui_IRenderTarget *self, void * ptm);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_TextOutA(soui_IRenderTarget *self, soui_int32 x, soui_int32 y, const char * lpszString, soui_int32 nCount);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_TextOutW(soui_IRenderTarget *self, soui_int32 x, soui_int32 y, const char * lpszString, soui_int32 nCount);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawRectangle(soui_IRenderTarget *self, const soui_rect * pRect);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_FillRectangle(soui_IRenderTarget *self, const soui_rect * pRect);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_FillSolidRect(soui_IRenderTarget *self, const soui_rect * pRect, soui_uint32 cr);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawRoundRect(soui_IRenderTarget *self, const soui_rect * pRect, soui_point pt);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_FillRoundRect(soui_IRenderTarget *self, const soui_rect * pRect, soui_point pt);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_FillSolidRoundRect(soui_IRenderTarget *self, const soui_rect * pRect, soui_point pt, soui_uint32 cr);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_ClearRect(soui_IRenderTarget *self, const soui_rect * pRect, soui_uint32 cr);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_InvertRect(soui_IRenderTarget *self, const soui_rect * pRect);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawEllipse(soui_IRenderTarget *self, const soui_rect * pRect);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_FillEllipse(soui_IRenderTarget *self, const soui_rect * pRect);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_FillSolidEllipse(soui_IRenderTarget *self, const soui_rect * pRect, soui_uint32 cr);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawArc(soui_IRenderTarget *self, const soui_rect * pRect, float startAngle, float sweepAngle, soui_bool useCenter);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawArc2(soui_IRenderTarget *self, const soui_rect * pRect, float startAngle, float sweepAngle, soui_int32 width);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_FillArc(soui_IRenderTarget *self, const soui_rect * pRect, float startAngle, float sweepAngle);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawLines(soui_IRenderTarget *self, soui_point * pPt, soui_size_t nCount);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawLine(soui_IRenderTarget *self, soui_point pt1, soui_point pt2);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_MoveToEx(soui_IRenderTarget *self, soui_point pt, soui_point * lpPoint);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_LineTo(soui_IRenderTarget *self, soui_point pt);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_GetCurrentPositionEx(soui_IRenderTarget *self, soui_point * lpPoint);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawPolygon(soui_IRenderTarget *self, soui_point * pPt, soui_size_t nCount);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_FillPolygon(soui_IRenderTarget *self, soui_point * pPt, soui_size_t nCount);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawGradientRect(soui_IRenderTarget *self, const soui_rect * pRect, soui_bool bVert, soui_point ptRoundCorner, const void * pGradients, soui_int32 nCount, soui_uint8 byAlpha);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawGradientRectEx(soui_IRenderTarget *self, const soui_rect * pRect, soui_point ptRoundCorner, const void * pGradients, soui_int32 nCount, const void * info, soui_uint8 byAlpha);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawGradientPath(soui_IRenderTarget *self, const soui_IPathS * path, const void * pGradients, soui_int32 nCount, const void * info, soui_uint8 byAlpha, const soui_rect * pRcBox);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawIconEx(soui_IRenderTarget *self, soui_int32 xLeft, soui_int32 yTop, soui_hicon hIcon, soui_int32 cxWidth, soui_int32 cyWidth, soui_uint32 diFlags);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawBitmap(soui_IRenderTarget *self, const soui_rect * pRcDest, const soui_IBitmapS * pBitmap, soui_int32 xSrc, soui_int32 ySrc, soui_uint8 byAlpha);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawBitmapEx(soui_IRenderTarget *self, const soui_rect * pRcDest, const soui_IBitmapS * pBitmap, const soui_rect * pRcSrc, soui_uint32 expendMode, soui_uint8 byAlpha);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawBitmap9Patch(soui_IRenderTarget *self, const soui_rect * pRcDest, const soui_IBitmapS * pBitmap, const soui_rect * pRcSrc, const soui_rect * pRcSourMargin, soui_uint32 expendMode, soui_uint8 byAlpha);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_BitBlt(soui_IRenderTarget *self, const soui_rect * pRcDest, soui_IRenderTarget * pRTSour, soui_int32 xSrc, soui_int32 ySrc, soui_uint32 dwRop);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_AlphaBlend(soui_IRenderTarget *self, const soui_rect * pRcDest, soui_IRenderTarget * pRTSrc, const soui_rect * pRcSrc, soui_uint8 byAlpha);
SOUI_CAPI soui_IRenderObj * SOUI_CAPI_CALL soui_IRenderTarget_GetCurrentObject(soui_IRenderTarget *self, soui_OBJTYPE uType);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_SelectDefaultObject(soui_IRenderTarget *self, soui_OBJTYPE objType, soui_IRenderObj ** pOldObj);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_SelectObject(soui_IRenderTarget *self, soui_IRenderObj * pObj, soui_IRenderObj ** pOldObj);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IRenderTarget_GetTextColor(soui_IRenderTarget *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IRenderTarget_SetTextColor(soui_IRenderTarget *self, soui_uint32 color);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRenderTarget_SetMaskFilter(soui_IRenderTarget *self, soui_IMaskFilter * pMaskFilter);
SOUI_CAPI soui_IMaskFilter * SOUI_CAPI_CALL soui_IRenderTarget_GetMaskFilter(soui_IRenderTarget *self);
SOUI_CAPI soui_hdc SOUI_CAPI_CALL soui_IRenderTarget_GetDC(soui_IRenderTarget *self, soui_uint32 uFlag);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRenderTarget_ReleaseDC(soui_IRenderTarget *self, soui_hdc hdc, const soui_rect * pRc);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_SetTransform(soui_IRenderTarget *self, const float * matrix, float * oldMatrix);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_GetTransform(soui_IRenderTarget *self, float * matrix);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IRenderTarget_GetPixel(soui_IRenderTarget *self, soui_int32 x, soui_int32 y);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IRenderTarget_SetPixel(soui_IRenderTarget *self, soui_int32 x, soui_int32 y, soui_uint32 cr);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_PushClipPath(soui_IRenderTarget *self, const soui_IPathS * path, soui_uint32 mode, soui_bool doAntiAlias);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawPath(soui_IRenderTarget *self, const soui_IPathS * path, soui_IPathEffect * pathEffect);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_FillPath(soui_IRenderTarget *self, const soui_IPathS * path);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_SetXfermode(soui_IRenderTarget *self, soui_int32 mode, soui_int32 * pOldMode);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderTarget_SetAntiAlias(soui_IRenderTarget *self, soui_bool bAntiAlias);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRenderTarget_GetAntiAlias(soui_IRenderTarget *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRenderTarget_SetImageFilter(soui_IRenderTarget *self, soui_IImageFilter * pImageEffect);
SOUI_CAPI soui_IImageFilter * SOUI_CAPI_CALL soui_IRenderTarget_GetImageFilter(soui_IRenderTarget *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_DrawSVG(soui_IRenderTarget *self, soui_ISvgObj * pSvg, const soui_rect * pRect, const soui_rect * prcSrc, soui_uint8 byAlpha);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_MeasureTextExA(soui_IRenderTarget *self, const char * pszText, soui_int32 cchLen, soui_int32 * pDx, soui_size * psz, soui_int32 * pCharCount);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IRenderTarget_MeasureTextExW(soui_IRenderTarget *self, const char * pszText, soui_int32 cchLen, soui_int32 * pDx, soui_size * psz, soui_int32 * pCharCount);

/* ===== ISvgObj ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvgObj_AddRef(soui_ISvgObj *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvgObj_Release(soui_ISvgObj *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvgObj_OnFinalRelease(soui_ISvgObj *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISvgObj_Load(soui_ISvgObj *self, char * strSvg);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvgObj_Free(soui_ISvgObj *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_ISvgObj_GetPtr(soui_ISvgObj *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvgObj_GetWidth(soui_ISvgObj *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvgObj_GetHeight(soui_ISvgObj *self);
SOUI_CAPI soui_size SOUI_CAPI_CALL soui_ISvgObj_Size(soui_ISvgObj *self);

/* ===== ITileImageFilter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileImageFilter_AddRef(soui_ITileImageFilter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileImageFilter_Release(soui_ITileImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileImageFilter_OnFinalRelease(soui_ITileImageFilter *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_ITileImageFilter_GetPtr(soui_ITileImageFilter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileImageFilter_Init(soui_ITileImageFilter *self, soui_rect srcRect, soui_rect dstRect, soui_IImageFilter * input);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SRENDER_CAPI_H__ */
