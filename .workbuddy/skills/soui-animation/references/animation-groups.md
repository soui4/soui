# 编排：SAnimatorSet 与 SAnimatorGroup

两者名字接近，用途不同：**SAnimatorSet 负责"怎么播"**（串行/并行/依赖），**SAnimatorGroup 负责"什么时候全播完"**（聚合完成回调）。

## SAnimatorSet

`SAnimatorSet` 本身也是 `IValueAnimator`，可嵌套进另一个 set。头文件 `SOUI/include/valueAnimator/SAnimatorSet.h`。

```cpp
m_propSet.Attach(new SAnimatorSet());
m_propSet->SetPlayMode(SEQUENCE);
m_propSet->AddAnimator(p1);
m_propSet->AddAnimatorAfter(p2, p1);   // p2 在 p1 之后
m_propSet->AddAnimatorWith(p3, p2);    // p3 与 p2 并行
m_propSet->start(this);                // this = ITimelineHandlersMgr（宿主）
```

- `PARALLEL`：`AddAnimator` 加入的对象一起播；`SEQUENCE`：按依赖关系依次播。
- `AddAnimatorAfter(newAnimator, afterAnimator)` 建立先后依赖；`AddAnimatorWith(newAnimator, withAnimator)` 建立并行关系。
- 重复播放前 `end()` 上一轮，否则多轮动画叠加。
- add 进去的 animator 由 set 持有引用；外部再存一份时用 `SAutoRefPtr`。

`demos/demo/MainDlg_PropAnimator.cpp` 的四角窗口"并行对向移动 / 依次向中心移动"就是 PARALLEL 与 SEQUENCE 的示范。

## SAnimatorGroup

`SAnimatorGroup` 定义在 `SValueAnimator.h`，带一个整型 ID；所有成员动画结束后，通过 `IAnimatorGroupListerer::OnAnimatorGroupEnd(group, id)` 通知一次（注意 SOUI 接口名就是 `Listerer` 拼写）。

`games/upgrade/client/UpgradeGame.cpp::OnPostCardDone`：

```cpp
SAutoRefPtr<IAnimatorGroup> group(new SAnimatorGroup(AGID_POSTCARD_DONE), FALSE);
group->SetListener(this);                  // UpgradeGame 实现 IAnimatorGroupListerer
for (int i = 0; i < 8; i++) {
    SSpriteCard *pCard = (SSpriteCard*)m_pGameBoard->FindChildByID(ID_STACK_CARD_BASE + i);
    AnchorPos toPos = m_pTheme->GetAnchorPos(AnchorName::kCardCenter);
    group->AddAnimator(Util::MoveSpriteTo(pCard, toPos, SPEED_POSTCARD));
}
m_animatorGroupList.AddTail(group);        // 必须用列表持有 group，否则局部变量即释放
```

完成回调里按 ID 分派并从列表移除：

```cpp
void UpgradeGame::OnAnimatorGroupEnd(IAnimatorGroup *pGroup, int nID)
{
    // 从 m_animatorGroupList 找到 pGroup 并 RemoveAt
    if (nID == AGID_POSTCARD_DONE) onBottomCardsExtended();
}
```

要点：

- `SAnimatorGroup` 只聚合完成事件，不改变成员动画的并行/串行方式；成员本身怎么播由各 animator 的 `start(container)` 决定。
- 必须把 group 存进长生命周期容器，否则`SetListener` 的裸指针回调在 group 析构后无从触发。
- 组 ID 用 enum 常量；`OnAnimatorGroupEnd` 里先移除列表项再做业务，避免重入时重复处理。

## 选择建议

| 需求 | 用 |
|---|---|
| 多个动画按固定顺序播放 | `SAnimatorSet` + `SEQUENCE` |
| 多个动画同时播放并作为整体管理 | `SAnimatorSet` + `PARALLEL` |
| 多个独立动画都结束后触发一次业务 | `SAnimatorGroup` |
| 单个动画结束触发业务 | `IAnimatorListener::onAnimationEnd` |
