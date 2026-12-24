#ifndef __SWNDCONTAINER_CAPI_H__
#define __SWNDCONTAINER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SWndContainer-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SWndContainer Interface
 * These macros provide C-style function call syntax for C++ interface methods
 *
 * Interfaces covered:
 *   ISwndContainer (inherits ITimelineHandlersMgr)
 */

/** ISwndContainer C API Macros (ITimelineHandlersMgr base interface) */
#define ISwndContainer_RegisterTimelineHandler(This, pHandler) \
    ((This)->lpVtbl->RegisterTimelineHandler(This, pHandler))

#define ISwndContainer_UnregisterTimelineHandler(This, pHandler) \
    ((This)->lpVtbl->UnregisterTimelineHandler(This, pHandler))

#define ISwndContainer_RegisterValueAnimator(This, pAnimator) \
    ((This)->lpVtbl->RegisterValueAnimator(This, pAnimator))

#define ISwndContainer_UnregisterValueAnimator(This, pAnimator) \
    ((This)->lpVtbl->UnregisterValueAnimator(This, pAnimator))

/** ISwndContainer specific interface macros */
#define ISwndContainer_RegisterDragDrop(This, swnd, pDropTarget) \
    ((This)->lpVtbl->RegisterDragDrop(This, swnd, pDropTarget))

#define ISwndContainer_UnregisterDragDrop(This, swnd) \
    ((This)->lpVtbl->UnregisterDragDrop(This, swnd))

#define ISwndContainer_OnFireEvent(This, evt) \
    ((This)->lpVtbl->OnFireEvent(This, evt))

#define ISwndContainer_GetMsgLoop(This) \
    ((This)->lpVtbl->GetMsgLoop(This))

#define ISwndContainer_GetScriptModule(This) \
    ((This)->lpVtbl->GetScriptModule(This))

#define ISwndContainer_GetHostHwnd(This) \
    ((This)->lpVtbl->GetHostHwnd(This))

#define ISwndContainer_IsTranslucent(This) \
    ((This)->lpVtbl->IsTranslucent(This))

#define ISwndContainer_IsSendWheel2Hover(This) \
    ((This)->lpVtbl->IsSendWheel2Hover(This))

#define ISwndContainer_GetScale(This) \
    ((This)->lpVtbl->GetScale(This))

#define ISwndContainer_GetTranslatorContext(This) \
    ((This)->lpVtbl->GetTranslatorContext(This))

#define ISwndContainer_GetContainerRect(This, ret) \
    ((This)->lpVtbl->GetContainerRect(This, ret))

#define ISwndContainer_UpdateRegion(This, rgn) \
    ((This)->lpVtbl->UpdateRegion(This, rgn))

#define ISwndContainer_OnRedraw(This, rc, bClip) \
    ((This)->lpVtbl->OnRedraw(This, rc, bClip))

#define ISwndContainer_OnGetSwndCapture(This) \
    ((This)->lpVtbl->OnGetSwndCapture(This))

#define ISwndContainer_OnSetSwndCapture(This, swnd) \
    ((This)->lpVtbl->OnSetSwndCapture(This, swnd))

#define ISwndContainer_OnReleaseSwndCapture(This) \
    ((This)->lpVtbl->OnReleaseSwndCapture(This))

#define ISwndContainer_GetHover(This) \
    ((This)->lpVtbl->GetHover(This))

#define ISwndContainer_GetFocus(This) \
    ((This)->lpVtbl->GetFocus(This))

#define ISwndContainer_OnSetSwndFocus(This, swnd) \
    ((This)->lpVtbl->OnSetSwndFocus(This, swnd))

#define ISwndContainer_UpdateWindow(This, bForce) \
    ((This)->lpVtbl->UpdateWindow(This, bForce))

#define ISwndContainer_UpdateTooltip(This) \
    ((This)->lpVtbl->UpdateTooltip(This))

#define ISwndContainer_SetToolTip(This, rc, tipAlign, pszTip) \
    ((This)->lpVtbl->SetToolTip(This, rc, tipAlign, pszTip))

