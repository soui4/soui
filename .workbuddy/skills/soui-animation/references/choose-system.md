# 选系统：补间动画 vs 数值/属性动画

SOUI 有两套动画系统，名字相似但能力完全不同。先选对系统，再写代码。

| 维度 | 补间动画 `IAnimation` | 数值/属性动画 `IValueAnimator` |
|---|---|---|
| 定义 | XML（`uires/anim/*.xml`），`anim:name` 加载 | C++ 构造，关键帧/属性名工厂函数 |
| 代表类 | `SAlphaAnimation` / `STranslateAnimation` / `SRotateAnimation` / `SScaleAnimation` / `SAnimationSet` | `SValueAnimator` / `SIntAnimator` / `SFloatAnimator` / `SPropertyAnimator` / `SAnimatorSet` / `SAnimatorGroup` |
| 改变对象 | 绘制变换矩阵 | 控件真实属性：`LayoutProperty::WIDTH/HEIGHT/WEIGHT/POSITION`、`WindowProperty::ALPHA/SCALE/ROTATE/TRANSLATE` 等 |
| 布局是否跟着变 | 否，命中测试与兄弟控件不变 | 是，改 `width/height/pos/weight` 会触发重排 |
| 回调 | `EventSwndAnimationStop` 等 | `IAnimatorListener` + `IAnimatorUpdateListener` |
| 典型用途 | 弹窗淡入淡出、按钮缩放反馈、飘心、loading 循环 | 棋子/卡牌沿路径移动、进度条数值滚动、滑杆位置、需要按帧驱动业务逻辑 |

## 判断顺序

1. 要不要**真实改变控件属性或触发重排**？要 → 属性动画；不要 → 补间动画。
2. 要不要**在动画过程中运行业务回调**（更新棋盘、切换帧资源、播放音效）？要 → 数值/属性动画的 update listener。
3. 要不要**多个动画严格串行/并行、全部完成后再干一件事**？要 → `SAnimatorSet` 或 `SAnimatorGroup`，而不是补间 XML 的 `startOffset` 拼凑。
4. 只是"看起来动一下"、不改状态 → 补间 XML，代码量最小。

## 常见误判

- 想让列表项"真的"变宽以便点击区域跟着变，却用 `<scale>` 补间：视觉变大但命中区仍是原尺寸。
- 想让棋子从 A 格移到 B 格并在结束后落子，却用 `<translate>` 补间：动画结束布局位置没变，业务状态与画面脱节。games 的做法是用 `SPropertyAnimator::ofPosition(LayoutProperty::POSITION, ...)` 改真实 `AnchorPos`，结束回调里再落子。
- 用 `WM_TIMER` 手动改属性模拟动画：这是 `timers.md` 明确禁止的帧调度方式，交给动画时间线。

## 混用规则

同一个窗口可以同时有补间动画和属性动画，但不要对同一属性下两套指令。`IAnimation` 对象只能挂到一个窗口；`IValueAnimator` 可以按需创建并用 `SAutoRefPtr` 持有。
