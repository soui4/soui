---
name: soui-animation
description: 为 SOUI 4 应用生成动画代码时使用，重点覆盖数值动画与属性动画：SValueAnimator 时间线、SPropertyAnimator 单属性/多属性关键帧、IAnimatorUpdateListener、SAnimatorSet 编排、SAnimatorGroup 完成回调、关键帧权重、动画生命周期与目标销毁清理，以及传统补间动画 XML。当用户提到动画、数值动画、属性动画、ValueAnimator、PropertyAnimator、AnimatorSet、关键帧、插值器、anim: 资源、淡入淡出、缩放旋转、棋子/卡牌移动动画时使用。范式来自 games/junqi/client、games/cnchess/client、games/upgrade/client 与 SOUI 源码。
agent_created: true
---

# SOUI 动画：数值动画、属性动画与补间动画

## 用途

把 SOUI 两套动画系统的选择口径与 C++/XML 范式固化下来，避免把通用 GUI 动画或 Android/WPF 写法直接套进 SOUI。应用里最容易出错的不是"动画怎么写"，而是**选错系统**、**时间线宿主传错**、**动画对象/目标控件生命周期没对齐**。本 Skill 以游戏客户端的真实动画代码为实证，给出可复制的骨架和自检清单。

事实来源：`SOUI/include/animation/`、`SOUI/include/valueAnimator/`、`SOUI/src/valueAnimator/`，`games/junqi/client`、`games/cnchess/client`、`games/upgrade/client`，以及 `demos/demo`、`demos/WidgetsGallery`。

## 与相邻 Skill 的边界

- 本 Skill 只管**动画**：选系统、写数值/属性动画、补间 XML、编排与清理。
- 控件、窗口、事件、布局、资源加载用 `soui-app-dev`；`timers.md` 管定时器，动画帧调度不要用定时器替代。
- 高分屏下 dp/px 与多倍图由 `soui-dpi-platform` 决定；本 Skill 只提醒在属性动画里显式单位。
- 框架自身动画模块维护、swinx、门禁用 `soui-dev`。
- `ofXxx` / `LoadAnimation` / `new SAnimatorSet` 返回的引用为什么用 `Attach` / `FALSE` 接管，由 `soui-objref` 解释；本 Skill 只规定动画对象该何时持有与清理。

## 生成前的固定动作

1. **先选系统**：只做绘制层淡入淡出/缩放/旋转、不改布局 → 补间动画 `IAnimation`（XML，`anim:` 资源）；要改真实 `width/height/pos/alpha/scale/rotate`、要按帧回调或要串行/并行编排 → 数值/属性动画 `IValueAnimator` / `SPropertyAnimator`。判断依据见 `references/choose-system.md`。
2. **确认时间线宿主**：`start()` 的参数是 `ITimelineHandlersMgr*`。应用代码传 `pTarget->GetContainer()` 或宿主窗口 `this`（`SHostWnd` 经 `SWndContainerImpl` 实现该接口）。宿主必须比动画活得久；页面切换时不要把时间线挂在即将销毁的子页。
3. **确认引用与所有权**：`ofXxx` / `CreateValueAnimatorByName` 返回带引用的对象，用 `SAutoRefPtr` 接住（工厂返回已 AddRef 时用 `FALSE` 避免二次 AddRef）；`SPropertyValuesHolder` 也要 `Release()` 或交给 `SAutoRefPtr`。
4. **确认目标生命周期**：动画持有 `IWindow*` 目标；目标销毁前必须 `end()` 或移除，并退订 `EventSwndDestroy` 回调。games 的 `CMovingCardMgr` 是标准做法。
5. **确认单位与 DPI**：`SLayoutSize` 属性（`WIDTH`/`HEIGHT`）用 `SLayoutSize(v, dp)`；`float` 属性（`SCALE`/`ROTATE`/`ALPHA`）是比例/角度；`ofPosition` 用 `AnchorPos`，其坐标来自布局参数原始值。`defUnit` 可变时显式写单位，见 `soui-dpi-platform/references/dpi-units.md`。
6. **确认线程**：动画时间线在 UI 线程推进；worker 线程只准备数据，通过 `STaskHelper::post(GetMsgLoop(), ...)` 回 UI 线程再 `start()` / `end()`。
7. **确认关闭路径**：`OnInitDialog` / `OnDestroy` 里 `end()` 仍在跑的动画并清空持有列表；"关闭动画"选项可直接 `end()` 让动画立即跳到终态并执行结束回调。

