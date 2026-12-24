#ifndef __SCTRL_CAPI_H__
#define __SCTRL_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SCtrls-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SCtrl Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 *
 * Interfaces covered:
 *   ICtrl      (inherits IObjRef)
 *   IOsrPanel  (inherits ICtrl)
 *   IItemPanel (inherits IOsrPanel)
 */

/** ICtrl C API Macros */
#define ICtrl_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ICtrl_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ICtrl_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ICtrl_ToIWindow(This) \
    ((This)->lpVtbl->ToIWindow(This))

/** IOsrPanel C API Macros */
#define IOsrPanel_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IOsrPanel_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IOsrPanel_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IOsrPanel_ToIWindow(This) \
    ((This)->lpVtbl->ToIWindow(This))

#define IOsrPanel_SetItemIndex(This, index) \
    ((This)->lpVtbl->SetItemIndex(This, index))

#define IOsrPanel_GetItemIndex(This) \
    ((This)->lpVtbl->GetItemIndex(This))

#define IOsrPanel_SetItemData(This, dwData) \
    ((This)->lpVtbl->SetItemData(This, dwData))

#define IOsrPanel_GetItemData(This) \
    ((This)->lpVtbl->GetItemData(This))

#define IOsrPanel_PtToHost(This, pt) \
    ((This)->lpVtbl->PtToHost(This, pt))

/** IItemPanel C API Macros */
#define IItemPanel_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IItemPanel_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IItemPanel_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IItemPanel_ToIWindow(This) \
    ((This)->lpVtbl->ToIWindow(This))

#define IItemPanel_SetItemIndex(This, index) \
    ((This)->lpVtbl->SetItemIndex(This, index))

#define IItemPanel_GetItemIndex(This) \
    ((This)->lpVtbl->GetItemIndex(This))

#define IItemPanel_SetItemData(This, dwData) \
    ((This)->lpVtbl->SetItemData(This, dwData))

#define IItemPanel_GetItemData(This) \
    ((This)->lpVtbl->GetItemData(This))

#define IItemPanel_PtToHost(This, pt) \
    ((This)->lpVtbl->PtToHost(This, pt))

#define IItemPanel_SetSkin(This, pSkin) \
    ((This)->lpVtbl->SetSkin(This, pSkin))

#define IItemPanel_SetColor(This, crBk, crSelBk) \
    ((This)->lpVtbl->SetColor(This, crBk, crSelBk))

#define IItemPanel_IsSelected(This) \
    ((This)->lpVtbl->IsSelected(This))

