#ifndef __SSKINPOOL_CAPI_H__
#define __SSKINPOOL_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SSkinPool-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SSkinPool Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ISkinPool C API Macros (IObjRef base interface methods) */
#define ISkinPool_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ISkinPool_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ISkinPool_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** ISkinPool C API Macros (ISkinPool specific methods) */
#define ISkinPool_GetSkin(This, strSkinName, nScale) \
    ((This)->lpVtbl->GetSkin(This, strSkinName, nScale))

#define ISkinPool_LoadSkins(This, xmlNode) \
    ((This)->lpVtbl->LoadSkins(This, xmlNode))

#define ISkinPool_AddSkin(This, skin) \
    ((This)->lpVtbl->AddSkin(This, skin))

#define ISkinPool_RemoveSkin(This, skin) \
    ((This)->lpVtbl->RemoveSkin(This, skin))

#define ISkinPool_RemoveAll(This) \
    ((This)->lpVtbl->RemoveAll(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ISkinPool ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinPool_AddRef(soui_ISkinPool *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinPool_Release(soui_ISkinPool *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinPool_OnFinalRelease(soui_ISkinPool *self);
SOUI_CAPI soui_ISkinObj * SOUI_CAPI_CALL soui_ISkinPool_GetSkin(soui_ISkinPool *self, const char * strSkinName, soui_int32 nScale);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinPool_LoadSkins(soui_ISkinPool *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISkinPool_AddSkin(soui_ISkinPool *self, soui_ISkinObj * skin);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISkinPool_RemoveSkin(soui_ISkinPool *self, soui_ISkinObj * skin);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinPool_RemoveAll(soui_ISkinPool *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SSKINPOOL_CAPI_H__ */
