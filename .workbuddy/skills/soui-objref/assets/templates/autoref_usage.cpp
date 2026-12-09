// SAutoRefPtr 四类来源的综合示例。复制时按实际接口替换类型名。
#include "stdafx.h"
#include <helper/obj-ref-impl.hpp>

// 1. 工厂/new 返回：引用算在我头上 -> Attach / FALSE
void OwnedExamples(SouiFactory &fac, IApplication *pApp)
{
    SAutoRefPtr<IResProvider> provider(fac.CreateResProvider(RES_FILE), FALSE);
    SAutoRefPtr<ISkinPool> skinPool;
    skinPool.Attach(SUiDef::CreateSkinPool(TRUE));

    // 替换资源：Attach 会先 Release 旧的
    provider.Attach(fac.CreateResProvider(RES_PE));

    // 组件工厂输出参数：传空的 SAutoRefPtr
    SComMgr2 comMgr;
    SAutoRefPtr<IRenderFactory> render;
    SAutoRefPtr<IImgDecoderFactory> imgDec;
    if (comMgr.CreateRender_GDI((IObjRef**)&render) &&
        comMgr.CreateImgDecoder((IObjRef**)&imgDec))
    {
        render->SetImgDecoderFactory(imgDec);
    }

    // 多接口实现类不要强转智能指针地址
    IObjRef *raw = NULL;
    if (comMgr.CreateTaskLoop(&raw) && raw)
    {
        SAutoRefPtr<ITaskLoop> loop;
        loop.Attach(static_cast<ITaskLoop *>(raw));
    }
}

// 2. 借用指针：引用属于窗口树 -> 临时用裸指针，需延寿用默认构造
void BorrowedExamples(SWindow *pRoot)
{
    SWindow *pBtn = pRoot->FindChildByName(L"btn_ok");   // 借用，不 AddRef
    if (!pBtn)
        return;

    pBtn->SetVisible(TRUE, FALSE);                       // 事件内临时使用：裸指针即可

    SAutoRefPtr<IWindow> keep(pBtn);                     // 需要跨作用域：AddRef 一份
    // 错误示例：keep.Attach(pBtn);  // 会把树持有的引用也减掉，导致提前销毁
}

// 3. 按值返回与容器持有
SAutoRefPtr<IValueAnimator> MakeScaleAnimator(IWindow *pTarget)
{
    float values[] = { 1.0f, 1.2f };
    SAutoRefPtr<IValueAnimator> animator(
        SPropertyAnimator::ofFloat(pTarget, WindowProperty::SCALE, values, 2), FALSE);
    animator->setDuration(300);
    return animator;                                     // 按值返回，调用方得到一份引用
}

void ContainerExample(IWindow *pTarget)
{
    typedef SMap<IWindow *, SAutoRefPtr<IValueAnimator> > AnimatorMap;
    static AnimatorMap s_map;
    s_map[pTarget] = MakeScaleAnimator(pTarget);          // 容器持有引用
    // 目标销毁时：先 end() 再 s_map.Remove(pTarget)
}

// 4. 显式释放与所有权移交
void LifetimeExamples()
{
    SAutoRefPtr<ITaskLoop> loop;
    loop.Attach(CreateTaskLoopSomehow());
    loop->stop();
    loop.Release();                                      // 提前触发析构，变量变为 NULL

    SAutoRefPtr<IResProvider> p;
    p.Attach(CreateResProviderSomehow());
    IResProvider *raw = p.Detach();                      // 所有权交给调用方
    if (raw)
        raw->Release();                                  // 接手方负责释放
}
