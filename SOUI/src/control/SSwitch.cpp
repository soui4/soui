#include <souistd.h>
#include "control/SSwitch.h"

SNSBEGIN

SSwitch::SSwitch()
    : m_pSkin(GETBUILTINSKIN(SKIN_SYS_SWITCH_BG))
    , m_pSkinForce(GETBUILTINSKIN(SKIN_SYS_SWITCH))
    , m_animator(NULL)
    , m_bPendingToggle(FALSE)
{
    m_animator.Attach(SApplication::getSingletonPtr()->CreateValueAnimatorByName(SFloatAnimator::GetClassName()));
    m_animator->setDuration(200);
    m_animator->addListener(this);
    m_animator->addUpdateListener(this);
}

SSwitch::~SSwitch()
{
}

void SSwitch::onAnimationEnd(IValueAnimator *pAnimator)
{
    SLOGI2("switch") << "fraction:" << pAnimator->getAnimatedFraction();
    SetCheck(!pAnimator->GetID());
    if (m_bPendingToggle)
    {
        // 当前动画结束后再启动积压的那一次 toggle。不能在 onAnimationEnd 里同步
        // start 同一个 animator：endAnimation 收尾还会 removeAnimationCallback，
        // 会把新注册的 timeline 回调摘掉，所以延到下一拍定时器里启动。
        SetTimer(1, 1);
    }
}

void SSwitch::OnTimer(char cTimerID)
{
    if (cTimerID != 1)
        return;
    KillTimer(1);
    if (!m_bPendingToggle)
        return;
    m_bPendingToggle = FALSE;
    // DoToggle 若发现动画仍在跑，会重新记下这次积压，并在该动画结束时再排一拍。
    DoToggle();
}

void SSwitch::DoToggle()
{
    if (!m_animator || !GetContainer())
        return;
    // 动画期间只积压一次 toggle：当前动画完整播完后自动再触发一次；
    // 已有积压事件时继续输入直接丢弃，避免高频点击把状态队列无限拉长。
    // 鼠标和键盘必须走同一条路径：运行中直接 start 同一个 animator 会重置
    // 进度并重复注册 timeline 回调，而 IsChecked() 在动画结束前还是旧值。
    if (m_animator->isRunning())
    {
        if (!m_bPendingToggle)
            m_bPendingToggle = TRUE;
        return;
    }
    if (m_bPendingToggle)
        return; // 已排队等待下一拍启动，新的输入直接丢弃
    m_animator->SetID(IsChecked());
    m_animator->start(GetContainer());
}

void SSwitch::onAnimationUpdate(IValueAnimator *pAnimator)
{
    Invalidate();
}

void SSwitch::OnPaint(IRenderTarget *pRT)
{
    CRect rcWnd = GetWindowRect();
    if (m_pSkin)
        m_pSkin->DrawByState(pRT, rcWnd, 0);
    if (!m_pSkinForce)
        return;
    SIZE skSize = m_pSkinForce->GetSkinSize();
    int dwSpace = rcWnd.Width() - skSize.cx;
    CRect rcDst;
    rcDst.top = 0;
    rcDst.bottom = skSize.cy;
    if (m_animator->isRunning())
    {
        float fac = m_animator->getAnimatedFraction();
        if (m_animator->GetID() == 0) // uncheck to check
        {
            rcDst.left = 0;
            rcDst.right = skSize.cx;
            rcDst.OffsetRect((int)(fac * (rcWnd.Width() - skSize.cx)), 0);
        }
        else // check to uncheck
        {
            rcDst.right = rcWnd.Width();
            rcDst.left = rcDst.right - skSize.cx;
            rcDst.OffsetRect(-(int)(fac * (rcWnd.Width() - skSize.cx)), 0);
        }
        rcDst.OffsetRect(rcWnd.TopLeft());

        BYTE alpha2 = (BYTE)(fac * 255);
        BYTE alpha1 = 255 - alpha2;

        DWORD dwState = GetState();
        m_pSkinForce->DrawByState2(pRT, rcDst, dwState, alpha1);
        dwState ^= WndState_Check;
        m_pSkinForce->DrawByState2(pRT, rcDst, dwState, alpha2);
    }
    else
    {
        rcDst.left = 0;
        rcDst.right = skSize.cx;
        if (IsChecked())
        {
            rcDst.OffsetRect(rcWnd.Width() - skSize.cx, 0);
        }
        rcDst.OffsetRect(rcWnd.TopLeft());
        m_pSkinForce->DrawByState(pRT, rcDst, GetState());
    }
}

void SSwitch::GetDesiredSize(SIZE *ret, int wid, int hei)
{
    if (m_pSkin)
        *ret = m_pSkin->GetSkinSize();
    else
        __baseCls::GetDesiredSize(ret, wid, hei);
}

void SSwitch::OnLButtonUp(UINT nFlags, CPoint point)
{
    if (!(GetState() & WndState_PushDown))
        return;
    ReleaseCapture();
    ModifyState(0, WndState_PushDown, TRUE);
    DoToggle();
}

void SSwitch::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == VK_SPACE)
    {
        // 与鼠标抬起共用 DoToggle：空格快速连按同样按"动画中最多积压一次"处理。
        DoToggle();
    }
    else if (nChar == VK_ESCAPE)
    {
        SetMsgHandled(FALSE);
    }
}

HRESULT SSwitch::OnAttrAnimator(const SStringW &value, BOOL bLoading)
{
    m_animator.Attach(SApplication::getSingletonPtr()->LoadValueAnimator(S_CW2T(value)));
    m_animator->addListener(this);
    m_animator->addUpdateListener(this);
    return S_FALSE;
}

HRESULT SSwitch::OnAttrCheck(const SStringW &strValue, BOOL bLoading)
{
    SetCheck(STRINGASBOOL(strValue));
    return bLoading ? S_OK : S_FALSE;
}

void SSwitch::OnScaleChanged(int scale)
{
    SWindow::OnScaleChanged(scale);
    GetScaleSkin(m_pSkin, scale);
    GetScaleSkin(m_pSkinForce, scale);
}
SNSEND