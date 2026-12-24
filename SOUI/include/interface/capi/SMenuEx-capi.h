#ifndef __SMENUEX_CAPI_H__
#define __SMENUEX_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../smenuex-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/** IObjRef base interface macros */
#define IMenuEx_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IMenuEx_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IMenuEx_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IMenuEx specific interface macros */
#define IMenuEx_LoadMenu(This, resId) \
    ((This)->lpVtbl->LoadMenu(This, resId))

#define IMenuEx_LoadMenuU8(This, resId) \
    ((This)->lpVtbl->LoadMenuU8(This, resId))

#define IMenuEx_LoadMenu2(This, xmlMenu) \
    ((This)->lpVtbl->LoadMenu2(This, xmlMenu))

#define IMenuEx_InsertMenu(This, uPosition, uFlags, id, strText, iIcon) \
    ((This)->lpVtbl->InsertMenu(This, uPosition, uFlags, id, strText, iIcon))

#define IMenuEx_AppendMenu(This, uFlags, id, lpNewItem, iIcon) \
    ((This)->lpVtbl->AppendMenu(This, uFlags, id, lpNewItem, iIcon))

#define IMenuEx_CheckMenuItem(This, uIdCheckItem, uCheck) \
    ((This)->lpVtbl->CheckMenuItem(This, uIdCheckItem, uCheck))

#define IMenuEx_CheckMenuRadioItem(This, idFirst, idLast, idCheck, uFlags) \
    ((This)->lpVtbl->CheckMenuRadioItem(This, idFirst, idLast, idCheck, uFlags))

#define IMenuEx_EnableMenuItem(This, uIDEnableItem, uEnable) \
    ((This)->lpVtbl->EnableMenuItem(This, uIDEnableItem, uEnable))

#define IMenuEx_DeleteMenu(This, uPosition, uFlags) \
    ((This)->lpVtbl->DeleteMenu(This, uPosition, uFlags))

#define IMenuEx_TrackPopupMenu(This, uFlags, x, y, hWnd, nScale) \
    ((This)->lpVtbl->TrackPopupMenu(This, uFlags, x, y, hWnd, nScale))

#define IMenuEx_DestroyMenu(This) \
    ((This)->lpVtbl->DestroyMenu(This))

#define IMenuEx_ModifyMenuString(This, uPosition, uFlags, lpItemString) \
    ((This)->lpVtbl->ModifyMenuString(This, uPosition, uFlags, lpItemString))

#define IMenuEx_SetMenuUserData(This, uPosition, uFlags, ulUserData) \
    ((This)->lpVtbl->SetMenuUserData(This, uPosition, uFlags, ulUserData))

#define IMenuEx_GetMenuUserData(This, uPosition, uFlags) \
    ((This)->lpVtbl->GetMenuUserData(This, uPosition, uFlags))

#define IMenuEx_GetContextHelpId(This) \
    ((This)->lpVtbl->GetContextHelpId(This))

#define IMenuEx_SetContextHelpId(This, dwId) \
    ((This)->lpVtbl->SetContextHelpId(This, dwId))

#define IMenuEx_GetSubMenu(This, nPos) \
    ((This)->lpVtbl->GetSubMenu(This, nPos))

#define IMenuEx_GetMenuString(This, uPosition, uFlags, lpItemString) \
    ((This)->lpVtbl->GetMenuString(This, uPosition, uFlags, lpItemString))

#define IMenuEx_GetHostWnd(This) \
    ((This)->lpVtbl->GetHostWnd(This))

#define IMenuEx_GetMenuItemCount(This) \
    ((This)->lpVtbl->GetMenuItemCount(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IMenuEx ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMenuEx_AddRef(soui_IMenuEx *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMenuEx_Release(soui_IMenuEx *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMenuEx_OnFinalRelease(soui_IMenuEx *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_LoadMenu(soui_IMenuEx *self, const char * resId);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_LoadMenuU8(soui_IMenuEx *self, const char * resId);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_LoadMenu2(soui_IMenuEx *self, soui_IXmlNode * xmlMenu);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_InsertMenu(soui_IMenuEx *self, soui_uint32 uPosition, soui_uint32 uFlags, soui_int32 id, const char * strText, soui_int32 iIcon);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_AppendMenu(soui_IMenuEx *self, soui_uint32 uFlags, soui_int32 id, const char * lpNewItem, soui_int32 iIcon);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_CheckMenuItem(soui_IMenuEx *self, soui_uint32 uIdCheckItem, soui_uint32 uCheck);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_CheckMenuRadioItem(soui_IMenuEx *self, soui_uint32 idFirst, soui_uint32 idLast, soui_uint32 idCheck, soui_uint32 uFlags);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_EnableMenuItem(soui_IMenuEx *self, soui_uint32 uIDEnableItem, soui_uint32 uEnable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_DeleteMenu(soui_IMenuEx *self, soui_uint32 uPosition, soui_uint32 uFlags);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IMenuEx_TrackPopupMenu(soui_IMenuEx *self, soui_uint32 uFlags, soui_int32 x, soui_int32 y, soui_hwnd hWnd, soui_int32 nScale);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMenuEx_DestroyMenu(soui_IMenuEx *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_ModifyMenuString(soui_IMenuEx *self, soui_uint32 uPosition, soui_uint32 uFlags, const char * lpItemString);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_SetMenuUserData(soui_IMenuEx *self, soui_uint32 uPosition, soui_uint32 uFlags, soui_uintptr ulUserData);
SOUI_CAPI soui_uintptr SOUI_CAPI_CALL soui_IMenuEx_GetMenuUserData(soui_IMenuEx *self, soui_uint32 uPosition, soui_uint32 uFlags);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IMenuEx_GetContextHelpId(soui_IMenuEx *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMenuEx_SetContextHelpId(soui_IMenuEx *self, soui_uint32 dwId);
SOUI_CAPI soui_IMenuEx * SOUI_CAPI_CALL soui_IMenuEx_GetSubMenu(soui_IMenuEx *self, soui_int32 nPos);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMenuEx_GetMenuString(soui_IMenuEx *self, soui_uint32 uPosition, soui_uint32 uFlags, soui_IStringT * lpItemString);
SOUI_CAPI soui_IHostWnd * SOUI_CAPI_CALL soui_IMenuEx_GetHostWnd(soui_IMenuEx *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMenuEx_GetMenuItemCount(soui_IMenuEx *self);

/* Global C entry points. */
SOUI_CAPI void SOUI_CAPI_CALL soui_EndMenuEx(soui_int32 nCmdId);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SMENUEX_CAPI_H__ */
