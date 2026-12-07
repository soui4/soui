/**
* @file       TestLvAdapter.c
* @brief      纯 C 实现的 ILvAdapter（配合 capi 宏）
*
* Describe   适配器是 C 接口里"手写虚表"的典型例子：
*               - 结构体第一个成员是 ILvAdapter，用指针相减取回自身
*               - AddRef / Release 手工管理引用计数
*               - 数据变化时通过 ILvDataSetObserver_onChanged 通知列表刷新
*               - getView 用 IWindow_FindIChildByName + IWindow_SetWindowText
*                 填充新版三列模板（标题 / 副标题 / 状态）
*/
#include "TestLvAdapter.h"
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <tchar.h>

/* 由 ILvAdapter* 反推 TestLvAdapter*。*/
#define TESTLV_FROM(p) ((TestLvAdapter *)((char *)(p) - offsetof(TestLvAdapter, adapter)))

static long WINAPI TestLvAdapter_AddRef(ILvAdapter *pObj)
{
    return ++TESTLV_FROM(pObj)->nRefs;
}

static long WINAPI TestLvAdapter_Release(ILvAdapter *pObj)
{
    TestLvAdapter *pThis = TESTLV_FROM(pObj);
    long nRet = --pThis->nRefs;
    if (nRet == 0)
    {
        if (pThis->obz)
        {
            ILvDataSetObserver_Release(pThis->obz);
            pThis->obz = NULL;
        }
        free(pThis);
    }
    return nRet;
}

static void WINAPI TestLvAdapter_OnFinalRelease(ILvAdapter *pObj)
{
    (void)pObj; /* Release 里已完成清理；虚表要求保留这个入口。*/
}

static void WINAPI TestLvAdapter_registerDataSetObserver(ILvAdapter *pObj,
                                                         ILvDataSetObserver *observer)
{
    TestLvAdapter *pThis = TESTLV_FROM(pObj);
    if (!pThis->obz && observer)
    {
        pThis->obz = observer;
        ILvDataSetObserver_AddRef(observer);
    }
}

static void WINAPI TestLvAdapter_unregisterDataSetObserver(ILvAdapter *pObj,
                                                           ILvDataSetObserver *observer)
{
    TestLvAdapter *pThis = TESTLV_FROM(pObj);
    if (pThis->obz == observer)
    {
        pThis->obz = NULL;
        ILvDataSetObserver_Release(observer);
    }
}

static int WINAPI TestLvAdapter_getCount(ILvAdapter *pObj)
{
    return TESTLV_FROM(pObj)->nItems;
}

/** 列表项复用：首次用 XML 模板初始化，随后按位置刷新三处文本。*/
static void WINAPI TestLvAdapter_getView(ILvAdapter *pObj, int position,
                                         IWindow *pItem, IXmlNode *xmlTemplate)
{
    TCHAR szTitle[64];
    TCHAR szSub[64];
    IWindow *pTitle;
    IWindow *pSub;
    IWindow *pBadge;
    (void)pObj;

    if (IWindow_GetChildrenCount(pItem) == 0)
        IWindow_InitFromXml(pItem, xmlTemplate);

    pTitle = IWindow_FindIChildByName(pItem, L"txt_test");
    pSub   = IWindow_FindIChildByName(pItem, L"txt_sub");
    pBadge = IWindow_FindIChildByName(pItem, L"txt_badge");

    _stprintf(szTitle, _T("Item %02d"), position + 1);
    _stprintf(szSub, _T("C API  ·  ILvAdapter  ·  #%d"), position + 1);
    if (pTitle)
        IWindow_SetWindowText(pTitle, szTitle);
    if (pSub)
        IWindow_SetWindowText(pSub, szSub);
    if (pBadge)
        IWindow_SetWindowText(pBadge,
            (position % 3 == 0) ? _T("ACTIVE") : _T("READY"));
}

