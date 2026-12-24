#ifndef __SPROPERTY_VALUES_HOLDER_CAPI_H__
#define __SPROPERTY_VALUES_HOLDER_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SPropertyAnimator-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/** IPropertyValuesHolder C API Macros (IObjRef base interface) */
#define IPropertyValuesHolder_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IPropertyValuesHolder_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IPropertyValuesHolder_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IPropertyValuesHolder specific interface macros */
#define IPropertyValuesHolder_SetPropertyName(This, propertyName) \
    ((This)->lpVtbl->SetPropertyName(This, propertyName))

#define IPropertyValuesHolder_GetPropertyName(This) \
    ((This)->lpVtbl->GetPropertyName(This))

#define IPropertyValuesHolder_SetByteValues(This, values, count) \
    ((This)->lpVtbl->SetByteValues(This, values, count))

#define IPropertyValuesHolder_SetShortValues(This, values, count) \
    ((This)->lpVtbl->SetShortValues(This, values, count))

#define IPropertyValuesHolder_SetColorRefValues(This, values, count) \
    ((This)->lpVtbl->SetColorRefValues(This, values, count))

#define IPropertyValuesHolder_SetFloatValues(This, values, count) \
    ((This)->lpVtbl->SetFloatValues(This, values, count))

#define IPropertyValuesHolder_SetIntValues(This, values, count) \
    ((This)->lpVtbl->SetIntValues(This, values, count))

#define IPropertyValuesHolder_SetLayoutSizeValues(This, values, count) \
    ((This)->lpVtbl->SetLayoutSizeValues(This, values, count))

#define IPropertyValuesHolder_SetPositionValues(This, values, count, valueSize) \
    ((This)->lpVtbl->SetPositionValues(This, values, count, valueSize))

#define IPropertyValuesHolder_GetAnimatedValue(This, fraction, pValue) \
    ((This)->lpVtbl->GetAnimatedValue(This, fraction, pValue))

#define IPropertyValuesHolder_GetValueType(This) \
    ((This)->lpVtbl->GetValueType(This))

#define IPropertyValuesHolder_GetValueSize(This) \
    ((This)->lpVtbl->GetValueSize(This))

#define IPropertyValuesHolder_GetStartValue(This, pValue) \
    ((This)->lpVtbl->GetStartValue(This, pValue))

#define IPropertyValuesHolder_GetEndValue(This, pValue) \
    ((This)->lpVtbl->GetEndValue(This, pValue))

#define IPropertyValuesHolder_Fraction2Index(This, fraction, idx) \
    ((This)->lpVtbl->Fraction2Index(This, fraction, idx))

#define IPropertyValuesHolder_Fraction2FrameIndex(This, fraction) \
    ((This)->lpVtbl->Fraction2FrameIndex(This, fraction))

#define IPropertyValuesHolder_GetValueByIndex(This, index, pValue, valueSize) \
    ((This)->lpVtbl->GetValueByIndex(This, index, pValue, valueSize))

#define IPropertyValuesHolder_GetKeyframeCount(This) \
    ((This)->lpVtbl->GetKeyframeCount(This))

#define IPropertyValuesHolder_SetKeyFrameWeights(This, weights, count) \
    ((This)->lpVtbl->SetKeyFrameWeights(This, weights, count))

#define IPropertyValuesHolder_GetKeyFrameWeights(This, weights, count) \
    ((This)->lpVtbl->GetKeyFrameWeights(This, weights, count))

/** IPropertyAnimator C API Macros (IValueAnimator base interface) */
#define IPropertyAnimator_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IPropertyAnimator_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IPropertyAnimator_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

/** IPropertyAnimator specific interface macros */
#define IPropertyAnimator_GetTarget(This) \
    ((This)->lpVtbl->GetTarget(This))

#define IPropertyAnimator_SetTarget(This, target) \
    ((This)->lpVtbl->SetTarget(This, target))

#define IPropertyAnimator_SetPropertyValuesHolder(This, pHolder) \
    ((This)->lpVtbl->SetPropertyValuesHolder(This, pHolder))

#define IPropertyAnimator_SetPropertyValuesHolders(This, pHolders, count) \
    ((This)->lpVtbl->SetPropertyValuesHolders(This, pHolders, count))

#define IPropertyAnimator_GetPropertyValuesHolderByName(This, propertyName) \
    ((This)->lpVtbl->GetPropertyValuesHolderByName(This, propertyName))