#define ISwndContainer_FrameToHost(This, rc) \
    ((This)->lpVtbl->FrameToHost(This, rc))

#define ISwndContainer_GetAcceleratorMgr(This) \
    ((This)->lpVtbl->GetAcceleratorMgr(This))

#define ISwndContainer_RegisterTrackMouseEvent(This, swnd) \
    ((This)->lpVtbl->RegisterTrackMouseEvent(This, swnd))

#define ISwndContainer_UnregisterTrackMouseEvent(This, swnd) \
    ((This)->lpVtbl->UnregisterTrackMouseEvent(This, swnd))

#define ISwndContainer_MarkWndTreeZorderDirty(This) \
    ((This)->lpVtbl->MarkWndTreeZorderDirty(This))

#define ISwndContainer_BuildWndTreeZorder(This) \
    ((This)->lpVtbl->BuildWndTreeZorder(This))

#define ISwndContainer_EnableIME(This, bEnable) \
    ((This)->lpVtbl->EnableIME(This, bEnable))

#define ISwndContainer_OnUpdateCursor(This) \
    ((This)->lpVtbl->OnUpdateCursor(This))

#define ISwndContainer_RegisterVideoCanvas(This, swnd) \
    ((This)->lpVtbl->RegisterVideoCanvas(This, swnd))

#define ISwndContainer_UnregisterVideoCanvas(This, swnd) \
    ((This)->lpVtbl->UnregisterVideoCanvas(This, swnd))

#define ISwndContainer_EnableHostPrivateUiDef(This, bEnable) \
    ((This)->lpVtbl->EnableHostPrivateUiDef(This, bEnable))

#define ISwndContainer_OnDropdownState(This, pDropdown, bCreate) \
    ((This)->lpVtbl->OnDropdownState(This, pDropdown, bCreate))

#define ISwndContainer_PostTask(This, runable, bAsync) \
    ((This)->lpVtbl->PostTask(This, runable, bAsync))

#define ISwndContainer_RemoveTasksForObject(This, pObj) \
    ((This)->lpVtbl->RemoveTasksForObject(This, pObj))

#define ISwndContainer_GetSwndFinder(This) \
    ((This)->lpVtbl->GetSwndFinder(This))

#define ISwndContainer_IsTimelineEnabled(This) \
    ((This)->lpVtbl->IsTimelineEnabled(This))

