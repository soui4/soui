#ifndef __SMESSAGEBOX_CAPI_H__
#define __SMESSAGEBOX_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SMessageBox-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SMessageBox
 * SMessageBox is a C function exported by SOUI.
 */
#define SOUI_MessageBox(hWnd, lpText, lpCaption, uType) \
    SMessageBox(hWnd, lpText, lpCaption, uType)

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* Global C entry points. */
SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_SMessageBox(soui_hwnd hWnd, const char *text, const char *caption, soui_uint32 uType);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SMESSAGEBOX_CAPI_H__ */