#define IItemPanel_SetSelected(This, bSelected, bUpdate) \
    ((This)->lpVtbl->SetSelected(This, bSelected, bUpdate))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IAnimateImgWnd ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimateImgWnd_AddRef(soui_IAnimateImgWnd *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimateImgWnd_Release(soui_IAnimateImgWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimateImgWnd_OnFinalRelease(soui_IAnimateImgWnd *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IAnimateImgWnd_ToIWindow(soui_IAnimateImgWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimateImgWnd_Start(soui_IAnimateImgWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimateImgWnd_Stop(soui_IAnimateImgWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAnimateImgWnd_IsPlaying(soui_IAnimateImgWnd *self);

/* ===== IComboBase ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBase_AddRef(soui_IComboBase *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBase_Release(soui_IComboBase *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboBase_OnFinalRelease(soui_IComboBase *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IComboBase_ToIWindow(soui_IComboBase *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBase_GetCurSel(soui_IComboBase *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBase_GetCount(soui_IComboBase *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBase_SetCurSel(soui_IComboBase *self, soui_int32 iSel);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBase_GetItemText(soui_IComboBase *self, soui_int32 iItem, soui_bool bRawText, soui_IStringT * str);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBase_GetItemTextA(soui_IComboBase *self, soui_int32 iItem, soui_bool bRawText, soui_IStringA * str);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBase_FindString(soui_IComboBase *self, const char * pszFind, soui_int32 nAfter, soui_bool bPartMatch);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBase_FindStringA(soui_IComboBase *self, const char * pszFind, soui_int32 nAfter, soui_bool bPartMatch);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboBase_DropDown(soui_IComboBase *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboBase_CloseUp(soui_IComboBase *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBase_IsDropdown(soui_IComboBase *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboBase_SetDropdown(soui_IComboBase *self, soui_bool bDropdown);

/* ===== IComboBox ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBox_AddRef(soui_IComboBox *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBox_Release(soui_IComboBox *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboBox_OnFinalRelease(soui_IComboBox *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IComboBox_ToIWindow(soui_IComboBox *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBox_GetCurSel(soui_IComboBox *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBox_GetCount(soui_IComboBox *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBox_SetCurSel(soui_IComboBox *self, soui_int32 iSel);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBox_GetItemText(soui_IComboBox *self, soui_int32 iItem, soui_bool bRawText, soui_IStringT * str);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBox_GetItemTextA(soui_IComboBox *self, soui_int32 iItem, soui_bool bRawText, soui_IStringA * str);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBox_FindString(soui_IComboBox *self, const char * pszFind, soui_int32 nAfter, soui_bool bPartMatch);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBox_FindStringA(soui_IComboBox *self, const char * pszFind, soui_int32 nAfter, soui_bool bPartMatch);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboBox_DropDown(soui_IComboBox *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboBox_CloseUp(soui_IComboBox *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBox_IsDropdown(soui_IComboBox *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboBox_SetDropdown(soui_IComboBox *self, soui_bool bDropdown);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IComboBox_GetItemData(soui_IComboBox *self, soui_uint32 iItem);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBox_SetItemData(soui_IComboBox *self, soui_uint32 iItem, soui_intptr lParam);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBox_InsertItem(soui_IComboBox *self, soui_int32 iPos, const char * pszText, soui_int32 iIcon, soui_intptr lParam);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboBox_InsertItemA(soui_IComboBox *self, soui_int32 iPos, const char * pszText, soui_int32 iIcon, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboBox_DeleteString(soui_IComboBox *self, soui_int32 iPos);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboBox_ResetContent(soui_IComboBox *self);
SOUI_CAPI soui_IListBox * SOUI_CAPI_CALL soui_IComboBox_GetIListBox(soui_IComboBox *self);

/* ===== IComboView ===== */
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboView_GetItemTextA(soui_IComboView *self, soui_int32 iItem, soui_bool bRawText, soui_IStringA * str);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboView_FindStringA(soui_IComboView *self, const char * pszFind, soui_int32 nAfter, soui_bool bPartMatch);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboView_AddRef(soui_IComboView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboView_Release(soui_IComboView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboView_OnFinalRelease(soui_IComboView *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IComboView_ToIWindow(soui_IComboView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboView_GetCurSel(soui_IComboView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboView_GetCount(soui_IComboView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboView_SetCurSel(soui_IComboView *self, soui_int32 iSel);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboView_GetItemText(soui_IComboView *self, soui_int32 iItem, soui_bool bRawText, soui_IStringT * str);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IComboView_FindString(soui_IComboView *self, const char * pszFind, soui_int32 nAfter, soui_bool bPartMatch);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboView_DropDown(soui_IComboView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboView_CloseUp(soui_IComboView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IComboView_IsDropdown(soui_IComboView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IComboView_SetDropdown(soui_IComboView *self, soui_bool bDropdown);
SOUI_CAPI soui_IListView * SOUI_CAPI_CALL soui_IComboView_GetIListView(soui_IComboView *self);

/* ===== ICtrl ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ICtrl_AddRef(soui_ICtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ICtrl_Release(soui_ICtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ICtrl_OnFinalRelease(soui_ICtrl *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ICtrl_ToIWindow(soui_ICtrl *self);

/* ===== IDateTimePicker ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IDateTimePicker_AddRef(soui_IDateTimePicker *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IDateTimePicker_Release(soui_IDateTimePicker *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDateTimePicker_OnFinalRelease(soui_IDateTimePicker *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IDateTimePicker_ToIWindow(soui_IDateTimePicker *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDateTimePicker_SetTime(soui_IDateTimePicker *self, soui_uint16 wYear, soui_uint16 wMonth, soui_uint16 wDay, soui_uint16 wHour, soui_uint16 wMinute, soui_uint16 wSecond);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDateTimePicker_GetTime(soui_IDateTimePicker *self, soui_uint16 * wYear, soui_uint16 * wMonth, soui_uint16 * wDay, soui_uint16 * wHour, soui_uint16 * wMinute, soui_uint16 * wSecond);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDateTimePicker_CloseUp(soui_IDateTimePicker *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDateTimePicker_DropDown(soui_IDateTimePicker *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IDateTimePicker_Clear(soui_IDateTimePicker *self);

/* ===== IEdit ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEdit_AddRef(soui_IEdit *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IEdit_Release(soui_IEdit *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEdit_OnFinalRelease(soui_IEdit *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IEdit_ToIWindow(soui_IEdit *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IEdit_GetCueText(soui_IEdit *self, soui_IStringT * pStr);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IEdit_GetCueColor(soui_IEdit *self);

/* ===== IHeaderCtrl ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHeaderCtrl_AddRef(soui_IHeaderCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHeaderCtrl_Release(soui_IHeaderCtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHeaderCtrl_OnFinalRelease(soui_IHeaderCtrl *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHeaderCtrl_ToIWindow(soui_IHeaderCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHeaderCtrl_InsertItem(soui_IHeaderCtrl *self, soui_int32 iItem, const char * pszText, soui_int32 nWidth, soui_uint32 fmt, soui_intptr lParam, soui_bool bDpiAware, float fWeight);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHeaderCtrl_InsertItemA(soui_IHeaderCtrl *self, soui_int32 iItem, const char * pszText, soui_int32 nWidth, soui_uint32 fmt, soui_intptr lParam, soui_bool bDpiAware, float fWeight);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHeaderCtrl_GetItem(soui_IHeaderCtrl *self, soui_int32 iItem, void * pItem);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHeaderCtrl_SetItem(soui_IHeaderCtrl *self, soui_int32 iItem, const void * pItem);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IHeaderCtrl_GetItemCount(soui_IHeaderCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHeaderCtrl_GetTotalWidth(soui_IHeaderCtrl *self, soui_bool bMinWid);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHeaderCtrl_IsAutoResize(soui_IHeaderCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHeaderCtrl_GetItemWidth(soui_IHeaderCtrl *self, soui_int32 iItem);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHeaderCtrl_DeleteItem(soui_IHeaderCtrl *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHeaderCtrl_DeleteAllItems(soui_IHeaderCtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHeaderCtrl_SetItemSort(soui_IHeaderCtrl *self, soui_int32 iItem, soui_uint32 sortFlag);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHeaderCtrl_SetItemVisible(soui_IHeaderCtrl *self, soui_int32 iItem, soui_bool visible);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHeaderCtrl_IsItemVisible(soui_IHeaderCtrl *self, soui_int32 iItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHeaderCtrl_GetOriItemIndex(soui_IHeaderCtrl *self, soui_int32 iOrder);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHeaderCtrl_GetItemRect(soui_IHeaderCtrl *self, soui_int32 iItem, soui_rect * prc);

/* ===== IHotKeyCtrl ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHotKeyCtrl_AddRef(soui_IHotKeyCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHotKeyCtrl_Release(soui_IHotKeyCtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHotKeyCtrl_OnFinalRelease(soui_IHotKeyCtrl *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IHotKeyCtrl_ToIWindow(soui_IHotKeyCtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHotKeyCtrl_SetRule(soui_IHotKeyCtrl *self, soui_uint16 wInvalidComp, soui_uint16 wModifier);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHotKeyCtrl_SetHotKey(soui_IHotKeyCtrl *self, soui_uint16 wKey, soui_uint16 wModifiers);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHotKeyCtrl_GetHotKey(soui_IHotKeyCtrl *self, soui_uint16 * wKey, soui_uint16 * wModifers);

/* ===== IIconWnd ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IIconWnd_AddRef(soui_IIconWnd *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IIconWnd_Release(soui_IIconWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IIconWnd_OnFinalRelease(soui_IIconWnd *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IIconWnd_ToIWindow(soui_IIconWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IIconWnd_SetIcon(soui_IIconWnd *self, soui_hicon hIcon);

/* ===== IImageWnd ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImageWnd_AddRef(soui_IImageWnd *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImageWnd_Release(soui_IImageWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IImageWnd_OnFinalRelease(soui_IImageWnd *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IImageWnd_ToIWindow(soui_IImageWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IImageWnd_SetSkin(soui_IImageWnd *self, soui_ISkinObj * pSkin, soui_int32 iFrame, soui_bool bAutoFree);
SOUI_CAPI soui_ISkinObj * SOUI_CAPI_CALL soui_IImageWnd_GetSkin(soui_IImageWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IImageWnd_SetImage(soui_IImageWnd *self, soui_IBitmapS * pBitmap, soui_FilterLevel fl);
SOUI_CAPI soui_IBitmapS * SOUI_CAPI_CALL soui_IImageWnd_GetImage(soui_IImageWnd *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IImageWnd_SetIcon(soui_IImageWnd *self, soui_int32 iIcon);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImageWnd_GetIcon(soui_IImageWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IImageWnd_SetSvg(soui_IImageWnd *self, soui_ISvgObj * pSvg);
SOUI_CAPI soui_ISvgObj * SOUI_CAPI_CALL soui_IImageWnd_GetSvg(soui_IImageWnd *self);

/* ===== IItemPanel ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IItemPanel_AddRef(soui_IItemPanel *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IItemPanel_Release(soui_IItemPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IItemPanel_OnFinalRelease(soui_IItemPanel *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IItemPanel_ToIWindow(soui_IItemPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IItemPanel_SetItemIndex(soui_IItemPanel *self, soui_intptr index);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IItemPanel_GetItemIndex(soui_IItemPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IItemPanel_SetItemData(soui_IItemPanel *self, soui_intptr dwData);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IItemPanel_GetItemData(soui_IItemPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IItemPanel_PtToHost(soui_IItemPanel *self, soui_point * pt);
SOUI_CAPI void SOUI_CAPI_CALL soui_IItemPanel_SetSkin(soui_IItemPanel *self, soui_ISkinObj * pSkin);
SOUI_CAPI void SOUI_CAPI_CALL soui_IItemPanel_SetColor(soui_IItemPanel *self, soui_uint32 crBk, soui_uint32 crSelBk);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IItemPanel_IsSelected(soui_IItemPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IItemPanel_SetSelected(soui_IItemPanel *self, soui_bool bSelected, soui_bool bUpdate);

/* ===== IListBox ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_AddRef(soui_IListBox *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_Release(soui_IListBox *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListBox_OnFinalRelease(soui_IListBox *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IListBox_ToIWindow(soui_IListBox *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_ShowScrollBar(soui_IListBox *self, soui_int32 wBar, soui_bool bShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_EnableScrollBar(soui_IListBox *self, soui_int32 wBar, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_IsScrollBarEnable(soui_IListBox *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListBox_SetScrollInfo(soui_IListBox *self, soui_scrollinfo si, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_SetScrollPos(soui_IListBox *self, soui_bool bVertical, soui_int32 nNewPos, soui_bool bRedraw);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_GetScrollPos(soui_IListBox *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_SetScrollRange(soui_IListBox *self, soui_bool bVertical, soui_int32 nMinPos, soui_int32 nMaxPos, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_GetScrollRange(soui_IListBox *self, soui_bool bVertical, soui_int32 * lpMinPos, soui_int32 * lpMaxPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_HasScrollBar(soui_IListBox *self, soui_bool bVertical);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_GetCount(soui_IListBox *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_GetCurSel(soui_IListBox *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_SetCurSel(soui_IListBox *self, soui_int32 nIndex, soui_bool bNotifyChange);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_GetTopIndex(soui_IListBox *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_SetTopIndex(soui_IListBox *self, soui_int32 nIndex);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_GetItemHeight(soui_IListBox *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListBox_SetItemHeight(soui_IListBox *self, soui_int32 nItemHeight);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IListBox_GetItemData(soui_IListBox *self, soui_int32 nIndex);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_SetItemData(soui_IListBox *self, soui_int32 nIndex, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_GetIText(soui_IListBox *self, soui_int32 nIndex, soui_bool bRawText, soui_IStringT * str);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListBox_DeleteAll(soui_IListBox *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_DeleteString(soui_IListBox *self, soui_int32 nIndex);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_AddString(soui_IListBox *self, const char * lpszItem, soui_int32 nImage, soui_intptr lParam);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_InsertString(soui_IListBox *self, soui_int32 nIndex, const char * lpszItem, soui_int32 nImage, soui_intptr lParam);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListBox_EnsureVisible(soui_IListBox *self, soui_int32 nIndex);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_FindString(soui_IListBox *self, soui_int32 iFindAfter, const char * pszText);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListBox_SetItemImage(soui_IListBox *self, soui_int32 nIndex, soui_int32 iImage);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListBox_GetItemImage(soui_IListBox *self, soui_int32 nIndex);

/* ===== IListView ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListView_AddRef(soui_IListView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListView_Release(soui_IListView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListView_OnFinalRelease(soui_IListView *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IListView_ToIWindow(soui_IListView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_ShowScrollBar(soui_IListView *self, soui_int32 wBar, soui_bool bShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_EnableScrollBar(soui_IListView *self, soui_int32 wBar, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_IsScrollBarEnable(soui_IListView *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListView_SetScrollInfo(soui_IListView *self, soui_scrollinfo si, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_SetScrollPos(soui_IListView *self, soui_bool bVertical, soui_int32 nNewPos, soui_bool bRedraw);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListView_GetScrollPos(soui_IListView *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_SetScrollRange(soui_IListView *self, soui_bool bVertical, soui_int32 nMinPos, soui_int32 nMaxPos, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_GetScrollRange(soui_IListView *self, soui_bool bVertical, soui_int32 * lpMinPos, soui_int32 * lpMaxPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_HasScrollBar(soui_IListView *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_SetAdapter(soui_IListView *self, soui_ILvAdapter * adapter);
SOUI_CAPI soui_ILvAdapter * SOUI_CAPI_CALL soui_IListView_GetAdapter(soui_IListView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListView_SetItemLocator(soui_IListView *self, soui_IListViewItemLocator * pItemLocator);
SOUI_CAPI soui_IListViewItemLocator * SOUI_CAPI_CALL soui_IListView_GetItemLocator(soui_IListView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListView_EnsureVisible(soui_IListView *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListView_SetSel(soui_IListView *self, soui_int32 iItem, soui_bool bNotify);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListView_GetSel(soui_IListView *self);
SOUI_CAPI soui_IItemPanel * SOUI_CAPI_CALL soui_IListView_HitTest(soui_IListView *self, const soui_point * pt);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListView_SetMultiSel(soui_IListView *self, soui_bool bMultiSel);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_GetMultiSel(soui_IListView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListView_AddSelItem(soui_IListView *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListView_RemoveSelItem(soui_IListView *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_IListView_ClearSelItems(soui_IListView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IListView_IsItemSelected(soui_IListView *self, soui_int32 iItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListView_GetSelItemCount(soui_IListView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IListView_GetSelItems(soui_IListView *self, soui_int32 * items, soui_int32 nMaxCount);

/* ===== IMcListView ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcListView_AddRef(soui_IMcListView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcListView_Release(soui_IMcListView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_OnFinalRelease(soui_IMcListView *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IMcListView_ToIWindow(soui_IMcListView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_ShowScrollBar(soui_IMcListView *self, soui_int32 wBar, soui_bool bShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_EnableScrollBar(soui_IMcListView *self, soui_int32 wBar, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_IsScrollBarEnable(soui_IMcListView *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_SetScrollInfo(soui_IMcListView *self, soui_scrollinfo si, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_SetScrollPos(soui_IMcListView *self, soui_bool bVertical, soui_int32 nNewPos, soui_bool bRedraw);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcListView_GetScrollPos(soui_IMcListView *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_SetScrollRange(soui_IMcListView *self, soui_bool bVertical, soui_int32 nMinPos, soui_int32 nMaxPos, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_GetScrollRange(soui_IMcListView *self, soui_bool bVertical, soui_int32 * lpMinPos, soui_int32 * lpMaxPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_HasScrollBar(soui_IMcListView *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_SetAdapter(soui_IMcListView *self, soui_IMcAdapter * adapter);
SOUI_CAPI soui_IMcAdapter * SOUI_CAPI_CALL soui_IMcListView_GetAdapter(soui_IMcListView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_SetItemLocator(soui_IMcListView *self, soui_IListViewItemLocator * pItemLocator);
SOUI_CAPI soui_IListViewItemLocator * SOUI_CAPI_CALL soui_IMcListView_GetItemLocator(soui_IMcListView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_EnsureVisible(soui_IMcListView *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_SetSel(soui_IMcListView *self, soui_int32 iItem, soui_bool bNotify);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcListView_GetSel(soui_IMcListView *self);
SOUI_CAPI soui_IItemPanel * SOUI_CAPI_CALL soui_IMcListView_HitTest(soui_IMcListView *self, const soui_point * pt);
SOUI_CAPI soui_IHeaderCtrl * SOUI_CAPI_CALL soui_IMcListView_GetIHeaderCtrl(soui_IMcListView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcListView_InsertColumn(soui_IMcListView *self, soui_int32 nIndex, const char * pszText, soui_int32 nWidth, soui_uint32 fmt, soui_intptr lParam, soui_bool bDpiAware, float fWeight);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_DeleteColumn(soui_IMcListView *self, soui_int32 iCol);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcListView_GetColumnCount(soui_IMcListView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_SetMultiSel(soui_IMcListView *self, soui_bool bMultiSel);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_GetMultiSel(soui_IMcListView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_AddSelItem(soui_IMcListView *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_RemoveSelItem(soui_IMcListView *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMcListView_ClearSelItems(soui_IMcListView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMcListView_IsItemSelected(soui_IMcListView *self, soui_int32 iItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcListView_GetSelItemCount(soui_IMcListView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMcListView_GetSelItems(soui_IMcListView *self, soui_int32 * items, soui_int32 nMaxCount);

/* ===== IOsrPanel ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IOsrPanel_AddRef(soui_IOsrPanel *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IOsrPanel_Release(soui_IOsrPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IOsrPanel_OnFinalRelease(soui_IOsrPanel *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IOsrPanel_ToIWindow(soui_IOsrPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IOsrPanel_SetItemIndex(soui_IOsrPanel *self, soui_intptr index);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IOsrPanel_GetItemIndex(soui_IOsrPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IOsrPanel_SetItemData(soui_IOsrPanel *self, soui_intptr dwData);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_IOsrPanel_GetItemData(soui_IOsrPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IOsrPanel_PtToHost(soui_IOsrPanel *self, soui_point * pt);

/* ===== IPanel ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPanel_AddRef(soui_IPanel *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPanel_Release(soui_IPanel *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPanel_OnFinalRelease(soui_IPanel *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IPanel_ToIWindow(soui_IPanel *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPanel_ShowScrollBar(soui_IPanel *self, soui_int32 wBar, soui_bool bShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPanel_EnableScrollBar(soui_IPanel *self, soui_int32 wBar, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPanel_IsScrollBarEnable(soui_IPanel *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPanel_SetScrollInfo(soui_IPanel *self, soui_scrollinfo si, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPanel_SetScrollPos(soui_IPanel *self, soui_bool bVertical, soui_int32 nNewPos, soui_bool bRedraw);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPanel_GetScrollPos(soui_IPanel *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPanel_SetScrollRange(soui_IPanel *self, soui_bool bVertical, soui_int32 nMinPos, soui_int32 nMaxPos, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPanel_GetScrollRange(soui_IPanel *self, soui_bool bVertical, soui_int32 * lpMinPos, soui_int32 * lpMaxPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPanel_HasScrollBar(soui_IPanel *self, soui_bool bVertical);

/* ===== IProgress ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IProgress_AddRef(soui_IProgress *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IProgress_Release(soui_IProgress *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IProgress_OnFinalRelease(soui_IProgress *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IProgress_ToIWindow(soui_IProgress *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IProgress_SetValue(soui_IProgress *self, soui_int32 nValue);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IProgress_GetValue(soui_IProgress *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IProgress_SetRange(soui_IProgress *self, soui_int32 nMin, soui_int32 nMax);
SOUI_CAPI void SOUI_CAPI_CALL soui_IProgress_GetRange(soui_IProgress *self, soui_int32 * pMin, soui_int32 * pMax);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IProgress_IsVertical(soui_IProgress *self);

/* ===== IRealWnd ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRealWnd_AddRef(soui_IRealWnd *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRealWnd_Release(soui_IRealWnd *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRealWnd_OnFinalRelease(soui_IRealWnd *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IRealWnd_ToIWindow(soui_IRealWnd *self);
SOUI_CAPI const soui_IStringT * SOUI_CAPI_CALL soui_IRealWnd_GetRealClassName(soui_IRealWnd *self);
SOUI_CAPI const soui_IStringT * SOUI_CAPI_CALL soui_IRealWnd_GetRealWindowName(soui_IRealWnd *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IRealWnd_GetRealStyle(soui_IRealWnd *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IRealWnd_GetRealStyleEx(soui_IRealWnd *self);
SOUI_CAPI soui_IXmlNode * SOUI_CAPI_CALL soui_IRealWnd_GetRealParam(soui_IRealWnd *self);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IRealWnd_GetRealHwnd(soui_IRealWnd *self, soui_bool bAutoCreate);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRealWnd_SetData(soui_IRealWnd *self, void * lpData);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IRealWnd_GetData(soui_IRealWnd *self);

/* ===== IRichEdit ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRichEdit_AddRef(soui_IRichEdit *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRichEdit_Release(soui_IRichEdit *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRichEdit_OnFinalRelease(soui_IRichEdit *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IRichEdit_ToIWindow(soui_IRichEdit *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_ShowScrollBar(soui_IRichEdit *self, soui_int32 wBar, soui_bool bShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_EnableScrollBar(soui_IRichEdit *self, soui_int32 wBar, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_IsScrollBarEnable(soui_IRichEdit *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRichEdit_SetScrollInfo(soui_IRichEdit *self, soui_scrollinfo si, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_SetScrollPos(soui_IRichEdit *self, soui_bool bVertical, soui_int32 nNewPos, soui_bool bRedraw);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRichEdit_GetScrollPos(soui_IRichEdit *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_SetScrollRange(soui_IRichEdit *self, soui_bool bVertical, soui_int32 nMinPos, soui_int32 nMaxPos, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_GetScrollRange(soui_IRichEdit *self, soui_bool bVertical, soui_int32 * lpMinPos, soui_int32 * lpMaxPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_HasScrollBar(soui_IRichEdit *self, soui_bool bVertical);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IRichEdit_SaveRtf(soui_IRichEdit *self, const char * pszFileName);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IRichEdit_LoadRtf(soui_IRichEdit *self, const char * pszFileName);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRichEdit_SetSel(soui_IRichEdit *self, soui_int32 nStartChar, soui_int32 nEndChar, soui_bool bNoScroll);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRichEdit_ReplaceSel(soui_IRichEdit *self, const char * pszText, soui_bool bCanUndo);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_GetWordWrap(soui_IRichEdit *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRichEdit_SetWordWrap(soui_IRichEdit *self, soui_bool fWordWrap);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_GetReadOnly(soui_IRichEdit *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_SetReadOnly(soui_IRichEdit *self, soui_bool bReadOnly);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRichEdit_GetLimitText(soui_IRichEdit *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_SetLimitText(soui_IRichEdit *self, soui_int32 nLength);
SOUI_CAPI soui_uint16 SOUI_CAPI_CALL soui_IRichEdit_GetDefaultAlign(soui_IRichEdit *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRichEdit_SetDefaultAlign(soui_IRichEdit *self, soui_uint16 wNewAlign);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_GetRichTextFlag(soui_IRichEdit *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRichEdit_SetRichTextFlag(soui_IRichEdit *self, soui_bool fRich);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IRichEdit_GetDefaultLeftIndent(soui_IRichEdit *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IRichEdit_SetDefaultLeftIndent(soui_IRichEdit *self, soui_int32 lNewIndent);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IRichEdit_SetSaveSelection(soui_IRichEdit *self, soui_bool fSaveSelection);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IRichEdit_SetDefaultTextColor(soui_IRichEdit *self, soui_uint32 cr);

/* ===== IScrollView ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IScrollView_AddRef(soui_IScrollView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IScrollView_Release(soui_IScrollView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScrollView_OnFinalRelease(soui_IScrollView *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IScrollView_ToIWindow(soui_IScrollView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IScrollView_ShowScrollBar(soui_IScrollView *self, soui_int32 wBar, soui_bool bShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IScrollView_EnableScrollBar(soui_IScrollView *self, soui_int32 wBar, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IScrollView_IsScrollBarEnable(soui_IScrollView *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScrollView_SetScrollInfo(soui_IScrollView *self, soui_scrollinfo si, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IScrollView_SetScrollPos(soui_IScrollView *self, soui_bool bVertical, soui_int32 nNewPos, soui_bool bRedraw);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IScrollView_GetScrollPos(soui_IScrollView *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IScrollView_SetScrollRange(soui_IScrollView *self, soui_bool bVertical, soui_int32 nMinPos, soui_int32 nMaxPos, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IScrollView_GetScrollRange(soui_IScrollView *self, soui_bool bVertical, soui_int32 * lpMinPos, soui_int32 * lpMaxPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IScrollView_HasScrollBar(soui_IScrollView *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScrollView_GetViewSize(soui_IScrollView *self, soui_size * szView);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScrollView_SetViewSize(soui_IScrollView *self, soui_size szView);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScrollView_GetViewOrigin(soui_IScrollView *self, soui_point * ptOri);
SOUI_CAPI void SOUI_CAPI_CALL soui_IScrollView_SetViewOrigin(soui_IScrollView *self, soui_point pt);

/* ===== ISearchDropdownList ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISearchDropdownList_AddRef(soui_ISearchDropdownList *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISearchDropdownList_Release(soui_ISearchDropdownList *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISearchDropdownList_OnFinalRelease(soui_ISearchDropdownList *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ISearchDropdownList_ToIWindow(soui_ISearchDropdownList *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISearchDropdownList_DropDown(soui_ISearchDropdownList *self, const soui_IStringT * pText);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISearchDropdownList_CloseUp(soui_ISearchDropdownList *self, soui_int32 code);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISearchDropdownList_IsDropdown(soui_ISearchDropdownList *self);

/* ===== ISliderBar ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISliderBar_AddRef(soui_ISliderBar *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISliderBar_Release(soui_ISliderBar *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISliderBar_OnFinalRelease(soui_ISliderBar *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ISliderBar_ToIWindow(soui_ISliderBar *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISliderBar_SetValue(soui_ISliderBar *self, soui_int32 nValue);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISliderBar_GetValue(soui_ISliderBar *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISliderBar_SetRange(soui_ISliderBar *self, soui_int32 nMin, soui_int32 nMax);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISliderBar_GetRange(soui_ISliderBar *self, soui_int32 * pMin, soui_int32 * pMax);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISliderBar_IsVertical(soui_ISliderBar *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISliderBar_SetSegments(soui_ISliderBar *self, const void * segments, soui_int32 count);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISliderBar_GetSegmentCount(soui_ISliderBar *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISliderBar_GetSegment(soui_ISliderBar *self, soui_int32 index, void * pSegment);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISliderBar_FindSegmentByValue(soui_ISliderBar *self, soui_int32 value);

/* ===== ISpinButtonCtrl ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISpinButtonCtrl_AddRef(soui_ISpinButtonCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISpinButtonCtrl_Release(soui_ISpinButtonCtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISpinButtonCtrl_OnFinalRelease(soui_ISpinButtonCtrl *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ISpinButtonCtrl_ToIWindow(soui_ISpinButtonCtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISpinButtonCtrl_SetValue(soui_ISpinButtonCtrl *self, soui_int32 nValue);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISpinButtonCtrl_SetRange(soui_ISpinButtonCtrl *self, soui_int32 nMin, soui_int32 nMax);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISpinButtonCtrl_SetStep(soui_ISpinButtonCtrl *self, soui_uint32 nStep);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISpinButtonCtrl_GetValue(soui_ISpinButtonCtrl *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ISpinButtonCtrl_GetIBuddy(soui_ISpinButtonCtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISpinButtonCtrl_SetBuddy(soui_ISpinButtonCtrl *self, soui_IWindow * pBuddy);

/* ===== IStackView ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IStackView_AddRef(soui_IStackView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IStackView_Release(soui_IStackView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IStackView_OnFinalRelease(soui_IStackView *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IStackView_ToIWindow(soui_IStackView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IStackView_SelectPage(soui_IStackView *self, soui_int32 iView, soui_bool enableAnimate);
SOUI_CAPI void SOUI_CAPI_CALL soui_IStackView_SetAniStyle(soui_IStackView *self, soui_StackViewAniStyle aniStyle);
SOUI_CAPI void SOUI_CAPI_CALL soui_IStackView_SetAniDir(soui_IStackView *self, soui_bool bVert);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IStackView_GetSelPage(soui_IStackView *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IStackView_GetPage(soui_IStackView *self, soui_int32 iPage);

/* ===== ITabCtrl ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITabCtrl_AddRef(soui_ITabCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITabCtrl_Release(soui_ITabCtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITabCtrl_OnFinalRelease(soui_ITabCtrl *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ITabCtrl_ToIWindow(soui_ITabCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITabCtrl_GetCurSel(soui_ITabCtrl *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITabCtrl_SetCurSel(soui_ITabCtrl *self, soui_int32 nIndex);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITabCtrl_SetItemTitle(soui_ITabCtrl *self, soui_int32 nIndex, const char * lpszTitle);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITabCtrl_InsertItem(soui_ITabCtrl *self, const char * lpContent, soui_int32 iInsert);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITabCtrl_GetItemCount(soui_ITabCtrl *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ITabCtrl_GetPage(soui_ITabCtrl *self, soui_int32 nIndex);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITabCtrl_RemoveItem(soui_ITabCtrl *self, soui_int32 nIndex, soui_int32 iSelPage);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITabCtrl_RemoveAllItems(soui_ITabCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITabCtrl_GetPageIndex(soui_ITabCtrl *self, const char * pszName, soui_bool bTitle);

/* ===== ITabPage ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITabPage_AddRef(soui_ITabPage *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITabPage_Release(soui_ITabPage *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITabPage_OnFinalRelease(soui_ITabPage *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ITabPage_ToIWindow(soui_ITabPage *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ITabPage_GetTitle(soui_ITabPage *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITabPage_SetTitle(soui_ITabPage *self, const char * lpszTitle);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITabPage_GetIconIndex(soui_ITabPage *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITabPage_SetIconIndex(soui_ITabPage *self, soui_int32 iIcon);

/* ===== ITileView ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileView_AddRef(soui_ITileView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileView_Release(soui_ITileView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileView_OnFinalRelease(soui_ITileView *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ITileView_ToIWindow(soui_ITileView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_ShowScrollBar(soui_ITileView *self, soui_int32 wBar, soui_bool bShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_EnableScrollBar(soui_ITileView *self, soui_int32 wBar, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_IsScrollBarEnable(soui_ITileView *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileView_SetScrollInfo(soui_ITileView *self, soui_scrollinfo si, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_SetScrollPos(soui_ITileView *self, soui_bool bVertical, soui_int32 nNewPos, soui_bool bRedraw);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileView_GetScrollPos(soui_ITileView *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_SetScrollRange(soui_ITileView *self, soui_bool bVertical, soui_int32 nMinPos, soui_int32 nMaxPos, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_GetScrollRange(soui_ITileView *self, soui_bool bVertical, soui_int32 * lpMinPos, soui_int32 * lpMaxPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_HasScrollBar(soui_ITileView *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_SetAdapter(soui_ITileView *self, soui_ILvAdapter * adapter);
SOUI_CAPI soui_ILvAdapter * SOUI_CAPI_CALL soui_ITileView_GetAdapter(soui_ITileView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileView_SetItemLocator(soui_ITileView *self, soui_ITileViewItemLocator * pItemLocator);
SOUI_CAPI soui_ITileViewItemLocator * SOUI_CAPI_CALL soui_ITileView_GetItemLocator(soui_ITileView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileView_EnsureVisible(soui_ITileView *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileView_SetSel(soui_ITileView *self, soui_int32 iItem, soui_bool bNotify);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileView_GetSel(soui_ITileView *self);
SOUI_CAPI soui_IItemPanel * SOUI_CAPI_CALL soui_ITileView_HitTest(soui_ITileView *self, const soui_point * pt);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileView_SetMultiSel(soui_ITileView *self, soui_bool bMultiSel);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_GetMultiSel(soui_ITileView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileView_AddSelItem(soui_ITileView *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileView_RemoveSelItem(soui_ITileView *self, soui_int32 iItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITileView_ClearSelItems(soui_ITileView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITileView_IsItemSelected(soui_ITileView *self, soui_int32 iItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileView_GetSelItemCount(soui_ITileView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITileView_GetSelItems(soui_ITileView *self, soui_int32 * items, soui_int32 nMaxCount);

/* ===== ITreeCtrl ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITreeCtrl_AddRef(soui_ITreeCtrl *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITreeCtrl_Release(soui_ITreeCtrl *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeCtrl_OnFinalRelease(soui_ITreeCtrl *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ITreeCtrl_ToIWindow(soui_ITreeCtrl *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_ShowScrollBar(soui_ITreeCtrl *self, soui_int32 wBar, soui_bool bShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_EnableScrollBar(soui_ITreeCtrl *self, soui_int32 wBar, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_IsScrollBarEnable(soui_ITreeCtrl *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeCtrl_SetScrollInfo(soui_ITreeCtrl *self, soui_scrollinfo si, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_SetScrollPos(soui_ITreeCtrl *self, soui_bool bVertical, soui_int32 nNewPos, soui_bool bRedraw);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITreeCtrl_GetScrollPos(soui_ITreeCtrl *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_SetScrollRange(soui_ITreeCtrl *self, soui_bool bVertical, soui_int32 nMinPos, soui_int32 nMaxPos, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_GetScrollRange(soui_ITreeCtrl *self, soui_bool bVertical, soui_int32 * lpMinPos, soui_int32 * lpMaxPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_HasScrollBar(soui_ITreeCtrl *self, soui_bool bVertical);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeCtrl_InsertItem(soui_ITreeCtrl *self, const char * lpszItem, soui_int32 nImage, soui_int32 nSelectedImage, soui_intptr lParam, soui_hstreeitem hParent, soui_hstreeitem hInsertAfter);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeCtrl_InsertItemA(soui_ITreeCtrl *self, const char * lpszItem, soui_int32 nImage, soui_int32 nSelectedImage, soui_intptr lParam, soui_hstreeitem hParent, soui_hstreeitem hInsertAfter);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_RemoveItem(soui_ITreeCtrl *self, soui_hstreeitem hItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeCtrl_RemoveAllItems(soui_ITreeCtrl *self);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeCtrl_GetRootItem(soui_ITreeCtrl *self);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeCtrl_GetNextSiblingItem(soui_ITreeCtrl *self, soui_hstreeitem hItem);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeCtrl_GetPrevSiblingItem(soui_ITreeCtrl *self, soui_hstreeitem hItem);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeCtrl_GetChildItem(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_bool bFirst);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeCtrl_GetParentItem(soui_ITreeCtrl *self, soui_hstreeitem hItem);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeCtrl_GetSelectedItem(soui_ITreeCtrl *self);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeCtrl_GetNextItem(soui_ITreeCtrl *self, soui_hstreeitem hItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeCtrl_SortChildren(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_fun_tree_sort_callback sortFunc, void * pCtx);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_SelectItem(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_bool bNotify);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_GetItemText(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_IStringT * strText);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_GetItemTextA(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_IStringA * strText);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_SetItemText(soui_ITreeCtrl *self, soui_hstreeitem hItem, const char * lpszItem);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_SetItemTextA(soui_ITreeCtrl *self, soui_hstreeitem hItem, const char * lpszItem);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_GetItemImage(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_int32 * nImage, soui_int32 * nSelectedImage);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_SetItemImage(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_int32 nImage, soui_int32 nSelectedImage);
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_ITreeCtrl_GetItemData(soui_ITreeCtrl *self, soui_hstreeitem hItem);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_SetItemData(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_ItemHasChildren(soui_ITreeCtrl *self, soui_hstreeitem hItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITreeCtrl_GetCheckState(soui_ITreeCtrl *self, soui_hstreeitem hItem);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_SetCheckState(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_bool bCheck);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_Expand(soui_ITreeCtrl *self, soui_hstreeitem hItem, soui_uint32 nCode);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeCtrl_EnsureVisible(soui_ITreeCtrl *self, soui_hstreeitem hItem);

/* ===== ITreeView ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITreeView_AddRef(soui_ITreeView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITreeView_Release(soui_ITreeView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeView_OnFinalRelease(soui_ITreeView *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_ITreeView_ToIWindow(soui_ITreeView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_ShowScrollBar(soui_ITreeView *self, soui_int32 wBar, soui_bool bShow);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_EnableScrollBar(soui_ITreeView *self, soui_int32 wBar, soui_bool bEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_IsScrollBarEnable(soui_ITreeView *self, soui_bool bVertical);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeView_SetScrollInfo(soui_ITreeView *self, soui_scrollinfo si, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_SetScrollPos(soui_ITreeView *self, soui_bool bVertical, soui_int32 nNewPos, soui_bool bRedraw);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITreeView_GetScrollPos(soui_ITreeView *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_SetScrollRange(soui_ITreeView *self, soui_bool bVertical, soui_int32 nMinPos, soui_int32 nMaxPos, soui_bool bRedraw);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_GetScrollRange(soui_ITreeView *self, soui_bool bVertical, soui_int32 * lpMinPos, soui_int32 * lpMaxPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_HasScrollBar(soui_ITreeView *self, soui_bool bVertical);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_SetAdapter(soui_ITreeView *self, soui_ITvAdapter * adapter);
SOUI_CAPI soui_ITvAdapter * SOUI_CAPI_CALL soui_ITreeView_GetAdapter(soui_ITreeView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeView_SetItemLocator(soui_ITreeView *self, soui_ITreeViewItemLocator * pItemLocator);
SOUI_CAPI soui_ITreeViewItemLocator * SOUI_CAPI_CALL soui_ITreeView_GetItemLocator(soui_ITreeView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeView_EnsureVisible(soui_ITreeView *self, soui_hstreeitem hItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeView_SetSel(soui_ITreeView *self, soui_hstreeitem hItem, soui_bool bNotify);
SOUI_CAPI soui_hstreeitem SOUI_CAPI_CALL soui_ITreeView_GetSel(soui_ITreeView *self);
SOUI_CAPI soui_IItemPanel * SOUI_CAPI_CALL soui_ITreeView_HitTest(soui_ITreeView *self, const soui_point * pt);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeView_SetMultiSel(soui_ITreeView *self, soui_bool bMultiSel);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_GetMultiSel(soui_ITreeView *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeView_AddSelItem(soui_ITreeView *self, soui_hstreeitem hItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeView_RemoveSelItem(soui_ITreeView *self, soui_hstreeitem hItem);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITreeView_ClearSelItems(soui_ITreeView *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITreeView_IsItemSelected(soui_ITreeView *self, soui_hstreeitem hItem);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITreeView_GetSelItemCount(soui_ITreeView *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITreeView_GetSelItems(soui_ITreeView *self, soui_hstreeitem * items, soui_int32 nMaxCount);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SCTRL_CAPI_H__ */
