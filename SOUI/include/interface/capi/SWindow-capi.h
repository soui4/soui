#ifndef __SWINDOW_CAPI_H__
#define __SWINDOW_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SWindow-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for IWindow Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IObject base interface macros */
#define IWindow_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IWindow_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IWindow_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IWindow_IsClass(This, lpszName) \
    ((This)->lpVtbl->IsClass(This, lpszName))

#define IWindow_GetClassNameList(This, ppClassNameList, nMaxCount) \
    ((This)->lpVtbl->GetClassNameList(This, ppClassNameList, nMaxCount))

#define IWindow_GetObjectClass(This) \
    ((This)->lpVtbl->GetObjectClass(This))

#define IWindow_GetObjectType(This) \
    ((This)->lpVtbl->GetObjectType(This))

#define IWindow_GetID(This) \
    ((This)->lpVtbl->GetID(This))

#define IWindow_SetID(This, nID) \
    ((This)->lpVtbl->SetID(This, nID))

#define IWindow_GetName(This) \
    ((This)->lpVtbl->GetName(This))

#define IWindow_GetNameA(This) \
    ((This)->lpVtbl->GetNameA(This))

#define IWindow_SetName(This, pszName) \
    ((This)->lpVtbl->SetName(This, pszName))

#define IWindow_InitFromXml(This, xmlNode) \
    ((This)->lpVtbl->InitFromXml(This, xmlNode))

#define IWindow_OnInitFinished(This, xmlNode) \
    ((This)->lpVtbl->OnInitFinished(This, xmlNode))

#define IWindow_ISetAttribute(This, strAttribName, strValue, bLoading) \
    ((This)->lpVtbl->ISetAttribute(This, strAttribName, strValue, bLoading))

#define IWindow_SetAttributeA(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttributeA(This, pszAttr, pszValue, bLoading))

#define IWindow_SetAttribute(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttribute(This, pszAttr, pszValue, bLoading))

#define IWindow_GetAttribute(This, strAttr, pValue) \
    ((This)->lpVtbl->GetAttribute(This, strAttr, pValue))

#define IWindow_AfterAttribute(This, pszAttr, pszValue, bLoading, hr) \
    ((This)->lpVtbl->AfterAttribute(This, pszAttr, pszValue, bLoading, hr))

#define IWindow_SetAttrHandler(This, attrHandler) \
    ((This)->lpVtbl->SetAttrHandler(This, attrHandler))

/** IWindow specific interface macros */
#define IWindow_QueryInterface(This, id, ppRet) \
    ((This)->lpVtbl->QueryInterface(This, id, ppRet))

#define IWindow_GetContainer(This) \
    ((This)->lpVtbl->GetContainer(This))

#define IWindow_SetContainer(This, pContainer) \
    ((This)->lpVtbl->SetContainer(This, pContainer))

#define IWindow_GetSwnd(This) \
    ((This)->lpVtbl->GetSwnd(This))

#define IWindow_GetLayout(This) \
    ((This)->lpVtbl->GetLayout(This))

#define IWindow_SetLayout(This, pLayout) \
    ((This)->lpVtbl->SetLayout(This, pLayout))

#define IWindow_GetLayoutParam(This) \
    ((This)->lpVtbl->GetLayoutParam(This))

#define IWindow_SetLayoutParam(This, pLayoutParam) \
    ((This)->lpVtbl->SetLayoutParam(This, pLayoutParam))

#define IWindow_IsFloat(This) \
    ((This)->lpVtbl->IsFloat(This))

#define IWindow_IsDisplay(This) \
    ((This)->lpVtbl->IsDisplay(This))

#define IWindow_IsMsgTransparent(This) \
    ((This)->lpVtbl->IsMsgTransparent(This))

#define IWindow_IsClipClient(This) \
    ((This)->lpVtbl->IsClipClient(This))

#define IWindow_SetToolTipText(This, pszText) \
    ((This)->lpVtbl->SetToolTipText(This, pszText))

#define IWindow_SetToolTipTextU8(This, pszText) \
    ((This)->lpVtbl->SetToolTipTextU8(This, pszText))

