#ifndef __STIMELINEHANDLER_CAPI_H__
#define __STIMELINEHANDLER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../STimelineHandler-i.h"
#include "../STimelineHandlersMgr-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for STimelineHandler Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ITimelineHandler C API Macros */
#define ITimelineHandler_OnNextFrame(This) \
    ((This)->lpVtbl->OnNextFrame(This))

/** ITimelineHandlersMgr C API Macros */
#define ITimelineHandlersMgr_RegisterTimelineHandler(This, pHandler) \
    ((This)->lpVtbl->RegisterTimelineHandler(This, pHandler))

#define ITimelineHandlersMgr_UnregisterTimelineHandler(This, pHandler) \
    ((This)->lpVtbl->UnregisterTimelineHandler(This, pHandler))

#define ITimelineHandlersMgr_RegisterValueAnimator(This, pAnimator) \
    ((This)->lpVtbl->RegisterValueAnimator(This, pAnimator))

#define ITimelineHandlersMgr_UnregisterValueAnimator(This, pAnimator) \
    ((This)->lpVtbl->UnregisterValueAnimator(This, pAnimator))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ITimelineHandler ===== */
SOUI_CAPI void SOUI_CAPI_CALL soui_ITimelineHandler_OnNextFrame(soui_ITimelineHandler *self);

/* ===== ITimelineHandlersMgr ===== */
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITimelineHandlersMgr_RegisterTimelineHandler(soui_ITimelineHandlersMgr *self, soui_ITimelineHandler * pHandler);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITimelineHandlersMgr_UnregisterTimelineHandler(soui_ITimelineHandlersMgr *self, soui_ITimelineHandler * pHandler);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITimelineHandlersMgr_RegisterValueAnimator(soui_ITimelineHandlersMgr *self, soui_IValueAnimator * pAnimator);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITimelineHandlersMgr_UnregisterValueAnimator(soui_ITimelineHandlersMgr *self, soui_IValueAnimator * pAnimator);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __STIMELINEHANDLER_CAPI_H__ */
