#ifndef __SRESPROVIDERMGR_CAPI_H__
#define __SRESPROVIDERMGR_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SResProviderMgr-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SResProviderMgr Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IResProviderMgr C API Macros */
#define IResProviderMgr_AddResProvider(This, pResProvider, pszUidef) \
    ((This)->lpVtbl->AddResProvider(This, pResProvider, pszUidef))

#define IResProviderMgr_AddResProviderA(This, pResProvider, pszUidef) \
    ((This)->lpVtbl->AddResProviderA(This, pResProvider, pszUidef))

#define IResProviderMgr_RemoveResProvider(This, pResProvider) \
    ((This)->lpVtbl->RemoveResProvider(This, pResProvider))

#define IResProviderMgr_RemoveAll(This) \
    ((This)->lpVtbl->RemoveAll(This))

#define IResProviderMgr_GetHeadResProvider(This) \
    ((This)->lpVtbl->GetHeadResProvider(This))

#define IResProviderMgr_GetTailResProvider(This) \
    ((This)->lpVtbl->GetTailResProvider(This))

#define IResProviderMgr_SetFilePrefix(This, pszFilePrefix) \
    ((This)->lpVtbl->SetFilePrefix(This, pszFilePrefix))

#define IResProviderMgr_GetFilePrefix(This, pszFilePrefix, cchMax) \
    ((This)->lpVtbl->GetFilePrefix(This, pszFilePrefix, cchMax))

#define IResProviderMgr_HasResource(This, pszType, pszResName) \
    ((This)->lpVtbl->HasResource(This, pszType, pszResName))

#define IResProviderMgr_LoadIcon(This, pszResName, cx, cy, bFromFile) \
    ((This)->lpVtbl->LoadIcon(This, pszResName, cx, cy, bFromFile))

#define IResProviderMgr_LoadCursor(This, pszResName, bFromFile) \
    ((This)->lpVtbl->LoadCursor(This, pszResName, bFromFile))

#define IResProviderMgr_LoadBitmap(This, pszResName, bFromFile) \
    ((This)->lpVtbl->LoadBitmap(This, pszResName, bFromFile))

#define IResProviderMgr_LoadImage(This, pszType, pszResName) \
    ((This)->lpVtbl->LoadImage(This, pszType, pszResName))

#define IResProviderMgr_LoadImgX(This, pszType, pszResName) \
    ((This)->lpVtbl->LoadImgX(This, pszType, pszResName))

#define IResProviderMgr_GetRawBufferSize(This, pszType, pszResName) \
    ((This)->lpVtbl->GetRawBufferSize(This, pszType, pszResName))

#define IResProviderMgr_GetRawBuffer(This, pszType, pszResName, pBuf, size) \
    ((This)->lpVtbl->GetRawBuffer(This, pszType, pszResName, pBuf, size))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IResProviderMgr ===== */
SOUI_CAPI void SOUI_CAPI_CALL soui_IResProviderMgr_AddResProvider(soui_IResProviderMgr *self, soui_IResProvider * pResProvider, const char * pszUidef);
SOUI_CAPI void SOUI_CAPI_CALL soui_IResProviderMgr_AddResProviderA(soui_IResProviderMgr *self, soui_IResProvider * pResProvider, const char * pszUidef);
SOUI_CAPI void SOUI_CAPI_CALL soui_IResProviderMgr_RemoveResProvider(soui_IResProviderMgr *self, soui_IResProvider * pResProvider);
SOUI_CAPI void SOUI_CAPI_CALL soui_IResProviderMgr_RemoveAll(soui_IResProviderMgr *self);
SOUI_CAPI soui_IResProvider * SOUI_CAPI_CALL soui_IResProviderMgr_GetHeadResProvider(soui_IResProviderMgr *self);
SOUI_CAPI soui_IResProvider * SOUI_CAPI_CALL soui_IResProviderMgr_GetTailResProvider(soui_IResProviderMgr *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IResProviderMgr_SetFilePrefix(soui_IResProviderMgr *self, const char * pszFilePrefix);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IResProviderMgr_GetFilePrefix(soui_IResProviderMgr *self, char * pszFilePrefix, soui_int32 cchMax);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IResProviderMgr_HasResource(soui_IResProviderMgr *self, const char * pszType, const char * pszResName);
SOUI_CAPI soui_hicon SOUI_CAPI_CALL soui_IResProviderMgr_LoadIcon(soui_IResProviderMgr *self, const char * pszResName, soui_int32 cx, soui_int32 cy, soui_bool bFromFile);
SOUI_CAPI soui_hcursor SOUI_CAPI_CALL soui_IResProviderMgr_LoadCursor(soui_IResProviderMgr *self, const char * pszResName, soui_bool bFromFile);
SOUI_CAPI soui_hbitmap SOUI_CAPI_CALL soui_IResProviderMgr_LoadBitmap(soui_IResProviderMgr *self, const char * pszResName, soui_bool bFromFile);
SOUI_CAPI soui_IBitmapS * SOUI_CAPI_CALL soui_IResProviderMgr_LoadImage(soui_IResProviderMgr *self, const char * pszType, const char * pszResName);
SOUI_CAPI soui_IImgX * SOUI_CAPI_CALL soui_IResProviderMgr_LoadImgX(soui_IResProviderMgr *self, const char * pszType, const char * pszResName);
SOUI_CAPI soui_size_t SOUI_CAPI_CALL soui_IResProviderMgr_GetRawBufferSize(soui_IResProviderMgr *self, const char * pszType, const char * pszResName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IResProviderMgr_GetRawBuffer(soui_IResProviderMgr *self, const char * pszType, const char * pszResName, void * pBuf, soui_size_t size);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SRESPROVIDERMGR_CAPI_H__ */
