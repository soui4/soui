# 三个 games 客户端的动画范式

以下路径均相对 `games/<game>/client/`，从真实代码提炼。生成棋子/卡牌/提示类动画时优先复用这些范式。

## junqi：路径关键帧 + 旋转 + 按帧切换资源

关键文件：`utils.cpp`、`JunqiGame.cpp`、`JunqiPiece.cpp`、`def_theme/anim/sel_piece.xml`。

- `Util::MoveSprite` / `MoveSpriteTo` / `OffsetSprite` 统一走 `SPropertyAnimator::ofPosition(LayoutProperty::POSITION, ...)`，读 `SAnchorLayoutParam` 的 `AnchorPos`。
- `JunqiGame.cpp::MoveChessman` 给路径每一步同时准备 `AnchorPos` 与 `ROTATE`，两个 holder 共享按距离算出的 `SetKeyFrameWeights`。
- `onAnimationUpdate` 用 `Fraction2FrameIndex(fraction)` 得到当前关键帧，与 `GetUserData()` 里的旧索引比较，只在跨帧时切换方向贴图。
- `SetID(ANI_MOVE)` 区分移动/交换；`onAnimationStart` 播落子音效，`onAnimationEnd` 里真正更新棋盘布局与目标框。
- `if (!m_bEnableAnimation) animator->end();` 作为关闭动画的统一路径。
- `JunqiPiece.cpp` 按 `GetPropertyName() == WindowProperty::ROTATE` 决定如何处理旋转属性。

## cnchess：代次标记 + 链式缩放 + 弹窗补间

关键文件：`utils.cpp`、`ChessGame.cpp`、`MainDlg.cpp`、`uires/anim/*.xml`。

- `ChessGame::SetAnimatorListener` 把游戏代次写进 ID 高字节：`nId | (m_nGameGeneration << 8)`；`onAnimationEnd` 先比对代次，丢弃上一局遗留回调。
- 移动结束回调里启动第二段缩放动画（`ANI_MOVEDOWN`），并再次挂 listener——多阶段动画靠结束回调串联，而不是把所有阶段塞进一条时间线。
- `MainDlg.cpp` 的提示气泡用 `Util::MoveAndHideSprite` 移动 + 淡出，由 `onAnimationEnd` 销毁提示窗口。
- 弹窗用 `enterAnimation` / `exitAnimation` 引用 `anim:modal_in` / `anim:modal_out`，属于纯视觉补间。

## upgrade：卡牌链 + 全组完成回调

关键文件：`SSpriteCard.cpp`、`CardInHand.cpp`、`UpgradeGame.cpp`、`def_theme/anim/*.xml`。

- `SSpriteCard.cpp` 的 `CMovingCardMgr` 与 junqi 同构：按目标防重、订阅 `EventSwndDestroy`、结束时退订。
- `CardInHand.cpp` 用三点路径 `{fromPos, toPos1, toPos2}` 做"先横移再下移"，`setDuration(nSpeed*2)`；并在 `onAnimationEnd` 里继续搬下一批牌，形成链式动画。
- `UpgradeGame.cpp::OnPostCardDone` 创建 `SAnimatorGroup(AGID_POSTCARD_DONE)`，加入 8 张牌的移动动画，group 存进 `m_animatorGroupList`；`OnAnimatorGroupEnd` 按 ID 触发 `onBottomCardsExtended()` 并从列表移除。
- `Util::EndAnimator(card)` 在新动画启动前结束旧动画，避免多动画抢同一张牌。

## 可复用结论

1. **普通动画封装成 Util 工厂**：`MoveSprite` / `ScaleSprite` / `MoveAndHideSprite`，业务代码只传目标、关键帧和速度。
2. **管理器统一处理生命周期**：`CMovingCardMgr` 应该是每个游戏的标配，不要在每个调用点重复写 `addListener` / `start` / 退订。
3. **结束状态在回调里提交**：棋盘/卡牌数据等业务逻辑在 `onAnimationEnd` 更新，保证画面与状态一致。
4. **多阶段动画用回调串联或 SAnimatorSet**，按"是否必须全部完成"选择 group。
5. **动画可关闭**：`end()` 直接跳终态，回调照常走，业务不需要两套分支。
