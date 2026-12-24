#ifndef __SHOSTWND_CAPI_H__
#define __SHOSTWND_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../shostwnd-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for IHostWnd / IHostDialog Interface
 * These macros provide C-style function call syntax for C++ interface methods
 * IHostWnd inherits from INativeWnd; IHostDialog inherits from IHostWnd.
 */

/** IObjRef base interface macros */
#define IHostWnd_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IHostWnd_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IHostWnd_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** INativeWnd base interface macros */
#define IHostWnd_CreateNative(This, lpWindowName, dwStyle, dwExStyle, x, y, nWidth, nHeight, hWndParent, nID, lpParam) \
    ((This)->lpVtbl->CreateNative(This, lpWindowName, dwStyle, dwExStyle, x, y, nWidth, nHeight, hWndParent, nID, lpParam))

#define IHostWnd_GetHwnd(This) \
    ((This)->lpVtbl->GetHwnd(This))

#define IHostWnd_SubclassWindow(This, hWnd) \
    ((This)->lpVtbl->SubclassWindow(This, hWnd))

#define IHostWnd_UnsubclassWindow(This, bForce) \
    ((This)->lpVtbl->UnsubclassWindow(This, bForce))

#define IHostWnd_GetCurrentMessage(This) \
    ((This)->lpVtbl->GetCurrentMessage(This))

#define IHostWnd_GetDlgCtrlID(This) \
    ((This)->lpVtbl->GetDlgCtrlID(This))

#define IHostWnd_GetStyle(This) \
    ((This)->lpVtbl->GetStyle(This))

#define IHostWnd_GetExStyle(This) \
    ((This)->lpVtbl->GetExStyle(This))

#define IHostWnd_GetWindowLongPtr(This, nIndex) \
    ((This)->lpVtbl->GetWindowLongPtr(This, nIndex))

#define IHostWnd_SetWindowLongPtr(This, nIndex, dwNewLong) \
    ((This)->lpVtbl->SetWindowLongPtr(This, nIndex, dwNewLong))

#define IHostWnd_GetParent(This) \
    ((This)->lpVtbl->GetParent(This))

#define IHostWnd_SetParent(This, hWndNewParent) \
    ((This)->lpVtbl->SetParent(This, hWndNewParent))

#define IHostWnd_IsWindowEnabled(This) \
    ((This)->lpVtbl->IsWindowEnabled(This))

#define IHostWnd_ModifyStyle(This, dwRemove, dwAdd, nFlags) \
    ((This)->lpVtbl->ModifyStyle(This, dwRemove, dwAdd, nFlags))

#define IHostWnd_ModifyStyleEx(This, dwRemove, dwAdd, nFlags) \
    ((This)->lpVtbl->ModifyStyleEx(This, dwRemove, dwAdd, nFlags))

#define IHostWnd_SetWindowPos(This, hWndInsertAfter, x, y, cx, cy, nFlags) \
    ((This)->lpVtbl->SetWindowPos(This, hWndInsertAfter, x, y, cx, cy, nFlags))

#define IHostWnd_CenterWindow(This, hWndCenter) \
    ((This)->lpVtbl->CenterWindow(This, hWndCenter))

#define IHostWnd_DestroyWindow(This) \
    ((This)->lpVtbl->DestroyWindow(This))

#define IHostWnd_IsWindow(This) \
    ((This)->lpVtbl->IsWindow(This))

#define IHostWnd_Invalidate(This, bErase) \
    ((This)->lpVtbl->Invalidate(This, bErase))

#define IHostWnd_InvalidateRect(This, lpRect, bErase) \
    ((This)->lpVtbl->InvalidateRect(This, lpRect, bErase))

#define IHostWnd_GetWindowRect(This, lpRect) \
    ((This)->lpVtbl->GetWindowRect(This, lpRect))

#define IHostWnd_GetClientRect(This, lpRect) \
    ((This)->lpVtbl->GetClientRect(This, lpRect))

#define IHostWnd_ClientToScreen(This, lpPoint) \
    ((This)->lpVtbl->ClientToScreen(This, lpPoint))

#define IHostWnd_ClientToScreen2(This, lpRect) \
    ((This)->lpVtbl->ClientToScreen2(This, lpRect))

#define IHostWnd_ScreenToClient(This, lpPoint) \
    ((This)->lpVtbl->ScreenToClient(This, lpPoint))

