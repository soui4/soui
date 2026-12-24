#ifndef __SADAPTER_CAPI_H__
#define __SADAPTER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SAdapter-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for Adapter Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ILvDataSetObserver C API Macros */
#define ILvDataSetObserver_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ILvDataSetObserver_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ILvDataSetObserver_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ILvDataSetObserver_onChanged(This) \
    ((This)->lpVtbl->onChanged(This))

#define ILvDataSetObserver_onInvalidated(This) \
    ((This)->lpVtbl->onInvalidated(This))

#define ILvDataSetObserver_OnItemChanged(This, iItem) \
    ((This)->lpVtbl->OnItemChanged(This, iItem))

/** ILvAdapter C API Macros */
#define ILvAdapter_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ILvAdapter_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ILvAdapter_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ILvAdapter_registerDataSetObserver(This, observer) \
    ((This)->lpVtbl->registerDataSetObserver(This, observer))

#define ILvAdapter_unregisterDataSetObserver(This, observer) \
    ((This)->lpVtbl->unregisterDataSetObserver(This, observer))

#define ILvAdapter_getCount(This) \
    ((This)->lpVtbl->getCount(This))

#define ILvAdapter_getView(This, position, pItem, xmlTemplate) \
    ((This)->lpVtbl->getView(This, position, pItem, xmlTemplate))

#define ILvAdapter_getItemViewType(This, position, dwState) \
    ((This)->lpVtbl->getItemViewType(This, position, dwState))

#define ILvAdapter_getViewTypeCount(This) \
    ((This)->lpVtbl->getViewTypeCount(This))

#define ILvAdapter_getViewDesiredSize(This, ret, position, pItem, wid, hei) \
    ((This)->lpVtbl->getViewDesiredSize(This, ret, position, pItem, wid, hei))

#define ILvAdapter_isEmpty(This) \
    ((This)->lpVtbl->isEmpty(This))

#define ILvAdapter_getItemDesc(This, position, pDesc) \
    ((This)->lpVtbl->getItemDesc(This, position, pDesc))

#define ILvAdapter_InitByTemplate(This, xmlTemplate) \
    ((This)->lpVtbl->InitByTemplate(This, xmlTemplate))

#define ILvAdapter_QueryInterface(This, id, ppObj) \
    ((This)->lpVtbl->QueryInterface(This, id, ppObj))

/**
 * IMcAdapter interface macros
 * IMcAdapter inherits from ILvAdapter; use ILvAdapter_ macros for inherited methods.
 */

/** IMcAdapter specific interface macros */
#define IMcAdapter_GetColumnName(This, iCol, pName) \
    ((This)->lpVtbl->GetColumnName(This, iCol, pName))

#define IMcAdapter_IsColumnVisible(This, iCol) \
    ((This)->lpVtbl->IsColumnVisible(This, iCol))

#define IMcAdapter_OnSort(This, iCol, pFmts, nCols) \
    ((This)->lpVtbl->OnSort(This, iCol, pFmts, nCols))

#define IMcAdapter_SetColumnsWidth(This, pColWid, nCols) \
    ((This)->lpVtbl->SetColumnsWidth(This, pColWid, nCols))

/** ITvDataSetObserver C API Macros */
#define ITvDataSetObserver_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ITvDataSetObserver_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ITvDataSetObserver_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ITvDataSetObserver_onBranchChanged(This, hBranch) \
    ((This)->lpVtbl->onBranchChanged(This, hBranch))

#define ITvDataSetObserver_onBranchInvalidated(This, hBranch, bInvalidParents, bInvalidChildren) \
    ((This)->lpVtbl->onBranchInvalidated(This, hBranch, bInvalidParents, bInvalidChildren))

#define ITvDataSetObserver_onBranchExpandedChanged(This, hBranch, bExpandedOld, bExpandedNew) \
    ((This)->lpVtbl->onBranchExpandedChanged(This, hBranch, bExpandedOld, bExpandedNew))

