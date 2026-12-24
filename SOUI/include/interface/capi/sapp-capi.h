#ifndef __SAPP_CAPI_H__
#define __SAPP_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../sapp-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for IApplication Interface
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IObjRef base interface macros */
#define IApplication_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IApplication_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IApplication_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IApplication specific interface macros */
#define IApplication_GetModule(This) \
    ((This)->lpVtbl->GetModule(This))

#define IApplication_LoadSystemNamedResource(This, pResProvider) \
    ((This)->lpVtbl->LoadSystemNamedResource(This, pResProvider))

#define IApplication_GetTranslator(This) \
    ((This)->lpVtbl->GetTranslator(This))

#define IApplication_SetTranslator(This, pTrans) \
    ((This)->lpVtbl->SetTranslator(This, pTrans))

#define IApplication_GetToolTipFactory(This) \
    ((This)->lpVtbl->GetToolTipFactory(This))

#define IApplication_SetToolTipFactory(This, pToolTipFac) \
    ((This)->lpVtbl->SetToolTipFactory(This, pToolTipFac))

#define IApplication_SetMsgLoopFactory(This, pMsgLoopFac) \
    ((This)->lpVtbl->SetMsgLoopFactory(This, pMsgLoopFac))

#define IApplication_GetMsgLoopFactory(This) \
    ((This)->lpVtbl->GetMsgLoopFactory(This))

#define IApplication_SetLogManager(This, pLogMgr) \
    ((This)->lpVtbl->SetLogManager(This, pLogMgr))

#define IApplication_GetLogManager(This) \
    ((This)->lpVtbl->GetLogManager(This))

#define IApplication_SetAttrStorageFactory(This, pAttrStorageFactory) \
    ((This)->lpVtbl->SetAttrStorageFactory(This, pAttrStorageFactory))

#define IApplication_GetAttrStorageFactory(This) \
    ((This)->lpVtbl->GetAttrStorageFactory(This))

#define IApplication_Run(This, hMainWnd) \
    ((This)->lpVtbl->Run(This, hMainWnd))

#define IApplication_Quit(This, nCode) \
    ((This)->lpVtbl->Quit(This, nCode))

#define IApplication_GetMainWnd(This) \
    ((This)->lpVtbl->GetMainWnd(This))

#define IApplication_AddMsgLoop(This, pMsgLoop, bReplace) \
    ((This)->lpVtbl->AddMsgLoop(This, pMsgLoop, bReplace))

#define IApplication_AddMsgLoop_Default(This, pMsgLoop) \
    ((This)->lpVtbl->AddMsgLoop(This, pMsgLoop, FALSE))

#define IApplication_RemoveMsgLoop(This) \
    ((This)->lpVtbl->RemoveMsgLoop(This))

#define IApplication_GetMsgLoop(This, dwThreadID) \
    ((This)->lpVtbl->GetMsgLoop(This, dwThreadID))

#define IApplication_GetMsgLoop_Current(This) \
    ((This)->lpVtbl->GetMsgLoop(This, GetCurrentThreadId()))

#define IApplication_GetResProviderMgr(This) \
    ((This)->lpVtbl->GetResProviderMgr(This))

#define IApplication_GetRealWndHander(This) \
    ((This)->lpVtbl->GetRealWndHander(This))

#define IApplication_SetRealWndHandler(This, pRealHandler) \
    ((This)->lpVtbl->SetRealWndHandler(This, pRealHandler))

#define IApplication_GetRenderFactory(This) \
    ((This)->lpVtbl->GetRenderFactory(This))

#define IApplication_SetRenderFactory(This, renderFac) \
    ((This)->lpVtbl->SetRenderFactory(This, renderFac))

#define IApplication_SetScriptFactory(This, pScriptModule) \
    ((This)->lpVtbl->SetScriptFactory(This, pScriptModule))

#define IApplication_GetScriptFactory(This) \
    ((This)->lpVtbl->GetScriptFactory(This))

