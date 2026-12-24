#ifndef __SRUNNABLE_CAPI_H__
#define __SRUNNABLE_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SRunnable-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SRunnable Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IRunnable C API Macros */
#define IRunnable_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IRunnable_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IRunnable_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IRunnable_clone(This) \
    ((This)->lpVtbl->clone(This))

#define IRunnable_run(This) \
    ((This)->lpVtbl->run(This))

#define IRunnable_getObject(This) \
    ((This)->lpVtbl->getObject(This))

#define IRunnable_getClassInfo(This) \
    ((This)->lpVtbl->getClassInfo(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IRunnable ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRunnable_AddRef(soui_IRunnable *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRunnable_Release(soui_IRunnable *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRunnable_OnFinalRelease(soui_IRunnable *self);
SOUI_CAPI soui_IRunnable * SOUI_CAPI_CALL soui_IRunnable_clone(soui_IRunnable *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRunnable_run(soui_IRunnable *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IRunnable_getObject(soui_IRunnable *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IRunnable_getClassInfo(soui_IRunnable *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SRUNNABLE_CAPI_H__ */
