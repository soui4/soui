#ifndef __STOOLTIP_CAPI_H__
#define __STOOLTIP_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../stooltip-i.h"

#ifdef __cplusplus
extern "C" {
#endif


/**
 * C API Helper Macros for IToolTip Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IObjRef base interface macros */
#define IToolTip_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IToolTip_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IToolTip_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IToolTip specific interface macros */
#define IToolTip_Create(This) \
    ((This)->lpVtbl->Create(This))

#define IToolTip_Destroy(This) \
    ((This)->lpVtbl->Destroy(This))

#define IToolTip_GetMsgFilter(This) \
    ((This)->lpVtbl->GetMsgFilter(This))

#define IToolTip_PreTranslateMessage(This, pMsg) \
    ((This)->lpVtbl->PreTranslateMessage(This, pMsg))

#define IToolTip_UpdateTip(This, id, rc, pszTip, nScale) \
    ((This)->lpVtbl->UpdateTip(This, id, rc, pszTip, nScale))

#define IToolTip_SetToolTip(This, rc, tipAlign, pszTip, nScale) \
    ((This)->lpVtbl->SetToolTip(This, rc, tipAlign, pszTip, nScale))

#define IToolTip_ClearTip(This) \
    ((This)->lpVtbl->ClearTip(This))

#define IToolTip_RelayEvent(This, pMsg) \
    ((This)->lpVtbl->RelayEvent(This, pMsg))

/** IToolTipFactory interface macros */
#define IToolTipFactory_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IToolTipFactory_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IToolTipFactory_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IToolTipFactory_CreateToolTip(This, hHost) \
    ((This)->lpVtbl->CreateToolTip(This, hHost))

#define IToolTipFactory_DestroyToolTip(This, pToolTip) \
    ((This)->lpVtbl->DestroyToolTip(This, pToolTip))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IToolTip ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IToolTip_AddRef(soui_IToolTip *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IToolTip_Release(soui_IToolTip *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IToolTip_OnFinalRelease(soui_IToolTip *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IToolTip_Create(soui_IToolTip *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IToolTip_Destroy(soui_IToolTip *self);
SOUI_CAPI soui_IMsgFilter * SOUI_CAPI_CALL soui_IToolTip_GetMsgFilter(soui_IToolTip *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IToolTip_PreTranslateMessage(soui_IToolTip *self, soui_msg * pMsg);
SOUI_CAPI void SOUI_CAPI_CALL soui_IToolTip_UpdateTip(soui_IToolTip *self, const void * id, soui_rect rc, const char * pszTip, soui_int32 nScale);
SOUI_CAPI void SOUI_CAPI_CALL soui_IToolTip_SetToolTip(soui_IToolTip *self, const soui_rect * rc, soui_uint32 tipAlign, const char * pszTip, soui_int32 nScale);
SOUI_CAPI void SOUI_CAPI_CALL soui_IToolTip_ClearTip(soui_IToolTip *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IToolTip_RelayEvent(soui_IToolTip *self, const soui_msg * pMsg);

/* ===== IToolTipFactory ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IToolTipFactory_AddRef(soui_IToolTipFactory *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IToolTipFactory_Release(soui_IToolTipFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IToolTipFactory_OnFinalRelease(soui_IToolTipFactory *self);
SOUI_CAPI soui_IToolTip * SOUI_CAPI_CALL soui_IToolTipFactory_CreateToolTip(soui_IToolTipFactory *self, soui_hwnd hHost);
SOUI_CAPI void SOUI_CAPI_CALL soui_IToolTipFactory_DestroyToolTip(soui_IToolTipFactory *self, soui_IToolTip * pToolTip);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __STOOLTIP_CAPI_H__ */