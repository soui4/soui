#pragma once
// 覆写 OnFinalRelease 的骨架：销毁前做清理，然后必须自己 delete this。
// 参考 SOUI/src/core/SWnd.cpp:672 的 SWindow::OnFinalRelease。
#include <interface/obj-ref-i.h>
#include <helper/obj-ref-impl.hpp>

SNSBEGIN

class CResourceOwner : public TObjRefImpl<IObjRef>
{
public:
    CResourceOwner() : m_pLoop(NULL) {}

    // 依赖对象通过 Attach 接管 new 的初始引用。
    void SetLoop(ITaskLoop *pLoop)
    {
        m_pLoop.Attach(pLoop);
    }

    STDMETHOD_(void, OnFinalRelease)(THIS) override
    {
        // 1. 先停止后台/断开回调，避免析构过程中再收到事件。
        if (m_pLoop)
            m_pLoop->stop();

        // 2. 退订事件、清空外部持有的裸指针。
        //    UnsubscribeAll();

        // 3. 释放成员智能指针（析构函数不会自动走到，因为这里 delete this）。
        m_pLoop.Release();

        // 4. 必须删除自己；否则对象永远不释放。
        delete this;
    }

private:
    SAutoRefPtr<ITaskLoop> m_pLoop;
};

// 若类继承多个接口，改用 TObjRefImpl2 并在其覆盖版本中做同样清理：
// class CMultiOwner : public TObjRefImpl2<IMyInterface, CMultiOwner>, public IListener
// {
//     STDMETHOD_(void, OnFinalRelease)(THIS) override
//     {
//         Cleanup();
//         delete this;   // static_cast<CMultiOwner*>(this) 由 TObjRefImpl2 处理
//     }
// };

SNSEND
