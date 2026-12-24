#ifndef __SGRADIENT_CAPI_H__
#define __SGRADIENT_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SGradient-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SGradient Interface
 * These macros provide C-style function call syntax for C++ interface methods
 * IGradient inherits from IObject.
 */

/** IObject base interface macros */
#define IGradient_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IGradient_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IGradient_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IGradient_IsClass(This, lpszName) \
    ((This)->lpVtbl->IsClass(This, lpszName))

#define IGradient_GetClassNameList(This, ppClassNameList, nMaxCount) \
    ((This)->lpVtbl->GetClassNameList(This, ppClassNameList, nMaxCount))

#define IGradient_GetObjectClass(This) \
    ((This)->lpVtbl->GetObjectClass(This))

#define IGradient_GetObjectType(This) \
    ((This)->lpVtbl->GetObjectType(This))

#define IGradient_GetID(This) \
    ((This)->lpVtbl->GetID(This))

#define IGradient_SetID(This, nID) \
    ((This)->lpVtbl->SetID(This, nID))

#define IGradient_GetName(This) \
    ((This)->lpVtbl->GetName(This))

#define IGradient_GetNameA(This) \
    ((This)->lpVtbl->GetNameA(This))

#define IGradient_SetName(This, pszName) \
    ((This)->lpVtbl->SetName(This, pszName))

#define IGradient_InitFromXml(This, xmlNode) \
    ((This)->lpVtbl->InitFromXml(This, xmlNode))

#define IGradient_OnInitFinished(This, xmlNode) \
    ((This)->lpVtbl->OnInitFinished(This, xmlNode))

#define IGradient_ISetAttribute(This, strAttribName, strValue, bLoading) \
    ((This)->lpVtbl->ISetAttribute(This, strAttribName, strValue, bLoading))

#define IGradient_SetAttributeA(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttributeA(This, pszAttr, pszValue, bLoading))

#define IGradient_SetAttribute(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttribute(This, pszAttr, pszValue, bLoading))

#define IGradient_GetAttribute(This, strAttr, pValue) \
    ((This)->lpVtbl->GetAttribute(This, strAttr, pValue))

#define IGradient_AfterAttribute(This, pszAttr, pszValue, bLoading, hr) \
    ((This)->lpVtbl->AfterAttribute(This, pszAttr, pszValue, bLoading, hr))

#define IGradient_SetAttrHandler(This, attrHandler) \
    ((This)->lpVtbl->SetAttrHandler(This, attrHandler))

/** IGradient specific interface macros */
#define IGradient_GetGradientData(This) \
    ((This)->lpVtbl->GetGradientData(This))

#define IGradient_GetGradientLength(This) \
    ((This)->lpVtbl->GetGradientLength(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IGradient ===== */
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IGradient_IsClass(soui_IGradient *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IGradient_GetClassNameList(soui_IGradient *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IGradient_GetObjectClass(soui_IGradient *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IGradient_GetObjectType(soui_IGradient *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IGradient_GetID(soui_IGradient *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IGradient_SetID(soui_IGradient *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IGradient_GetName(soui_IGradient *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IGradient_GetNameA(soui_IGradient *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IGradient_SetName(soui_IGradient *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IGradient_InitFromXml(soui_IGradient *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IGradient_OnInitFinished(soui_IGradient *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IGradient_ISetAttribute(soui_IGradient *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IGradient_SetAttributeA(soui_IGradient *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IGradient_SetAttribute(soui_IGradient *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IGradient_GetAttribute(soui_IGradient *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IGradient_AfterAttribute(soui_IGradient *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_IGradient_SetAttrHandler(soui_IGradient *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IGradient_AddRef(soui_IGradient *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IGradient_Release(soui_IGradient *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IGradient_OnFinalRelease(soui_IGradient *self);
SOUI_CAPI const void * SOUI_CAPI_CALL soui_IGradient_GetGradientData(soui_IGradient *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IGradient_GetGradientLength(soui_IGradient *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SGRADIENT_CAPI_H__ */
