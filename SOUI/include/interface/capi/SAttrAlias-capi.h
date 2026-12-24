#ifndef __SATTRALIAS_CAPI_H__
#define __SATTRALIAS_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SAttrAlias-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SAttrAlias Interface
 * These macros provide C-style function call syntax for C++ interface methods
 * IAttrAlias inherits from IObjRef.
 */

/** IObjRef base interface macros */
#define IAttrAlias_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IAttrAlias_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IAttrAlias_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IAttrAlias specific interface macros */
#define IAttrAlias_GetAttrAlias(This, pszAttr, pszClsName, objType) \
    ((This)->lpVtbl->GetAttrAlias(This, pszAttr, pszClsName, objType))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IAttrAlias ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAttrAlias_AddRef(soui_IAttrAlias *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAttrAlias_Release(soui_IAttrAlias *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAttrAlias_OnFinalRelease(soui_IAttrAlias *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IAttrAlias_GetAttrAlias(soui_IAttrAlias *self, const char * pszAttr, const char * pszClsName, soui_int32 objType);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SATTRALIAS_CAPI_H__ */
