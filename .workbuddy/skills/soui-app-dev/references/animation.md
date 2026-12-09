# 动画使用参考

SOUI 有两套动画系统，**用途不同，不要混用**：传统补间动画（`IAnimation`，XML 定义）和属性动画（`IValueAnimator` / `SPropertyAnimator`，C++ 定义）。基于 `demos/demo/MainDlg_Animation.cpp`、`MainDlg_PropAnimator.cpp`、`SOUI/include/animation/`、`SOUI/include/valueAnimator/`。数值动画与属性动画的完整范式见 `soui-animation` Skill；本页只做选择提示与补间动画速查。

## 两套系统的选择

| 系统 | 类 | 定义方式 | 适用场景 |
|---|---|---|---|
| 补间动画 | `SAlphaAnimation` / `STranslateAnimation` / `SRotateAnimation` / `SScaleAnimation` / `SAnimationSet` | XML（`<set>` / `<alpha>` 等），`LoadAnimation` 加载 | 窗口出现/消失、飘心、点击反馈、一次性视觉特效；只改变绘制变换，不改变布局属性 |
| 属性动画 | `SValueAnimator` / `SPropertyAnimator` / `SAnimatorSet` | C++ 构造关键帧 | 改变真实布局属性（width/height/weight/position）、需要精确编排（并行/串行/依赖）、需要回调监听 |

简单判断：**要改控件真实尺寸/位置属性用属性动画；要做淡入淡出、缩放、旋转这类视觉效果用补间动画**。

## 补间动画（XML）

动画 XML 放 `uires/anim/`，通过 `anim:名称` 加载。元素：

```xml
<!-- alpha_in.xml：淡入 -->
<set interpolator="Decelerate" shareInterpolator="true">
  <alpha duration="1000" fromAlpha="0.05" toAlpha="1.0"/>
</set>

<!-- xxl_fx_pop.xml：组合 scale（弹出+缩回+消失） -->
<set>
  <scale duration="260" fromXScale="0.2" toXScale="1.15" fromYScale="0.2" toYScale="1.15"
         pivotX="50%" pivotY="50%" interpolator="Decelerate"/>
  <scale duration="140" startOffset="260" fromXScale="1.15" toXScale="1.0" .../>
  <scale duration="300" startOffset="1350" fromXScale="1.0" toXScale="0.05" ... fillAfter="true"/>
</set>
```

常用属性：

- `duration`：时长（毫秒）。
- `fromAlpha` / `toAlpha`（alpha）；`fromXDelta` / `toXDelta` / `fromYDelta` / `toYDelta`（translate）；`fromDegrees` / `toDegrees` + `pivotX` / `pivotY`（rotate）；`fromXScale` / `toXScale` / `fromYScale` / `toYScale` + `pivot`（scale）。
- `interpolator`：插值器名（见下）。
- `startOffset`：延迟启动。
- `repeatCount` / `repeatMode`（`restart` / `reverse`）：`-1` 表示无限循环。
- `fillAfter`：结束后保持终态。

C++ 加载与应用：

```cpp
IAnimation *pAni = SApplication::getSingletonPtr()->LoadAnimation(_T("anim:rotate"));
if (pAni)
{
    pWnd->SetAnimation(pAni);   // 同一个 IAnimation 只能挂到一个窗口
    pAni->Release();            // SetAnimation 内部已 AddRef，用完 Release
}
```

动态投放动画（demo 的"飘心"）：定时器触发 → `CreateChildrenFromXml` 创建子窗口 → `SetAnimation` → 监听 `EventSwndAnimationStop` 事件销毁窗口（避免无限增长）。见 `MainDlg_Animation.cpp::OnTimer`。

## 数值动画与属性动画

这部分已拆到独立的 `soui-animation` Skill，覆盖 `SValueAnimator` 时间线、`SPropertyAnimator` 单属性/多属性关键帧、`IAnimatorUpdateListener`、`SAnimatorSet` / `SAnimatorGroup` 编排、关键帧权重与目标销毁清理，范式来自 `games/junqi/client`、`games/cnchess/client`、`games/upgrade/client`。本页只保留一句话结论：

```cpp
SLayoutSize values[] = { SLayoutSize(100.f, dp), SLayoutSize(300.f, dp) };
SAutoRefPtr<IValueAnimator> animator(SPropertyAnimator::ofLayoutSize(
    pTarget, LayoutProperty::WIDTH, values, 2), FALSE);
animator->setDuration(1000);
animator->start(pTarget->GetContainer());  // ITimelineHandlersMgr*
```

需要写完整数值/属性动画代码时，转到 `soui-animation`。本 Skill 只在任务同时涉及控件/布局/事件时提供界面骨架。

## 插值器

补间动画 XML 的 `interpolator` 和属性动画都可设置。实现类在 `SOUI/include/animation/SInterpolatorImpl.h`，注册的标签名：

- `Linear` — 匀速
- `Accelerate` — 加速（可配 factor）
- `Decelerate` — 减速（可配 factor），适合"弹出后减速停住"
- `AccelerateDecelerate` — 两端慢中间快，默认观感自然
- `Anticipate` — 先反向蓄力
- `AnticipateOvershoot` — 蓄力后过冲回弹
- `Bounce` — 弹跳
- 还有 `Overshoot` 等

选择建议：进入/出现用 `Decelerate`，退出用 `Accelerate`，强调/弹性用 `AnticipateOvershoot` 或 `Bounce`，连续循环用 `Linear`。

## 使用场景对照

| 需求 | 方案 |
|---|---|
| 窗口淡入淡出 | 补间 `<alpha>` |
| 图标弹出/按下反馈 | 补间 `<scale>` + `Decelerate` |
| 列表项从右侧滑入 | 补间 `<translate>` |
| .loading 循环动画 | 补间 + `repeatCount="-1"` + `repeatMode="reverse"` |
| 改变控件宽度/高度 | 属性动画 `ofLayoutSize(LayoutProperty::WIDTH/HEIGHT)` |
| 权重变化带动兄弟控件重排 | 属性动画 `ofFloat(LayoutProperty::WEIGHT)` |
| 锚点布局位置移动 | 属性动画 `ofPosition(LayoutProperty::POSITION)` |
| 多个动画同时/依次播放 | `SAnimatorSet` 的 `PARALLEL` / `SEQUENCE` |

## 常见错误

- 想改控件真实宽度却用补间 `<scale>` —— 视觉变了但布局没变，命中测试和兄弟控件位置不对。
- 同一个 `IAnimation` 挂到多个窗口 —— 源码注释明确"只允许挂到一个窗口"。
- `LoadAnimation` 后忘记 `Release()` —— 引用泄漏。
- `start(this)` 传错对象 —— 时间线没宿主，动画不跑或页面切换后丢失。
- 循环动画投放子窗口但不监听 `EventSwndAnimationStop` 清理 —— 窗口无限增长。
- AnimatorSet 重复播放前没 `end()` —— 多轮动画叠加。
