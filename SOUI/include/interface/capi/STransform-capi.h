#ifndef __STRANSFORM_CAPI_H__
#define __STRANSFORM_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../STransform-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for STransform Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ITransformation C API Macros */
#define ITransformation_GetMatrix(This) \
    ((This)->lpVtbl->GetMatrix(This))

#define ITransformation_GetAlpha(This) \
    ((This)->lpVtbl->GetAlpha(This))

#define ITransformation_SetAlpha(This, alpha) \
    ((This)->lpVtbl->SetAlpha(This, alpha))

#define ITransformation_Clear(This) \
    ((This)->lpVtbl->Clear(This))

#define ITransformation_SetTransformationType(This, type) \
    ((This)->lpVtbl->SetTransformationType(This, type))

#define ITransformation_Compose(This, t) \
    ((This)->lpVtbl->Compose(This, t))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ITransformation ===== */
SOUI_CAPI soui_IMatrix * SOUI_CAPI_CALL soui_ITransformation_GetMatrix(soui_ITransformation *self);
SOUI_CAPI soui_uint8 SOUI_CAPI_CALL soui_ITransformation_GetAlpha(soui_ITransformation *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITransformation_SetAlpha(soui_ITransformation *self, soui_uint8 alpha);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITransformation_Clear(soui_ITransformation *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITransformation_SetTransformationType(soui_ITransformation *self, soui_int32 type);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITransformation_Compose(soui_ITransformation *self, const soui_ITransformation * t);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __STRANSFORM_CAPI_H__ */
