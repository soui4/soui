#ifndef __SVALUEANIMATOR_CAPI_H__
#define __SVALUEANIMATOR_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SValueAnimator-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SValueAnimator Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 *
 * Interfaces covered:
 *   IAnimatorUpdateListener  (no base interface)
 *   IAnimatorListener        (no base interface)
 *   IValueAnimator           (inherits IObject)
 *   IAnimatorGroupListerer   (no base interface)
 *   IAnimatorGroup           (inherits IObjRef)
 */

/** IAnimatorUpdateListener C API Macros */
#define IAnimatorUpdateListener_onAnimationUpdate(This, pAnimator) \
    ((This)->lpVtbl->onAnimationUpdate(This, pAnimator))

/** IAnimatorListener C API Macros */
#define IAnimatorListener_onAnimationStart(This, pAnimator) \
    ((This)->lpVtbl->onAnimationStart(This, pAnimator))

#define IAnimatorListener_onAnimationEnd(This, pAnimator) \
    ((This)->lpVtbl->onAnimationEnd(This, pAnimator))

#define IAnimatorListener_onAnimationRepeat(This, pAnimator) \
    ((This)->lpVtbl->onAnimationRepeat(This, pAnimator))

/** IValueAnimator C API Macros (IObject base interface) */
#define IValueAnimator_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IValueAnimator_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IValueAnimator_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IValueAnimator_IsClass(This, lpszName) \
    ((This)->lpVtbl->IsClass(This, lpszName))

#define IValueAnimator_GetClassNameList(This, ppClassNameList, nMaxCount) \
    ((This)->lpVtbl->GetClassNameList(This, ppClassNameList, nMaxCount))

#define IValueAnimator_GetObjectClass(This) \
    ((This)->lpVtbl->GetObjectClass(This))

#define IValueAnimator_GetObjectType(This) \
    ((This)->lpVtbl->GetObjectType(This))

#define IValueAnimator_GetID(This) \
    ((This)->lpVtbl->GetID(This))

#define IValueAnimator_SetID(This, nID) \
    ((This)->lpVtbl->SetID(This, nID))

#define IValueAnimator_GetName(This) \
    ((This)->lpVtbl->GetName(This))

#define IValueAnimator_GetNameA(This) \
    ((This)->lpVtbl->GetNameA(This))

#define IValueAnimator_SetName(This, pszName) \
    ((This)->lpVtbl->SetName(This, pszName))

#define IValueAnimator_InitFromXml(This, xmlNode) \
    ((This)->lpVtbl->InitFromXml(This, xmlNode))

#define IValueAnimator_OnInitFinished(This, xmlNode) \
    ((This)->lpVtbl->OnInitFinished(This, xmlNode))

#define IValueAnimator_ISetAttribute(This, strAttribName, strValue, bLoading) \
    ((This)->lpVtbl->ISetAttribute(This, strAttribName, strValue, bLoading))

#define IValueAnimator_SetAttributeA(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttributeA(This, pszAttr, pszValue, bLoading))

#define IValueAnimator_SetAttribute(This, pszAttr, pszValue, bLoading) \
    ((This)->lpVtbl->SetAttribute(This, pszAttr, pszValue, bLoading))

#define IValueAnimator_GetAttribute(This, strAttr, pValue) \
    ((This)->lpVtbl->GetAttribute(This, strAttr, pValue))

#define IValueAnimator_AfterAttribute(This, pszAttr, pszValue, bLoading, hr) \
    ((This)->lpVtbl->AfterAttribute(This, pszAttr, pszValue, bLoading, hr))

#define IValueAnimator_SetAttrHandler(This, attrHandler) \
    ((This)->lpVtbl->SetAttrHandler(This, attrHandler))

/** IValueAnimator specific interface macros */
#define IValueAnimator_setDuration(This, duration) \
    ((This)->lpVtbl->setDuration(This, duration))

#define IValueAnimator_getDuration(This) \
    ((This)->lpVtbl->getDuration(This))

#define IValueAnimator_getTotalDuration(This) \
    ((This)->lpVtbl->getTotalDuration(This))

#define IValueAnimator_setCurrentPlayTime(This, playTime) \
    ((This)->lpVtbl->setCurrentPlayTime(This, playTime))

#define IValueAnimator_setCurrentFraction(This, fraction) \
    ((This)->lpVtbl->setCurrentFraction(This, fraction))

#define IValueAnimator_getCurrentPlayTime(This) \
    ((This)->lpVtbl->getCurrentPlayTime(This))

#define IValueAnimator_getStartDelay(This) \
    ((This)->lpVtbl->getStartDelay(This))