#define IWindow_IsChecked(This) \
    ((This)->lpVtbl->IsChecked(This))

#define IWindow_SetCheck(This, bCheck) \
    ((This)->lpVtbl->SetCheck(This, bCheck))

#define IWindow_IsDisabled(This, bCheckParent) \
    ((This)->lpVtbl->IsDisabled(This, bCheckParent))

#define IWindow_EnableWindow(This, bEnable, bUpdate) \
    ((This)->lpVtbl->EnableWindow(This, bEnable, bUpdate))

#define IWindow_IsVisible(This, bCheckParent) \
    ((This)->lpVtbl->IsVisible(This, bCheckParent))

#define IWindow_SetVisible(This, bVisible, bUpdate) \
    ((This)->lpVtbl->SetVisible(This, bVisible, bUpdate))

#define IWindow_GetUserData(This) \
    ((This)->lpVtbl->GetUserData(This))

#define IWindow_SetUserData(This, uData) \
    ((This)->lpVtbl->SetUserData(This, uData))

#define IWindow_DoColorize(This, cr) \
    ((This)->lpVtbl->DoColorize(This, cr))

#define IWindow_GetColorizeColor(This) \
    ((This)->lpVtbl->GetColorizeColor(This))

#define IWindow_SSendMessage(This, uMsg, wParam, lParam, pbMsgHandled) \
    ((This)->lpVtbl->SSendMessage(This, uMsg, wParam, lParam, pbMsgHandled))

#define IWindow_SDispatchMessage(This, uMsg, wParam, lParam) \
    ((This)->lpVtbl->SDispatchMessage(This, uMsg, wParam, lParam))

#define IWindow_IsFocusable(This) \
    ((This)->lpVtbl->IsFocusable(This))

#define IWindow_IsFocused(This) \
    ((This)->lpVtbl->IsFocused(This))

#define IWindow_SetFocus(This) \
    ((This)->lpVtbl->SetFocus(This))

#define IWindow_KillFocus(This) \
    ((This)->lpVtbl->KillFocus(This))

#define IWindow_Invalidate(This) \
    ((This)->lpVtbl->Invalidate(This))

#define IWindow_InvalidateRect(This, lprect) \
    ((This)->lpVtbl->InvalidateRect(This, lprect))

#define IWindow_LockUpdate(This) \
    ((This)->lpVtbl->LockUpdate(This))

#define IWindow_UnlockUpdate(This) \
    ((This)->lpVtbl->UnlockUpdate(This))

#define IWindow_IsUpdateLocked(This, bCheckParent) \
    ((This)->lpVtbl->IsUpdateLocked(This, bCheckParent))

#define IWindow_Update(This, bForce) \
    ((This)->lpVtbl->Update(This, bForce))

#define IWindow_SetWindowRgn(This, pRgn, bRedraw) \
    ((This)->lpVtbl->SetWindowRgn(This, pRgn, bRedraw))

#define IWindow_GetWindowRgn(This) \
    ((This)->lpVtbl->GetWindowRgn(This))

#define IWindow_SetWindowPath(This, pPath, bRedraw) \
    ((This)->lpVtbl->SetWindowPath(This, pPath, bRedraw))

#define IWindow_GetWindowPath(This) \
    ((This)->lpVtbl->GetWindowPath(This))

#define IWindow_Move2(This, x, y, cx, cy) \
    ((This)->lpVtbl->Move2(This, x, y, cx, cy))

#define IWindow_OffsetWindow(This, dx, dy) \
    ((This)->lpVtbl->OffsetWindow(This, dx, dy))

#define IWindow_Move(This, prect) \
    ((This)->lpVtbl->Move(This, prect))

#define IWindow_GetWindowRect(This, prect) \
    ((This)->lpVtbl->GetWindowRect(This, prect))

#define IWindow_GetClientRect(This, prect) \
    ((This)->lpVtbl->GetClientRect(This, prect))

#define IWindow_GetVisibleRect(This, prect) \
    ((This)->lpVtbl->GetVisibleRect(This, prect))

#define IWindow_IsContainPoint(This, pt, bClientOnly) \
    ((This)->lpVtbl->IsContainPoint(This, pt, bClientOnly))

