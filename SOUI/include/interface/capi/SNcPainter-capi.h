#ifndef __SNCPAINTER_CAPI_H__
#define __SNCPAINTER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SNcPainter-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SNcPainter Interface
 * These macros provide C-style function call syntax for C++ interface methods
 * INcPainter inherits from IObject.
 */

/** IObject base interface macros */
#define INcPainter_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define INcPainter_Release(This) \
    ((This)->lpVtbl->Release(This))

#define INcPainter_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define INcPainter_IsClass(This, lpszName) \
    ((This)->lpVtbl->IsClass(This, lpszName))

#define INcPainter_GetClassNameList(This, ppClassNameList, nMaxCount) \
    ((This)->lpVtbl->GetClassNameList(This, ppClassNameList, nMaxCount))

#define INcPainter_GetObjectClass(This) \
    ((This)->lpVtbl->GetObjectClass(This))

#define INcPainter_GetObjectType(This) \
    ((This)->lpVtbl->GetObjectType(This))

#define INcPainter_GetID(This) \
    ((This)->lpVtbl->GetID(This))

#define INcPainter_SetID(This, nID) \
    ((This)->lpVtbl->SetID(This, nID))

#define INcPainter_GetName(This) \
    ((This)->lpVtbl->GetName(This))

#define INcPainter_GetNameA(This) \
    ((This)->lpVtbl->GetNameA(This))

#define INcPainter_SetName(This, pszName) \
    ((This)->lpVtbl->SetName(This, pszName))

#define INcPainter_InitFromXml(This, xmlNode) \
    ((This)->lpVtbl->InitFromXml(This, xmlNode))

#define INcPainter_OnInitFinished(This, xmlNode) \
    ((This)->lpVtbl->OnInitFinished(This, xmlNode))

#define INcPainter_ISetAttribute(This, strAttribName, strValue, bLoading) \
    ((This)->lpVtbl->ISetAttribute(This, strAttribName, strValue, bLoading))

#define INcPainter_SetAttributeA(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttributeA(This, pszAttr, pszValue, bLoading))

#define INcPainter_SetAttribute(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttribute(This, pszAttr, pszValue, bLoading))

#define INcPainter_GetAttribute(This, strAttr, pValue) \
    ((This)->lpVtbl->GetAttribute(This, strAttr, pValue))

#define INcPainter_AfterAttribute(This, pszAttr, pszValue, bLoading, hr) \
    ((This)->lpVtbl->AfterAttribute(This, pszAttr, pszValue, bLoading, hr))

#define INcPainter_SetAttrHandler(This, attrHandler) \
    ((This)->lpVtbl->SetAttrHandler(This, attrHandler))

/** INcPainter specific interface macros */
#define INcPainter_GetRoot(This) \
    ((This)->lpVtbl->GetRoot(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== INcPainter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_INcPainter_AddRef(soui_INcPainter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_INcPainter_Release(soui_INcPainter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_INcPainter_OnFinalRelease(soui_INcPainter *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_INcPainter_IsClass(soui_INcPainter *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_INcPainter_GetClassNameList(soui_INcPainter *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_INcPainter_GetObjectClass(soui_INcPainter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_INcPainter_GetObjectType(soui_INcPainter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_INcPainter_GetID(soui_INcPainter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_INcPainter_SetID(soui_INcPainter *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_INcPainter_GetName(soui_INcPainter *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_INcPainter_GetNameA(soui_INcPainter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_INcPainter_SetName(soui_INcPainter *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_INcPainter_InitFromXml(soui_INcPainter *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_INcPainter_OnInitFinished(soui_INcPainter *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_INcPainter_ISetAttribute(soui_INcPainter *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_INcPainter_SetAttributeA(soui_INcPainter *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_INcPainter_SetAttribute(soui_INcPainter *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_INcPainter_GetAttribute(soui_INcPainter *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_INcPainter_AfterAttribute(soui_INcPainter *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_INcPainter_SetAttrHandler(soui_INcPainter *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_INcPainter_GetRoot(soui_INcPainter *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SNCPAINTER_CAPI_H__ */
