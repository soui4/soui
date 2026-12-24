#ifndef __SMATRIX_CAPI_H__
#define __SMATRIX_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SMatrix-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SMatrix Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IMatrix C API Macros */
#define IMatrix_Data(This) \
    ((This)->lpVtbl->Data(This))

#define IMatrix_reset(This) \
    ((This)->lpVtbl->reset(This))

#define IMatrix_setIdentity(This) \
    ((This)->lpVtbl->setIdentity(This))

#define IMatrix_isIdentity(This) \
    ((This)->lpVtbl->isIdentity(This))

#define IMatrix_setTranslate(This, dx, dy) \
    ((This)->lpVtbl->setTranslate(This, dx, dy))

#define IMatrix_setScale(This, sx, sy) \
    ((This)->lpVtbl->setScale(This, sx, sy))

#define IMatrix_setScale2(This, sx, sy, px, py) \
    ((This)->lpVtbl->setScale2(This, sx, sy, px, py))

#define IMatrix_setRotate(This, degrees) \
    ((This)->lpVtbl->setRotate(This, degrees))

#define IMatrix_setRotate2(This, degrees, px, py) \
    ((This)->lpVtbl->setRotate2(This, degrees, px, py))

#define IMatrix_setSkew(This, kx, ky) \
    ((This)->lpVtbl->setSkew(This, kx, ky))

#define IMatrix_setSkew2(This, kx, ky, px, py) \
    ((This)->lpVtbl->setSkew2(This, kx, ky, px, py))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IMatrix ===== */
SOUI_CAPI void * SOUI_CAPI_CALL soui_IMatrix_Data(soui_IMatrix *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMatrix_reset(soui_IMatrix *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMatrix_setIdentity(soui_IMatrix *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMatrix_isIdentity(soui_IMatrix *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMatrix_setTranslate(soui_IMatrix *self, float dx, float dy);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMatrix_setScale(soui_IMatrix *self, float sx, float sy);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMatrix_setScale2(soui_IMatrix *self, float sx, float sy, float px, float py);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMatrix_setRotate(soui_IMatrix *self, float degrees);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMatrix_setRotate2(soui_IMatrix *self, float degrees, float px, float py);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMatrix_setSkew(soui_IMatrix *self, float kx, float ky);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMatrix_setSkew2(soui_IMatrix *self, float kx, float ky, float px, float py);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SMATRIX_CAPI_H__ */