#define IWindow_SwndFromPoint(This, pt, bIncludeMsgTransparent) \
    ((This)->lpVtbl->SwndFromPoint(This, pt, bIncludeMsgTransparent))

#define IWindow_SetTimer(This, id, uElapse) \
    ((This)->lpVtbl->SetTimer(This, id, uElapse))

#define IWindow_KillTimer(This, id) \
    ((This)->lpVtbl->KillTimer(This, id))

#define IWindow_GetCapture(This) \
    ((This)->lpVtbl->GetCapture(This))

#define IWindow_SetCapture(This) \
    ((This)->lpVtbl->SetCapture(This))

#define IWindow_ReleaseCapture(This) \
    ((This)->lpVtbl->ReleaseCapture(This))

#define IWindow_SetAnimation(This, animation) \
    ((This)->lpVtbl->SetAnimation(This, animation))

#define IWindow_StartAnimation(This, animation, bStartNow) \
    ((This)->lpVtbl->StartAnimation(This, animation, bStartNow))

#define IWindow_GetAnimation(This) \
    ((This)->lpVtbl->GetAnimation(This))

#define IWindow_ClearAnimation(This) \
    ((This)->lpVtbl->ClearAnimation(This))

#define IWindow_SetAlpha(This, byAlpha) \
    ((This)->lpVtbl->SetAlpha(This, byAlpha))

#define IWindow_GetAlpha(This) \
    ((This)->lpVtbl->GetAlpha(This))

#define IWindow_SetMatrix(This, mtx, bInvalidate) \
    ((This)->lpVtbl->SetMatrix(This, mtx, bInvalidate))

#define IWindow_GetMatrix(This, mtx) \
    ((This)->lpVtbl->GetMatrix(This, mtx))

#define IWindow_GetScale(This) \
    ((This)->lpVtbl->GetScale(This))

#define IWindow_RequestRelayout(This) \
    ((This)->lpVtbl->RequestRelayout(This))

#define IWindow_UpdateLayout(This) \
    ((This)->lpVtbl->UpdateLayout(This))

#define IWindow_UpdateChildrenPosition(This) \
    ((This)->lpVtbl->UpdateChildrenPosition(This))

#define IWindow_IsLayoutDirty(This) \
    ((This)->lpVtbl->IsLayoutDirty(This))

#define IWindow_OnGetDlgCode(This) \
    ((This)->lpVtbl->OnGetDlgCode(This))

#define IWindow_GetIRoot(This) \
    ((This)->lpVtbl->GetIRoot(This))

#define IWindow_GetIParent(This) \
    ((This)->lpVtbl->GetIParent(This))

#define IWindow_GetIWindow(This, uCode) \
    ((This)->lpVtbl->GetIWindow(This, uCode))

#define IWindow_GetIChild(This, iChild) \
    ((This)->lpVtbl->GetIChild(This, iChild))

#define IWindow_GetChildrenCount(This) \
    ((This)->lpVtbl->GetChildrenCount(This))

#define IWindow_IsDescendant(This, pTest) \
    ((This)->lpVtbl->IsDescendant(This, pTest))

#define IWindow_SetIOwner(This, pOwner) \
    ((This)->lpVtbl->SetIOwner(This, pOwner))

#define IWindow_GetIOwner(This) \
    ((This)->lpVtbl->GetIOwner(This))

#define IWindow_BringWindowToTop(This) \
    ((This)->lpVtbl->BringWindowToTop(This))

#define IWindow_AdjustIZOrder(This, pInsertAfter) \
    ((This)->lpVtbl->AdjustIZOrder(This, pInsertAfter))

#define IWindow_InsertIChild(This, pNewChild, pInsertAfter) \
    ((This)->lpVtbl->InsertIChild(This, pNewChild, pInsertAfter))

#define IWindow_RemoveIChild(This, pChild) \
    ((This)->lpVtbl->RemoveIChild(This, pChild))

#define IWindow_CreateChildrenFromXml(This, pszXml) \
    ((This)->lpVtbl->CreateChildrenFromXml(This, pszXml))

#define IWindow_CreateChildrenFromResId(This, pszResId) \
    ((This)->lpVtbl->CreateChildrenFromResId(This, pszResId))