#define ITvDataSetObserver_notifyItemBeforeRemove(This, hItem) \
    ((This)->lpVtbl->notifyItemBeforeRemove(This, hItem))

/** ITvAdapter C API Macros */
#define ITvAdapter_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ITvAdapter_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ITvAdapter_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ITvAdapter_registerDataSetObserver(This, observer) \
    ((This)->lpVtbl->registerDataSetObserver(This, observer))

#define ITvAdapter_unregisterDataSetObserver(This, observer) \
    ((This)->lpVtbl->unregisterDataSetObserver(This, observer))

#define ITvAdapter_GetItemDataByIndex(This, hItem, idx) \
    ((This)->lpVtbl->GetItemDataByIndex(This, hItem, idx))

#define ITvAdapter_SetItemDataByIndex(This, hItem, idx, data) \
    ((This)->lpVtbl->SetItemDataByIndex(This, hItem, idx, data))

#define ITvAdapter_GetParentItem(This, hItem) \
    ((This)->lpVtbl->GetParentItem(This, hItem))

#define ITvAdapter_GetFirstChildItem(This, hItem) \
    ((This)->lpVtbl->GetFirstChildItem(This, hItem))

#define ITvAdapter_GetLastChildItem(This, hItem) \
    ((This)->lpVtbl->GetLastChildItem(This, hItem))

#define ITvAdapter_GetPrevSiblingItem(This, hItem) \
    ((This)->lpVtbl->GetPrevSiblingItem(This, hItem))

#define ITvAdapter_GetNextSiblingItem(This, hItem) \
    ((This)->lpVtbl->GetNextSiblingItem(This, hItem))

#define ITvAdapter_HasChildren(This, hItem) \
    ((This)->lpVtbl->HasChildren(This, hItem))

#define ITvAdapter_IsItemVisible(This, hItem) \
    ((This)->lpVtbl->IsItemVisible(This, hItem))

#define ITvAdapter_GetFirstVisibleItem(This) \
    ((This)->lpVtbl->GetFirstVisibleItem(This))

#define ITvAdapter_GetLastVisibleItem(This) \
    ((This)->lpVtbl->GetLastVisibleItem(This))

#define ITvAdapter_IsDecendentItem(This, hItem, hChild) \
    ((This)->lpVtbl->IsDecendentItem(This, hItem, hChild))

#define ITvAdapter_GetPrevVisibleItem(This, hItem) \
    ((This)->lpVtbl->GetPrevVisibleItem(This, hItem))

#define ITvAdapter_GetNextVisibleItem(This, hItem) \
    ((This)->lpVtbl->GetNextVisibleItem(This, hItem))

#define ITvAdapter_ExpandItem(This, hItem, code) \
    ((This)->lpVtbl->ExpandItem(This, hItem, code))

#define ITvAdapter_IsItemExpanded(This, hItem) \
    ((This)->lpVtbl->IsItemExpanded(This, hItem))

#define ITvAdapter_SetItemExpanded(This, hItem, bExpanded) \
    ((This)->lpVtbl->SetItemExpanded(This, hItem, bExpanded))

#define ITvAdapter_getView(This, hItem, pItem, pXmlTemplate) \
    ((This)->lpVtbl->getView(This, hItem, pItem, pXmlTemplate))

#define ITvAdapter_getViewType(This, hItem) \
    ((This)->lpVtbl->getViewType(This, hItem))

#define ITvAdapter_getViewTypeCount(This) \
    ((This)->lpVtbl->getViewTypeCount(This))

#define ITvAdapter_getViewDesiredSize(This, ret, hItem, pItem, wid, hei) \
    ((This)->lpVtbl->getViewDesiredSize(This, ret, hItem, pItem, wid, hei))

#define ITvAdapter_isViewWidthMatchParent(This) \
    ((This)->lpVtbl->isViewWidthMatchParent(This))

