#include "stdafx.h"
#include <valueAnimator/SAnimatorSet.h>
#include <valueAnimator/SValueAnimator.h>

// 一、SAnimatorSet：控制播放顺序
void CMyDlg::PlaySequence(IWindow *pTarget)
{
    m_propSet.Attach(new SAnimatorSet());
    m_propSet->SetPlayMode(SEQUENCE);

    SAutoRefPtr<IValueAnimator> p1(SPropertyAnimator::ofFloat(
        pTarget, WindowProperty::ALPHA, alphaValues, 2), FALSE);
    SAutoRefPtr<IValueAnimator> p2(SPropertyAnimator::ofPosition(
        pTarget, LayoutProperty::POSITION, positions, ARRAYSIZE(positions), sizeof(AnchorPos)), FALSE);

    m_propSet->AddAnimator(p1);
    m_propSet->AddAnimatorAfter(p2, p1);  // p2 在 p1 之后
    m_propSet->start(this);               // this = ITimelineHandlersMgr（宿主窗口）
}

// 重复播放前结束上一轮，避免动画叠加。
void CMyDlg::RestartSequence(IWindow *pTarget)
{
    if (m_propSet) {
        m_propSet->end();
        m_propSet->RemoveAllAnimators();
    }
    PlaySequence(pTarget);
}

// 二、SAnimatorGroup：只关心"全部完成"
void CMyDlg::MoveAllCards(SSpriteCard **cards, int count, int groupId)
{
    SAutoRefPtr<IAnimatorGroup> group(new SAnimatorGroup(groupId), FALSE);
    group->SetListener(this);                  // 实现 IAnimatorGroupListerer
    for (int i = 0; i < count; ++i) {
        AnchorPos toPos = m_theme.GetAnchorPos(AnchorName::kCardCenter);
        group->AddAnimator(Util::MoveSpriteTo(cards[i], toPos, SPEED_POSTCARD));
    }
    m_animatorGroupList.AddTail(group);        // group 必须长生命周期持有
}

void CMyDlg::OnAnimatorGroupEnd(IAnimatorGroup *pGroup, int nID)
{
    for (SPOSITION it = m_animatorGroupList.GetHeadPosition(); it;) {
        SPOSITION pos = it;
        if (m_animatorGroupList.GetNext(it) == pGroup) {
            m_animatorGroupList.RemoveAt(pos);
            break;
        }
    }
    // 按 nID 分派业务，例如 AGID_POSTCARD_DONE -> onBottomCardsExtended()
}
