#ifndef __SSKINOBJ_CAPI_H__
#define __SSKINOBJ_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SSkinobj-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SSkinobj Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ISkinObj C API Macros (IObject base interface methods) */
#define ISkinObj_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ISkinObj_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ISkinObj_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ISkinObj_IsClass(This, lpszName) \
    ((This)->lpVtbl->IsClass(This, lpszName))

#define ISkinObj_GetClassNameList(This, ppClassNameList, nMaxCount) \
    ((This)->lpVtbl->GetClassNameList(This, ppClassNameList, nMaxCount))

#define ISkinObj_GetObjectClass(This) \
    ((This)->lpVtbl->GetObjectClass(This))

#define ISkinObj_GetObjectType(This) \
    ((This)->lpVtbl->GetObjectType(This))

#define ISkinObj_GetID(This) \
    ((This)->lpVtbl->GetID(This))

#define ISkinObj_SetID(This, nID) \
    ((This)->lpVtbl->SetID(This, nID))

#define ISkinObj_GetName(This) \
    ((This)->lpVtbl->GetName(This))

#define ISkinObj_GetNameA(This) \
    ((This)->lpVtbl->GetNameA(This))

#define ISkinObj_SetName(This, pszName) \
    ((This)->lpVtbl->SetName(This, pszName))

#define ISkinObj_InitFromXml(This, xmlNode) \
    ((This)->lpVtbl->InitFromXml(This, xmlNode))

#define ISkinObj_OnInitFinished(This, xmlNode) \
    ((This)->lpVtbl->OnInitFinished(This, xmlNode))

#define ISkinObj_ISetAttribute(This, strAttribName, strValue, bLoading) \
    ((This)->lpVtbl->ISetAttribute(This, strAttribName, strValue, bLoading))

#define ISkinObj_SetAttributeA(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttributeA(This, pszAttr, pszValue, bLoading))

#define ISkinObj_SetAttribute(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttribute(This, pszAttr, pszValue, bLoading))

#define ISkinObj_GetAttribute(This, strAttr, pValue) \
    ((This)->lpVtbl->GetAttribute(This, strAttr, pValue))

#define ISkinObj_AfterAttribute(This, pszAttr, pszValue, bLoading, hr) \
    ((This)->lpVtbl->AfterAttribute(This, pszAttr, pszValue, bLoading, hr))

#define ISkinObj_SetAttrHandler(This, attrHandler) \
    ((This)->lpVtbl->SetAttrHandler(This, attrHandler))

/** ISkinObj C API Macros (ISkinObj specific methods) */
#define ISkinObj_DrawByState2(This, pRT, rcDraw, dwState, byAlpha) \
    ((This)->lpVtbl->DrawByState2(This, pRT, rcDraw, dwState, byAlpha))

#define ISkinObj_DrawByState(This, pRT, rcDraw, dwState) \
    ((This)->lpVtbl->DrawByState(This, pRT, rcDraw, dwState))

#define ISkinObj_DrawByIndex2(This, pRT, rcDraw, iState, byAlpha) \
    ((This)->lpVtbl->DrawByIndex2(This, pRT, rcDraw, iState, byAlpha))

#define ISkinObj_DrawByIndex(This, pRT, rcDraw, iState) \
    ((This)->lpVtbl->DrawByIndex(This, pRT, rcDraw, iState))

#define ISkinObj_GetSkinSize(This) \
    ((This)->lpVtbl->GetSkinSize(This))

#define ISkinObj_GetStates(This) \
    ((This)->lpVtbl->GetStates(This))

#define ISkinObj_GetAlpha(This) \
    ((This)->lpVtbl->GetAlpha(This))

#define ISkinObj_SetAlpha(This, byAlpha) \
    ((This)->lpVtbl->SetAlpha(This, byAlpha))

#define ISkinObj_OnColorize(This, cr) \
    ((This)->lpVtbl->OnColorize(This, cr))

#define ISkinObj_GetScale(This) \
    ((This)->lpVtbl->GetScale(This))

#define ISkinObj_SetScale(This, scale) \
    ((This)->lpVtbl->SetScale(This, scale))

#define ISkinObj_Scale(This, nScale) \
    ((This)->lpVtbl->Scale(This, nScale))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ISkinObj ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinObj_AddRef(soui_ISkinObj *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinObj_Release(soui_ISkinObj *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_OnFinalRelease(soui_ISkinObj *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISkinObj_IsClass(soui_ISkinObj *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinObj_GetClassNameList(soui_ISkinObj *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ISkinObj_GetObjectClass(soui_ISkinObj *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinObj_GetObjectType(soui_ISkinObj *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinObj_GetID(soui_ISkinObj *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_SetID(soui_ISkinObj *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ISkinObj_GetName(soui_ISkinObj *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ISkinObj_GetNameA(soui_ISkinObj *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_SetName(soui_ISkinObj *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISkinObj_InitFromXml(soui_ISkinObj *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_OnInitFinished(soui_ISkinObj *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ISkinObj_ISetAttribute(soui_ISkinObj *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ISkinObj_SetAttributeA(soui_ISkinObj *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ISkinObj_SetAttribute(soui_ISkinObj *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISkinObj_GetAttribute(soui_ISkinObj *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ISkinObj_AfterAttribute(soui_ISkinObj *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_SetAttrHandler(soui_ISkinObj *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_DrawByState2(soui_ISkinObj *self, soui_IRenderTarget * pRT, const soui_rect * rcDraw, soui_uint32 dwState, soui_uint8 byAlpha);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_DrawByState(soui_ISkinObj *self, soui_IRenderTarget * pRT, const soui_rect * rcDraw, soui_uint32 dwState);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_DrawByIndex2(soui_ISkinObj *self, soui_IRenderTarget * pRT, const soui_rect * rcDraw, soui_int32 iState, soui_uint8 byAlpha);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_DrawByIndex(soui_ISkinObj *self, soui_IRenderTarget * pRT, const soui_rect * rcDraw, soui_int32 iState);
SOUI_CAPI soui_size SOUI_CAPI_CALL soui_ISkinObj_GetSkinSize(soui_ISkinObj *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinObj_GetStates(soui_ISkinObj *self);
SOUI_CAPI soui_uint8 SOUI_CAPI_CALL soui_ISkinObj_GetAlpha(soui_ISkinObj *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_SetAlpha(soui_ISkinObj *self, soui_uint8 byAlpha);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_OnColorize(soui_ISkinObj *self, soui_uint32 cr);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISkinObj_GetScale(soui_ISkinObj *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISkinObj_SetScale(soui_ISkinObj *self, soui_int32 scale);
SOUI_CAPI soui_ISkinObj * SOUI_CAPI_CALL soui_ISkinObj_Scale(soui_ISkinObj *self, soui_int32 nScale);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SSKINOBJ_CAPI_H__ */
