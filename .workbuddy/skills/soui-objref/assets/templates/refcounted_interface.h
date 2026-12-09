#pragma once
// 自定义 IObjRef 接口与实现类的骨架。
// 替换 IMyCallback / CMyCallback / 方法签名即可；引用计数部分不要手写。
#include <interface/obj-ref-i.h>
#include <helper/obj-ref-impl.hpp>

SNSBEGIN

#undef INTERFACE
#define INTERFACE IMyCallback
DECLARE_INTERFACE_(IMyCallback, IObjRef)
{
    STDMETHOD_(void, OnResult)(THIS_ int nCode, LPCWSTR pszMessage) PURE;
    STDMETHOD_(BOOL, IsCancelled)(THIS) SCONST PURE;
};

// 单接口实现：TObjRefImpl<接口> 即可。构造后 m_cRef == 1。
class CMyCallback : public TObjRefImpl<IMyCallback>
{
public:
    CMyCallback() : m_bCancelled(FALSE) {}

    STDMETHOD_(void, OnResult)(THIS_ int nCode, LPCWSTR pszMessage) override
    {
        if (m_bCancelled)
            return;
        // 业务处理：保持轻量，不要在这里 Release 自己。
    }

    STDMETHOD_(BOOL, IsCancelled)(THIS) SCONST override
    {
        return m_bCancelled;
    }

    void Cancel() { m_bCancelled = TRUE; }

private:
    BOOL m_bCancelled;
};

// 多接口实现：用 TObjRefImpl2<主接口, 实现类> 保证 delete 的类型正确。
/*
class CMyHandler : public TObjRefImpl2<IMyCallback, CMyHandler>,
                   public IOtherInterface
{
    ...
};
*/

// 调用方用法（在 .cpp 中）：
//   SAutoRefPtr<IMyCallback> cb;
//   cb.Attach(new CMyCallback());          // 接管 new 的初始引用
//   // 或 SAutoRefPtr<IMyCallback> cb(new CMyCallback(), FALSE);
//   PostTask(cb);                          // 按值传，自动 AddRef

SNSEND
