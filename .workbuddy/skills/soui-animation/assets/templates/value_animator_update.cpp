#include "stdafx.h"
#include <valueAnimator/SValueAnimator.h>

// 纯数值动画：进度条/计数器等"只有数值在变"的场景。
// 成员：SAutoRefPtr<SIntAnimator> m_valueAni;
void CProgressCtrl::InitValueAnimator()
{
    m_valueAni.Attach(new SIntAnimator());
    m_valueAni->setDuration(200);
    m_valueAni->addUpdateListener(this);
    m_valueAni->addListener(this);
}

void CProgressCtrl::SetProgressAnimated(int nFrom, int nTo)
{
    if (!GetContainer())
        return;
    if (m_valueAni->isRunning())
        m_valueAni->end();          // 复用前结束上一轮
    m_valueAni->setRange(nFrom, nTo);
    m_valueAni->SetID(ANI_PROGRESS);
    m_valueAni->start(GetContainer());
}

void CProgressCtrl::onAnimationUpdate(IValueAnimator *pAnimator)
{
    if (pAnimator != m_valueAni)
        return;
    int nValue = m_valueAni->getValue();   // 每帧最新值
    // 用 nValue 刷新自绘状态，保持回调轻量。
    Invalidate();
}

void CProgressCtrl::onAnimationStart(IValueAnimator *) {}
void CProgressCtrl::onAnimationEnd(IValueAnimator *) {}
void CProgressCtrl::onAnimationRepeat(IValueAnimator *) {}

void CProgressCtrl::OnDestroy()
{
    if (m_valueAni) {
        m_valueAni->end();
        m_valueAni->removeAllUpdateListeners();
        m_valueAni->removeListener(this);
    }
    __super::OnDestroy();
}
