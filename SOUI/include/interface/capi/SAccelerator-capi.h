#ifndef __SACCELERATOR_CAPI_H__
#define __SACCELERATOR_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SAccelerator-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SAccelerator Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 * IAccelerator, IAcceleratorTarget and IAcceleratorMgr are declared with DECLARE_INTERFACE
 * (no parent interface, no AddRef/Release/OnFinalRelease).
 */

/** IAccelerator C API Macros */
#define IAccelerator_GetModifier(This) \
    ((This)->lpVtbl->GetModifier(This))

#define IAccelerator_GetKey(This) \
    ((This)->lpVtbl->GetKey(This))

#define IAccelerator_GetAcc(This) \
    ((This)->lpVtbl->GetAcc(This))

/** IAcceleratorTarget C API Macros */
#define IAcceleratorTarget_OnAcceleratorPressed(This, acc) \
    ((This)->lpVtbl->OnAcceleratorPressed(This, acc))

/** IAcceleratorMgr C API Macros */
#define IAcceleratorMgr_RegisterAccelerator(This, pAcc, target) \
    ((This)->lpVtbl->RegisterAccelerator(This, pAcc, target))

#define IAcceleratorMgr_UnregisterAccelerator(This, pAcc, target) \
    ((This)->lpVtbl->UnregisterAccelerator(This, pAcc, target))

#define IAcceleratorMgr_UnregisterAccelerators(This, target) \
    ((This)->lpVtbl->UnregisterAccelerators(This, target))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IAccelerator ===== */
SOUI_CAPI soui_uint16 SOUI_CAPI_CALL soui_IAccelerator_GetModifier(soui_IAccelerator *self);
SOUI_CAPI soui_uint16 SOUI_CAPI_CALL soui_IAccelerator_GetKey(soui_IAccelerator *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IAccelerator_GetAcc(soui_IAccelerator *self);

/* ===== IAcceleratorMgr ===== */
SOUI_CAPI void SOUI_CAPI_CALL soui_IAcceleratorMgr_RegisterAccelerator(soui_IAcceleratorMgr *self, const soui_IAccelerator * pAcc, soui_IAcceleratorTarget * target);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAcceleratorMgr_UnregisterAccelerator(soui_IAcceleratorMgr *self, const soui_IAccelerator * pAcc, soui_IAcceleratorTarget * target);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAcceleratorMgr_UnregisterAccelerators(soui_IAcceleratorMgr *self, soui_IAcceleratorTarget * target);

/* ===== IAcceleratorTarget ===== */
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAcceleratorTarget_OnAcceleratorPressed(soui_IAcceleratorTarget *self, const soui_IAccelerator * acc);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SACCELERATOR_CAPI_H__ */