#define ITvAdapter_InitByTemplate(This, pXmlTemplate) \
    ((This)->lpVtbl->InitByTemplate(This, pXmlTemplate))

#define ITvAdapter_QueryInterface(This, id, ppObj) \
    ((This)->lpVtbl->QueryInterface(This, id, ppObj))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ILvAdapter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILvAdapter_AddRef(soui_ILvAdapter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILvAdapter_Release(soui_ILvAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvAdapter_OnFinalRelease(soui_ILvAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvAdapter_registerDataSetObserver(soui_ILvAdapter *self, soui_ILvDataSetObserver * observer);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvAdapter_unregisterDataSetObserver(soui_ILvAdapter *self, soui_ILvDataSetObserver * observer);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILvAdapter_getCount(soui_ILvAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvAdapter_getView(soui_ILvAdapter *self, soui_int32 position, soui_IWindow * pItem, soui_IXmlNode * xmlTemplate);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILvAdapter_getItemViewType(soui_ILvAdapter *self, soui_int32 position, soui_uint32 dwState);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILvAdapter_getViewTypeCount(soui_ILvAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvAdapter_getViewDesiredSize(soui_ILvAdapter *self, soui_size * ret, soui_int32 position, soui_IWindow * pItem, soui_int32 wid, soui_int32 hei);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILvAdapter_isEmpty(soui_ILvAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvAdapter_getItemDesc(soui_ILvAdapter *self, soui_int32 positoin, soui_IStringW * pDesc);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvAdapter_InitByTemplate(soui_ILvAdapter *self, soui_IXmlNode * xmlTemplate);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ILvAdapter_QueryInterface(soui_ILvAdapter *self, const soui_guid * id, soui_IObjRef ** ppObj);

/* ===== ILvDataSetObserver ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILvDataSetObserver_AddRef(soui_ILvDataSetObserver *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILvDataSetObserver_Release(soui_ILvDataSetObserver *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvDataSetObserver_OnFinalRelease(soui_ILvDataSetObserver *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvDataSetObserver_onChanged(soui_ILvDataSetObserver *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvDataSetObserver_onInvalidated(soui_ILvDataSetObserver *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILvDataSetObserver_OnItemChanged(soui_ILvDataSetObserver *self, soui_int32 iItem);

/* ===== IMcAdapter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcAdapter_AddRef(soui_IMcAdapter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcAdapter_Release(soui_IMcAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcAdapter_OnFinalRelease(soui_IMcAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcAdapter_registerDataSetObserver(soui_IMcAdapter *self, soui_ILvDataSetObserver * observer);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcAdapter_unregisterDataSetObserver(soui_IMcAdapter *self, soui_ILvDataSetObserver * observer);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcAdapter_getCount(soui_IMcAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcAdapter_getView(soui_IMcAdapter *self, soui_int32 position, soui_IWindow * pItem, soui_IXmlNode * xmlTemplate);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcAdapter_getItemViewType(soui_IMcAdapter *self, soui_int32 position, soui_uint32 dwState);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcAdapter_getViewTypeCount(soui_IMcAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcAdapter_getViewDesiredSize(soui_IMcAdapter *self, soui_size * ret, soui_int32 position, soui_IWindow * pItem, soui_int32 wid, soui_int32 hei);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcAdapter_isEmpty(soui_IMcAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcAdapter_getItemDesc(soui_IMcAdapter *self, soui_int32 positoin, soui_IStringW * pDesc);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcAdapter_InitByTemplate(soui_IMcAdapter *self, soui_IXmlNode * xmlTemplate);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IMcAdapter_QueryInterface(soui_IMcAdapter *self, const soui_guid * id, soui_IObjRef ** ppObj);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcAdapter_GetColumnName(soui_IMcAdapter *self, soui_int32 iCol, soui_IStringW * pName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcAdapter_IsColumnVisible(soui_IMcAdapter *self, soui_int32 iCol);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcAdapter_OnSort(soui_IMcAdapter *self, soui_int32 iCol, soui_uint32 * pFmts, soui_int32 nCols);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcAdapter_SetColumnsWidth(soui_IMcAdapter *self, soui_int32 * pColWid, soui_int32 nCols);

/* ===== ITvAdapter ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITvAdapter_AddRef(soui_ITvAdapter *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITvAdapter_Release(soui_ITvAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvAdapter_OnFinalRelease(soui_ITvAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvAdapter_registerDataSetObserver(soui_ITvAdapter *self, soui_ITvDataSetObserver * observer);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvAdapter_unregisterDataSetObserver(soui_ITvAdapter *self, soui_ITvDataSetObserver * observer);
SOUI_CAPI soui_uintptr SOUI_CAPI_CALL soui_ITvAdapter_GetItemDataByIndex(soui_ITvAdapter *self, soui_hstreeitem hItem, soui_DATA_INDEX idx);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvAdapter_SetItemDataByIndex(soui_ITvAdapter *self, soui_hstreeitem hItem, soui_DATA_INDEX idx, soui_uintptr data);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITvAdapter_GetParentItem(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITvAdapter_GetFirstChildItem(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITvAdapter_GetLastChildItem(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITvAdapter_GetPrevSiblingItem(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITvAdapter_GetNextSiblingItem(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITvAdapter_HasChildren(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITvAdapter_IsItemVisible(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITvAdapter_GetFirstVisibleItem(soui_ITvAdapter *self);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITvAdapter_GetLastVisibleItem(soui_ITvAdapter *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITvAdapter_IsDecendentItem(soui_ITvAdapter *self, soui_hstreeitem hItem, soui_hstreeitem hChild);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITvAdapter_GetPrevVisibleItem(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITvAdapter_GetNextVisibleItem(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvAdapter_ExpandItem(soui_ITvAdapter *self, soui_hstreeitem hItem, soui_uint32 code);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITvAdapter_IsItemExpanded(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvAdapter_SetItemExpanded(soui_ITvAdapter *self, soui_hstreeitem hItem, soui_bool bExpanded);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvAdapter_getView(soui_ITvAdapter *self, soui_hstreeitem hItem, soui_IWindow * pItem, soui_IXmlNode * pXmlTemplate);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITvAdapter_getViewType(soui_ITvAdapter *self, soui_hstreeitem hItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITvAdapter_getViewTypeCount(soui_ITvAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvAdapter_getViewDesiredSize(soui_ITvAdapter *self, soui_size * ret, soui_hstreeitem hItem, soui_IWindow * pItem, soui_int32 wid, soui_int32 hei);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITvAdapter_isViewWidthMatchParent(soui_ITvAdapter *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvAdapter_InitByTemplate(soui_ITvAdapter *self, soui_IXmlNode * pXmlTemplate);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_ITvAdapter_QueryInterface(soui_ITvAdapter *self, const soui_guid * id, soui_IObjRef ** ppObj);

/* ===== ITvDataSetObserver ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITvDataSetObserver_AddRef(soui_ITvDataSetObserver *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITvDataSetObserver_Release(soui_ITvDataSetObserver *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvDataSetObserver_OnFinalRelease(soui_ITvDataSetObserver *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvDataSetObserver_onBranchChanged(soui_ITvDataSetObserver *self, soui_hstreeitem hBranch);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvDataSetObserver_onBranchInvalidated(soui_ITvDataSetObserver *self, soui_hstreeitem hBranch, soui_bool bInvalidParents, soui_bool bInvalidChildren);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvDataSetObserver_onBranchExpandedChanged(soui_ITvDataSetObserver *self, soui_hstreeitem hBranch, soui_bool bExpandedOld, soui_bool bExpandedNew);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITvDataSetObserver_notifyItemBeforeRemove(soui_ITvDataSetObserver *self, soui_hstreeitem hItem);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SADAPTER_CAPI_H__ */