#define IApplication_InitXmlNamedID(This, pNames, nIds, nCount) \
    ((This)->lpVtbl->InitXmlNamedID(This, pNames, nIds, nCount))

#define IApplication_LoadXmlDocment(This, strResId) \
    ((This)->lpVtbl->LoadXmlDocment(This, strResId))

#define IApplication_LoadXmlDocmentU8(This, strResId) \
    ((This)->lpVtbl->LoadXmlDocmentU8(This, strResId))

#define IApplication_LoadAnimation(This, strResId) \
    ((This)->lpVtbl->LoadAnimation(This, strResId))

#define IApplication_LoadAnimationU8(This, strResId) \
    ((This)->lpVtbl->LoadAnimationU8(This, strResId))

#define IApplication_LoadValueAnimator(This, strResId) \
    ((This)->lpVtbl->LoadValueAnimator(This, strResId))

#define IApplication_LoadValueAnimatorU8(This, strResId) \
    ((This)->lpVtbl->LoadValueAnimatorU8(This, strResId))

#define IApplication_LoadImage(This, strResId) \
    ((This)->lpVtbl->LoadImage(This, strResId))

#define IApplication_LoadImageU8(This, strResId) \
    ((This)->lpVtbl->LoadImageU8(This, strResId))

#define IApplication_LoadTranslator(This, strResId) \
    ((This)->lpVtbl->LoadTranslator(This, strResId))

#define IApplication_LoadTranslatorU8(This, strResId) \
    ((This)->lpVtbl->LoadTranslatorU8(This, strResId))

#define IApplication_InstallTranslator(This, trModule) \
    ((This)->lpVtbl->InstallTranslator(This, trModule))

#define IApplication_UnnstallTranslator(This, langId) \
    ((This)->lpVtbl->UnnstallTranslator(This, langId))

#define IApplication_EnableNotifyCenter(This, bEnable, interval) \
    ((This)->lpVtbl->EnableNotifyCenter(This, bEnable, interval))

#define IApplication_EnableNotifyCenter_Default(This, bEnable) \
    ((This)->lpVtbl->EnableNotifyCenter(This, bEnable, 20))

#define IApplication_GetInnerSingleton(This, type) \
    ((This)->lpVtbl->GetInnerSingleton(This, type))

#define IApplication_CreateObject(This, pszName, nType) \
    ((This)->lpVtbl->CreateObject(This, pszName, nType))

#define IApplication_SetCreateObjectCallback(This, cbCreateObj) \
    ((This)->lpVtbl->SetCreateObjectCallback(This, cbCreateObj))

#define IApplication_RegisterObjFactory(This, objFac, bReplace) \
    ((This)->lpVtbl->RegisterObjFactory(This, objFac, bReplace))

#define IApplication_RegisterObjFactory_Default(This, objFac) \
    ((This)->lpVtbl->RegisterObjFactory(This, objFac, FALSE))

#define IApplication_UnregisterObjFactory(This, objFac) \
    ((This)->lpVtbl->UnregisterObjFactory(This, objFac))

#define IApplication_SetDefaultFontInfo(This, pszFontInfo) \
    ((This)->lpVtbl->SetDefaultFontInfo(This, pszFontInfo))

#define IApplication_CreateTaskLoop(This, nCount, priority, bAutoStart) \
    ((This)->lpVtbl->CreateTaskLoop(This, nCount, priority, bAutoStart))

#define IApplication_CreateTaskLoop_Default(This, nCount, priority) \
    ((This)->lpVtbl->CreateTaskLoop(This, nCount, priority, TRUE))

#define IApplication_GetTaskLoop(This, iTaskLoop) \
    ((This)->lpVtbl->GetTaskLoop(This, iTaskLoop))

#define IApplication_GetTaskLoop_Default(This) \
    ((This)->lpVtbl->GetTaskLoop(This, 0))

#define IApplication_SetCreateTaskLoopCallback(This, cbCreateTaskLoop) \
    ((This)->lpVtbl->SetCreateTaskLoopCallback(This, cbCreateTaskLoop))

