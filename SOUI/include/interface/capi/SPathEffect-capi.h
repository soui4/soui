#ifndef __SPATHEFFECT_CAPI_H__
#define __SPATHEFFECT_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SPathEffect-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SPathEffect Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IPathEffect C API Macros */
#define IPathEffect_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IPathEffect_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IPathEffect_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IPathEffect_GetRealPathEffect(This) \
    ((This)->lpVtbl->GetRealPathEffect(This))

/**
 * ICornerPathEffect interface macros
 * ICornerPathEffect inherits from IPathEffect; use IPathEffect_ macros for inherited methods.
 */
#define ICornerPathEffect_Init(This, radius) \
    ((This)->lpVtbl->Init(This, radius))

/**
 * IDashPathEffect interface macros
 * IDashPathEffect inherits from IPathEffect; use IPathEffect_ macros for inherited methods.
 */
#define IDashPathEffect_Init(This, intervals, count, phase) \
    ((This)->lpVtbl->Init(This, intervals, count, phase))

/**
 * IDiscretePathEffect interface macros
 * IDiscretePathEffect inherits from IPathEffect; use IPathEffect_ macros for inherited methods.
 */
#define IDiscretePathEffect_Init(This, segmentLength, deviation) \
    ((This)->lpVtbl->Init(This, segmentLength, deviation))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ICornerPathEffect ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ICornerPathEffect_AddRef(soui_ICornerPathEffect *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ICornerPathEffect_Release(soui_ICornerPathEffect *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICornerPathEffect_OnFinalRelease(soui_ICornerPathEffect *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_ICornerPathEffect_GetRealPathEffect(soui_ICornerPathEffect *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICornerPathEffect_Init(soui_ICornerPathEffect *self, float radius);

/* ===== IDashPathEffect ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IDashPathEffect_AddRef(soui_IDashPathEffect *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IDashPathEffect_Release(soui_IDashPathEffect *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDashPathEffect_OnFinalRelease(soui_IDashPathEffect *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IDashPathEffect_GetRealPathEffect(soui_IDashPathEffect *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDashPathEffect_Init(soui_IDashPathEffect *self, float * intervals, soui_int32 count, float phase);

/* ===== IDiscretePathEffect ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IDiscretePathEffect_AddRef(soui_IDiscretePathEffect *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IDiscretePathEffect_Release(soui_IDiscretePathEffect *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDiscretePathEffect_OnFinalRelease(soui_IDiscretePathEffect *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IDiscretePathEffect_GetRealPathEffect(soui_IDiscretePathEffect *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDiscretePathEffect_Init(soui_IDiscretePathEffect *self, float segmentLength, float deviation);

/* ===== IPathEffect ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPathEffect_AddRef(soui_IPathEffect *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPathEffect_Release(soui_IPathEffect *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPathEffect_OnFinalRelease(soui_IPathEffect *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IPathEffect_GetRealPathEffect(soui_IPathEffect *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SPATHEFFECT_CAPI_H__ */
