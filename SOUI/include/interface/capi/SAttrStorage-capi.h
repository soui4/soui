#ifndef __SATTRSTORAGE_CAPI_H__
#define __SATTRSTORAGE_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SAttrStorage-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SAttrStorage Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IAttrStorage C API Macros */
#define IAttrStorage_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IAttrStorage_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IAttrStorage_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IAttrStorage_OnSetAttribute(This, strName, strValue, bHandled) \
    ((This)->lpVtbl->OnSetAttribute(This, strName, strValue, bHandled))

#define IAttrStorage_OnGetAttribute(This, strName, strValue) \
    ((This)->lpVtbl->OnGetAttribute(This, strName, strValue))

/** IAttrStorageFactory C API Macros */
#define IAttrStorageFactory_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IAttrStorageFactory_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IAttrStorageFactory_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IAttrStorageFactory_CreateAttrStorage(This, owner, ppAttrStorage) \
    ((This)->lpVtbl->CreateAttrStorage(This, owner, ppAttrStorage))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IAttrStorage ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAttrStorage_AddRef(soui_IAttrStorage *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAttrStorage_Release(soui_IAttrStorage *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAttrStorage_OnFinalRelease(soui_IAttrStorage *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAttrStorage_OnSetAttribute(soui_IAttrStorage *self, const soui_IStringW * strName, const soui_IStringW * strValue, soui_bool bHandled);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAttrStorage_OnGetAttribute(soui_IAttrStorage *self, const soui_IStringW * strName, soui_IStringW * strValue);

/* ===== IAttrStorageFactory ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAttrStorageFactory_AddRef(soui_IAttrStorageFactory *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAttrStorageFactory_Release(soui_IAttrStorageFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAttrStorageFactory_OnFinalRelease(soui_IAttrStorageFactory *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAttrStorageFactory_CreateAttrStorage(soui_IAttrStorageFactory *self, soui_IWindow * owner, soui_IAttrStorage ** ppAttrStorage);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SATTRSTORAGE_CAPI_H__ */
