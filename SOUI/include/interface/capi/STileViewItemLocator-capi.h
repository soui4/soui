#ifndef __STILEVIEWITEMLOCATOR_CAPI_H__
#define __STILEVIEWITEMLOCATOR_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../STileViewItemLocator-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/** C API Helper Macros for ITileViewItemLocator Interface */

/** IObjRef base interface macros */
#define ITileViewItemLocator_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ITileViewItemLocator_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ITileViewItemLocator_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** ITileViewItemLocator specific interface macros */
#define ITileViewItemLocator_SetAdapter(This, pAdapter) \
    ((This)->lpVtbl->SetAdapter(This, pAdapter))

#define ITileViewItemLocator_OnDataSetChanged(This) \
    ((This)->lpVtbl->OnDataSetChanged(This))

#define ITileViewItemLocator_GetItemHeight(This, iItem) \
    ((This)->lpVtbl->GetItemHeight(This, iItem))

#define ITileViewItemLocator_SetItemHeight(This, iItem, nHeight) \
    ((This)->lpVtbl->SetItemHeight(This, iItem, nHeight))

#define ITileViewItemLocator_GetItemRect(This, iItem) \
    ((This)->lpVtbl->GetItemRect(This, iItem))

#define ITileViewItemLocator_SetTileViewWidth(This, width, bDpiAware) \
    ((This)->lpVtbl->SetTileViewWidth(This, width, bDpiAware))

#define ITileViewItemLocator_GetItemRowAndColIndex(This, iItem, row, col) \
    ((This)->lpVtbl->GetItemRowAndColIndex(This, iItem, row, col))

#define ITileViewItemLocator_IsLastInRow(This, iItem) \
    ((This)->lpVtbl->IsLastInRow(This, iItem))

#define ITileViewItemLocator_GetUpItem(This, iItem) \
    ((This)->lpVtbl->GetUpItem(This, iItem))

#define ITileViewItemLocator_GetDownItem(This, iItem) \
    ((This)->lpVtbl->GetDownItem(This, iItem))

#define ITileViewItemLocator_GetTotalHeight(This) \
    ((This)->lpVtbl->GetTotalHeight(This))

#define ITileViewItemLocator_Item2Position(This, iItem) \
    ((This)->lpVtbl->Item2Position(This, iItem))

#define ITileViewItemLocator_Position2Item(This, position) \
    ((This)->lpVtbl->Position2Item(This, position))

#define ITileViewItemLocator_GetScrollLineSize(This) \
    ((This)->lpVtbl->GetScrollLineSize(This))

#define ITileViewItemLocator_GetMarginSize(This) \
    ((This)->lpVtbl->GetMarginSize(This))

#define ITileViewItemLocator_SetScale(This, scale) \
    ((This)->lpVtbl->SetScale(This, scale))

#define ITileViewItemLocator_GetCountInRow(This) \
    ((This)->lpVtbl->GetCountInRow(This))

#define ITileViewItemLocator_GetItemLineHeight(This) \
    ((This)->lpVtbl->GetItemLineHeight(This))

#define ITileViewItemLocator_GetItemWidth(This) \
    ((This)->lpVtbl->GetItemWidth(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ITileViewItemLocator ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_AddRef(soui_ITileViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_Release(soui_ITileViewItemLocator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileViewItemLocator_OnFinalRelease(soui_ITileViewItemLocator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileViewItemLocator_SetAdapter(soui_ITileViewItemLocator *self, soui_ILvAdapter * pAdapter);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileViewItemLocator_OnDataSetChanged(soui_ITileViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_GetItemHeight(soui_ITileViewItemLocator *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileViewItemLocator_SetItemHeight(soui_ITileViewItemLocator *self, soui_int32 iItem, soui_int32 nHeight);
SOUI_CAPI soui_rect SOUI_CAPI_CALL soui_ITileViewItemLocator_GetItemRect(soui_ITileViewItemLocator *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileViewItemLocator_SetTileViewWidth(soui_ITileViewItemLocator *self, soui_int32 width, soui_bool bDpiAware);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileViewItemLocator_GetItemRowAndColIndex(soui_ITileViewItemLocator *self, soui_int32 iItem, soui_int32 * row, soui_int32 * col);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileViewItemLocator_IsLastInRow(soui_ITileViewItemLocator *self, soui_int32 iItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_GetUpItem(soui_ITileViewItemLocator *self, soui_int32 iItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_GetDownItem(soui_ITileViewItemLocator *self, soui_int32 iItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_GetTotalHeight(soui_ITileViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_Item2Position(soui_ITileViewItemLocator *self, soui_int32 iItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_Position2Item(soui_ITileViewItemLocator *self, soui_int32 position);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_GetScrollLineSize(soui_ITileViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_GetMarginSize(soui_ITileViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_SetScale(soui_ITileViewItemLocator *self, soui_int32 scale);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_GetCountInRow(soui_ITileViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_GetItemLineHeight(soui_ITileViewItemLocator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileViewItemLocator_GetItemWidth(soui_ITileViewItemLocator *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __STILEVIEWITEMLOCATOR_CAPI_H__ */
