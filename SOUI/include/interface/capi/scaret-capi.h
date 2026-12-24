#ifndef __SCARET_CAPI_H__
#define __SCARET_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../scaret-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for ICaret Interface
 * These macros provide C-style function call syntax for C++ interface methods
 * ICaret inherits from IObject.
 */

/** IObjRef base interface macros */
#define ICaret_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ICaret_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ICaret_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IObject base interface macros */
#define ICaret_IsClass(This, lpszName) \
    ((This)->lpVtbl->IsClass(This, lpszName))

#define ICaret_GetClassNameList(This, ppClassNameList, nMaxCount) \
    ((This)->lpVtbl->GetClassNameList(This, ppClassNameList, nMaxCount))

#define ICaret_GetObjectClass(This) \
    ((This)->lpVtbl->GetObjectClass(This))

#define ICaret_GetObjectType(This) \
    ((This)->lpVtbl->GetObjectType(This))

#define ICaret_GetID(This) \
    ((This)->lpVtbl->GetID(This))

#define ICaret_SetID(This, nID) \
    ((This)->lpVtbl->SetID(This, nID))

#define ICaret_GetName(This) \
    ((This)->lpVtbl->GetName(This))

#define ICaret_GetNameA(This) \
    ((This)->lpVtbl->GetNameA(This))

#define ICaret_SetName(This, pszName) \
    ((This)->lpVtbl->SetName(This, pszName))

#define ICaret_InitFromXml(This, xmlNode) \
    ((This)->lpVtbl->InitFromXml(This, xmlNode))

#define ICaret_OnInitFinished(This, xmlNode) \
    ((This)->lpVtbl->OnInitFinished(This, xmlNode))

#define ICaret_ISetAttribute(This, strAttribName, strValue, bLoading) \
    ((This)->lpVtbl->ISetAttribute(This, strAttribName, strValue, bLoading))

#define ICaret_SetAttributeA(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttributeA(This, pszAttr, pszValue, bLoading))

#define ICaret_SetAttribute(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttribute(This, pszAttr, pszValue, bLoading))

#define ICaret_SetAttribute_Default(This, pszAttr, pszValue) \
    ((This)->lpVtbl->SetAttribute(This, pszAttr, pszValue, FALSE))

#define ICaret_SetAttributeA_Default(This, pszAttr, pszValue) \
    ((This)->lpVtbl->SetAttributeA(This, pszAttr, pszValue, FALSE))

#define ICaret_GetAttribute(This, strAttr, pValue) \
    ((This)->lpVtbl->GetAttribute(This, strAttr, pValue))

#define ICaret_AfterAttribute(This, pszAttr, pszValue, bLoading, hr) \
    ((This)->lpVtbl->AfterAttribute(This, pszAttr, pszValue, bLoading, hr))

#define ICaret_SetAttrHandler(This, attrHandler) \
    ((This)->lpVtbl->SetAttrHandler(This, attrHandler))

/** ICaret specific interface macros */
#define ICaret_Init(This, hBmp, nWid, nHei) \
    ((This)->lpVtbl->Init(This, hBmp, nWid, nHei))

#define ICaret_SetPosition(This, x, y) \
    ((This)->lpVtbl->SetPosition(This, x, y))

#define ICaret_SetVisible(This, bVisible, owner) \
    ((This)->lpVtbl->SetVisible(This, bVisible, owner))

#define ICaret_IsVisible(This) \
    ((This)->lpVtbl->IsVisible(This))

#define ICaret_Draw(This, pRT) \
    ((This)->lpVtbl->Draw(This, pRT))

#define ICaret_GetRect(This) \
    ((This)->lpVtbl->GetRect(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ICaret ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ICaret_AddRef(soui_ICaret *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ICaret_Release(soui_ICaret *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICaret_OnFinalRelease(soui_ICaret *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ICaret_IsClass(soui_ICaret *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ICaret_GetClassNameList(soui_ICaret *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ICaret_GetObjectClass(soui_ICaret *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ICaret_GetObjectType(soui_ICaret *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ICaret_GetID(soui_ICaret *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICaret_SetID(soui_ICaret *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ICaret_GetName(soui_ICaret *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ICaret_GetNameA(soui_ICaret *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICaret_SetName(soui_ICaret *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ICaret_InitFromXml(soui_ICaret *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICaret_OnInitFinished(soui_ICaret *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ICaret_ISetAttribute(soui_ICaret *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ICaret_SetAttributeA(soui_ICaret *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ICaret_SetAttribute(soui_ICaret *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ICaret_GetAttribute(soui_ICaret *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ICaret_AfterAttribute(soui_ICaret *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICaret_SetAttrHandler(soui_ICaret *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ICaret_Init(soui_ICaret *self, soui_hbitmap hBmp, soui_int32 nWid, soui_int32 nHei);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICaret_SetPosition(soui_ICaret *self, soui_int32 x, soui_int32 y);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ICaret_SetVisible(soui_ICaret *self, soui_bool bVisible, soui_swnd owner);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ICaret_IsVisible(soui_ICaret *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICaret_Draw(soui_ICaret *self, soui_IRenderTarget * pRT);
SOUI_CAPI soui_rect SOUI_CAPI_CALL soui_ICaret_GetRect(soui_ICaret *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SCARET_CAPI_H__ */
