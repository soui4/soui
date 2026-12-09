# 动画生命周期与目标清理

动画对象持有目标 `IWindow*`，目标可能比动画先销毁。三个 games 客户端共用同一套管理器模式（`games/*/client/utils.cpp` 与 upgrade 的 `SSpriteCard.cpp`），生成动画代码时照这个骨架。

## CMovingCardMgr 模式

职责：每个目标最多一个动画；动画结束或目标销毁时清理映射；新动画启动前先结束旧动画。

```cpp
class CMovingCardMgr : public IAnimatorListener {
    typedef SMap<IWindow *, SAutoRefPtr<IValueAnimator> > MovingCardMap;

public:
    void StartAnimator(IValueAnimator *ani, IWindow *pTarget)
    {
        EndTargetAnimator(pTarget);              // 1. 先结束旧动画
        ani->addListener(this);
        m_mapMovingCards[pTarget] = ani;
        auto slot = Subscriber(&CMovingCardMgr::OnTargetDestroy, this);
        pTarget->SubscribeEvent(EventSwndDestroy::EventID, &slot);
        ani->start(pTarget->GetContainer());      // 2. 时间线挂在目标容器
    }

    BOOL EndTargetAnimator(IWindow *pTarget)
    {
        MovingCardMap::CPair *pPair = m_mapMovingCards.Lookup(pTarget);
        if (!pPair) return FALSE;
        pPair->m_value->end();                    // 3. end 触发 onAnimationEnd 清理
        return TRUE;
    }

protected:
    BOOL OnTargetDestroy(IEvtArgs *e)
    {
        IWindow *pTarget = (IWindow *)e->Sender();
        m_mapMovingCards.RemoveKey(pTarget);      // 4. 目标先没了，直接移除
        return TRUE;
    }

    void onAnimationEnd(IValueAnimator *pAnimator) override
    {
        IPropertyAnimator *pProp = sobj_cast<IPropertyAnimator>(pAnimator);
        SASSERT(pProp);
        IWindow *pTarget = pProp->GetTarget();
        auto slot = Subscriber(&CMovingCardMgr::OnTargetDestroy, this);
        pTarget->UnsubscribeEvent(EventSwndDestroy::EventID, &slot);
        m_mapMovingCards.RemoveKey(pTarget);
    }
    void onAnimationStart(IValueAnimator *) override {}
    void onAnimationRepeat(IValueAnimator *) override {}
};
```

要点：

- `Subscriber(&Class::Method, this)` 生成的 slot 按函数指针 + this 判等，订阅与退订各建一个等价 slot 即可。
- `end()` 会触发 `onAnimationEnd`，所以 `EndTargetAnimator` 不需要手动 `RemoveKey`；映射清理只在一处做。
- `start(pTarget->GetContainer())` 要求目标已经入树；`GetContainer()` 为空时动画不会跑。
- 动画结束后 `SAutoRefPtr` 从映射中移除，引用随即释放；不要把 animator 再存一份到长生命周期成员里。

## 与窗口关闭路径配合

- 页面/对话框 `OnDestroy` 里遍历当前持有列表逐个 `end()`；`end()` 后不要立即删除目标控件，等结束回调把映射清完。
- 如果业务在动画结束回调里销毁目标窗口（games 的提示气泡就是这么做的），必须在 `onAnimationEnd` 里先退订再销毁，避免 `EventSwndDestroy` 回调里访问已释放的管理器。
- "关闭动画"选项：`if (!m_bEnableAnimation) animator->end();`（junqi/cnchess 的写法），让终态一致，业务回调照常执行。

## 代次标记防止陈旧回调

`games/cnchess/client/ChessGame.cpp` 给动画 ID 高字节写入游戏代次：

```cpp
pAnimator->SetID(nId | (int)(m_nGameGeneration << 8));
// onAnimationEnd:
if ((pPropAnimator->GetID() >> 8) != (int)m_nGameGeneration) return; // 上一局的动画
int nAniID = pPropAnimator->GetID() & 0xFF;
```

重开局、换关卡、刷新页面后旧动画的结束回调可能晚到；用代次标记丢弃比逐个 `end()` 更稳。升级游戏 `UpgradeGame.cpp` 也用 `SAnimatorGroup` 的 ID 区分完成事件。
