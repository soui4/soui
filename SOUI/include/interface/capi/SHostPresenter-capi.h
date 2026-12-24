#ifndef __SHOSTPRESENTER_CAPI_H__
#define __SHOSTPRESENTER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SHostPresenter-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for IHostPresenter Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IObjRef base interface macros */
#define IHostPresenter_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IHostPresenter_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IHostPresenter_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IHostPresenter specific interface macros */
#define IHostPresenter_OnHostCreate(This) \
    ((This)->lpVtbl->OnHostCreate(This))

#define IHostPresenter_OnHostDestroy(This) \
    ((This)->lpVtbl->OnHostDestroy(This))

#define IHostPresenter_OnHostResize(This, szHost) \
    ((This)->lpVtbl->OnHostResize(This, szHost))

#define IHostPresenter_OnHostPresent(This, hdc, pMemRT, rcDirty, byAlpha) \
    ((This)->lpVtbl->OnHostPresent(This, hdc, pMemRT, rcDirty, byAlpha))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IHostPresenter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostPresenter_AddRef(soui_IHostPresenter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHostPresenter_Release(soui_IHostPresenter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostPresenter_OnFinalRelease(soui_IHostPresenter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostPresenter_OnHostCreate(soui_IHostPresenter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostPresenter_OnHostDestroy(soui_IHostPresenter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostPresenter_OnHostResize(soui_IHostPresenter *self, soui_size szHost);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHostPresenter_OnHostPresent(soui_IHostPresenter *self, soui_hdc hdc, soui_IRenderTarget * pMemRT, const soui_rect * rcDirty, soui_uint8 byAlpha);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SHOSTPRESENTER_CAPI_H__ */