#define IWindow_InitFromResId(This, pszResId) \
    ((This)->lpVtbl->InitFromResId(This, pszResId))

#define IWindow_FindIChildByID(This, nId) \
    ((This)->lpVtbl->FindIChildByID(This, nId))

#define IWindow_FindIChildByName(This, pszName) \
    ((This)->lpVtbl->FindIChildByName(This, pszName))

#define IWindow_FindIChildByNameA(This, pszName) \
    ((This)->lpVtbl->FindIChildByNameA(This, pszName))

#define IWindow_DestroyIChild(This, pChild) \
    ((This)->lpVtbl->DestroyIChild(This, pChild))

#define IWindow_DestroyAllChildren(This) \
    ((This)->lpVtbl->DestroyAllChildren(This))

#define IWindow_Destroy(This) \
    ((This)->lpVtbl->Destroy(This))

#define IWindow_GetNextLayoutIChild(This, pCurChild) \
    ((This)->lpVtbl->GetNextLayoutIChild(This, pCurChild))

#define IWindow_GetChildrenLayoutRect(This, prc) \
    ((This)->lpVtbl->GetChildrenLayoutRect(This, prc))

#define IWindow_GetDesiredSize(This, pSize, nParentWid, nParentHei) \
    ((This)->lpVtbl->GetDesiredSize(This, pSize, nParentWid, nParentHei))

#define IWindow_GetBkgndColor(This) \
    ((This)->lpVtbl->GetBkgndColor(This))

#define IWindow_SetWindowText(This, lpszText) \
    ((This)->lpVtbl->SetWindowText(This, lpszText))

#define IWindow_SetWindowTextU8(This, lpszText) \
    ((This)->lpVtbl->SetWindowTextU8(This, lpszText))

#define IWindow_GetWindowText(This, pBuf, nBufLen, bRawText) \
    ((This)->lpVtbl->GetWindowText(This, pBuf, nBufLen, bRawText))

#define IWindow_GetWindowTextU8(This, pStr, bRawText) \
    ((This)->lpVtbl->GetWindowTextU8(This, pStr, bRawText))

#define IWindow_GetState(This) \
    ((This)->lpVtbl->GetState(This))

#define IWindow_ModifyState(This, dwStateAdd, dwStateRemove, bUpdate) \
    ((This)->lpVtbl->ModifyState(This, dwStateAdd, dwStateRemove, bUpdate))

#define IWindow_GetISelectedSiblingInGroup(This) \
    ((This)->lpVtbl->GetISelectedSiblingInGroup(This))

#define IWindow_GetISelectedChildInGroup(This) \
    ((This)->lpVtbl->GetISelectedChildInGroup(This))

#define IWindow_IsSiblingsAutoGroupped(This) \
    ((This)->lpVtbl->IsSiblingsAutoGroupped(This))

#define IWindow_CreateCaret(This, pBmp, nWid, nHeight) \
    ((This)->lpVtbl->CreateCaret(This, pBmp, nWid, nHeight))

#define IWindow_ShowCaret(This, bShow) \
    ((This)->lpVtbl->ShowCaret(This, bShow))

#define IWindow_SetCaretPos(This, x, y) \
    ((This)->lpVtbl->SetCaretPos(This, x, y))

#define IWindow_SetEventMute(This, bMute) \
    ((This)->lpVtbl->SetEventMute(This, bMute))

#define IWindow_SubscribeEvent(This, evtId, pSlot) \
    ((This)->lpVtbl->SubscribeEvent(This, evtId, pSlot))

#define IWindow_UnsubscribeEvent(This, evtId, pSlot) \
    ((This)->lpVtbl->UnsubscribeEvent(This, evtId, pSlot))

#define IWindow_AddEvent(This, dwEventID, pszEventHandlerName) \
    ((This)->lpVtbl->AddEvent(This, dwEventID, pszEventHandlerName))

#define IWindow_RemoveEvent(This, dwEventID) \
    ((This)->lpVtbl->RemoveEvent(This, dwEventID))

#define IWindow_FireEvent(This, evt) \
    ((This)->lpVtbl->FireEvent(This, evt))

