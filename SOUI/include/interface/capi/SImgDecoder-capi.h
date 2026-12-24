#ifndef __SIMGDECODER_CAPI_H__
#define __SIMGDECODER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SImgDecoder-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SImgDecoder Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IImgFrame C API Macros */
#define IImgFrame_GetSize(This, pWid, pHei) \
    ((This)->lpVtbl->GetSize(This, pWid, pHei))

#define IImgFrame_GetPixels(This) \
    ((This)->lpVtbl->GetPixels(This))

#define IImgFrame_GetDelay(This) \
    ((This)->lpVtbl->GetDelay(This))

/** IImgX C API Macros */
#define IImgX_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IImgX_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IImgX_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IImgX_LoadFromMemory(This, pBuf, bufLen) \
    ((This)->lpVtbl->LoadFromMemory(This, pBuf, bufLen))

#define IImgX_LoadFromFileW(This, pszFileName) \
    ((This)->lpVtbl->LoadFromFileW(This, pszFileName))

#define IImgX_LoadFromFileA(This, pszFileName) \
    ((This)->lpVtbl->LoadFromFileA(This, pszFileName))

#define IImgX_GetFrameCount(This) \
    ((This)->lpVtbl->GetFrameCount(This))

#define IImgX_GetFrame(This, iFrame) \
    ((This)->lpVtbl->GetFrame(This, iFrame))

/** IImgDecoderFactory C API Macros */
#define IImgDecoderFactory_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IImgDecoderFactory_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IImgDecoderFactory_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IImgDecoderFactory_CreateImgX(This, ppImgDecoder) \
    ((This)->lpVtbl->CreateImgX(This, ppImgDecoder))

#define IImgDecoderFactory_SaveImage(This, pBits, nWid, nHei, pszFileName, pFormat) \
    ((This)->lpVtbl->SaveImage(This, pBits, nWid, nHei, pszFileName, pFormat))

#define IImgDecoderFactory_SaveImage2(This, pBits, nWid, nHei, pszFileName, imgFmt) \
    ((This)->lpVtbl->SaveImage2(This, pBits, nWid, nHei, pszFileName, imgFmt))

#define IImgDecoderFactory_GetDescription(This) \
    ((This)->lpVtbl->GetDescription(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IImgDecoderFactory ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgDecoderFactory_AddRef(soui_IImgDecoderFactory *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgDecoderFactory_Release(soui_IImgDecoderFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IImgDecoderFactory_OnFinalRelease(soui_IImgDecoderFactory *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IImgDecoderFactory_CreateImgX(soui_IImgDecoderFactory *self, soui_IImgX ** ppImgDecoder);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IImgDecoderFactory_SaveImage(soui_IImgDecoderFactory *self, soui_uint8 * pBits, soui_int32 nWid, soui_int32 nHei, const char * pszFileName, const void * pFormat);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IImgDecoderFactory_SaveImage2(soui_IImgDecoderFactory *self, soui_uint8 * pBits, soui_int32 nWid, soui_int32 nHei, const char * pszFileName, soui_ImgFmt imgFmt);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IImgDecoderFactory_GetDescription(soui_IImgDecoderFactory *self);

/* ===== IImgFrame ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgFrame_AddRef(soui_IImgFrame *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgFrame_Release(soui_IImgFrame *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IImgFrame_OnFinalRelease(soui_IImgFrame *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IImgFrame_GetSize(soui_IImgFrame *self, soui_uint32 * pWid, soui_uint32 * pHei);
SOUI_CAPI const void * SOUI_CAPI_CALL soui_IImgFrame_GetPixels(soui_IImgFrame *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgFrame_GetDelay(soui_IImgFrame *self);

/* ===== IImgX ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgX_AddRef(soui_IImgX *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgX_Release(soui_IImgX *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IImgX_OnFinalRelease(soui_IImgX *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgX_LoadFromMemory(soui_IImgX *self, const void * pBuf, soui_size_t bufLen);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgX_LoadFromFileW(soui_IImgX *self, const char * pszFileName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IImgX_LoadFromFileA(soui_IImgX *self, const char * pszFileName);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IImgX_GetFrameCount(soui_IImgX *self);
SOUI_CAPI soui_IImgFrame * SOUI_CAPI_CALL soui_IImgX_GetFrame(soui_IImgX *self, soui_uint32 iFrame);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SIMGDECODER_CAPI_H__ */
