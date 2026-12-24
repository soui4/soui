#ifndef __SRESPROVIDER_CAPI_H__
#define __SRESPROVIDER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SResProvider-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SResProvider Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IResProvider C API Macros */
#define IResProvider_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IResProvider_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IResProvider_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IResProvider_Init(This, wParam, lParam) \
    ((This)->lpVtbl->Init(This, wParam, lParam))

#define IResProvider_HasResource(This, pszType, pszResName) \
    ((This)->lpVtbl->HasResource(This, pszType, pszResName))

#define IResProvider_LoadIcon(This, pszResName, cx, cy) \
    ((This)->lpVtbl->LoadIcon(This, pszResName, cx, cy))

#define IResProvider_LoadBitmap(This, pszResName) \
    ((This)->lpVtbl->LoadBitmap(This, pszResName))

#define IResProvider_LoadCursor(This, pszResName) \
    ((This)->lpVtbl->LoadCursor(This, pszResName))

#define IResProvider_LoadImage(This, pszType, pszResName) \
    ((This)->lpVtbl->LoadImage(This, pszType, pszResName))

#define IResProvider_LoadImgX(This, pszType, pszResName) \
    ((This)->lpVtbl->LoadImgX(This, pszType, pszResName))

#define IResProvider_GetRawBufferSize(This, pszType, pszResName) \
    ((This)->lpVtbl->GetRawBufferSize(This, pszType, pszResName))

#define IResProvider_GetRawBuffer(This, pszType, pszResName, pBuf, size) \
    ((This)->lpVtbl->GetRawBuffer(This, pszType, pszResName, pBuf, size))

#define IResProvider_EnumResource(This, funEnumCB, lp) \
    ((This)->lpVtbl->EnumResource(This, funEnumCB, lp))

#define IResProvider_EnumFile(This, funEnumCB, lp) \
    ((This)->lpVtbl->EnumFile(This, funEnumCB, lp))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IResProvider ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IResProvider_AddRef(soui_IResProvider *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IResProvider_Release(soui_IResProvider *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IResProvider_OnFinalRelease(soui_IResProvider *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IResProvider_Init(soui_IResProvider *self, soui_uintptr wParam, soui_intptr lParam);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IResProvider_HasResource(soui_IResProvider *self, const char * pszType, const char * pszResName);
SOUI_CAPI soui_hicon SOUI_CAPI_CALL soui_IResProvider_LoadIcon(soui_IResProvider *self, const char * pszResName, soui_int32 cx, soui_int32 cy);
SOUI_CAPI soui_hbitmap SOUI_CAPI_CALL soui_IResProvider_LoadBitmap(soui_IResProvider *self, const char * pszResName);
SOUI_CAPI soui_hcursor SOUI_CAPI_CALL soui_IResProvider_LoadCursor(soui_IResProvider *self, const char * pszResName);
SOUI_CAPI soui_IBitmapS * SOUI_CAPI_CALL soui_IResProvider_LoadImage(soui_IResProvider *self, const char * pszType, const char * pszResName);
SOUI_CAPI soui_IImgX * SOUI_CAPI_CALL soui_IResProvider_LoadImgX(soui_IResProvider *self, const char * pszType, const char * pszResName);
SOUI_CAPI soui_size_t SOUI_CAPI_CALL soui_IResProvider_GetRawBufferSize(soui_IResProvider *self, const char * pszType, const char * pszResName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IResProvider_GetRawBuffer(soui_IResProvider *self, const char * pszType, const char * pszResName, void * pBuf, soui_size_t size);
SOUI_CAPI void SOUI_CAPI_CALL soui_IResProvider_EnumResource(soui_IResProvider *self, void * funEnumCB, soui_intptr lp);
SOUI_CAPI void SOUI_CAPI_CALL soui_IResProvider_EnumFile(soui_IResProvider *self, void * funEnumCB, soui_intptr lp);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SRESPROVIDER_CAPI_H__ */
