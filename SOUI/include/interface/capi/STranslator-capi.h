#ifndef __STRANSLATOR_CAPI_H__
#define __STRANSLATOR_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../STranslator-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for STranslator Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ITranslator C API Macros */
#define ITranslator_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ITranslator_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ITranslator_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ITranslator_Load(This, pData, uType) \
    ((This)->lpVtbl->Load(This, pData, uType))

#define ITranslator_GetName(This, szBuf) \
    ((This)->lpVtbl->GetName(This, szBuf))

#define ITranslator_GetNameA(This, str) \
    ((This)->lpVtbl->GetNameA(This, str))

#define ITranslator_NameEqual(This, pszName) \
    ((This)->lpVtbl->NameEqual(This, pszName))

#define ITranslator_NameEqualA(This, str) \
    ((This)->lpVtbl->NameEqualA(This, str))

#define ITranslator_guid(This) \
    ((This)->lpVtbl->guid(This))

#define ITranslator_tr(This, strSrc, strCtx, pszOut, nLen) \
    ((This)->lpVtbl->tr(This, strSrc, strCtx, pszOut, nLen))

#define ITranslator_getFontInfo(This, strFont) \
    ((This)->lpVtbl->getFontInfo(This, strFont))

/** ITranslatorMgr C API Macros */
#define ITranslatorMgr_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ITranslatorMgr_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ITranslatorMgr_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ITranslatorMgr_IsValid(This) \
    ((This)->lpVtbl->IsValid(This))

#define ITranslatorMgr_SetLanguage(This, pszLang) \
    ((This)->lpVtbl->SetLanguage(This, pszLang))

#define ITranslatorMgr_SetLanguageA(This, pszLang) \
    ((This)->lpVtbl->SetLanguageA(This, pszLang))

#define ITranslatorMgr_GetLanguage(This, szOut) \
    ((This)->lpVtbl->GetLanguage(This, szOut))

#define ITranslatorMgr_GetLanguageA(This, out) \
    ((This)->lpVtbl->GetLanguageA(This, out))

#define ITranslatorMgr_CreateTranslator(This, ppTranslator) \
    ((This)->lpVtbl->CreateTranslator(This, ppTranslator))

#define ITranslatorMgr_InstallTranslator(This, ppTranslator) \
    ((This)->lpVtbl->InstallTranslator(This, ppTranslator))

#define ITranslatorMgr_UninstallTranslator(This, id) \
    ((This)->lpVtbl->UninstallTranslator(This, id))

#define ITranslatorMgr_tr(This, strSrc, strCtx, pszOut, nLen) \
    ((This)->lpVtbl->tr(This, strSrc, strCtx, pszOut, nLen))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ITranslator ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITranslator_AddRef(soui_ITranslator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITranslator_Release(soui_ITranslator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITranslator_OnFinalRelease(soui_ITranslator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITranslator_Load(soui_ITranslator *self, void * pData, soui_uint32 uType);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITranslator_GetName(soui_ITranslator *self, char * szBuf, soui_uint32 szBuf_cap);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITranslator_GetNameA(soui_ITranslator *self, soui_IStringA * str);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITranslator_NameEqual(soui_ITranslator *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITranslator_NameEqualA(soui_ITranslator *self, const soui_IStringA * str);
SOUI_CAPI soui_guid SOUI_CAPI_CALL soui_ITranslator_guid(soui_ITranslator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITranslator_tr(soui_ITranslator *self, const soui_IStringW * strSrc, const soui_IStringW * strCtx, char * pszOut, soui_int32 nLen);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITranslator_getFontInfo(soui_ITranslator *self, soui_IStringW * strFont);

/* ===== ITranslatorMgr ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITranslatorMgr_AddRef(soui_ITranslatorMgr *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITranslatorMgr_Release(soui_ITranslatorMgr *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITranslatorMgr_OnFinalRelease(soui_ITranslatorMgr *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITranslatorMgr_IsValid(soui_ITranslatorMgr *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITranslatorMgr_SetLanguage(soui_ITranslatorMgr *self, const char * pszLang);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITranslatorMgr_SetLanguageA(soui_ITranslatorMgr *self, const char * pszLang);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITranslatorMgr_GetLanguage(soui_ITranslatorMgr *self, char * szOut, soui_uint32 szOut_cap);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITranslatorMgr_GetLanguageA(soui_ITranslatorMgr *self, soui_IStringA * out);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITranslatorMgr_CreateTranslator(soui_ITranslatorMgr *self, soui_ITranslator ** ppTranslator);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITranslatorMgr_InstallTranslator(soui_ITranslatorMgr *self, soui_ITranslator * ppTranslator);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITranslatorMgr_UninstallTranslator(soui_ITranslatorMgr *self, const soui_guid * id);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITranslatorMgr_tr(soui_ITranslatorMgr *self, const soui_IStringW * strSrc, const soui_IStringW * strCtx, char * pszOut, soui_int32 nLen);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __STRANSLATOR_CAPI_H__ */
