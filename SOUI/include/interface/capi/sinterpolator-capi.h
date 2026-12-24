#ifndef __SINTERPOLATOR_CAPI_H__
#define __SINTERPOLATOR_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../sinterpolator-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Interpolator constants */
#define INTERPOLATOR_INPUT_MIN      0.0f
#define INTERPOLATOR_INPUT_MAX      1.0f

/**
 * C API Helper Macros for sinterpolator Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IInterpolator C API Macros (IObject base interface) */
#define IInterpolator_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IInterpolator_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IInterpolator_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IInterpolator_IsClass(This, lpszName) \
    ((This)->lpVtbl->IsClass(This, lpszName))

#define IInterpolator_GetClassNameList(This, ppClassNameList, nMaxCount) \
    ((This)->lpVtbl->GetClassNameList(This, ppClassNameList, nMaxCount))

#define IInterpolator_GetObjectClass(This) \
    ((This)->lpVtbl->GetObjectClass(This))

#define IInterpolator_GetObjectType(This) \
    ((This)->lpVtbl->GetObjectType(This))

#define IInterpolator_GetID(This) \
    ((This)->lpVtbl->GetID(This))

#define IInterpolator_SetID(This, nID) \
    ((This)->lpVtbl->SetID(This, nID))

#define IInterpolator_GetName(This) \
    ((This)->lpVtbl->GetName(This))

#define IInterpolator_GetNameA(This) \
    ((This)->lpVtbl->GetNameA(This))

#define IInterpolator_SetName(This, pszName) \
    ((This)->lpVtbl->SetName(This, pszName))

#define IInterpolator_InitFromXml(This, xmlNode) \
    ((This)->lpVtbl->InitFromXml(This, xmlNode))

#define IInterpolator_OnInitFinished(This, xmlNode) \
    ((This)->lpVtbl->OnInitFinished(This, xmlNode))

#define IInterpolator_ISetAttribute(This, strAttribName, strValue, bLoading) \
    ((This)->lpVtbl->ISetAttribute(This, strAttribName, strValue, bLoading))

#define IInterpolator_SetAttributeA(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttributeA(This, pszAttr, pszValue, bLoading))

#define IInterpolator_SetAttribute(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttribute(This, pszAttr, pszValue, bLoading))

#define IInterpolator_GetAttribute(This, strAttr, pValue) \
    ((This)->lpVtbl->GetAttribute(This, strAttr, pValue))

#define IInterpolator_AfterAttribute(This, pszAttr, pszValue, bLoading, hr) \
    ((This)->lpVtbl->AfterAttribute(This, pszAttr, pszValue, bLoading, hr))

#define IInterpolator_SetAttrHandler(This, attrHandler) \
    ((This)->lpVtbl->SetAttrHandler(This, attrHandler))

/** IInterpolator specific interface macros */
#define IInterpolator_getInterpolation(This, input) \
    ((This)->lpVtbl->getInterpolation(This, input))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IInterpolator ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IInterpolator_AddRef(soui_IInterpolator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IInterpolator_Release(soui_IInterpolator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IInterpolator_OnFinalRelease(soui_IInterpolator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IInterpolator_IsClass(soui_IInterpolator *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IInterpolator_GetClassNameList(soui_IInterpolator *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IInterpolator_GetObjectClass(soui_IInterpolator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IInterpolator_GetObjectType(soui_IInterpolator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IInterpolator_GetID(soui_IInterpolator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IInterpolator_SetID(soui_IInterpolator *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IInterpolator_GetName(soui_IInterpolator *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IInterpolator_GetNameA(soui_IInterpolator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IInterpolator_SetName(soui_IInterpolator *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IInterpolator_InitFromXml(soui_IInterpolator *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IInterpolator_OnInitFinished(soui_IInterpolator *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IInterpolator_ISetAttribute(soui_IInterpolator *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IInterpolator_SetAttributeA(soui_IInterpolator *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IInterpolator_SetAttribute(soui_IInterpolator *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IInterpolator_GetAttribute(soui_IInterpolator *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IInterpolator_AfterAttribute(soui_IInterpolator *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_IInterpolator_SetAttrHandler(soui_IInterpolator *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI float SOUI_CAPI_CALL soui_IInterpolator_getInterpolation(soui_IInterpolator *self, float input);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SINTERPOLATOR_CAPI_H__ */
