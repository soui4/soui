#pragma once
#include <core/SWnd.h>
#include <valueAnimator/SPropertyAnimator.h>

// 与 games/junqi/client/utils.cpp、games/upgrade/client/SSpriteCard.cpp 同构。
// 职责：同一目标只允许一个动画；目标销毁或动画结束时清理映射。
class CAnimatorMgr : public IAnimatorListener {
    typedef SMap<IWindow *, SAutoRefPtr<IValueAnimator> > AnimatorMap;

public:
    void StartAnimator(IValueAnimator *pAnimator, IWindow *pTarget)
    {
        if (!pAnimator || !pTarget)
            return;
        EndTargetAnimator(pTarget);              // 先结束旧动画，避免抢同一属性
        pAnimator->addListener(this);
        m_mapAnimators[pTarget] = pAnimator;
        auto slot = Subscriber(&CAnimatorMgr::OnTargetDestroy, this);
        pTarget->SubscribeEvent(EventSwndDestroy::EventID, &slot);
        pAnimator->start(pTarget->GetContainer()); // 目标必须已入树
    }

    BOOL EndTargetAnimator(IWindow *pTarget)
    {
        AnimatorMap::CPair *pPair = m_mapAnimators.Lookup(pTarget);
        if (!pPair)
            return FALSE;
        pPair->m_value->end();                    // 触发 onAnimationEnd 统一清理
        return TRUE;
    }

    void EndAll()
    {
        SPOSITION pos = m_mapAnimators.GetStartPosition();
        while (pos) {
            AnimatorMap::CPair *pPair = m_mapAnimators.GetNext(pos);
            pPair->m_value->end();
        }
    }

protected:
    BOOL OnTargetDestroy(IEvtArgs *e)
    {
        IWindow *pTarget = (IWindow *)e->Sender();
        m_mapAnimators.RemoveKey(pTarget);
        return TRUE;
    }

    void onAnimationStart(IValueAnimator *) override {}
    void onAnimationRepeat(IValueAnimator *) override {}
    void onAnimationEnd(IValueAnimator *pAnimator) override
    {
        IPropertyAnimator *pProp = sobj_cast<IPropertyAnimator>(pAnimator);
        if (!pProp)
            return;
        IWindow *pTarget = pProp->GetTarget();
        auto slot = Subscriber(&CAnimatorMgr::OnTargetDestroy, this);
        pTarget->UnsubscribeEvent(EventSwndDestroy::EventID, &slot);
        m_mapAnimators.RemoveKey(pTarget);
    }

private:
    AnimatorMap m_mapAnimators;
};

static CAnimatorMgr s_animMgr;
