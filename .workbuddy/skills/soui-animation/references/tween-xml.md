# 补间动画 XML

补间动画是不改布局属性的绘制变换，定义放 `uires/anim/*.xml`，通过 `anim:名称` 加载。cnchess 的弹窗、junqi 的选中棋子、upgrade 的倍数提示都在用。

## 基本元素

```xml
<!-- cnchess/client/uires/anim/modal_in.xml -->
<set interpolator="Decelerate" shareInterpolator="true">
  <alpha duration="200" fromAlpha="0.0" toAlpha="1.0"/>
  <translate duration="200" fromXDelta="0.0" toXDelta="0.0"
             fromYDelta="100.0%" toYDelta="0.0"/>
</set>

<!-- junqi/client/def_theme/anim/sel_piece.xml -->
<set repeatCount="-1" fillAfter="true">
  <scale duration="300" startOffset="0" fromScale="1.0" toScale="1.2"
         pivotX="50%" pivotY="50%" repeatCount="1" repeatMode="reverse"/>
  <scale duration="400" startOffset="600" fromScale="1.0" toScale="1.0"
         pivotX="50%" pivotY="50%"/>
</set>
```

元素：`set` / `alpha` / `scale` / `translate` / `rotate`。常用属性：

- `duration`（毫秒）、`startOffset`（延迟）、`interpolator`、`shareInterpolator`。
- `fromAlpha`/`toAlpha`；`fromXDelta`/`toXDelta`/`fromYDelta`/`toYDelta`；`fromScale`/`toScale` 或 `fromXScale`/`toXScale`/`fromYScale`/`toYScale` + `pivotX`/`pivotY`；`fromDegrees`/`toDegrees` + pivot。
- `repeatCount="-1"` 无限循环；`repeatMode="restart|reverse"`。
- `fillAfter="true"` 结束后保持终态；不写则回到初态。

## 插值器

注册名（`SOUI/include/animation/SInterpolatorImpl.h`）：`Linear`、`Accelerate`、`Decelerate`、`AccelerateDecelerate`、`Anticipate`、`AnticipateOvershoot`、`Overshoot`、`Bounce`。

选择：进入/出现用 `Decelerate`，退出用 `Accelerate`，强调/弹性用 `AnticipateOvershoot` 或 `Bounce`，循环用 `Linear`。默认 `AccelerateDecelerate` 观感较自然。

## 挂在窗口上

```cpp
IAnimation *pAni = SApplication::getSingletonPtr()->LoadAnimation(_T("anim:modal_in"));
if (pAni) {
    pWnd->SetAnimation(pAni);   // 同一个 IAnimation 只能挂一个窗口，内部 AddRef
    pAni->Release();            // 释放 LoadAnimation 的引用
}
```

弹窗可以只在 XML 里写 `enterAnimation` / `exitAnimation`，由 `modalview` 自己加载：

```xml
<modalview size="-2,-1" pos="0,0,4" offset="-0.5,-0.5"
           enterAnimation="anim:modal_in" exitAnimation="anim:modal_out">
  ...
</modalview>
```

这是 cnchess `dlg_login_modal.xml` / `dlg_peace_ack_modal.xml` 的实证写法。

## 动态投放的清理

定时器周期性创建带动画的子窗口时（demo 的飘心），必须监听 `EventSwndAnimationStop` 并销毁窗口，否则窗口数无限增长。不要用定时器模拟动画帧；见 `soui-app-dev/references/timers.md`。

## 何时不要用它

需要改真实宽度/高度/位置、需要在动画过程中按帧执行业务、需要严格编排多个动画时，改用数值/属性动画，见 `value-animator.md` 与 `property-animation.md`。
