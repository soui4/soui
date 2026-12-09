#include "stdafx.h"
#include <core/SWnd.h>
#include <valueAnimator/SPropertyAnimator.h>
#include "animator_lifetime.h"

// 目标：改变真实布局宽度；dp 单位显式写出，避免 defUnit 变化导致尺寸漂移。
void CMyDlg::AnimateWidth(SWindow *pTarget, float fromDp, float toDp, long duration)
{
    if (!pTarget || !pTarget->GetContainer())
        return;

    SLayoutSize values[] = { SLayoutSize(fromDp, SOUI::dp), SLayoutSize(toDp, SOUI::dp) };
    SAutoRefPtr<IValueAnimator> animator(
        SPropertyAnimator::ofLayoutSize(pTarget, LayoutProperty::WIDTH, values, ARRAYSIZE(values)), FALSE);
    animator->setDuration(duration);
    animator->setInterpolator(NULL); // 线性；需要缓动时换成 SInterpolatorImpl 的实现
    animator->SetID(ANI_RESIZE);
    s_animMgr.StartAnimator(animator, pTarget); // 先 end 旧动画，再 addListener + start(container)
}

// 目标：棋子/卡牌沿锚点路径移动并同时淡出。
void CMyDlg::AnimateMoveAndFade(SWindow *pTarget, const AnchorPos &from, const AnchorPos &to, long duration)
{
    if (!pTarget || !pTarget->GetContainer())
        return;

    AnchorPos positions[] = { from, to };
    BYTE alphas[] = { 255, 0 };
    SAutoRefPtr<IPropertyValuesHolder> posHolder(
        SPropertyValuesHolder::ofPosition(LayoutProperty::POSITION, positions, ARRAYSIZE(positions), sizeof(AnchorPos)), FALSE);
    SAutoRefPtr<IPropertyValuesHolder> alphaHolder(
        SPropertyValuesHolder::ofByte(WindowProperty::ALPHA, alphas, ARRAYSIZE(alphas)), FALSE);
    IPropertyValuesHolder *holders[] = { posHolder, alphaHolder };

    SAutoRefPtr<IValueAnimator> animator(
        SPropertyAnimator::ofPropertyValuesHolder(pTarget, holders, ARRAYSIZE(holders)), FALSE);
    animator->setDuration(duration);
    animator->SetID(ANI_MOVE_AND_FADE);
    s_animMgr.StartAnimator(animator, pTarget);
}

// 关闭动画时不要取消业务逻辑：end() 跳到终态并照常触发 onAnimationEnd。
void CMyDlg::DisableAnimations(SWindow *pTarget)
{
    s_animMgr.EndTargetAnimator(pTarget);
}
