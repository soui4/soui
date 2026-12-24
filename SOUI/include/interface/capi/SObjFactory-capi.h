#ifndef __SOBJFACTORY_CAPI_H__
#define __SOBJFACTORY_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SObjFactory-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for IObjectFactory Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IObjRef base interface macros */
#define IObjectFactory_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IObjectFactory_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IObjectFactory_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IObjectFactory specific interface macros */
#define IObjectFactory_NewObject(This) \
    ((This)->lpVtbl->NewObject(This))

#define IObjectFactory_BaseClassName(This) \
    ((This)->lpVtbl->BaseClassName(This))

#define IObjectFactory_GetObjectInfo(This, info) \
    ((This)->lpVtbl->GetObjectInfo(This, info))

#define IObjectFactory_Clone(This) \
    ((This)->lpVtbl->Clone(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IObjectFactory ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IObjectFactory_AddRef(soui_IObjectFactory *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IObjectFactory_Release(soui_IObjectFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IObjectFactory_OnFinalRelease(soui_IObjectFactory *self);
SOUI_CAPI soui_IObject * SOUI_CAPI_CALL soui_IObjectFactory_NewObject(soui_IObjectFactory *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IObjectFactory_BaseClassName(soui_IObjectFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IObjectFactory_GetObjectInfo(soui_IObjectFactory *self, void * info);
SOUI_CAPI soui_IObjectFactory * SOUI_CAPI_CALL soui_IObjectFactory_Clone(soui_IObjectFactory *self);

/* Global C entry points. */
SOUI_CAPI void SOUI_CAPI_CALL soui_ObjInfo_New(void *pInfo, const char *name, soui_int32 type, const char *alias);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ObjInfo_IsValid(const void *pInfo);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SOBJFACTORY_CAPI_H__ */
