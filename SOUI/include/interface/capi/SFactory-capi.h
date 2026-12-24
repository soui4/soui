#ifndef __SFACTORY_CAPI_H__
#define __SFACTORY_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SFactory-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SFactory Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ISouiFactory C API Macros */
#define ISouiFactory_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ISouiFactory_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ISouiFactory_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ISouiFactory_CreateApp(This, pRenderFac, hInst, pszHostClassName, bImeApp) \
    ((This)->lpVtbl->CreateApp(This, pRenderFac, hInst, pszHostClassName, bImeApp))

#define ISouiFactory_CreateNativeWnd(This) \
    ((This)->lpVtbl->CreateNativeWnd(This))

#define ISouiFactory_CreateHostWnd(This, pszResID) \
    ((This)->lpVtbl->CreateHostWnd(This, pszResID))

#define ISouiFactory_CreateHostDialog(This, pszResID) \
    ((This)->lpVtbl->CreateHostDialog(This, pszResID))

#define ISouiFactory_CreateStringA(This, pszSrc) \
    ((This)->lpVtbl->CreateStringA(This, pszSrc))

#define ISouiFactory_CreateStringW(This, pszSrc) \
    ((This)->lpVtbl->CreateStringW(This, pszSrc))

#define ISouiFactory_CreateXmlDoc(This) \
    ((This)->lpVtbl->CreateXmlDoc(This))

#define ISouiFactory_CreateResProvider(This, resType) \
    ((This)->lpVtbl->CreateResProvider(This, resType))

#define ISouiFactory_CreateFuncSlot(This, fun, ctx) \
    ((This)->lpVtbl->CreateFuncSlot(This, fun, ctx))

#define ISouiFactory_CreateMenu(This, hMenu) \
    ((This)->lpVtbl->CreateMenu(This, hMenu))

#define ISouiFactory_CreateMenuEx(This) \
    ((This)->lpVtbl->CreateMenuEx(This))

#define ISouiFactory_CreateTimer(This, pEvtSlot) \
    ((This)->lpVtbl->CreateTimer(This, pEvtSlot))

#define ISouiFactory_CreateAnimatorGroup(This) \
    ((This)->lpVtbl->CreateAnimatorGroup(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ISouiFactory ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISouiFactory_AddRef(soui_ISouiFactory *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISouiFactory_Release(soui_ISouiFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISouiFactory_OnFinalRelease(soui_ISouiFactory *self);
SOUI_CAPI soui_IApplication * SOUI_CAPI_CALL soui_ISouiFactory_CreateApp(soui_ISouiFactory *self, soui_IRenderFactory * pRenderFac, soui_hmodule hInst, const char * pszHostClassName, soui_bool bImeApp);
SOUI_CAPI soui_INativeWnd * SOUI_CAPI_CALL soui_ISouiFactory_CreateNativeWnd(soui_ISouiFactory *self);
SOUI_CAPI soui_IHostWnd * SOUI_CAPI_CALL soui_ISouiFactory_CreateHostWnd(soui_ISouiFactory *self, const char * pszResID);
SOUI_CAPI soui_IHostDialog * SOUI_CAPI_CALL soui_ISouiFactory_CreateHostDialog(soui_ISouiFactory *self, const char * pszResID);
SOUI_CAPI soui_IStringA * SOUI_CAPI_CALL soui_ISouiFactory_CreateStringA(soui_ISouiFactory *self, const char * pszSrc);
SOUI_CAPI soui_IStringW * SOUI_CAPI_CALL soui_ISouiFactory_CreateStringW(soui_ISouiFactory *self, const char * pszSrc);
SOUI_CAPI soui_IXmlDoc * SOUI_CAPI_CALL soui_ISouiFactory_CreateXmlDoc(soui_ISouiFactory *self);
SOUI_CAPI soui_IResProvider * SOUI_CAPI_CALL soui_ISouiFactory_CreateResProvider(soui_ISouiFactory *self, soui_BUILTIN_RESTYPE resType);
SOUI_CAPI soui_IEvtSlot * SOUI_CAPI_CALL soui_ISouiFactory_CreateFuncSlot(soui_ISouiFactory *self, soui_fun_callback fun, void * ctx);
SOUI_CAPI soui_IMenu * SOUI_CAPI_CALL soui_ISouiFactory_CreateMenu(soui_ISouiFactory *self, soui_hmenu hMenu);
SOUI_CAPI soui_IMenuEx * SOUI_CAPI_CALL soui_ISouiFactory_CreateMenuEx(soui_ISouiFactory *self);
SOUI_CAPI soui_ITimer * SOUI_CAPI_CALL soui_ISouiFactory_CreateTimer(soui_ISouiFactory *self, soui_IEvtSlot * pEvtSlot);
SOUI_CAPI soui_IAnimatorGroup * SOUI_CAPI_CALL soui_ISouiFactory_CreateAnimatorGroup(soui_ISouiFactory *self);

/* Global C entry points. */
SOUI_CAPI soui_ISouiFactory *SOUI_CAPI_CALL soui_CreateSouiFactory(void);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SFACTORY_CAPI_H__ */