#define IValueAnimator_setStartDelay(This, startDelay) \
    ((This)->lpVtbl->setStartDelay(This, startDelay))

#define IValueAnimator_setRepeatCount(This, value) \
    ((This)->lpVtbl->setRepeatCount(This, value))

#define IValueAnimator_getRepeatCount(This) \
    ((This)->lpVtbl->getRepeatCount(This))

#define IValueAnimator_setRepeatMode(This, value) \
    ((This)->lpVtbl->setRepeatMode(This, value))

#define IValueAnimator_getRepeatMode(This) \
    ((This)->lpVtbl->getRepeatMode(This))

#define IValueAnimator_addUpdateListener(This, listener) \
    ((This)->lpVtbl->addUpdateListener(This, listener))

#define IValueAnimator_removeAllUpdateListeners(This) \
    ((This)->lpVtbl->removeAllUpdateListeners(This))

#define IValueAnimator_removeUpdateListener(This, listener) \
    ((This)->lpVtbl->removeUpdateListener(This, listener))

#define IValueAnimator_setInterpolator(This, value) \
    ((This)->lpVtbl->setInterpolator(This, value))

#define IValueAnimator_getInterpolator(This) \
    ((This)->lpVtbl->getInterpolator(This))

#define IValueAnimator_addListener(This, p) \
    ((This)->lpVtbl->addListener(This, p))

#define IValueAnimator_removeListener(This, p) \
    ((This)->lpVtbl->removeListener(This, p))

#define IValueAnimator_start(This, pContainer) \
    ((This)->lpVtbl->start(This, pContainer))

#define IValueAnimator_end(This) \
    ((This)->lpVtbl->end(This))

#define IValueAnimator_isRunning(This) \
    ((This)->lpVtbl->isRunning(This))

#define IValueAnimator_isStarted(This) \
    ((This)->lpVtbl->isStarted(This))

#define IValueAnimator_reverse(This) \
    ((This)->lpVtbl->reverse(This))

#define IValueAnimator_commitAnimationFrame(This, frameTime) \
    ((This)->lpVtbl->commitAnimationFrame(This, frameTime))

#define IValueAnimator_getAnimatedFraction(This) \
    ((This)->lpVtbl->getAnimatedFraction(This))

#define IValueAnimator_clone(This) \
    ((This)->lpVtbl->clone(This))

#define IValueAnimator_copy(This, src) \
    ((This)->lpVtbl->copy(This, src))

#define IValueAnimator_onEvaluateValue(This, fraction) \
    ((This)->lpVtbl->onEvaluateValue(This, fraction))

#define IValueAnimator_GetTimelineHandler(This) \
    ((This)->lpVtbl->GetTimelineHandler(This))

#define IValueAnimator_GetUserData(This) \
    ((This)->lpVtbl->GetUserData(This))

#define IValueAnimator_SetUserData(This, pUserData) \
    ((This)->lpVtbl->SetUserData(This, pUserData))

/** IAnimatorGroupListerer C API Macros */
#define IAnimatorGroupListerer_OnAnimatorGroupEnd(This, pGroup, nID) \
    ((This)->lpVtbl->OnAnimatorGroupEnd(This, pGroup, nID))

/** IAnimatorGroup C API Macros (IObjRef base interface) */
#define IAnimatorGroup_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IAnimatorGroup_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IAnimatorGroup_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IAnimatorGroup_AddAnimator(This, ani) \
    ((This)->lpVtbl->AddAnimator(This, ani))

#define IAnimatorGroup_RemoveAnimator(This, ani) \
    ((This)->lpVtbl->RemoveAnimator(This, ani))

