#ifndef __STASKLOOP_CAPI_H__
#define __STASKLOOP_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../STaskLoop-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for STaskLoop Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** ITaskLoopListener C API Macros */
#define ITaskLoopListener_onStart(This, taskLoop) \
    ((This)->lpVtbl->onStart(This, taskLoop))

#define ITaskLoopListener_onStop(This, taskLoop) \
    ((This)->lpVtbl->onStop(This, taskLoop))

/** ITaskLoop C API Macros */
#define ITaskLoop_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define ITaskLoop_Release(This) \
    ((This)->lpVtbl->Release(This))

#define ITaskLoop_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define ITaskLoop_getName(This, pszBuf, nBufLen) \
    ((This)->lpVtbl->getName(This, pszBuf, nBufLen))

#define ITaskLoop_start(This, pszName, priority) \
    ((This)->lpVtbl->start(This, pszName, priority))

#define ITaskLoop_stop(This) \
    ((This)->lpVtbl->stop(This))

#define ITaskLoop_postTask(This, runnable, waitUntilDone, priority) \
    ((This)->lpVtbl->postTask(This, runnable, waitUntilDone, priority))

#define ITaskLoop_cancelTasksForObject(This, object) \
    ((This)->lpVtbl->cancelTasksForObject(This, object))

#define ITaskLoop_cancelTask(This, taskId) \
    ((This)->lpVtbl->cancelTask(This, taskId))

#define ITaskLoop_getTaskCount(This) \
    ((This)->lpVtbl->getTaskCount(This))

#define ITaskLoop_isRunning(This) \
    ((This)->lpVtbl->isRunning(This))

#define ITaskLoop_getRunningTaskInfo(This, buf, bufLen) \
    ((This)->lpVtbl->getRunningTaskInfo(This, buf, bufLen))

#define ITaskLoop_setHeartBeatTask(This, pTask, intervel) \
    ((This)->lpVtbl->setHeartBeatTask(This, pTask, intervel))

#define ITaskLoop_setListener(This, listener) \
    ((This)->lpVtbl->setListener(This, listener))

#define ITaskLoop_getListener(This) \
    ((This)->lpVtbl->getListener(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== ITaskLoop ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITaskLoop_AddRef(soui_ITaskLoop *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITaskLoop_Release(soui_ITaskLoop *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITaskLoop_OnFinalRelease(soui_ITaskLoop *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITaskLoop_getName(soui_ITaskLoop *self, char * pszBuf, soui_int32 nBufLen);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITaskLoop_start(soui_ITaskLoop *self, const char * pszName, soui_Priority priority);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITaskLoop_stop(soui_ITaskLoop *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITaskLoop_postTask(soui_ITaskLoop *self, const soui_IRunnable * runnable, soui_bool waitUntilDone, soui_int32 priority);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITaskLoop_cancelTasksForObject(soui_ITaskLoop *self, void * object);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITaskLoop_cancelTask(soui_ITaskLoop *self, soui_int32 taskId);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITaskLoop_getTaskCount(soui_ITaskLoop *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITaskLoop_isRunning(soui_ITaskLoop *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITaskLoop_getRunningTaskInfo(soui_ITaskLoop *self, char * buf, soui_int32 bufLen);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITaskLoop_setHeartBeatTask(soui_ITaskLoop *self, soui_IRunnable * pTask, soui_int32 intervel);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITaskLoop_setListener(soui_ITaskLoop *self, soui_ITaskLoopListener * listener);
SOUI_CAPI soui_ITaskLoopListener * SOUI_CAPI_CALL soui_ITaskLoop_getListener(soui_ITaskLoop *self);

/* ===== ITaskLoopListener ===== */
SOUI_CAPI void SOUI_CAPI_CALL soui_ITaskLoopListener_onStart(soui_ITaskLoopListener *self, soui_ITaskLoop * taskLoop);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITaskLoopListener_onStop(soui_ITaskLoopListener *self, soui_ITaskLoop * taskLoop);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __STASKLOOP_CAPI_H__ */
