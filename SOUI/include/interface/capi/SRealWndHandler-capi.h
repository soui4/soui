#ifndef __SREALWNDHANDLER_CAPI_H__
#define __SREALWNDHANDLER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SRealWndHandler-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SRealWndHandler Interface
 * These macros provide C-style function call syntax for C++ interface methods
 * IRealWndHandler inherits from IObjRef.
 */

/** IObjRef base interface macros */
#define IRealWndHandler_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IRealWndHandler_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IRealWndHandler_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IRealWndHandler specific interface macros */
#define IRealWndHandler_OnRealWndCreate(This, pRealWnd) \
    ((This)->lpVtbl->OnRealWndCreate(This, pRealWnd))

#define IRealWndHandler_OnRealWndDestroy(This, pRealWnd) \
    ((This)->lpVtbl->OnRealWndDestroy(This, pRealWnd))

#define IRealWndHandler_OnRealWndInit(This, pRealWnd) \
    ((This)->lpVtbl->OnRealWndInit(This, pRealWnd))

#define IRealWndHandler_OnRealWndPosition(This, pRealWnd, rcWnd) \
    ((This)->lpVtbl->OnRealWndPosition(This, pRealWnd, rcWnd))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IRealWndHandler ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRealWndHandler_AddRef(soui_IRealWndHandler *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRealWndHandler_Release(soui_IRealWndHandler *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRealWndHandler_OnFinalRelease(soui_IRealWndHandler *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IRealWndHandler_OnRealWndCreate(soui_IRealWndHandler *self, soui_IWindow * pRealWnd);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRealWndHandler_OnRealWndDestroy(soui_IRealWndHandler *self, soui_IWindow * pRealWnd);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRealWndHandler_OnRealWndInit(soui_IRealWndHandler *self, soui_IWindow * pRealWnd);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRealWndHandler_OnRealWndPosition(soui_IRealWndHandler *self, soui_IWindow * pRealWnd, const soui_rect * rcWnd);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SREALWNDHANDLER_CAPI_H__ */