#define IPropertyAnimator_GetPropertyValuesHolderByIndex(This, index) \
    ((This)->lpVtbl->GetPropertyValuesHolderByIndex(This, index))

#define IPropertyAnimator_GetPropertyValuesHolderCount(This) \
    ((This)->lpVtbl->GetPropertyValuesHolderCount(This))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IPropertyAnimator ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_AddRef(soui_IPropertyAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_Release(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_OnFinalRelease(soui_IPropertyAnimator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyAnimator_IsClass(soui_IPropertyAnimator *self, const char * lpszName);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_GetClassNameList(soui_IPropertyAnimator *self, void * ppClassNameList, soui_int32 nMaxCount);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IPropertyAnimator_GetObjectClass(soui_IPropertyAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_GetObjectType(soui_IPropertyAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_GetID(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_SetID(soui_IPropertyAnimator *self, soui_int32 nID);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IPropertyAnimator_GetName(soui_IPropertyAnimator *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IPropertyAnimator_GetNameA(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_SetName(soui_IPropertyAnimator *self, const char * pszName);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyAnimator_InitFromXml(soui_IPropertyAnimator *self, soui_IXmlNode * xmlNode);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_OnInitFinished(soui_IPropertyAnimator *self, soui_IXmlNode * xmlNode);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IPropertyAnimator_ISetAttribute(soui_IPropertyAnimator *self, const soui_IStringW * strAttribName, const soui_IStringW * strValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IPropertyAnimator_SetAttributeA(soui_IPropertyAnimator *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IPropertyAnimator_SetAttribute(soui_IPropertyAnimator *self, const char * pszAttr, const char * pszValue, soui_bool bLoading);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyAnimator_GetAttribute(soui_IPropertyAnimator *self, const char * strAttr, soui_IStringW * pValue);
SOUI_CAPI soui_result SOUI_CAPI_CALL soui_IPropertyAnimator_AfterAttribute(soui_IPropertyAnimator *self, const char * pszAttr, const char * pszValue, soui_bool bLoading, soui_result hr);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_SetAttrHandler(soui_IPropertyAnimator *self, soui_fun_attr_handler attrHandler);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_setDuration(soui_IPropertyAnimator *self, soui_int32 duration);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_getDuration(soui_IPropertyAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_getTotalDuration(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_setCurrentPlayTime(soui_IPropertyAnimator *self, soui_int32 playTime);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_setCurrentFraction(soui_IPropertyAnimator *self, float fraction);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_getCurrentPlayTime(soui_IPropertyAnimator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_getStartDelay(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_setStartDelay(soui_IPropertyAnimator *self, soui_int32 startDelay);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_setRepeatCount(soui_IPropertyAnimator *self, soui_int32 value);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_getRepeatCount(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_setRepeatMode(soui_IPropertyAnimator *self, soui_RepeatMode value);
SOUI_CAPI soui_RepeatMode SOUI_CAPI_CALL soui_IPropertyAnimator_getRepeatMode(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_addUpdateListener(soui_IPropertyAnimator *self, soui_IAnimatorUpdateListener * listener);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_removeAllUpdateListeners(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_removeUpdateListener(soui_IPropertyAnimator *self, soui_IAnimatorUpdateListener * listener);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_setInterpolator(soui_IPropertyAnimator *self, soui_IInterpolator * value);
SOUI_CAPI soui_IInterpolator * SOUI_CAPI_CALL soui_IPropertyAnimator_getInterpolator(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_addListener(soui_IPropertyAnimator *self, soui_IAnimatorListener * p);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_removeListener(soui_IPropertyAnimator *self, soui_IAnimatorListener * p);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_start(soui_IPropertyAnimator *self, soui_ITimelineHandlersMgr * pContainer);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_end(soui_IPropertyAnimator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyAnimator_isRunning(soui_IPropertyAnimator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyAnimator_isStarted(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_reverse(soui_IPropertyAnimator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyAnimator_commitAnimationFrame(soui_IPropertyAnimator *self, soui_uint64 frameTime);
SOUI_CAPI float SOUI_CAPI_CALL soui_IPropertyAnimator_getAnimatedFraction(soui_IPropertyAnimator *self);
SOUI_CAPI soui_IValueAnimator * SOUI_CAPI_CALL soui_IPropertyAnimator_clone(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_copy(soui_IPropertyAnimator *self, const soui_IValueAnimator * src);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_onEvaluateValue(soui_IPropertyAnimator *self, float fraction);
SOUI_CAPI soui_ITimelineHandler * SOUI_CAPI_CALL soui_IPropertyAnimator_GetTimelineHandler(soui_IPropertyAnimator *self);
SOUI_CAPI void * SOUI_CAPI_CALL soui_IPropertyAnimator_GetUserData(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_SetUserData(soui_IPropertyAnimator *self, void * pUserData);
SOUI_CAPI soui_IWindow * SOUI_CAPI_CALL soui_IPropertyAnimator_GetTarget(soui_IPropertyAnimator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_SetTarget(soui_IPropertyAnimator *self, soui_IWindow * target);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_SetPropertyValuesHolder(soui_IPropertyAnimator *self, soui_IPropertyValuesHolder * pHolder);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyAnimator_SetPropertyValuesHolders(soui_IPropertyAnimator *self, soui_IPropertyValuesHolder ** pHolders, soui_int32 count);
SOUI_CAPI soui_IPropertyValuesHolder * SOUI_CAPI_CALL soui_IPropertyAnimator_GetPropertyValuesHolderByName(soui_IPropertyAnimator *self, const char * propertyName);
SOUI_CAPI soui_IPropertyValuesHolder * SOUI_CAPI_CALL soui_IPropertyAnimator_GetPropertyValuesHolderByIndex(soui_IPropertyAnimator *self, soui_int32 index);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyAnimator_GetPropertyValuesHolderCount(soui_IPropertyAnimator *self);

/* ===== IPropertyValuesHolder ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyValuesHolder_AddRef(soui_IPropertyValuesHolder *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyValuesHolder_Release(soui_IPropertyValuesHolder *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_OnFinalRelease(soui_IPropertyValuesHolder *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_SetPropertyName(soui_IPropertyValuesHolder *self, const char * propertyName);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_IPropertyValuesHolder_GetPropertyName(soui_IPropertyValuesHolder *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_SetByteValues(soui_IPropertyValuesHolder *self, const soui_uint8 * values, soui_int32 count);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_SetShortValues(soui_IPropertyValuesHolder *self, const soui_int16 * values, soui_int32 count);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_SetColorRefValues(soui_IPropertyValuesHolder *self, const soui_uint32 * values, soui_int32 count);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_SetFloatValues(soui_IPropertyValuesHolder *self, const float * values, soui_int32 count);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_SetIntValues(soui_IPropertyValuesHolder *self, const soui_int32 * values, soui_int32 count);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_SetLayoutSizeValues(soui_IPropertyValuesHolder *self, const void * values, soui_int32 count);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_SetPositionValues(soui_IPropertyValuesHolder *self, const void * values, soui_int32 count, soui_int32 valueSize);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyValuesHolder_GetAnimatedValue(soui_IPropertyValuesHolder *self, float fraction, void * pValue);
SOUI_CAPI soui_PROP_TYPE SOUI_CAPI_CALL soui_IPropertyValuesHolder_GetValueType(soui_IPropertyValuesHolder *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyValuesHolder_GetValueSize(soui_IPropertyValuesHolder *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_GetStartValue(soui_IPropertyValuesHolder *self, void * pValue);
SOUI_CAPI void SOUI_CAPI_CALL soui_IPropertyValuesHolder_GetEndValue(soui_IPropertyValuesHolder *self, void * pValue);
SOUI_CAPI float SOUI_CAPI_CALL soui_IPropertyValuesHolder_Fraction2Index(soui_IPropertyValuesHolder *self, float fraction, soui_int32 * idx);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyValuesHolder_Fraction2FrameIndex(soui_IPropertyValuesHolder *self, float fraction);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyValuesHolder_GetValueByIndex(soui_IPropertyValuesHolder *self, soui_int32 index, void * pValue, soui_int32 valueSize);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IPropertyValuesHolder_GetKeyframeCount(soui_IPropertyValuesHolder *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyValuesHolder_SetKeyFrameWeights(soui_IPropertyValuesHolder *self, const float * weights, soui_int32 count);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IPropertyValuesHolder_GetKeyFrameWeights(soui_IPropertyValuesHolder *self, float * weights, soui_int32 count);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SPROPERTY_VALUES_HOLDER_CAPI_H__ */
