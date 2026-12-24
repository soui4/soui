#ifndef __STIMER_CAPI_H__
#define __STIMER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../STimer-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for ITimer Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ITimer C API Macros (IObjRef base interface methods) */
#define ITimer_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ITimer_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ITimer_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** ITimer C API Macros (ITimer specific methods) */
#define ITimer_StartTimer(This, nElapse, bRepeat, uData) \
    ((This)->lpVtbl->StartTimer(This, nElapse, bRepeat, uData))

#define ITimer_KillTimer(This) \
    ((This)->lpVtbl->KillTimer(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ITimer ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITimer_AddRef(soui_ITimer *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITimer_Release(soui_ITimer *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITimer_OnFinalRelease(soui_ITimer *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITimer_StartTimer(soui_ITimer *self, soui_int32 nElapse, soui_bool bRepeat, soui_intptr uData);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITimer_KillTimer(soui_ITimer *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __STIMER_CAPI_H__ */
