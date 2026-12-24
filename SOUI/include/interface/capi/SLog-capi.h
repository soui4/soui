#ifndef __SLOG_CAPI_H__
#define __SLOG_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../slog-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SLog Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IOutputFileBuilder C API Macros */
#define IOutputFileBuilder_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IOutputFileBuilder_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IOutputFileBuilder_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IOutputFileBuilder_buildOutputFile(This, pszFileName, nLen, pszLogName, pid, curFileIndex) \
    ((This)->lpVtbl->buildOutputFile(This, pszFileName, nLen, pszLogName, pid, curFileIndex))

/** ILogMgr C API Macros */
#define ILogMgr_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ILogMgr_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ILogMgr_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ILogMgr_config(This, configPath) \
    ((This)->lpVtbl->config(This, configPath))

#define ILogMgr_configFromString(This, configContent) \
    ((This)->lpVtbl->configFromString(This, configContent))

#define ILogMgr_start(This) \
    ((This)->lpVtbl->start(This))

#define ILogMgr_stop(This) \
    ((This)->lpVtbl->stop(This))

#define ILogMgr_prePushLog(This, level) \
    ((This)->lpVtbl->prePushLog(This, level))

#define ILogMgr_pushLog(This, level, filter, log, file, line, func, pRetAddr) \
    ((This)->lpVtbl->pushLog(This, level, filter, log, file, line, func, pRetAddr))

#define ILogMgr_isLoggerEnable(This) \
    ((This)->lpVtbl->isLoggerEnable(This))

#define ILogMgr_enableLogger(This, enable) \
    ((This)->lpVtbl->enableLogger(This, enable))

#define ILogMgr_setLoggerName(This, name_u8) \
    ((This)->lpVtbl->setLoggerName(This, name_u8))

#define ILogMgr_setLoggerPath(This, path_u8) \
    ((This)->lpVtbl->setLoggerPath(This, path_u8))

#define ILogMgr_setLoggerLevel(This, nLevel) \
    ((This)->lpVtbl->setLoggerLevel(This, nLevel))

#define ILogMgr_setLoggerFileLine(This, enable) \
    ((This)->lpVtbl->setLoggerFileLine(This, enable))

#define ILogMgr_setLoggerDisplay(This, enable) \
    ((This)->lpVtbl->setLoggerDisplay(This, enable))

#define ILogMgr_setLoggerOutFile(This, enable) \
    ((This)->lpVtbl->setLoggerOutFile(This, enable))

#define ILogMgr_setLoggerLimitsize(This, limitsize) \
    ((This)->lpVtbl->setLoggerLimitsize(This, limitsize))

#define ILogMgr_setOutputFileBuilder(This, pOutputFileBuilder) \
    ((This)->lpVtbl->setOutputFileBuilder(This, pOutputFileBuilder))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ILogMgr ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILogMgr_AddRef(soui_ILogMgr *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ILogMgr_Release(soui_ILogMgr *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILogMgr_OnFinalRelease(soui_ILogMgr *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_config(soui_ILogMgr *self, const char * configPath);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_configFromString(soui_ILogMgr *self, const char * configContent);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_start(soui_ILogMgr *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_stop(soui_ILogMgr *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_prePushLog(soui_ILogMgr *self, soui_int32 level);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_pushLog(soui_ILogMgr *self, soui_int32 level, const char * filter, const char * log, const char * file, soui_int32 line, const char * func, const void * pRetAddr);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_isLoggerEnable(soui_ILogMgr *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_enableLogger(soui_ILogMgr *self, soui_bool enable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_setLoggerName(soui_ILogMgr *self, const char * name_u8);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_setLoggerPath(soui_ILogMgr *self, const char * path_u8);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_setLoggerLevel(soui_ILogMgr *self, soui_int32 nLevel);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_setLoggerFileLine(soui_ILogMgr *self, soui_bool enable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_setLoggerDisplay(soui_ILogMgr *self, soui_bool enable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_setLoggerOutFile(soui_ILogMgr *self, soui_bool enable);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ILogMgr_setLoggerLimitsize(soui_ILogMgr *self, soui_uint32 limitsize);
SOUI_CAPI void SOUI_CAPI_CALL soui_ILogMgr_setOutputFileBuilder(soui_ILogMgr *self, soui_IOutputFileBuilder * pOutputFileBuilder);

/* ===== IOutputFileBuilder ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IOutputFileBuilder_AddRef(soui_IOutputFileBuilder *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IOutputFileBuilder_Release(soui_IOutputFileBuilder *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IOutputFileBuilder_OnFinalRelease(soui_IOutputFileBuilder *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IOutputFileBuilder_buildOutputFile(soui_IOutputFileBuilder *self, char * pszFileName, soui_int32 nLen, const char * pszLogName, soui_uint32 pid, soui_int32 curFileIndex);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SLOG_CAPI_H__ */