#define IHostWnd_ScreenToClient2(This, lpRect) \
    ((This)->lpVtbl->ScreenToClient2(This, lpRect))

#define IHostWnd_MapWindowPoints(This, hWndTo, lpPoint, nCount) \
    ((This)->lpVtbl->MapWindowPoints(This, hWndTo, lpPoint, nCount))

#define IHostWnd_MapWindowRect(This, hWndTo, lpRect) \
    ((This)->lpVtbl->MapWindowRect(This, hWndTo, lpRect))

#define IHostWnd_SetTimer(This, nIDEvent, nElapse, lpfnTimer) \
    ((This)->lpVtbl->SetTimer(This, nIDEvent, nElapse, lpfnTimer))

#define IHostWnd_KillTimer(This, nIDEvent) \
    ((This)->lpVtbl->KillTimer(This, nIDEvent))

#define IHostWnd_GetDC(This) \
    ((This)->lpVtbl->GetDC(This))

#define IHostWnd_GetWindowDC(This) \
    ((This)->lpVtbl->GetWindowDC(This))

#define IHostWnd_ReleaseDC(This, hDC) \
    ((This)->lpVtbl->ReleaseDC(This, hDC))

#define IHostWnd_CreateCaret(This, hBitmap, nWidth, nHeight) \
    ((This)->lpVtbl->CreateCaret(This, hBitmap, nWidth, nHeight))

#define IHostWnd_HideCaret(This) \
    ((This)->lpVtbl->HideCaret(This))

#define IHostWnd_ShowCaret(This) \
    ((This)->lpVtbl->ShowCaret(This))

#define IHostWnd_GetCapture(This) \
    ((This)->lpVtbl->GetCapture(This))

#define IHostWnd_SetCapture(This) \
    ((This)->lpVtbl->SetCapture(This))

#define IHostWnd_ReleaseCapture(This) \
    ((This)->lpVtbl->ReleaseCapture(This))

#define IHostWnd_SetFocus(This) \
    ((This)->lpVtbl->SetFocus(This))

#define IHostWnd_SendMessage(This, message, wParam, lParam) \
    ((This)->lpVtbl->SendMessage(This, message, wParam, lParam))

#define IHostWnd_PostMessage(This, message, wParam, lParam) \
    ((This)->lpVtbl->PostMessage(This, message, wParam, lParam))

#define IHostWnd_SendNotifyMessage(This, message, wParam, lParam) \
    ((This)->lpVtbl->SendNotifyMessage(This, message, wParam, lParam))

#define IHostWnd_SetWindowText(This, lpszString) \
    ((This)->lpVtbl->SetWindowText(This, lpszString))

#define IHostWnd_GetWindowText(This, lpszStringBuf, nMaxCount) \
    ((This)->lpVtbl->GetWindowText(This, lpszStringBuf, nMaxCount))

#define IHostWnd_IsIconic(This) \
    ((This)->lpVtbl->IsIconic(This))

#define IHostWnd_IsZoomed(This) \
    ((This)->lpVtbl->IsZoomed(This))

#define IHostWnd_IsWindowVisible(This) \
    ((This)->lpVtbl->IsWindowVisible(This))

#define IHostWnd_MoveWindow(This, x, y, nWidth, nHeight, bRepaint) \
    ((This)->lpVtbl->MoveWindow(This, x, y, nWidth, nHeight, bRepaint))

#define IHostWnd_MoveWindow2(This, lpRect, bRepaint) \
    ((This)->lpVtbl->MoveWindow2(This, lpRect, bRepaint))

#define IHostWnd_ShowWindow(This, nCmdShow) \
    ((This)->lpVtbl->ShowWindow(This, nCmdShow))

#define IHostWnd_UpdateWindow(This) \
    ((This)->lpVtbl->UpdateWindow(This))

#define IHostWnd_SetWindowRgn(This, hRgn, bRedraw) \
    ((This)->lpVtbl->SetWindowRgn(This, hRgn, bRedraw))

#define IHostWnd_SetLayeredWindowAttributes(This, crKey, bAlpha, dwFlags) \
    ((This)->lpVtbl->SetLayeredWindowAttributes(This, crKey, bAlpha, dwFlags))