#define IApplication_CreateScriptModule(This, ppScriptModule) \
    ((This)->lpVtbl->CreateScriptModule(This, ppScriptModule))

#define IApplication_SetEditCtxMenuTemplateResId(This, resId, pResProvider) \
    ((This)->lpVtbl->SetEditCtxMenuTemplateResId(This, resId, pResProvider))

#define IApplication_SetEditCtxMenuTemplateResId_Default(This, resId) \
    ((This)->lpVtbl->SetEditCtxMenuTemplateResId(This, resId, NULL))

#define IApplication_SetMessageBoxTemplateResId(This, resId, pResProvider) \
    ((This)->lpVtbl->SetMessageBoxTemplateResId(This, resId, pResProvider))

#define IApplication_SetMessageBoxTemplateResId_Default(This, resId) \
    ((This)->lpVtbl->SetMessageBoxTemplateResId(This, resId, NULL))

#define IApplication_SetAttrAlias(This, pAttrAlias) \
    ((This)->lpVtbl->SetAttrAlias(This, pAttrAlias))

#define IApplication_GetAttrAlias(This) \
    ((This)->lpVtbl->GetAttrAlias(This))

#define IApplication_GetBaseClassName(This, pszClassName, objType, pszBaseClassName) \
    ((This)->lpVtbl->GetBaseClassName(This, pszClassName, objType, pszBaseClassName))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IApplication ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IApplication_AddRef(soui_IApplication *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IApplication_Release(soui_IApplication *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_OnFinalRelease(soui_IApplication *self);
SOUI_CAPI soui_hmodule SOUI_CAPI_CALL soui_IApplication_GetModule(soui_IApplication *self);
SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_IApplication_LoadSystemNamedResource(soui_IApplication *self, soui_IResProvider * pResProvider);
SOUI_CAPI soui_ITranslatorMgr * SOUI_CAPI_CALL soui_IApplication_GetTranslator(soui_IApplication *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetTranslator(soui_IApplication *self, soui_ITranslatorMgr * pTrans);
SOUI_CAPI soui_IToolTipFactory * SOUI_CAPI_CALL soui_IApplication_GetToolTipFactory(soui_IApplication *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetToolTipFactory(soui_IApplication *self, soui_IToolTipFactory * pToolTipFac);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_SetMsgLoopFactory(soui_IApplication *self, soui_IMsgLoopFactory * pMsgLoopFac);
SOUI_CAPI soui_IMsgLoopFactory * SOUI_CAPI_CALL soui_IApplication_GetMsgLoopFactory(soui_IApplication *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetLogManager(soui_IApplication *self, soui_ILogMgr * pLogMgr);
SOUI_CAPI soui_ILogMgr * SOUI_CAPI_CALL soui_IApplication_GetLogManager(soui_IApplication *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetAttrStorageFactory(soui_IApplication *self, soui_IAttrStorageFactory * pAttrStorageFactory);
SOUI_CAPI soui_IAttrStorageFactory * SOUI_CAPI_CALL soui_IApplication_GetAttrStorageFactory(soui_IApplication *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IApplication_Run(soui_IApplication *self, soui_hwnd hMainWnd);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_Quit(soui_IApplication *self, soui_int32 nCode);
SOUI_CAPI soui_hwnd SOUI_CAPI_CALL soui_IApplication_GetMainWnd(soui_IApplication *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_AddMsgLoop(soui_IApplication *self, soui_IMessageLoop * pMsgLoop, soui_bool bReplace);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_RemoveMsgLoop(soui_IApplication *self);
SOUI_CAPI soui_IMessageLoop * SOUI_CAPI_CALL soui_IApplication_GetMsgLoop(soui_IApplication *self, soui_uint32 dwThreadID);
SOUI_CAPI soui_IResProviderMgr * SOUI_CAPI_CALL soui_IApplication_GetResProviderMgr(soui_IApplication *self);
SOUI_CAPI soui_IRealWndHandler * SOUI_CAPI_CALL soui_IApplication_GetRealWndHander(soui_IApplication *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetRealWndHandler(soui_IApplication *self, soui_IRealWndHandler * pRealHandler);
SOUI_CAPI soui_IRenderFactory * SOUI_CAPI_CALL soui_IApplication_GetRenderFactory(soui_IApplication *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_SetRenderFactory(soui_IApplication *self, soui_IRenderFactory * renderFac);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetScriptFactory(soui_IApplication *self, soui_IScriptFactory * pScriptModule);
SOUI_CAPI soui_IScriptFactory * SOUI_CAPI_CALL soui_IApplication_GetScriptFactory(soui_IApplication *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_InitXmlNamedID(soui_IApplication *self, const char *const *pNames, const soui_int32 * nIds, soui_int32 nCount);
SOUI_CAPI soui_IXmlDoc * SOUI_CAPI_CALL soui_IApplication_LoadXmlDocment(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_IXmlDoc * SOUI_CAPI_CALL soui_IApplication_LoadXmlDocmentU8(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_IAnimation * SOUI_CAPI_CALL soui_IApplication_LoadAnimation(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_IAnimation * SOUI_CAPI_CALL soui_IApplication_LoadAnimationU8(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_IValueAnimator * SOUI_CAPI_CALL soui_IApplication_LoadValueAnimator(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_IValueAnimator * SOUI_CAPI_CALL soui_IApplication_LoadValueAnimatorU8(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_IBitmapS * SOUI_CAPI_CALL soui_IApplication_LoadImage(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_IBitmapS * SOUI_CAPI_CALL soui_IApplication_LoadImageU8(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_ITranslator * SOUI_CAPI_CALL soui_IApplication_LoadTranslator(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_ITranslator * SOUI_CAPI_CALL soui_IApplication_LoadTranslatorU8(soui_IApplication *self, const char * strResId);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_InstallTranslator(soui_IApplication *self, soui_ITranslator * trModule);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_UnnstallTranslator(soui_IApplication *self, const soui_guid * langId);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_EnableNotifyCenter(soui_IApplication *self, soui_bool bEnable, soui_int32 interval);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IApplication_GetInnerSingleton(soui_IApplication *self, soui_SingletonType type);
SOUI_CAPI soui_IObject * SOUI_CAPI_CALL soui_IApplication_CreateObject(soui_IApplication *self, const char * pszName, soui_SObjectType nType);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetCreateObjectCallback(soui_IApplication *self, void * cbCreateObj);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_RegisterObjFactory(soui_IApplication *self, const soui_IObjectFactory * objFac, soui_bool bReplace);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_UnregisterObjFactory(soui_IApplication *self, const soui_IObjectFactory * objFac);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetDefaultFontInfo(soui_IApplication *self, const char * pszFontInfo);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_CreateTaskLoop(soui_IApplication *self, soui_int32 nCount, soui_Priority priority, soui_bool bAutoStart);
SOUI_CAPI soui_ITaskLoop * SOUI_CAPI_CALL soui_IApplication_GetTaskLoop(soui_IApplication *self, soui_int32 iTaskLoop);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetCreateTaskLoopCallback(soui_IApplication *self, soui_fun_crate_task_loop cbCreateTaskLoop);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IApplication_CreateScriptModule(soui_IApplication *self, soui_IScriptModule ** ppScriptModule);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_SetEditCtxMenuTemplateResId(soui_IApplication *self, const char * resId, soui_IResProvider * pResProvider);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_SetMessageBoxTemplateResId(soui_IApplication *self, const char * resId, soui_IResProvider * pResProvider);
SOUI_CAPI void SOUI_CAPI_CALL soui_IApplication_SetAttrAlias(soui_IApplication *self, soui_IAttrAlias * pAttrAlias);
SOUI_CAPI const soui_IAttrAlias * SOUI_CAPI_CALL soui_IApplication_GetAttrAlias(soui_IApplication *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IApplication_GetBaseClassName(soui_IApplication *self, const char * pszClassName, soui_int32 objType, char * pszBaseClassName, soui_uint32 pszBaseClassName_cap);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SAPP_CAPI_H__ */
