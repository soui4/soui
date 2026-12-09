# 动画常见故障与排查

| 症状 | 原因 | 处理 |
|---|---|---|
| 动画完全不播 | `start(NULL)` 或容器已销毁；目标还没 `GetContainer()` | 传 `pTarget->GetContainer()` 或宿主窗口；等控件入树后再启动 |
| 动画只跑第一帧/立刻结束 | 局部 `SAutoRefPtr` 出作用域即释放，或 set/group 没存进长生命周期容器 | 成员持有 animator/group，或用 `m_animatorGroupList` 这类列表 |
| 属性没变化但没报错 | 用补间 `<scale>` / `<translate>` 改了绘制，没有改真实布局属性 | 需要真实重排就换 `SPropertyAnimator` + `LayoutProperty` |
| 位置动画启动断言失败 | 目标不是 AnchorLayout 节点，`GetRawData()` 不是 `SAnchorLayoutParamStruct` | 先确认父布局为 anchorlayout，再读 `AnchorPos` |
| 回调进了但 ID 对不上 | 多个动画共用一个 listener，未用 `SetID` 区分 | 每个动画设置业务 ID；需要代次时把代次写进高字节 |
| 结束回调晚到，改动了新一局的状态 | 重开局时旧动画仍在跑 | 重开前 `end()` 全部动画；同时用代次标记丢弃陈旧回调 |
| 同一控件动画抖动/回退 | 新动画启动时旧动画还在抢同一属性 | 先 `EndTargetAnimator(target)`，再启动新动画 |
| 多属性动画出现撕裂 | 位置与透明度拆成两个 animator | 用 `SPropertyValuesHolder` 合并，保证同帧更新 |
| 目标销毁后崩溃 | 动画持有裸 `IWindow*` | 订阅 `EventSwndDestroy`，在 `onAnimationEnd` 退订并 `RemoveKey` |
| 引用泄漏 | `ofXxx` / `LoadAnimation` 返回的引用没释放 | 用 `SAutoRefPtr` 或成对 `Release()`；holder 也要释放 |
| 窗口数无限增长 | 循环补间动画创建子窗口但没监听 `EventSwndAnimationStop` | 动画结束事件里销毁投放的窗口 |
| 画面与业务数据不一致 | 在动画开始时就提交了棋盘/卡牌数据 | 把提交放到 `onAnimationEnd`，并考虑关闭动画时 `end()` 的终态路径 |
| 动画卡顿、节奏不对 | 用 `WM_TIMER` 做帧调度，或关键帧权重没按距离设置 | 交给动画时间线；路径动画用 `SetKeyFrameWeights` |
| 高分屏下尺寸不对 | `ofFloat(LayoutProperty::WIDTH)` 传裸 px 数值 | 用 `ofLayoutSize` + `SLayoutSize(v, dp)`，见 `soui-dpi-platform` |

## 排查顺序

1. 先确认系统选对：绘制变换 vs 真实属性。
2. 再确认 `start(container)` 的容器有效、目标已入树。
3. 查引用与持有：animator、set、group 是否还在作用域内。
4. 查生命周期：目标销毁时是否 `end()` 并退订。
5. 查 ID/代次：回调是否来自过期动画。
6. 最后检查单位、关键帧权重与插值器。

动画是否流畅、插值是否符合预期只能 GUI 人工验证；静态可核对的是 API 顺序、引用管理、ID 与清理路径。
