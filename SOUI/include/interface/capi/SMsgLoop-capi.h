#ifndef __SMSGLOOP_CAPI_H__
#define __SMSGLOOP_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SMsgLoop-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SMsgLoop Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IMsgFilter C API Macros */
#define IMsgFilter_PreTranslateMessage(This, pMsg) \
    ((This)->lpVtbl->PreTranslateMessage(This, pMsg))

/** IIdleHandler C API Macros */
#define IIdleHandler_OnIdle(This, iRun) \
    ((This)->lpVtbl->OnIdle(This, iRun))

/** IMessageLoop C API Macros */
#define IMessageLoop_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IMessageLoop_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IMessageLoop_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IMessageLoop_AddMessageFilter(This, pMessageFilter) \
    ((This)->lpVtbl->AddMessageFilter(This, pMessageFilter))

#define IMessageLoop_RemoveMessageFilter(This, pMessageFilter) \
    ((This)->lpVtbl->RemoveMessageFilter(This, pMessageFilter))

#define IMessageLoop_AddIdleHandler(This, pIdleHandler) \
    ((This)->lpVtbl->AddIdleHandler(This, pIdleHandler))

#define IMessageLoop_RemoveIdleHandler(This, pIdleHandler) \
    ((This)->lpVtbl->RemoveIdleHandler(This, pIdleHandler))

#define IMessageLoop_PreTranslateMessage(This, pMsg) \
    ((This)->lpVtbl->PreTranslateMessage(This, pMsg))

#define IMessageLoop_OnIdle(This, nIdleCount) \
    ((This)->lpVtbl->OnIdle(This, nIdleCount))

#define IMessageLoop_Run(This) \
    ((This)->lpVtbl->Run(This))

#define IMessageLoop_IsRunning(This) \
    ((This)->lpVtbl->IsRunning(This))

#define IMessageLoop_OnMsg(This, pMsg) \
    ((This)->lpVtbl->OnMsg(This, pMsg))

#define IMessageLoop_Quit(This, exitCode) \
    ((This)->lpVtbl->Quit(This, exitCode))

#define IMessageLoop_PostTask(This, runable) \
    ((This)->lpVtbl->PostTask(This, runable))

#define IMessageLoop_RemoveTasksForObject(This, pObj) \
    ((This)->lpVtbl->RemoveTasksForObject(This, pObj))

#define IMessageLoop_ExecutePendingTask(This) \
    ((This)->lpVtbl->ExecutePendingTask(This))

#define IMessageLoop_PeekMsg(This, pMsg, wMsgFilterMin, wMsgFilterMax, bRemove) \
    ((This)->lpVtbl->PeekMsg(This, pMsg, wMsgFilterMin, wMsgFilterMax, bRemove))

#define IMessageLoop_WaitMsg(This) \
    ((This)->lpVtbl->WaitMsg(This))

#define IMessageLoop_HandleMsg(This) \
    ((This)->lpVtbl->HandleMsg(This))

#define IMessageLoop_OnStart(This) \
    ((This)->lpVtbl->OnStart(This))

#define IMessageLoop_OnStop(This) \
    ((This)->lpVtbl->OnStop(This))

/** IMsgLoopFactory C API Macros */
#define IMsgLoopFactory_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IMsgLoopFactory_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IMsgLoopFactory_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IMsgLoopFactory_CreateMsgLoop(This, ppMsgLoop, pParentLoop) \
    ((This)->lpVtbl->CreateMsgLoop(This, ppMsgLoop, pParentLoop))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IIdleHandler ===== */
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IIdleHandler_OnIdle(soui_IIdleHandler *self, soui_int32 iRun);

/* ===== IMessageLoop ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMessageLoop_AddRef(soui_IMessageLoop *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMessageLoop_Release(soui_IMessageLoop *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMessageLoop_OnFinalRelease(soui_IMessageLoop *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_AddMessageFilter(soui_IMessageLoop *self, soui_IMsgFilter * pMessageFilter);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_RemoveMessageFilter(soui_IMessageLoop *self, soui_IMsgFilter * pMessageFilter);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_AddIdleHandler(soui_IMessageLoop *self, soui_IIdleHandler * pIdleHandler);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_RemoveIdleHandler(soui_IMessageLoop *self, soui_IIdleHandler * pIdleHandler);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_PreTranslateMessage(soui_IMessageLoop *self, soui_msg * pMsg);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_OnIdle(soui_IMessageLoop *self, soui_int32 nIdleCount);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMessageLoop_Run(soui_IMessageLoop *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_IsRunning(soui_IMessageLoop *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMessageLoop_OnMsg(soui_IMessageLoop *self, soui_msg * pMsg);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMessageLoop_Quit(soui_IMessageLoop *self, soui_int32 exitCode);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_PostTask(soui_IMessageLoop *self, soui_IRunnable * runable);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMessageLoop_RemoveTasksForObject(soui_IMessageLoop *self, void * pObj);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMessageLoop_ExecutePendingTask(soui_IMessageLoop *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_PeekMsg(soui_IMessageLoop *self, soui_msg * pMsg, soui_uint32 wMsgFilterMin, soui_uint32 wMsgFilterMax, soui_bool bRemove);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMessageLoop_WaitMsg(soui_IMessageLoop *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMessageLoop_HandleMsg(soui_IMessageLoop *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMessageLoop_OnStart(soui_IMessageLoop *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMessageLoop_OnStop(soui_IMessageLoop *self);

/* ===== IMsgFilter ===== */
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IMsgFilter_PreTranslateMessage(soui_IMsgFilter *self, soui_msg * pMsg);

/* ===== IMsgLoopFactory ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMsgLoopFactory_AddRef(soui_IMsgLoopFactory *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IMsgLoopFactory_Release(soui_IMsgLoopFactory *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IMsgLoopFactory_OnFinalRelease(soui_IMsgLoopFactory *self);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IMsgLoopFactory_CreateMsgLoop(soui_IMsgLoopFactory *self, soui_IMessageLoop ** ppMsgLoop, soui_IMessageLoop * pParentLoop);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SMSGLOOP_CAPI_H__ */