#define IAnimatorGroup_SetListener(This, listener) \
    ((This)->lpVtbl->SetListener(This, listener))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IAnimatorGroup ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorGroup_AddRef(soui_IAnimatorGroup *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorGroup_Release(soui_IAnimatorGroup *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorGroup_OnFinalRelease(soui_IAnimatorGroup *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAnimatorGroup_AddAnimator(soui_IAnimatorGroup *self, soui_IValueAnimator * ani);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAnimatorGroup_RemoveAnimator(soui_IAnimatorGroup *self, soui_IValueAnimator * ani);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorGroup_SetListener(soui_IAnimatorGroup *self, soui_IAnimatorGroupListerer * listener);

/* ===== IAnimatorGroupListerer ===== */
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorGroupListerer_OnAnimatorGroupEnd(soui_IAnimatorGroupListerer *self, soui_IAnimatorGroup * pGroup, soui_int32 nID);

/* ===== IAnimatorListener ===== */
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorListener_onAnimationStart(soui_IAnimatorListener *self, soui_IValueAnimator * pAnimator);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorListener_onAnimationEnd(soui_IAnimatorListener *self, soui_IValueAnimator * pAnimator);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorListener_onAnimationRepeat(soui_IAnimatorListener *self, soui_IValueAnimator * pAnimator);

/* ===== IAnimatorSet ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_AddRef(soui_IAnimatorSet *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_Release(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_OnFinalRelease(soui_IAnimatorSet *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAnimatorSet_IsClass(soui_IAnimatorSet *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_GetClassNameList(soui_IAnimatorSet *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IAnimatorSet_GetObjectClass(soui_IAnimatorSet *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_GetObjectType(soui_IAnimatorSet *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_GetID(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_SetID(soui_IAnimatorSet *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IAnimatorSet_GetName(soui_IAnimatorSet *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IAnimatorSet_GetNameA(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_SetName(soui_IAnimatorSet *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAnimatorSet_InitFromXml(soui_IAnimatorSet *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_OnInitFinished(soui_IAnimatorSet *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAnimatorSet_ISetAttribute(soui_IAnimatorSet *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAnimatorSet_SetAttributeA(soui_IAnimatorSet *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAnimatorSet_SetAttribute(soui_IAnimatorSet *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAnimatorSet_GetAttribute(soui_IAnimatorSet *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IAnimatorSet_AfterAttribute(soui_IAnimatorSet *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_SetAttrHandler(soui_IAnimatorSet *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_setDuration(soui_IAnimatorSet *self, soui_int32 duration);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_getDuration(soui_IAnimatorSet *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_getTotalDuration(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_setCurrentPlayTime(soui_IAnimatorSet *self, soui_int32 playTime);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_setCurrentFraction(soui_IAnimatorSet *self, float fraction);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_getCurrentPlayTime(soui_IAnimatorSet *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_getStartDelay(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_setStartDelay(soui_IAnimatorSet *self, soui_int32 startDelay);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_setRepeatCount(soui_IAnimatorSet *self, soui_int32 value);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_getRepeatCount(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_setRepeatMode(soui_IAnimatorSet *self, soui_RepeatMode value);
SOUI_CAPI soui_RepeatMode SOUI_CAPI_CALL soui_IAnimatorSet_getRepeatMode(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_addUpdateListener(soui_IAnimatorSet *self, soui_IAnimatorUpdateListener * listener);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_removeAllUpdateListeners(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_removeUpdateListener(soui_IAnimatorSet *self, soui_IAnimatorUpdateListener * listener);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_setInterpolator(soui_IAnimatorSet *self, soui_IInterpolator * value);
SOUI_CAPI soui_IInterpolator * SOUI_CAPI_CALL soui_IAnimatorSet_getInterpolator(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_addListener(soui_IAnimatorSet *self, soui_IAnimatorListener * p);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_removeListener(soui_IAnimatorSet *self, soui_IAnimatorListener * p);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_start(soui_IAnimatorSet *self, soui_ITimelineHandlersMgr * pContainer);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_end(soui_IAnimatorSet *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAnimatorSet_isRunning(soui_IAnimatorSet *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAnimatorSet_isStarted(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_reverse(soui_IAnimatorSet *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IAnimatorSet_commitAnimationFrame(soui_IAnimatorSet *self, soui_uint64 frameTime);
SOUI_CAPI float SOUI_CAPI_CALL soui_IAnimatorSet_getAnimatedFraction(soui_IAnimatorSet *self);
SOUI_CAPI soui_IValueAnimator * SOUI_CAPI_CALL soui_IAnimatorSet_clone(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_copy(soui_IAnimatorSet *self, const soui_IValueAnimator * src);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_onEvaluateValue(soui_IAnimatorSet *self, float fraction);
SOUI_CAPI soui_ITimelineHandler * SOUI_CAPI_CALL soui_IAnimatorSet_GetTimelineHandler(soui_IAnimatorSet *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IAnimatorSet_GetUserData(soui_IAnimatorSet *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_SetUserData(soui_IAnimatorSet *self, void * pUserData);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_AddAnimator(soui_IAnimatorSet *self, soui_IValueAnimator * pAnimator);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_AddAnimatorAfter(soui_IAnimatorSet *self, soui_IValueAnimator * pAnimator, soui_IValueAnimator * pAfterAnimator);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_AddAnimatorWith(soui_IAnimatorSet *self, soui_IValueAnimator * pAnimator, soui_IValueAnimator * pWithAnimator);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_RemoveAnimator(soui_IAnimatorSet *self, soui_IValueAnimator * pAnimator);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_RemoveAllAnimators(soui_IAnimatorSet *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IAnimatorSet_GetAnimatorCount(soui_IAnimatorSet *self);
SOUI_CAPI soui_IValueAnimator * SOUI_CAPI_CALL soui_IAnimatorSet_GetAnimatorAt(soui_IAnimatorSet *self, soui_int32 index);
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorSet_SetPlayMode(soui_IAnimatorSet *self, soui_AnimatorSetPlayMode mode);
SOUI_CAPI soui_AnimatorSetPlayMode SOUI_CAPI_CALL soui_IAnimatorSet_GetPlayMode(soui_IAnimatorSet *self);

/* ===== IAnimatorUpdateListener ===== */
SOUI_CAPI void SOUI_CAPI_CALL soui_IAnimatorUpdateListener_onAnimationUpdate(soui_IAnimatorUpdateListener *self, soui_IValueAnimator * pAnimator);

/* ===== IValueAnimator ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_AddRef(soui_IValueAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_Release(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_OnFinalRelease(soui_IValueAnimator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IValueAnimator_IsClass(soui_IValueAnimator *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_GetClassNameList(soui_IValueAnimator *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IValueAnimator_GetObjectClass(soui_IValueAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_GetObjectType(soui_IValueAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_GetID(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_SetID(soui_IValueAnimator *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IValueAnimator_GetName(soui_IValueAnimator *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IValueAnimator_GetNameA(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_SetName(soui_IValueAnimator *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IValueAnimator_InitFromXml(soui_IValueAnimator *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_OnInitFinished(soui_IValueAnimator *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IValueAnimator_ISetAttribute(soui_IValueAnimator *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IValueAnimator_SetAttributeA(soui_IValueAnimator *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IValueAnimator_SetAttribute(soui_IValueAnimator *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IValueAnimator_GetAttribute(soui_IValueAnimator *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IValueAnimator_AfterAttribute(soui_IValueAnimator *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_SetAttrHandler(soui_IValueAnimator *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_setDuration(soui_IValueAnimator *self, soui_int32 duration);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_getDuration(soui_IValueAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_getTotalDuration(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_setCurrentPlayTime(soui_IValueAnimator *self, soui_int32 playTime);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_setCurrentFraction(soui_IValueAnimator *self, float fraction);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_getCurrentPlayTime(soui_IValueAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_getStartDelay(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_setStartDelay(soui_IValueAnimator *self, soui_int32 startDelay);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_setRepeatCount(soui_IValueAnimator *self, soui_int32 value);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IValueAnimator_getRepeatCount(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_setRepeatMode(soui_IValueAnimator *self, soui_RepeatMode value);
SOUI_CAPI soui_RepeatMode SOUI_CAPI_CALL soui_IValueAnimator_getRepeatMode(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_addUpdateListener(soui_IValueAnimator *self, soui_IAnimatorUpdateListener * listener);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_removeAllUpdateListeners(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_removeUpdateListener(soui_IValueAnimator *self, soui_IAnimatorUpdateListener * listener);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_setInterpolator(soui_IValueAnimator *self, soui_IInterpolator * value);
SOUI_CAPI soui_IInterpolator * SOUI_CAPI_CALL soui_IValueAnimator_getInterpolator(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_addListener(soui_IValueAnimator *self, soui_IAnimatorListener * p);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_removeListener(soui_IValueAnimator *self, soui_IAnimatorListener * p);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_start(soui_IValueAnimator *self, soui_ITimelineHandlersMgr * pContainer);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_end(soui_IValueAnimator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IValueAnimator_isRunning(soui_IValueAnimator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IValueAnimator_isStarted(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_reverse(soui_IValueAnimator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IValueAnimator_commitAnimationFrame(soui_IValueAnimator *self, soui_uint64 frameTime);
SOUI_CAPI float SOUI_CAPI_CALL soui_IValueAnimator_getAnimatedFraction(soui_IValueAnimator *self);
SOUI_CAPI soui_IValueAnimator * SOUI_CAPI_CALL soui_IValueAnimator_clone(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_copy(soui_IValueAnimator *self, const soui_IValueAnimator * src);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_onEvaluateValue(soui_IValueAnimator *self, float fraction);
SOUI_CAPI soui_ITimelineHandler * SOUI_CAPI_CALL soui_IValueAnimator_GetTimelineHandler(soui_IValueAnimator *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IValueAnimator_GetUserData(soui_IValueAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IValueAnimator_SetUserData(soui_IValueAnimator *self, void * pUserData);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SVALUEANIMATOR_CAPI_H__ */