#define IWindow_FireCommand(This) \
    ((This)->lpVtbl->FireCommand(This))

#define IWindow_FireCtxMenu(This, pt) \
    ((This)->lpVtbl->FireCtxMenu(This, pt))

#define IWindow_SwndProc(This, uMsg, wParam, lParam, lResult) \
    ((This)->lpVtbl->SwndProc(This, uMsg, wParam, lParam, lResult))

#define IWindow_SetSwndProc(This, swndProc) \
    ((This)->lpVtbl->SetSwndProc(This, swndProc))

#define IWindow_GetHostHwnd(This) \
    ((This)->lpVtbl->GetHostHwnd(This))

#define IWindow_GetTimelineHandlersMgr(This) \
    ((This)->lpVtbl->GetTimelineHandlersMgr(This))

#define IWindow_IsVideoCanvas(This) \
    ((This)->lpVtbl->IsVideoCanvas(This))

#define IWindow_RegisterDragDrop(This, pDragTarget) \
    ((This)->lpVtbl->RegisterDragDrop(This, pDragTarget))

#define IWindow_UnregisterDragDrop(This) \
    ((This)->lpVtbl->UnregisterDragDrop(This))

#define IWindow_SetLayer(This, nLayer) \
    ((This)->lpVtbl->SetLayer(This, nLayer))

#define IWindow_GetLayer(This) \
    ((This)->lpVtbl->GetLayer(This))

#define IWindow_SetAnimatorValue(This, pHolder, fraction, state) \
    ((This)->lpVtbl->SetAnimatorValue(This, pHolder, fraction, state))

#define IWindow_SetPivot(This, x, y) \
    ((This)->lpVtbl->SetPivot(This, x, y))

