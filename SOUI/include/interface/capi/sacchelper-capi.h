#ifndef __SACCHELPER_CAPI_H__
#define __SACCHELPER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../sacchelper-i.h"

#ifdef _WIN32

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for IAccHelper Interface
 * These macros provide C-style function call syntax for C++ interface methods
 * IAccHelper inherits from IUnknown.
 */

/** IUnknown base interface macros */
#define IAccHelper_QueryInterface(This, riid, ppvObject) \
    ((This)->lpVtbl->QueryInterface(This, riid, ppvObject))

#define IAccHelper_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IAccHelper_Release(This) \
    ((This)->lpVtbl->Release(This))

/** IAccHelper specific interface macros */
#define IAccHelper_SetOwner(This, pOwner) \
    ((This)->lpVtbl->SetOwner(This, pOwner))

#define IAccHelper_GetOwner(This) \
    ((This)->lpVtbl->GetOwner(This))

#ifdef __cplusplus
}
#endif

#endif /**< _WIN32 */

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IAccHelper ===== */
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccHelper_QueryInterface(soui_IAccHelper *self, const soui_guid * riid, void ** ppvObject);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IAccHelper_AddRef(soui_IAccHelper *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IAccHelper_Release(soui_IAccHelper *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAccHelper_SetOwner(soui_IAccHelper *self, soui_IWindow * pOwner);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IAccHelper_GetOwner(soui_IAccHelper *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SACCHELPER_CAPI_H__ */