#define ISwndContainer_IsDesignerMode(This) \
    ((This)->lpVtbl->IsDesignerMode(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ISwndContainer ===== */
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_RegisterTimelineHandler(soui_ISwndContainer *self, soui_ITimelineHandler * pHandler);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_UnregisterTimelineHandler(soui_ISwndContainer *self, soui_ITimelineHandler * pHandler);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_RegisterValueAnimator(soui_ISwndContainer *self, soui_IValueAnimator * pAnimator);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_UnregisterValueAnimator(soui_ISwndContainer *self, soui_IValueAnimator * pAnimator);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_RegisterDragDrop(soui_ISwndContainer *self, soui_swnd swnd, soui_IDropTarget * pDropTarget);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_UnregisterDragDrop(soui_ISwndContainer *self, soui_swnd swnd);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_OnFireEvent(soui_ISwndContainer *self, soui_IEvtArgs * evt);
SOUI_CAPI soui_IMessageLoop * SOUI_CAPI_CALL soui_ISwndContainer_GetMsgLoop(soui_ISwndContainer *self);
SOUI_CAPI soui_IScriptModule * SOUI_CAPI_CALL soui_ISwndContainer_GetScriptModule(soui_ISwndContainer *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_ISwndContainer_GetHostHwnd(soui_ISwndContainer *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_IsTranslucent(soui_ISwndContainer *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_IsSendWheel2Hover(soui_ISwndContainer *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISwndContainer_GetScale(soui_ISwndContainer *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ISwndContainer_GetTranslatorContext(soui_ISwndContainer *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_GetContainerRect(soui_ISwndContainer *self, soui_rect * ret);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_UpdateRegion(soui_ISwndContainer *self, soui_IRegionS * rgn);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_OnRedraw(soui_ISwndContainer *self, const soui_rect * rc, soui_bool bClip);
SOUI_CAPI soui_swnd SOUI_CAPI_CALL soui_ISwndContainer_OnGetSwndCapture(soui_ISwndContainer *self);
SOUI_CAPI soui_swnd SOUI_CAPI_CALL soui_ISwndContainer_OnSetSwndCapture(soui_ISwndContainer *self, soui_swnd swnd);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_OnReleaseSwndCapture(soui_ISwndContainer *self);
SOUI_CAPI soui_swnd SOUI_CAPI_CALL soui_ISwndContainer_GetHover(soui_ISwndContainer *self);
SOUI_CAPI soui_swnd SOUI_CAPI_CALL soui_ISwndContainer_GetFocus(soui_ISwndContainer *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_OnSetSwndFocus(soui_ISwndContainer *self, soui_swnd swnd);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_UpdateWindow(soui_ISwndContainer *self, soui_bool bForce);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_UpdateTooltip(soui_ISwndContainer *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_SetToolTip(soui_ISwndContainer *self, const soui_rect * rc, soui_uint32 tipAlign, const char * pszTip);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_FrameToHost(soui_ISwndContainer *self, soui_rect * rc);
SOUI_CAPI soui_IAcceleratorMgr * SOUI_CAPI_CALL soui_ISwndContainer_GetAcceleratorMgr(soui_ISwndContainer *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_RegisterTrackMouseEvent(soui_ISwndContainer *self, soui_swnd swnd);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_UnregisterTrackMouseEvent(soui_ISwndContainer *self, soui_swnd swnd);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_MarkWndTreeZorderDirty(soui_ISwndContainer *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_BuildWndTreeZorder(soui_ISwndContainer *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_EnableIME(soui_ISwndContainer *self, soui_bool bEnable);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_OnUpdateCursor(soui_ISwndContainer *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_RegisterVideoCanvas(soui_ISwndContainer *self, soui_swnd swnd);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_UnregisterVideoCanvas(soui_ISwndContainer *self, soui_swnd swnd);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_EnableHostPrivateUiDef(soui_ISwndContainer *self, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_PostTask(soui_ISwndContainer *self, soui_IRunnable * runable, soui_bool bAsync);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISwndContainer_RemoveTasksForObject(soui_ISwndContainer *self, void * pObj);
SOUI_CAPI soui_ISwndFinder * SOUI_CAPI_CALL soui_ISwndContainer_GetSwndFinder(soui_ISwndContainer *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_IsTimelineEnabled(soui_ISwndContainer *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndContainer_IsDesignerMode(soui_ISwndContainer *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndContainer_OnDropdownState(soui_ISwndContainer *self, soui_IHostWnd * pDropdown, soui_bool bCreate);

/* ===== ISwndFinder ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISwndFinder_AddRef(soui_ISwndFinder *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISwndFinder_Release(soui_ISwndFinder *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndFinder_OnFinalRelease(soui_ISwndFinder *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ISwndFinder_FindChildByName(soui_ISwndFinder *self, soui_IWindow * pParent, const char * strName, soui_int32 nDeep);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ISwndFinder_FindChildByID(soui_ISwndFinder *self, soui_IWindow * pParent, soui_int32 nID, soui_int32 nDeep);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndFinder_CacheResultForName(soui_ISwndFinder *self, soui_IWindow * pParent, const char * strName, soui_int32 nDeep, soui_IWindow * pResult);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISwndFinder_CacheResultForID(soui_ISwndFinder *self, soui_IWindow * pParent, soui_int32 nID, soui_int32 nDeep, soui_IWindow * pResult);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndFinder_EraseCacheForName(soui_ISwndFinder *self, soui_IWindow * pParent, const char * strName, soui_int32 nDeep);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISwndFinder_EraseCacheForID(soui_ISwndFinder *self, soui_IWindow * pParent, soui_int32 nID, soui_int32 nDeep);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SWNDCONTAINER_CAPI_H__ */
