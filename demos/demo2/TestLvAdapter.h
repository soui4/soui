/**
* @file       TestLvAdapter.h
* @brief      纯 C 实现的 ILvAdapter：手写虚函数表 + 引用计数
*/
#pragma once
#include <windows.h>
#include <interface/SAdapter-i.h>
#include "soui_app.h"   /* 统一的 capi 宏入口（含 IPC 段的 C 兼容处理） */

typedef struct TestLvAdapter
{
    ILvAdapter adapter;             /* 必须是第一个成员：C 版"继承" */
    long nRefs;
    ILvDataSetObserver *obz;
    int nItems;
} TestLvAdapter;

BOOL TestLvAdapter_Init(ILvAdapter **ppAdapter);

void TestLvAdapter_notifyChanged(ILvAdapter *pAdapter);
void TestLvAdapter_notifyInvalidated(ILvAdapter *pAdapter);
void TestLvAdapter_notifyItemChanged(ILvAdapter *pAdapter, int iItem);

void TestLvAdapter_Add(ILvAdapter *pAdapter);
void TestLvAdapter_Clean(ILvAdapter *pAdapter);
