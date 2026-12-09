// IObject 体系内的类型转换与引用托管。
// 前提：只有 IObject 派生类型才能 sobj_cast；IResProvider 等纯 IObjRef 接口请用 static_cast。
#include "stdafx.h"

void ConvertAndKeep(IObject *pObj)
{
    // sobj_cast 做运行时类型检查，失败返回 NULL；不改变引用计数。
    IWindow *pWnd = sobj_cast<IWindow>(pObj);
    if (!pWnd)
        return;

    // pObj / pWnd 都是借用时就直接用；需要独立持有则默认构造 AddRef。
    SAutoRefPtr<IWindow> keep(pWnd);

    // 通过接口指针访问：operator-> 不 AddRef。
    keep->SetVisible(TRUE, FALSE);

    // 转换回其他接口时同样是裸指针，托管规则不变。
    IObject *pBack = static_cast<IObject *>(keep.Get());  // IWindow -> IObject 向上转换
    SAutoRefPtr<IObject> keepObj(pBack);   // 又建立一份独立引用
}

// 组件工厂返回的 IObjRef* 转回具体接口：用 static_cast，不用 C 风格强转智能指针地址。
void FromFactory(SComMgr2 &comMgr)
{
    IObjRef *raw = NULL;
    if (!comMgr.CreateTranslator(&raw) || !raw)
        return;

    SAutoRefPtr<ITranslator> trans;
    trans.Attach(static_cast<ITranslator *>(raw));   // raw 的 1 个引用归 trans 所有
}
