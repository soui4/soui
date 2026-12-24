#ifndef __SMENU_CAPI_H__
#define __SMENU_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../smenu-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/** IObjRef base interface macros */
#define IMenu_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IMenu_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IMenu_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IMenu specific interface macros */
#define IMenu_Attach(This, hMenu) \
    ((This)->lpVtbl->Attach(This, hMenu))

#define IMenu_Detach(This) \
    ((This)->lpVtbl->Detach(This))

#define IMenu_GetHMenu(This) \
    ((This)->lpVtbl->GetHMenu(This))

#define IMenu_LoadMenu(This, resId) \
    ((This)->lpVtbl->LoadMenu(This, resId))

#define IMenu_LoadMenuU8(This, resId) \
    ((This)->lpVtbl->LoadMenuU8(This, resId))

#define IMenu_LoadMenu2(This, xmlMenu) \
    ((This)->lpVtbl->LoadMenu2(This, xmlMenu))

#define IMenu_SetIconSkin(This, icons) \
    ((This)->lpVtbl->SetIconSkin(This, icons))

#define IMenu_InsertMenu(This, uPosition, uFlags, nIDNewItem, strText, iIcon, hIcon) \
    ((This)->lpVtbl->InsertMenu(This, uPosition, uFlags, nIDNewItem, strText, iIcon, hIcon))

#define IMenu_AppendMenu(This, uFlags, uIDNewItem, strText, iIcon, hIcon) \
    ((This)->lpVtbl->AppendMenu(This, uFlags, uIDNewItem, strText, iIcon, hIcon))

#define IMenu_EnableMenuItem(This, uIDEnableItem, uEnable) \
    ((This)->lpVtbl->EnableMenuItem(This, uIDEnableItem, uEnable))

#define IMenu_CheckMenuItem(This, uIdCheckItem, uCheck) \
    ((This)->lpVtbl->CheckMenuItem(This, uIdCheckItem, uCheck))

#define IMenu_CheckMenuRadioItem(This, idFirst, idLast, idCheck, uFlags) \
    ((This)->lpVtbl->CheckMenuRadioItem(This, idFirst, idLast, idCheck, uFlags))

#define IMenu_DeleteMenu(This, uPosition, uFlags) \
    ((This)->lpVtbl->DeleteMenu(This, uPosition, uFlags))

#define IMenu_TrackPopupMenu(This, uFlags, x, y, hWnd, prcRect, nScale) \
    ((This)->lpVtbl->TrackPopupMenu(This, uFlags, x, y, hWnd, prcRect, nScale))

#define IMenu_DestroyMenu(This) \
    ((This)->lpVtbl->DestroyMenu(This))

#define IMenu_ModifyMenuString(This, uPosition, uFlags, lpItemString) \
    ((This)->lpVtbl->ModifyMenuString(This, uPosition, uFlags, lpItemString))

#define IMenu_SetMenuUserData(This, uPosition, uFlags, ulUserData) \
    ((This)->lpVtbl->SetMenuUserData(This, uPosition, uFlags, ulUserData))

#define IMenu_GetMenuUserData(This, uPosition, uFlags) \
    ((This)->lpVtbl->GetMenuUserData(This, uPosition, uFlags))

#define IMenu_GetContextHelpId(This) \
    ((This)->lpVtbl->GetContextHelpId(This))

#define IMenu_SetContextHelpId(This, dwId) \
    ((This)->lpVtbl->SetContextHelpId(This, dwId))

#define IMenu_GetSubMenu(This, nPos) \
    ((This)->lpVtbl->GetSubMenu(This, nPos))

#define IMenu_GetMenuString(This, uPosition, uFlags, lpItemString) \
    ((This)->lpVtbl->GetMenuString(This, uPosition, uFlags, lpItemString))

#define IMenu_GetMenuItemCount(This) \
    ((This)->lpVtbl->GetMenuItemCount(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IMenu ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMenu_AddRef(soui_IMenu *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMenu_Release(soui_IMenu *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMenu_OnFinalRelease(soui_IMenu *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_Attach(soui_IMenu *self, soui_hmenu hMenu);
SOUI_CAPI soui_hmenu SOUI_CAPI_CALL soui_IMenu_Detach(soui_IMenu *self);
SOUI_CAPI soui_hmenu SOUI_CAPI_CALL soui_IMenu_GetHMenu(soui_IMenu *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_LoadMenu(soui_IMenu *self, const char * resId);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_LoadMenuU8(soui_IMenu *self, const char * resId);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_LoadMenu2(soui_IMenu *self, soui_IXmlNode * xmlMenu);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMenu_SetIconSkin(soui_IMenu *self, soui_ISkinObj * icons);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_InsertMenu(soui_IMenu *self, soui_uint32 uPosition, soui_uint32 uFlags, soui_uintptr nIDNewItem, const char * strText, soui_int32 iIcon, soui_hicon hIcon);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_AppendMenu(soui_IMenu *self, soui_uint32 uFlags, soui_uintptr uIDNewItem, const char * strText, soui_int32 iIcon, soui_hicon hIcon);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_EnableMenuItem(soui_IMenu *self, soui_uint32 uIDEnableItem, soui_uint32 uEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_CheckMenuItem(soui_IMenu *self, soui_uint32 uIdCheckItem, soui_uint32 uCheck);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_CheckMenuRadioItem(soui_IMenu *self, soui_uint32 idFirst, soui_uint32 idLast, soui_uint32 idCheck, soui_uint32 uFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_DeleteMenu(soui_IMenu *self, soui_uint32 uPosition, soui_uint32 uFlags);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IMenu_TrackPopupMenu(soui_IMenu *self, soui_uint32 uFlags, soui_int32 x, soui_int32 y, soui_hwnd hWnd, const soui_rect * prcRect, soui_int32 nScale);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMenu_DestroyMenu(soui_IMenu *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_ModifyMenuString(soui_IMenu *self, soui_uint32 uPosition, soui_uint32 uFlags, const char * lpItemString);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_SetMenuUserData(soui_IMenu *self, soui_uint32 uPosition, soui_uint32 uFlags, soui_uintptr ulUserData);
SOUI_CAPI soui_uintptr SOUI_CAPI_CALL soui_IMenu_GetMenuUserData(soui_IMenu *self, soui_uint32 uPosition, soui_uint32 uFlags);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IMenu_GetContextHelpId(soui_IMenu *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMenu_SetContextHelpId(soui_IMenu *self, soui_uint32 dwId);
SOUI_CAPI soui_hmenu SOUI_CAPI_CALL soui_IMenu_GetSubMenu(soui_IMenu *self, soui_int32 nPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenu_GetMenuString(soui_IMenu *self, soui_uint32 uPosition, soui_uint32 uFlags, soui_IStringT * lpItemString);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMenu_GetMenuItemCount(soui_IMenu *self);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SMENU_CAPI_H__ */
