#ifndef __SEVTARGS_CAPI_H__
#define __SEVTARGS_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SEvtArgs-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SEvtArgs Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IEvtArgs C API Macros */
#define IEvtArgs_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IEvtArgs_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IEvtArgs_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IEvtArgs_IsClass(This, lpszName) \
    ((This)->lpVtbl->IsClass(This, lpszName))

#define IEvtArgs_GetClassNameList(This, ppClassNameList, nMaxCount) \
    ((This)->lpVtbl->GetClassNameList(This, ppClassNameList, nMaxCount))

#define IEvtArgs_GetObjectClass(This) \
    ((This)->lpVtbl->GetObjectClass(This))

#define IEvtArgs_GetObjectType(This) \
    ((This)->lpVtbl->GetObjectType(This))

#define IEvtArgs_GetID(This) \
    ((This)->lpVtbl->GetID(This))

#define IEvtArgs_SetID(This, nID) \
    ((This)->lpVtbl->SetID(This, nID))

#define IEvtArgs_GetName(This) \
    ((This)->lpVtbl->GetName(This))

#define IEvtArgs_GetNameA(This) \
    ((This)->lpVtbl->GetNameA(This))

#define IEvtArgs_SetName(This, pszName) \
    ((This)->lpVtbl->SetName(This, pszName))

#define IEvtArgs_InitFromXml(This, xmlNode) \
    ((This)->lpVtbl->InitFromXml(This, xmlNode))

#define IEvtArgs_OnInitFinished(This, xmlNode) \
    ((This)->lpVtbl->OnInitFinished(This, xmlNode))

#define IEvtArgs_ISetAttribute(This, strAttribName, strValue, bLoading) \
    ((This)->lpVtbl->ISetAttribute(This, strAttribName, strValue, bLoading))

#define IEvtArgs_SetAttributeA(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttributeA(This, pszAttr, pszValue, bLoading))

#define IEvtArgs_SetAttribute(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttribute(This, pszAttr, pszValue, bLoading))

#define IEvtArgs_GetAttribute(This, strAttr, pValue) \
    ((This)->lpVtbl->GetAttribute(This, strAttr, pValue))

#define IEvtArgs_AfterAttribute(This, pszAttr, pszValue, bLoading, hr) \
    ((This)->lpVtbl->AfterAttribute(This, pszAttr, pszValue, bLoading, hr))

#define IEvtArgs_SetAttrHandler(This, attrHandler) \
    ((This)->lpVtbl->SetAttrHandler(This, attrHandler))

#define IEvtArgs_Sender(This) \
    ((This)->lpVtbl->Sender(This))

#define IEvtArgs_IdFrom(This) \
    ((This)->lpVtbl->IdFrom(This))

#define IEvtArgs_SetIdFrom(This, id) \
    ((This)->lpVtbl->SetIdFrom(This, id))

#define IEvtArgs_NameFrom(This) \
    ((This)->lpVtbl->NameFrom(This))

#define IEvtArgs_SetNameFrom(This, name) \
    ((This)->lpVtbl->SetNameFrom(This, name))

#define IEvtArgs_IsBubbleUp(This) \
    ((This)->lpVtbl->IsBubbleUp(This))

#define IEvtArgs_SetBubbleUp(This, bBubbleUp) \
    ((This)->lpVtbl->SetBubbleUp(This, bBubbleUp))

#define IEvtArgs_HandleCount(This) \
    ((This)->lpVtbl->HandleCount(This))

#define IEvtArgs_IncreaseHandleCount(This) \
    ((This)->lpVtbl->IncreaseHandleCount(This))

#define IEvtArgs_Data(This) \
    ((This)->lpVtbl->Data(This))

/** IEvtSlot C API Macros */
#define IEvtSlot_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IEvtSlot_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IEvtSlot_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IEvtSlot_Run(This, pArg) \
    ((This)->lpVtbl->Run(This, pArg))

#define IEvtSlot_Clone(This) \
    ((This)->lpVtbl->Clone(This))

#define IEvtSlot_Equal(This, sour) \
    ((This)->lpVtbl->Equal(This, sour))

#define IEvtSlot_GetSlotType(This) \
    ((This)->lpVtbl->GetSlotType(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IEvtArgs ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEvtArgs_AddRef(soui_IEvtArgs *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEvtArgs_Release(soui_IEvtArgs *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtArgs_OnFinalRelease(soui_IEvtArgs *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IEvtArgs_IsClass(soui_IEvtArgs *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEvtArgs_GetClassNameList(soui_IEvtArgs *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IEvtArgs_GetObjectClass(soui_IEvtArgs *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEvtArgs_GetObjectType(soui_IEvtArgs *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEvtArgs_GetID(soui_IEvtArgs *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtArgs_SetID(soui_IEvtArgs *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IEvtArgs_GetName(soui_IEvtArgs *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IEvtArgs_GetNameA(soui_IEvtArgs *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtArgs_SetName(soui_IEvtArgs *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IEvtArgs_InitFromXml(soui_IEvtArgs *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtArgs_OnInitFinished(soui_IEvtArgs *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IEvtArgs_ISetAttribute(soui_IEvtArgs *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IEvtArgs_SetAttributeA(soui_IEvtArgs *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IEvtArgs_SetAttribute(soui_IEvtArgs *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IEvtArgs_GetAttribute(soui_IEvtArgs *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IEvtArgs_AfterAttribute(soui_IEvtArgs *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtArgs_SetAttrHandler(soui_IEvtArgs *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI soui_IObject * SOUI_CAPI_CALL soui_IEvtArgs_Sender(soui_IEvtArgs *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEvtArgs_IdFrom(soui_IEvtArgs *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtArgs_SetIdFrom(soui_IEvtArgs *self, soui_int32 id);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IEvtArgs_NameFrom(soui_IEvtArgs *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtArgs_SetNameFrom(soui_IEvtArgs *self, const char * name);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IEvtArgs_IsBubbleUp(soui_IEvtArgs *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtArgs_SetBubbleUp(soui_IEvtArgs *self, soui_bool bBubbleUp);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IEvtArgs_HandleCount(soui_IEvtArgs *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtArgs_IncreaseHandleCount(soui_IEvtArgs *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IEvtArgs_Data(soui_IEvtArgs *self);

/* ===== IEvtSlot ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEvtSlot_AddRef(soui_IEvtSlot *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEvtSlot_Release(soui_IEvtSlot *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEvtSlot_OnFinalRelease(soui_IEvtSlot *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IEvtSlot_Run(soui_IEvtSlot *self, soui_IEvtArgs * pArg);
SOUI_CAPI soui_IEvtSlot * SOUI_CAPI_CALL soui_IEvtSlot_Clone(soui_IEvtSlot *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IEvtSlot_Equal(soui_IEvtSlot *self, const soui_IEvtSlot * sour);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IEvtSlot_GetSlotType(soui_IEvtSlot *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SEVTARGS_CAPI_H__ */