## 场景路由

| 用户要什么 | 先读 | 可复制模板 |
|---|---|---|
| 判断用补间还是属性动画、两套系统能力边界 | `references/choose-system.md` | — |
| 纯数值动画（计数器、进度、自定义求值）、`IAnimatorUpdateListener` | `references/value-animator.md` | `assets/templates/value_animator_update.cpp` |
| 属性动画：`ofFloat` / `ofInt` / `ofLayoutSize` / `ofPosition`、多属性 holder、关键帧权重 | `references/property-animation.md` | `assets/templates/property_animator.cpp` |
| 动画对象管理：按目标防重、目标销毁退订、结束回调清理 | `references/lifecycle.md` | `assets/templates/animator_lifetime.h` |
| `SAnimatorSet` 串行/并行与 `SAnimatorGroup` 全组完成回调 | `references/animation-groups.md` | `assets/templates/animator_group.cpp` |
| 补间动画 XML、插值器、`enterAnimation`/`exitAnimation` | `references/tween-xml.md` | `assets/templates/tween_anim.xml` |
| 三个 games 客户端的完整范式与踩坑 | `references/games-patterns.md` | — |
| 动画不播、回调不进、状态错乱的排查 | `references/pitfalls.md` | — |

一次任务常跨多个场景（例如"棋子沿路径移动并旋转，结束后更新棋盘"要读 property-animation + lifecycle + games-patterns）。按依赖顺序读，不必一次全读。

## 高频硬规则

- **`IAnimation` 与 `IValueAnimator` 不是一回事**：前者只改变绘制变换，命中测试和兄弟控件布局不变；后者改真实属性。想让控件"真的"变宽/变位置，必须走属性动画。
- **`start(container)` 的容器决定时间线归属**：传目标控件的 `GetContainer()` 或宿主窗口；不要传已经销毁的子页，也不要传 `NULL`。
- **同一目标同时只允许一个同类动画**：games 统一用 `EndTargetAnimator(target)` 先 `end()` 再启动新的，否则多个动画抢同一属性。
- **多属性用 holder，不要串多个动画**：位置 + 透明度、位置 + 旋转放在一个 `SPropertyAnimator` 的 holders 里，保证同一帧同时生效；需要不同时长/先后才拆成多个动画并用 `SAnimatorSet` 编排。
- **关键帧权重控制节奏**：`SetKeyFrameWeights(weights, n)` 的权重来自相邻关键帧的距离，让等间隔关键帧按真实路程分配时间；不设置则按索引均匀推进。
- **`end()` 不是 `cancel()`**：`end()` 会把值跳到终态并触发结束回调，是"关闭动画"与无动画模式的正确手段；需要中途放弃且不改终态时，先退订监听再清理。
- **回调里按 ID 区分动画**：`SetID(id)` / `GetID()` 标识业务动作；`SetUserData` 携带阶段数据。cnchess 把游戏代次写进 ID 高字节，丢弃上一局遗留回调。
- **目标销毁必须退订**：`SubscribeEvent(EventSwndDestroy::EventID, ...)` + `end()`，在 `onAnimationEnd` 里退订并移除映射，避免动画持有已销毁窗口。
- **补间动画 `IAnimation` 同一对象只能挂一个窗口**；`LoadAnimation` 后 `Release()`；动态投放的子窗口要监听 `EventSwndAnimationStop` 清理。

## 交付自检

- [ ] 系统选择正确：视觉特效走补间 XML，真实属性变化走数值/属性动画。
- [ ] `start()` 传入活着的 `ITimelineHandlersMgr`（目标 `GetContainer()` 或宿主窗口）。
- [ ] 工厂返回值用 `SAutoRefPtr` 管理；`SPropertyValuesHolder` 已释放或托管。
- [ ] 同一目标的新动画启动前先 `end()` 旧动画；销毁路径有 `end()` + 退订。
- [ ] 多属性动画使用 holder；关键帧有权重时已调用 `SetKeyFrameWeights`。
- [ ] 动画 ID / userData 能区分业务动作与代次；`onAnimationEnd` 清理映射。
- [ ] XML 补间动画有正确 `anim:` 资源 ID，`repeatCount` / `fillAfter` 符合预期。
- [ ] 说明哪些视觉效果需要 GUI 人工验证，未验证的如实标注。
