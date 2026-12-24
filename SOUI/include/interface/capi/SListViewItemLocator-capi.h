#ifndef __SLISTVIEWITEMLOCATOR_CAPI_H__
#define __SLISTVIEWITEMLOCATOR_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SListViewItemLocator-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/** C API Helper Macros for IListViewItemLocator Interface */

/** IObjRef base interface macros */
#define IListViewItemLocator_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IListViewItemLocator_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IListViewItemLocator_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IListViewItemLocator specific interface macros */
#define IListViewItemLocator_SetAdapter(This, pAdapter) \
    ((This)->lpVtbl->SetAdapter(This, pAdapter))

#define IListViewItemLocator_OnDataSetChanged(This) \
    ((This)->lpVtbl->OnDataSetChanged(This))

#define IListViewItemLocator_IsFixHeight(This) \
    ((This)->lpVtbl->IsFixHeight(This))

#define IListViewItemLocator_GetItemHeight(This, iItem) \
    ((This)->lpVtbl->GetItemHeight(This, iItem))

#define IListViewItemLocator_SetItemHeight(This, iItem, nHeight) \
    ((This)->lpVtbl->SetItemHeight(This, iItem, nHeight))

#define IListViewItemLocator_GetTotalHeight(This) \
    ((This)->lpVtbl->GetTotalHeight(This))

#define IListViewItemLocator_Item2Position(This, iItem) \
    ((This)->lpVtbl->Item2Position(This, iItem))

#define IListViewItemLocator_Position2Item(This, position) \
    ((This)->lpVtbl->Position2Item(This, position))

#define IListViewItemLocator_GetScrollLineSize(This) \
    ((This)->lpVtbl->GetScrollLineSize(This))

#define IListViewItemLocator_GetDividerSize(This) \
    ((This)->lpVtbl->GetDividerSize(This))

#define IListViewItemLocator_SetScale(This, nScale) \
    ((This)->lpVtbl->SetScale(This, nScale))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IListViewItemLocator ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListViewItemLocator_AddRef(soui_IListViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListViewItemLocator_Release(soui_IListViewItemLocator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListViewItemLocator_OnFinalRelease(soui_IListViewItemLocator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListViewItemLocator_SetAdapter(soui_IListViewItemLocator *self, soui_ILvAdapter * pAdapter);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListViewItemLocator_OnDataSetChanged(soui_IListViewItemLocator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListViewItemLocator_IsFixHeight(soui_IListViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListViewItemLocator_GetItemHeight(soui_IListViewItemLocator *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListViewItemLocator_SetItemHeight(soui_IListViewItemLocator *self, soui_int32 iItem, soui_int32 nHeight);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListViewItemLocator_GetTotalHeight(soui_IListViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListViewItemLocator_Item2Position(soui_IListViewItemLocator *self, soui_int32 iItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListViewItemLocator_Position2Item(soui_IListViewItemLocator *self, soui_int32 position);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListViewItemLocator_GetScrollLineSize(soui_IListViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListViewItemLocator_GetDividerSize(soui_IListViewItemLocator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListViewItemLocator_SetScale(soui_IListViewItemLocator *self, soui_int32 nScale);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SLISTVIEWITEMLOCATOR_CAPI_H__ */
