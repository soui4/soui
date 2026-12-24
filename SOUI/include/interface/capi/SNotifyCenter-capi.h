#ifndef __SNOTIFYCENTER_CAPI_H__
#define __SNOTIFYCENTER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SNotifyCenter-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SNotifyCenter Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** INotifyCenter C API Macros */
#define INotifyCenter_FireEventSync(This, e) \
    ((This)->lpVtbl->FireEventSync(This, e))

#define INotifyCenter_FireEventAsync(This, e) \
    ((This)->lpVtbl->FireEventAsync(This, e))

#define INotifyCenter_RegisterEventMap(This, slot) \
    ((This)->lpVtbl->RegisterEventMap(This, slot))

#define INotifyCenter_UnregisterEventMap(This, slot) \
    ((This)->lpVtbl->UnregisterEventMap(This, slot))

#define INotifyCenter_RunOnUI(This, pRunnable, bSync) \
    ((This)->lpVtbl->RunOnUI(This, pRunnable, bSync))

#define INotifyCenter_RunOnUI2(This, fun, wp, lp, bSync) \
    ((This)->lpVtbl->RunOnUI2(This, fun, wp, lp, bSync))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== INotifyCenter ===== */
SOUI_CAPI void SOUI_CAPI_CALL soui_INotifyCenter_FireEventSync(soui_INotifyCenter *self, soui_IEvtArgs * e);
SOUI_CAPI void SOUI_CAPI_CALL soui_INotifyCenter_FireEventAsync(soui_INotifyCenter *self, soui_IEvtArgs * e);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_INotifyCenter_RegisterEventMap(soui_INotifyCenter *self, const soui_IEvtSlot * slot);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_INotifyCenter_UnregisterEventMap(soui_INotifyCenter *self, const soui_IEvtSlot * slot);
SOUI_CAPI void SOUI_CAPI_CALL soui_INotifyCenter_RunOnUI(soui_INotifyCenter *self, soui_IRunnable * pRunnable, soui_bool bSync);
SOUI_CAPI void SOUI_CAPI_CALL soui_INotifyCenter_RunOnUI2(soui_INotifyCenter *self, soui_fun_run_on_ui fun, soui_uintptr wp, soui_intptr lp, soui_bool bSync);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SNOTIFYCENTER_CAPI_H__ */
