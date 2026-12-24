#ifndef __SACCPROXY_CAPI_H__
#define __SACCPROXY_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../saccproxy-i.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32

/** IObjRef base interface macros */
#define IAccProxy_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IAccProxy_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IAccProxy_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IAccProxy specific interface macros */
#define IAccProxy_get_accName(This, pszName) \
    ((This)->lpVtbl->get_accName(This, pszName))

#define IAccProxy_get_accValue(This, pszValue) \
    ((This)->lpVtbl->get_accValue(This, pszValue))

#define IAccProxy_get_accDescription(This, pszDescription) \
    ((This)->lpVtbl->get_accDescription(This, pszDescription))

#define IAccProxy_get_accRole(This, pvarRole) \
    ((This)->lpVtbl->get_accRole(This, pvarRole))

#define IAccProxy_get_accState(This, pvarState) \
    ((This)->lpVtbl->get_accState(This, pvarState))

#define IAccProxy_get_accHelp(This, pszHelp) \
    ((This)->lpVtbl->get_accHelp(This, pszHelp))

#define IAccProxy_get_accHelpTopic(This, pszHelpFile, pidTopic) \
    ((This)->lpVtbl->get_accHelpTopic(This, pszHelpFile, pidTopic))

#define IAccProxy_get_accKeyboardShortcut(This, pszKeyboardShortcut) \
    ((This)->lpVtbl->get_accKeyboardShortcut(This, pszKeyboardShortcut))

#define IAccProxy_get_accDefaultAction(This, pszDefaultAction) \
    ((This)->lpVtbl->get_accDefaultAction(This, pszDefaultAction))

#define IAccProxy_accSelect(This, flagsSelect) \
    ((This)->lpVtbl->accSelect(This, flagsSelect))

#define IAccProxy_accDoDefaultAction(This) \
    ((This)->lpVtbl->accDoDefaultAction(This))

#define IAccProxy_put_accName(This, szName) \
    ((This)->lpVtbl->put_accName(This, szName))

#define IAccProxy_put_accValue(This, szValue) \
    ((This)->lpVtbl->put_accValue(This, szValue))

#endif /**< _WIN32 */

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IAccProxy ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAccProxy_AddRef(soui_IAccProxy *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAccProxy_Release(soui_IAccProxy *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAccProxy_OnFinalRelease(soui_IAccProxy *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_get_accName(soui_IAccProxy *self, void ** pszName);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_get_accValue(soui_IAccProxy *self, void ** pszValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_get_accDescription(soui_IAccProxy *self, void ** pszDescription);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_get_accRole(soui_IAccProxy *self, void * pvarRole);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_get_accState(soui_IAccProxy *self, void * pvarState);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_get_accHelp(soui_IAccProxy *self, void ** pszHelp);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_get_accHelpTopic(soui_IAccProxy *self, void ** pszHelpFile, soui_int32 * pidTopic);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_get_accKeyboardShortcut(soui_IAccProxy *self, void ** pszKeyboardShortcut);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_get_accDefaultAction(soui_IAccProxy *self, void ** pszDefaultAction);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_accSelect(soui_IAccProxy *self, soui_int32 flagsSelect);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_accDoDefaultAction(soui_IAccProxy *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_put_accName(soui_IAccProxy *self, const char * szName);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_put_accValue(soui_IAccProxy *self, const char * szValue);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAccProxy_GetAccChildCount(soui_IAccProxy *self);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IAccProxy_GetAccChild(soui_IAccProxy *self, soui_int32 iChild);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAccProxy_GetAccSelIndex(soui_IAccProxy *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAccProxy_GetAccSubItemCount(soui_IAccProxy *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IAccProxy_GetAccSubItemName(soui_IAccProxy *self, soui_int32 iChild);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAccProxy_GetAccSubItemRole(soui_IAccProxy *self, soui_int32 iChild);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IAccProxy_GetAccSubItemState(soui_IAccProxy *self, soui_int32 iChild);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAccProxy_GetAccSubItemRect(soui_IAccProxy *self, soui_int32 iChild, soui_rect * prc);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAccProxy_GetAccSubItemSel(soui_IAccProxy *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAccProxy_SetAccSubItemSel(soui_IAccProxy *self, soui_int32 iChild);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAccProxy_HitTestAccSubItem(soui_IAccProxy *self, soui_int32 x, soui_int32 y);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SACCPROXY_CAPI_H__ */
