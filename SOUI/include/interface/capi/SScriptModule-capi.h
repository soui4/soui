#ifndef __SSCRIPTMODULE_CAPI_H__
#define __SSCRIPTMODULE_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SScriptModule-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SScriptModule Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IScriptModule C API Macros */
#define IScriptModule_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IScriptModule_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IScriptModule_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IScriptModule_GetScriptEngine(This) \
    ((This)->lpVtbl->GetScriptEngine(This))

#define IScriptModule_getIdentifierString(This) \
    ((This)->lpVtbl->getIdentifierString(This))

#define IScriptModule_executeScriptFile(This, pszScriptFile) \
    ((This)->lpVtbl->executeScriptFile(This, pszScriptFile))

#define IScriptModule_executeScriptBuffer(This, buff, sz) \
    ((This)->lpVtbl->executeScriptBuffer(This, buff, sz))

#define IScriptModule_executeScriptedEventHandler(This, handler_name, pEvt) \
    ((This)->lpVtbl->executeScriptedEventHandler(This, handler_name, pEvt))

#define IScriptModule_executeMain(This, hInst, pszWorkDir, pszArgs) \
    ((This)->lpVtbl->executeMain(This, hInst, pszWorkDir, pszArgs))

#define IScriptModule_getIdleHandler(This) \
    ((This)->lpVtbl->getIdleHandler(This))

/** IScriptFactory C API Macros */
#define IScriptFactory_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IScriptFactory_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IScriptFactory_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IScriptFactory_CreateScriptModule(This, ppScriptModule) \
    ((This)->lpVtbl->CreateScriptModule(This, ppScriptModule))

#define IScriptFactory_RegisterNativeCallHandler(This, fn, ctx) \
    ((This)->lpVtbl->RegisterNativeCallHandler(This, fn, ctx))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IScriptFactory ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IScriptFactory_AddRef(soui_IScriptFactory *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IScriptFactory_Release(soui_IScriptFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScriptFactory_OnFinalRelease(soui_IScriptFactory *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IScriptFactory_CreateScriptModule(soui_IScriptFactory *self, soui_IScriptModule ** ppScriptModule);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScriptFactory_RegisterNativeCallHandler(soui_IScriptFactory *self, soui_pfn_script_native_call fn, void * ctx);

/* ===== IScriptModule ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IScriptModule_AddRef(soui_IScriptModule *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IScriptModule_Release(soui_IScriptModule *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScriptModule_OnFinalRelease(soui_IScriptModule *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IScriptModule_GetScriptEngine(soui_IScriptModule *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IScriptModule_getIdentifierString(soui_IScriptModule *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IScriptModule_executeScriptFile(soui_IScriptModule *self, const char * pszScriptFile);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScriptModule_executeScriptBuffer(soui_IScriptModule *self, const char * buff, soui_size_t sz);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IScriptModule_executeScriptedEventHandler(soui_IScriptModule *self, const char * handler_name, soui_IEvtArgs * pEvt);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IScriptModule_executeMain(soui_IScriptModule *self, soui_hinstance hInst, const char * pszWorkDir, const char * pszArgs);
SOUI_CAPI soui_IIdleHandler * SOUI_CAPI_CALL soui_IScriptModule_getIdleHandler(soui_IScriptModule *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SSCRIPTMODULE_CAPI_H__ */