#define IHostWnd_UpdateLayeredWindow(This, hdcDst, pptDst, psize, hdcSrc, pptSrc, crKey, pblend, dwFlags) \
    ((This)->lpVtbl->UpdateLayeredWindow(This, hdcDst, pptDst, psize, hdcSrc, pptSrc, crKey, pblend, dwFlags))

#define IHostWnd_SetMsgHandler(This, fun, ctx) \
    ((This)->lpVtbl->SetMsgHandler(This, fun, ctx))

#define IHostWnd_GetMsgHandler(This) \
    ((This)->lpVtbl->GetMsgHandler(This))

/** IHostWnd specific interface macros */
#define IHostWnd_CreateEx(This, hWndParent, dwStyle, dwExStyle, x, y, nWidth, nHeight, xmlInit) \
    ((This)->lpVtbl->CreateEx(This, hWndParent, dwStyle, dwExStyle, x, y, nWidth, nHeight, xmlInit))

#define IHostWnd_CreateEx_Default(This, hWndParent, dwStyle, dwExStyle, x, y, nWidth, nHeight) \
    ((This)->lpVtbl->CreateEx(This, hWndParent, dwStyle, dwExStyle, x, y, nWidth, nHeight, NULL))

#define IHostWnd_Create(This, hWndParent, x, y, nWidth, nHeight) \
    ((This)->lpVtbl->Create(This, hWndParent, x, y, nWidth, nHeight))

#define IHostWnd_Create_Default(This, hWndParent) \
    ((This)->lpVtbl->Create(This, hWndParent, 0, 0, 0, 0))

#define IHostWnd_Attach(This, hWnd, xmlInit) \
    ((This)->lpVtbl->Attach(This, hWnd, xmlInit))

#define IHostWnd_Attach_Default(This, hWnd) \
    ((This)->lpVtbl->Attach(This, hWnd, NULL))

#define IHostWnd_Detach(This) \
    ((This)->lpVtbl->Detach(This))

#define IHostWnd_SetLayoutId(This, pszLayoutId) \
    ((This)->lpVtbl->SetLayoutId(This, pszLayoutId))

#define IHostWnd_InitFromXml(This, pNode) \
    ((This)->lpVtbl->InitFromXml(This, pNode))

#define IHostWnd_GetIRoot(This) \
    ((This)->lpVtbl->GetIRoot(This))

#define IHostWnd_IsTranslucent(This) \
    ((This)->lpVtbl->IsTranslucent(This))

#define IHostWnd_GetPresenter(This) \
    ((This)->lpVtbl->GetPresenter(This))

#define IHostWnd_SetPresenter(This, pPresenter) \
    ((This)->lpVtbl->SetPresenter(This, pPresenter))

#define IHostWnd_GetMsgLoop(This) \
    ((This)->lpVtbl->GetMsgLoop(This))

#define IHostWnd_FindIChildByID(This, nId) \
    ((This)->lpVtbl->FindIChildByID(This, nId))

#define IHostWnd_FindIChildByName(This, pszName) \
    ((This)->lpVtbl->FindIChildByName(This, pszName))

#define IHostWnd_FindIChildByNameA(This, pszName) \
    ((This)->lpVtbl->FindIChildByNameA(This, pszName))

#define IHostWnd_GetNcPainter(This) \
    ((This)->lpVtbl->GetNcPainter(This))

#define IHostWnd_SetEventHandler(This, fun, ctx) \
    ((This)->lpVtbl->SetEventHandler(This, fun, ctx))

#define IHostWnd_GetEventHandler(This) \
    ((This)->lpVtbl->GetEventHandler(This))

#define IHostWnd_AnimateHostWindow(This, dwTime, dwFlags) \
    ((This)->lpVtbl->AnimateHostWindow(This, dwTime, dwFlags))

#define IHostWnd_EnableDragDrop(This) \
    ((This)->lpVtbl->EnableDragDrop(This))

#define IHostWnd_ShowHostWnd(This, uShowCmd, bWaitAniDone) \
    ((This)->lpVtbl->ShowHostWnd(This, uShowCmd, bWaitAniDone))

#define IHostWnd_EnablePrivateUiDef(This, bEnable) \
    ((This)->lpVtbl->EnablePrivateUiDef(This, bEnable))

#define IHostWnd_SetScale(This, nScale, pDestRect) \
    ((This)->lpVtbl->SetScale(This, nScale, pDestRect))

/**
 * IHostDialog interface macros
 * IHostDialog inherits from IHostWnd; use IHostWnd_ macros for inherited methods.
 */