#define IWindow_GetPivot(This, x, y) \
    ((This)->lpVtbl->GetPivot(This, x, y))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ILayout ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayout_AddRef(soui_ILayout *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayout_Release(soui_ILayout *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayout_OnFinalRelease(soui_ILayout *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayout_IsClass(soui_ILayout *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayout_GetClassNameList(soui_ILayout *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ILayout_GetObjectClass(soui_ILayout *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayout_GetObjectType(soui_ILayout *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayout_GetID(soui_ILayout *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayout_SetID(soui_ILayout *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ILayout_GetName(soui_ILayout *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ILayout_GetNameA(soui_ILayout *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayout_SetName(soui_ILayout *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayout_InitFromXml(soui_ILayout *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayout_OnInitFinished(soui_ILayout *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ILayout_ISetAttribute(soui_ILayout *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ILayout_SetAttributeA(soui_ILayout *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ILayout_SetAttribute(soui_ILayout *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayout_GetAttribute(soui_ILayout *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ILayout_AfterAttribute(soui_ILayout *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayout_SetAttrHandler(soui_ILayout *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayout_IsParamAcceptable(soui_ILayout *self, const soui_ILayoutParam * pLayoutParam);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayout_LayoutChildren(soui_ILayout *self, soui_IWindow * pParent);
SOUI_CAPI soui_ILayoutParam * SOUI_CAPI_CALL soui_ILayout_CreateLayoutParam(soui_ILayout *self);
SOUI_CAPI soui_size SOUI_CAPI_CALL soui_ILayout_MeasureChildren(soui_ILayout *self, const soui_IWindow * pParent, soui_int32 nWidth, soui_int32 nHeight);

/* ===== ILayoutParam ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayoutParam_AddRef(soui_ILayoutParam *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayoutParam_Release(soui_ILayoutParam *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayoutParam_OnFinalRelease(soui_ILayoutParam *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayoutParam_IsClass(soui_ILayoutParam *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayoutParam_GetClassNameList(soui_ILayoutParam *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ILayoutParam_GetObjectClass(soui_ILayoutParam *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayoutParam_GetObjectType(soui_ILayoutParam *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILayoutParam_GetID(soui_ILayoutParam *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayoutParam_SetID(soui_ILayoutParam *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ILayoutParam_GetName(soui_ILayoutParam *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ILayoutParam_GetNameA(soui_ILayoutParam *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayoutParam_SetName(soui_ILayoutParam *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayoutParam_InitFromXml(soui_ILayoutParam *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayoutParam_OnInitFinished(soui_ILayoutParam *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ILayoutParam_ISetAttribute(soui_ILayoutParam *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ILayoutParam_SetAttributeA(soui_ILayoutParam *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ILayoutParam_SetAttribute(soui_ILayoutParam *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayoutParam_GetAttribute(soui_ILayoutParam *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ILayoutParam_AfterAttribute(soui_ILayoutParam *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayoutParam_SetAttrHandler(soui_ILayoutParam *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayoutParam_Clear(soui_ILayoutParam *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayoutParam_IsMatchParent(soui_ILayoutParam *self, soui_ORIENTATION orientation);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayoutParam_IsWrapContent(soui_ILayoutParam *self, soui_ORIENTATION orientation);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayoutParam_IsSpecifiedSize(soui_ILayoutParam *self, soui_ORIENTATION orientation);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayoutParam_GetSpecifiedSize(soui_ILayoutParam *self, soui_ORIENTATION orientation, void * pLayoutSize);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayoutParam_SetSpecifiedSize(soui_ILayoutParam *self, soui_ORIENTATION orientation, const void * layoutSize);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayoutParam_SetMatchParent(soui_ILayoutParam *self, soui_ORIENTATION orientation);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILayoutParam_SetWrapContent(soui_ILayoutParam *self, soui_ORIENTATION orientation);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILayoutParam_SetAnimatorValue(soui_ILayoutParam *self, soui_IPropertyValuesHolder * pHolder, float fraction, soui_ANI_STATE state);
SOUI_CAPI void * SOUI_CAPI_CALL soui_ILayoutParam_GetRawData(soui_ILayoutParam *self);
SOUI_CAPI soui_ILayoutParam * SOUI_CAPI_CALL soui_ILayoutParam_Clone(soui_ILayoutParam *self);

/* ===== IWindow ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWindow_AddRef(soui_IWindow *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWindow_Release(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_OnFinalRelease(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsClass(soui_IWindow *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWindow_GetClassNameList(soui_IWindow *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IWindow_GetObjectClass(soui_IWindow *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWindow_GetObjectType(soui_IWindow *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWindow_GetID(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetID(soui_IWindow *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IWindow_GetName(soui_IWindow *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IWindow_GetNameA(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetName(soui_IWindow *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_InitFromXml(soui_IWindow *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_OnInitFinished(soui_IWindow *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IWindow_ISetAttribute(soui_IWindow *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IWindow_SetAttributeA(soui_IWindow *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IWindow_SetAttribute(soui_IWindow *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_GetAttribute(soui_IWindow *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IWindow_AfterAttribute(soui_IWindow *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetAttrHandler(soui_IWindow *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IWindow_QueryInterface(soui_IWindow *self, const soui_guid * id, soui_IObjRef ** ppRet);
SOUI_CAPI soui_ISwndContainer * SOUI_CAPI_CALL soui_IWindow_GetContainer(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetContainer(soui_IWindow *self, soui_ISwndContainer * pContainer);
SOUI_CAPI soui_swnd SOUI_CAPI_CALL soui_IWindow_GetSwnd(soui_IWindow *self);
SOUI_CAPI soui_ILayout * SOUI_CAPI_CALL soui_IWindow_GetLayout(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetLayout(soui_IWindow *self, soui_ILayout * pLayout);
SOUI_CAPI soui_ILayoutParam * SOUI_CAPI_CALL soui_IWindow_GetLayoutParam(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_SetLayoutParam(soui_IWindow *self, soui_ILayoutParam * pLayoutParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsFloat(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsDisplay(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsMsgTransparent(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsClipClient(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetToolTipText(soui_IWindow *self, const char * pszText);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetToolTipTextU8(soui_IWindow *self, const char * pszText);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsChecked(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetCheck(soui_IWindow *self, soui_bool bCheck);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsDisabled(soui_IWindow *self, soui_bool bCheckParent);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_EnableWindow(soui_IWindow *self, soui_bool bEnable, soui_bool bUpdate);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsVisible(soui_IWindow *self, soui_bool bCheckParent);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetVisible(soui_IWindow *self, soui_bool bVisible, soui_bool bUpdate);
SOUI_CAPI soui_uintptr SOUI_CAPI_CALL soui_IWindow_GetUserData(soui_IWindow *self);
SOUI_CAPI soui_uintptr SOUI_CAPI_CALL soui_IWindow_SetUserData(soui_IWindow *self, soui_uintptr uData);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_DoColorize(soui_IWindow *self, soui_uint32 cr);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IWindow_GetColorizeColor(soui_IWindow *self);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IWindow_SSendMessage(soui_IWindow *self, soui_uint32 uMsg, soui_uintptr wParam, soui_intptr lParam, soui_bool * pbMsgHandled);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SDispatchMessage(soui_IWindow *self, soui_uint32 uMsg, soui_uintptr wParam, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsFocusable(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsFocused(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetFocus(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_KillFocus(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_Invalidate(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_InvalidateRect(soui_IWindow *self, const soui_rect * lprect);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_LockUpdate(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_UnlockUpdate(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsUpdateLocked(soui_IWindow *self, soui_bool bCheckParent);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_Update(soui_IWindow *self, soui_bool bForce);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetWindowRgn(soui_IWindow *self, soui_IRegionS * pRgn, soui_bool bRedraw);
SOUI_CAPI soui_IRegionS * SOUI_CAPI_CALL soui_IWindow_GetWindowRgn(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetWindowPath(soui_IWindow *self, soui_IPathS * pPath, soui_bool bRedraw);
SOUI_CAPI soui_IPathS * SOUI_CAPI_CALL soui_IWindow_GetWindowPath(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_Move2(soui_IWindow *self, soui_int32 x, soui_int32 y, soui_int32 cx, soui_int32 cy);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_OffsetWindow(soui_IWindow *self, soui_int32 dx, soui_int32 dy);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_Move(soui_IWindow *self, const soui_rect * prect);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_GetWindowRect(soui_IWindow *self, soui_rect * prect);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_GetClientRect(soui_IWindow *self, soui_rect * prect);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_GetVisibleRect(soui_IWindow *self, soui_rect * prect);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsContainPoint(soui_IWindow *self, soui_point pt, soui_bool bClientOnly);
SOUI_CAPI soui_swnd SOUI_CAPI_CALL soui_IWindow_SwndFromPoint(soui_IWindow *self, soui_point * pt, soui_bool bIncludeMsgTransparent);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_SetTimer(soui_IWindow *self, char id, soui_uint32 uElapse);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_KillTimer(soui_IWindow *self, char id);
SOUI_CAPI soui_swnd SOUI_CAPI_CALL soui_IWindow_GetCapture(soui_IWindow *self);
SOUI_CAPI soui_swnd SOUI_CAPI_CALL soui_IWindow_SetCapture(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_ReleaseCapture(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetAnimation(soui_IWindow *self, soui_IAnimation * animation);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_StartAnimation(soui_IWindow *self, soui_IAnimation * animation, soui_bool bStartNow);
SOUI_CAPI soui_IAnimation * SOUI_CAPI_CALL soui_IWindow_GetAnimation(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_ClearAnimation(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetAlpha(soui_IWindow *self, soui_uint8 byAlpha);
SOUI_CAPI soui_uint8 SOUI_CAPI_CALL soui_IWindow_GetAlpha(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetMatrix(soui_IWindow *self, const soui_IMatrix * mtx, soui_bool bInvalidate);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_GetMatrix(soui_IWindow *self, soui_IMatrix * mtx);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWindow_GetScale(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_RequestRelayout(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_UpdateLayout(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_UpdateChildrenPosition(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsLayoutDirty(soui_IWindow *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IWindow_OnGetDlgCode(soui_IWindow *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_GetIRoot(soui_IWindow *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_GetIParent(soui_IWindow *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_GetIWindow(soui_IWindow *self, soui_int32 uCode);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_GetIChild(soui_IWindow *self, soui_int32 iChild);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IWindow_GetChildrenCount(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsDescendant(soui_IWindow *self, const soui_IWindow * pTest);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetIOwner(soui_IWindow *self, soui_IWindow * pOwner);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_GetIOwner(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_BringWindowToTop(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_AdjustIZOrder(soui_IWindow *self, soui_IWindow * pInsertAfter);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_InsertIChild(soui_IWindow *self, soui_IWindow * pNewChild, soui_IWindow * pInsertAfter);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_RemoveIChild(soui_IWindow *self, soui_IWindow * pChild);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_CreateChildrenFromXml(soui_IWindow *self, const char * pszXml);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_CreateChildrenFromResId(soui_IWindow *self, const char * pszResId);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_InitFromResId(soui_IWindow *self, const char * pszResId);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_FindIChildByID(soui_IWindow *self, soui_int32 nId);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_FindIChildByName(soui_IWindow *self, const char * pszName);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_FindIChildByNameA(soui_IWindow *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_DestroyIChild(soui_IWindow *self, soui_IWindow * pChild);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_DestroyAllChildren(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_Destroy(soui_IWindow *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_GetNextLayoutIChild(soui_IWindow *self, const soui_IWindow * pCurChild);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_GetChildrenLayoutRect(soui_IWindow *self, soui_rect * prc);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_GetDesiredSize(soui_IWindow *self, soui_size * pSize, soui_int32 nParentWid, soui_int32 nParentHei);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IWindow_GetBkgndColor(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetWindowText(soui_IWindow *self, const char * lpszText);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetWindowTextU8(soui_IWindow *self, const char * lpszText);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWindow_GetWindowText(soui_IWindow *self, char * pBuf, soui_int32 nBufLen, soui_bool bRawText);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWindow_GetWindowTextU8(soui_IWindow *self, soui_IStringA * pStr, soui_bool bRawText);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IWindow_GetState(soui_IWindow *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IWindow_ModifyState(soui_IWindow *self, soui_uint32 dwStateAdd, soui_uint32 dwStateRemove, soui_bool bUpdate);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_GetISelectedSiblingInGroup(soui_IWindow *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IWindow_GetISelectedChildInGroup(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsSiblingsAutoGroupped(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_CreateCaret(soui_IWindow *self, soui_hbitmap pBmp, soui_int32 nWid, soui_int32 nHeight);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_ShowCaret(soui_IWindow *self, soui_bool bShow);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetCaretPos(soui_IWindow *self, soui_int32 x, soui_int32 y);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetEventMute(soui_IWindow *self, soui_bool bMute);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_SubscribeEvent(soui_IWindow *self, soui_uint32 evtId, const soui_IEvtSlot * pSlot);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_UnsubscribeEvent(soui_IWindow *self, soui_uint32 evtId, const soui_IEvtSlot * pSlot);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_AddEvent(soui_IWindow *self, soui_uint32 dwEventID, const char * pszEventHandlerName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_RemoveEvent(soui_IWindow *self, soui_uint32 dwEventID);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_FireEvent(soui_IWindow *self, soui_IEvtArgs * evt);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_FireCommand(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_FireCtxMenu(soui_IWindow *self, soui_point pt);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_SwndProc(soui_IWindow *self, soui_uint32 uMsg, soui_uintptr wParam, soui_intptr lParam, soui_intptr * lResult);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetSwndProc(soui_IWindow *self, soui_fun_swnd_proc swndProc);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IWindow_GetHostHwnd(soui_IWindow *self);
SOUI_CAPI soui_ITimelineHandlersMgr * SOUI_CAPI_CALL soui_IWindow_GetTimelineHandlersMgr(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_IsVideoCanvas(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_RegisterDragDrop(soui_IWindow *self, soui_IDropTarget * pDragTarget);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_UnregisterDragDrop(soui_IWindow *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetLayer(soui_IWindow *self, soui_int32 nLayer);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWindow_GetLayer(soui_IWindow *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWindow_SetAnimatorValue(soui_IWindow *self, soui_IPropertyValuesHolder * pHolder, float fraction, soui_ANI_STATE state);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_SetPivot(soui_IWindow *self, float x, float y);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWindow_GetPivot(soui_IWindow *self, float * x, float * y);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SWINDOW_CAPI_H__ */