static int WINAPI TestLvAdapter_getItemViewType(ILvAdapter *pObj, int position, DWORD dwState)
{
    (void)pObj; (void)position; (void)dwState;
    return 0;
}

static int WINAPI TestLvAdapter_getViewTypeCount(ILvAdapter *pObj)
{
    (void)pObj;
    return 1;
}

static void WINAPI TestLvAdapter_getViewDesiredSize(ILvAdapter *pObj, SIZE *ret,
                                                    int position, IWindow *pItem,
                                                    int wid, int hei)
{
    (void)pObj; (void)position;
    IWindow_GetDesiredSize(pItem, ret, wid, hei);
}

static BOOL WINAPI TestLvAdapter_isEmpty(ILvAdapter *pObj)
{
    return TestLvAdapter_getCount(pObj) == 0;
}

/** IStringW 没有对应 capi 宏，这一处保留直接虚表调用。*/
static void WINAPI TestLvAdapter_getItemDesc(ILvAdapter *pObj, int position, IStringW *pDesc)
{
    (void)pObj; (void)position;
    pDesc->lpVtbl->Assign(pDesc, L"demo item");
}

static void WINAPI TestLvAdapter_InitByTemplate(ILvAdapter *pObj, IXmlNode *xmlTemplate)
{
    (void)pObj; (void)xmlTemplate;
}

static HRESULT WINAPI TestLvAdapter_QueryInterface(ILvAdapter *pObj, REFGUID id,
                                                   IObjRef **ppObj)
{
    (void)pObj; (void)id; (void)ppObj;
    return E_NOINTERFACE;
}

static ILvAdapterVtbl vtblTestLv = {
    TestLvAdapter_AddRef,
    TestLvAdapter_Release,
    TestLvAdapter_OnFinalRelease,
    TestLvAdapter_registerDataSetObserver,
    TestLvAdapter_unregisterDataSetObserver,
    TestLvAdapter_getCount,
    TestLvAdapter_getView,
    TestLvAdapter_getItemViewType,
    TestLvAdapter_getViewTypeCount,
    TestLvAdapter_getViewDesiredSize,
    TestLvAdapter_isEmpty,
    TestLvAdapter_getItemDesc,
    TestLvAdapter_InitByTemplate,
    TestLvAdapter_QueryInterface
};

BOOL TestLvAdapter_Init(ILvAdapter **ppAdapter)
{
    TestLvAdapter *pAdapter = (TestLvAdapter *)calloc(1, sizeof(TestLvAdapter));
    if (!pAdapter)
        return FALSE;

    pAdapter->adapter.lpVtbl = &vtblTestLv;
    pAdapter->nRefs = 1;
    pAdapter->nItems = 5;
    *ppAdapter = &pAdapter->adapter;
    return TRUE;
}

void TestLvAdapter_notifyChanged(ILvAdapter *pObj)
{
    ILvDataSetObserver *obz = TESTLV_FROM(pObj)->obz;
    if (obz)
        ILvDataSetObserver_onChanged(obz);
}

void TestLvAdapter_notifyInvalidated(ILvAdapter *pObj)
{
    ILvDataSetObserver *obz = TESTLV_FROM(pObj)->obz;
    if (obz)
        ILvDataSetObserver_onInvalidated(obz);
}

void TestLvAdapter_notifyItemChanged(ILvAdapter *pObj, int iItem)
{
    ILvDataSetObserver *obz = TESTLV_FROM(pObj)->obz;
    if (obz)
        ILvDataSetObserver_OnItemChanged(obz, iItem);
}

void TestLvAdapter_Add(ILvAdapter *pObj)
{
    TESTLV_FROM(pObj)->nItems++;
    TestLvAdapter_notifyChanged(pObj);
}

void TestLvAdapter_Clean(ILvAdapter *pObj)
{
    TESTLV_FROM(pObj)->nItems = 0;
    TestLvAdapter_notifyChanged(pObj);
}