/** IHostDialog specific interface macros */
#define IHostDialog_DoModal(This, hParent, dwStyle, dwExStyle) \
    ((This)->lpVtbl->DoModal(This, hParent, dwStyle, dwExStyle))

#define IHostDialog_DoModal_Default(This) \
    ((This)->lpVtbl->DoModal(This, NULL, WS_POPUP | WS_CLIPCHILDREN, 0))

#define IHostDialog_EndDialog(This, nResult) \
    ((This)->lpVtbl->EndDialog(This, nResult))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IHostDialog ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostDialog_AddRef(soui_IHostDialog *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostDialog_Release(soui_IHostDialog *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_OnFinalRelease(soui_IHostDialog *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_CreateNative(soui_IHostDialog *self, const char * lpWindowName, soui_uint32 dwStyle, soui_uint32 dwExStyle, soui_int32 x, soui_int32 y, soui_int32 nWidth, soui_int32 nHeight, soui_hwnd hWndParent, soui_int32 nID, void * lpParam);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_GetHwnd(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_SubclassWindow(soui_IHostDialog *self, soui_hwnd hWnd);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_UnsubclassWindow(soui_IHostDialog *self, soui_bool bForce);
SOUI_CAPI const soui_msg * SOUI_CAPI_CALL soui_IHostDialog_GetCurrentMessage(soui_IHostDialog *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostDialog_GetDlgCtrlID(soui_IHostDialog *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IHostDialog_GetStyle(soui_IHostDialog *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IHostDialog_GetExStyle(soui_IHostDialog *self);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IHostDialog_GetWindowLongPtr(soui_IHostDialog *self, soui_int32 nIndex);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IHostDialog_SetWindowLongPtr(soui_IHostDialog *self, soui_int32 nIndex, soui_intptr dwNewLong);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_GetParent(soui_IHostDialog *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_SetParent(soui_IHostDialog *self, soui_hwnd hWndNewParent);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_IsWindowEnabled(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_ModifyStyle(soui_IHostDialog *self, soui_uint32 dwRemove, soui_uint32 dwAdd, soui_uint32 nFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_ModifyStyleEx(soui_IHostDialog *self, soui_uint32 dwRemove, soui_uint32 dwAdd, soui_uint32 nFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_SetWindowPos(soui_IHostDialog *self, soui_hwnd hWndInsertAfter, soui_int32 x, soui_int32 y, soui_int32 cx, soui_int32 cy, soui_uint32 nFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_CenterWindow(soui_IHostDialog *self, soui_hwnd hWndCenter);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_DestroyWindow(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_IsWindow(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_Invalidate(soui_IHostDialog *self, soui_bool bErase);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_InvalidateRect(soui_IHostDialog *self, const soui_rect * lpRect, soui_bool bErase);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_GetWindowRect(soui_IHostDialog *self, soui_rect * lpRect);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_GetClientRect(soui_IHostDialog *self, soui_rect * lpRect);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_ClientToScreen(soui_IHostDialog *self, soui_point * lpPoint);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_ClientToScreen2(soui_IHostDialog *self, soui_rect * lpRect);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_ScreenToClient(soui_IHostDialog *self, soui_point * lpPoint);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_ScreenToClient2(soui_IHostDialog *self, soui_rect * lpRect);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostDialog_MapWindowPoints(soui_IHostDialog *self, soui_hwnd hWndTo, soui_point * lpPoint, soui_uint32 nCount);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostDialog_MapWindowRect(soui_IHostDialog *self, soui_hwnd hWndTo, soui_rect * lpRect);
SOUI_CAPI soui_uintptr SOUI_CAPI_CALL soui_IHostDialog_SetTimer(soui_IHostDialog *self, soui_uintptr nIDEvent, soui_uint32 nElapse, soui_timer_proc lpfnTimer);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_KillTimer(soui_IHostDialog *self, soui_uintptr nIDEvent);
SOUI_CAPI soui_hdc SOUI_CAPI_CALL soui_IHostDialog_GetDC(soui_IHostDialog *self);
SOUI_CAPI soui_hdc SOUI_CAPI_CALL soui_IHostDialog_GetWindowDC(soui_IHostDialog *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostDialog_ReleaseDC(soui_IHostDialog *self, soui_hdc hDC);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_CreateCaret(soui_IHostDialog *self, soui_hbitmap hBitmap, soui_int32 nWidth, soui_int32 nHeight);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_HideCaret(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_ShowCaret(soui_IHostDialog *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_GetCapture(soui_IHostDialog *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_SetCapture(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_ReleaseCapture(soui_IHostDialog *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_SetFocus(soui_IHostDialog *self);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IHostDialog_SendMessage(soui_IHostDialog *self, soui_uint32 message, soui_uintptr wParam, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_PostMessage(soui_IHostDialog *self, soui_uint32 message, soui_uintptr wParam, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_SendNotifyMessage(soui_IHostDialog *self, soui_uint32 message, soui_uintptr wParam, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_SetWindowText(soui_IHostDialog *self, const char * lpszString);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostDialog_GetWindowText(soui_IHostDialog *self, char * lpszStringBuf, soui_int32 nMaxCount);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_IsIconic(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_IsZoomed(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_IsWindowVisible(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_MoveWindow(soui_IHostDialog *self, soui_int32 x, soui_int32 y, soui_int32 nWidth, soui_int32 nHeight, soui_bool bRepaint);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_MoveWindow2(soui_IHostDialog *self, const soui_rect * lpRect, soui_bool bRepaint);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_ShowWindow(soui_IHostDialog *self, soui_int32 nCmdShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_UpdateWindow(soui_IHostDialog *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostDialog_SetWindowRgn(soui_IHostDialog *self, soui_hrgn hRgn, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_SetLayeredWindowAttributes(soui_IHostDialog *self, soui_uint32 crKey, soui_uint8 bAlpha, soui_uint32 dwFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_UpdateLayeredWindow(soui_IHostDialog *self, soui_hdc hdcDst, soui_point * pptDst, soui_size * psize, soui_hdc hdcSrc, soui_point * pptSrc, soui_uint32 crKey, void * pblend, soui_uint32 dwFlags);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_SetMsgHandler(soui_IHostDialog *self, soui_fun_msg_handler fun, void * ctx);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IHostDialog_GetMsgHandler(soui_IHostDialog *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_CreateEx(soui_IHostDialog *self, soui_hwnd hWndParent, soui_uint32 dwStyle, soui_uint32 dwExStyle, soui_int32 x, soui_int32 y, soui_int32 nWidth, soui_int32 nHeight, soui_IXmlNode * xmlInit);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostDialog_Create(soui_IHostDialog *self, soui_hwnd hWndParent, soui_int32 x, soui_int32 y, soui_int32 nWidth, soui_int32 nHeight);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_Attach(soui_IHostDialog *self, soui_hwnd hWnd, soui_IXmlNode * xmlInit);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_Detach(soui_IHostDialog *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_SetLayoutId(soui_IHostDialog *self, const char * pszLayoutId);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_InitFromXml(soui_IHostDialog *self, soui_IXmlNode * pNode);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHostDialog_GetIRoot(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_IsTranslucent(soui_IHostDialog *self);
SOUI_CAPI soui_IHostPresenter * SOUI_CAPI_CALL soui_IHostDialog_GetPresenter(soui_IHostDialog *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_SetPresenter(soui_IHostDialog *self, soui_IHostPresenter * pPresenter);
SOUI_CAPI soui_IMessageLoop * SOUI_CAPI_CALL soui_IHostDialog_GetMsgLoop(soui_IHostDialog *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHostDialog_FindIChildByID(soui_IHostDialog *self, soui_int32 nId);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHostDialog_FindIChildByName(soui_IHostDialog *self, const char * pszName);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHostDialog_FindIChildByNameA(soui_IHostDialog *self, const char * pszName);
SOUI_CAPI soui_INcPainter * SOUI_CAPI_CALL soui_IHostDialog_GetNcPainter(soui_IHostDialog *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_SetEventHandler(soui_IHostDialog *self, soui_fun_callback fun, void * ctx);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IHostDialog_GetEventHandler(soui_IHostDialog *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostDialog_AnimateHostWindow(soui_IHostDialog *self, soui_uint32 dwTime, soui_uint32 dwFlags);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_EnableDragDrop(soui_IHostDialog *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_ShowHostWnd(soui_IHostDialog *self, soui_int32 uShowCmd, soui_bool bWaitAniDone);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_EnablePrivateUiDef(soui_IHostDialog *self, soui_bool bEnable);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_SetScale(soui_IHostDialog *self, soui_int32 nScale, const soui_rect * pDestRect);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IHostDialog_DoModal(soui_IHostDialog *self, soui_hwnd hParent, soui_uint32 dwStyle, soui_uint32 dwExStyle);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostDialog_EndDialog(soui_IHostDialog *self, soui_intptr nResult);

/* ===== IHostWnd ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostWnd_AddRef(soui_IHostWnd *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostWnd_Release(soui_IHostWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostWnd_OnFinalRelease(soui_IHostWnd *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_CreateNative(soui_IHostWnd *self, const char * lpWindowName, soui_uint32 dwStyle, soui_uint32 dwExStyle, soui_int32 x, soui_int32 y, soui_int32 nWidth, soui_int32 nHeight, soui_hwnd hWndParent, soui_int32 nID, void * lpParam);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_GetHwnd(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_SubclassWindow(soui_IHostWnd *self, soui_hwnd hWnd);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_UnsubclassWindow(soui_IHostWnd *self, soui_bool bForce);
SOUI_CAPI const soui_msg * SOUI_CAPI_CALL soui_IHostWnd_GetCurrentMessage(soui_IHostWnd *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostWnd_GetDlgCtrlID(soui_IHostWnd *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IHostWnd_GetStyle(soui_IHostWnd *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IHostWnd_GetExStyle(soui_IHostWnd *self);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IHostWnd_GetWindowLongPtr(soui_IHostWnd *self, soui_int32 nIndex);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IHostWnd_SetWindowLongPtr(soui_IHostWnd *self, soui_int32 nIndex, soui_intptr dwNewLong);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_GetParent(soui_IHostWnd *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_SetParent(soui_IHostWnd *self, soui_hwnd hWndNewParent);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_IsWindowEnabled(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_ModifyStyle(soui_IHostWnd *self, soui_uint32 dwRemove, soui_uint32 dwAdd, soui_uint32 nFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_ModifyStyleEx(soui_IHostWnd *self, soui_uint32 dwRemove, soui_uint32 dwAdd, soui_uint32 nFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_SetWindowPos(soui_IHostWnd *self, soui_hwnd hWndInsertAfter, soui_int32 x, soui_int32 y, soui_int32 cx, soui_int32 cy, soui_uint32 nFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_CenterWindow(soui_IHostWnd *self, soui_hwnd hWndCenter);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_DestroyWindow(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_IsWindow(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_Invalidate(soui_IHostWnd *self, soui_bool bErase);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_InvalidateRect(soui_IHostWnd *self, const soui_rect * lpRect, soui_bool bErase);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_GetWindowRect(soui_IHostWnd *self, soui_rect * lpRect);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_GetClientRect(soui_IHostWnd *self, soui_rect * lpRect);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_ClientToScreen(soui_IHostWnd *self, soui_point * lpPoint);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_ClientToScreen2(soui_IHostWnd *self, soui_rect * lpRect);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_ScreenToClient(soui_IHostWnd *self, soui_point * lpPoint);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_ScreenToClient2(soui_IHostWnd *self, soui_rect * lpRect);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostWnd_MapWindowPoints(soui_IHostWnd *self, soui_hwnd hWndTo, soui_point * lpPoint, soui_uint32 nCount);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostWnd_MapWindowRect(soui_IHostWnd *self, soui_hwnd hWndTo, soui_rect * lpRect);
SOUI_CAPI soui_uintptr SOUI_CAPI_CALL soui_IHostWnd_SetTimer(soui_IHostWnd *self, soui_uintptr nIDEvent, soui_uint32 nElapse, soui_timer_proc lpfnTimer);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_KillTimer(soui_IHostWnd *self, soui_uintptr nIDEvent);
SOUI_CAPI soui_hdc SOUI_CAPI_CALL soui_IHostWnd_GetDC(soui_IHostWnd *self);
SOUI_CAPI soui_hdc SOUI_CAPI_CALL soui_IHostWnd_GetWindowDC(soui_IHostWnd *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostWnd_ReleaseDC(soui_IHostWnd *self, soui_hdc hDC);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_CreateCaret(soui_IHostWnd *self, soui_hbitmap hBitmap, soui_int32 nWidth, soui_int32 nHeight);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_HideCaret(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_ShowCaret(soui_IHostWnd *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_GetCapture(soui_IHostWnd *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_SetCapture(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_ReleaseCapture(soui_IHostWnd *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_SetFocus(soui_IHostWnd *self);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IHostWnd_SendMessage(soui_IHostWnd *self, soui_uint32 message, soui_uintptr wParam, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_PostMessage(soui_IHostWnd *self, soui_uint32 message, soui_uintptr wParam, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_SendNotifyMessage(soui_IHostWnd *self, soui_uint32 message, soui_uintptr wParam, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_SetWindowText(soui_IHostWnd *self, const char * lpszString);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostWnd_GetWindowText(soui_IHostWnd *self, char * lpszStringBuf, soui_int32 nMaxCount);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_IsIconic(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_IsZoomed(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_IsWindowVisible(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_MoveWindow(soui_IHostWnd *self, soui_int32 x, soui_int32 y, soui_int32 nWidth, soui_int32 nHeight, soui_bool bRepaint);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_MoveWindow2(soui_IHostWnd *self, const soui_rect * lpRect, soui_bool bRepaint);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_ShowWindow(soui_IHostWnd *self, soui_int32 nCmdShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_UpdateWindow(soui_IHostWnd *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostWnd_SetWindowRgn(soui_IHostWnd *self, soui_hrgn hRgn, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_SetLayeredWindowAttributes(soui_IHostWnd *self, soui_uint32 crKey, soui_uint8 bAlpha, soui_uint32 dwFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_UpdateLayeredWindow(soui_IHostWnd *self, soui_hdc hdcDst, soui_point * pptDst, soui_size * psize, soui_hdc hdcSrc, soui_point * pptSrc, soui_uint32 crKey, void * pblend, soui_uint32 dwFlags);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostWnd_SetMsgHandler(soui_IHostWnd *self, soui_fun_msg_handler fun, void * ctx);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IHostWnd_GetMsgHandler(soui_IHostWnd *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_CreateEx(soui_IHostWnd *self, soui_hwnd hWndParent, soui_uint32 dwStyle, soui_uint32 dwExStyle, soui_int32 x, soui_int32 y, soui_int32 nWidth, soui_int32 nHeight, soui_IXmlNode * xmlInit);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IHostWnd_Create(soui_IHostWnd *self, soui_hwnd hWndParent, soui_int32 x, soui_int32 y, soui_int32 nWidth, soui_int32 nHeight);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_Attach(soui_IHostWnd *self, soui_hwnd hWnd, soui_IXmlNode * xmlInit);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_Detach(soui_IHostWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostWnd_SetLayoutId(soui_IHostWnd *self, const char * pszLayoutId);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_InitFromXml(soui_IHostWnd *self, soui_IXmlNode * pNode);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHostWnd_GetIRoot(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_IsTranslucent(soui_IHostWnd *self);
SOUI_CAPI soui_IHostPresenter * SOUI_CAPI_CALL soui_IHostWnd_GetPresenter(soui_IHostWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostWnd_SetPresenter(soui_IHostWnd *self, soui_IHostPresenter * pPresenter);
SOUI_CAPI soui_IMessageLoop * SOUI_CAPI_CALL soui_IHostWnd_GetMsgLoop(soui_IHostWnd *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHostWnd_FindIChildByID(soui_IHostWnd *self, soui_int32 nId);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHostWnd_FindIChildByName(soui_IHostWnd *self, const char * pszName);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHostWnd_FindIChildByNameA(soui_IHostWnd *self, const char * pszName);
SOUI_CAPI soui_INcPainter * SOUI_CAPI_CALL soui_IHostWnd_GetNcPainter(soui_IHostWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostWnd_SetEventHandler(soui_IHostWnd *self, soui_fun_callback fun, void * ctx);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IHostWnd_GetEventHandler(soui_IHostWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHostWnd_AnimateHostWindow(soui_IHostWnd *self, soui_uint32 dwTime, soui_uint32 dwFlags);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostWnd_EnableDragDrop(soui_IHostWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostWnd_ShowHostWnd(soui_IHostWnd *self, soui_int32 uShowCmd, soui_bool bWaitAniDone);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostWnd_EnablePrivateUiDef(soui_IHostWnd *self, soui_bool bEnable);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostWnd_SetScale(soui_IHostWnd *self, soui_int32 nScale, const soui_rect * pDestRect);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SHOSTWND_CAPI_H__ */
