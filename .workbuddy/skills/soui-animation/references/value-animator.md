# 数值动画：SValueAnimator 与 TValueAnimator

数值动画只产生随时间变化的数值，不绑定控件属性。它是属性动画的基类，也单独用于进度、计数器、滑杆等场景。

## 核心概念

`SValueAnimator` 是 UI 线程上的时间线驱动器（`SOUI/src/valueAnimator/SValueAnimator.cpp`）：

- 统一时间脉冲通过 `ITimelineHandlersMgr` 推进，`start(ITimelineHandlersMgr*)` 必须传入活着的容器。
- 默认插值器是 `AccelerateDecelerateInterpolator`；`setInterpolator(NULL)` 变线性。
- `setDuration(ms)` / `setStartDelay(ms)` / `setRepeatCount(n)` / `setRepeatMode(RESTART|REVERSE)` 控制节奏；`INFINITE` 表示无限循环。
- `getAnimatedFraction()` 返回当前帧插值后的进度；`IAnimatorUpdateListener::onAnimationUpdate` 每帧回调。
- `end()` 立即跳到终态并触发结束回调；`reverse()` 反向播放；`setCurrentPlayTime(ms)` / `setCurrentFraction(f)` 可定位。
- `SetID(int)` / `GetID()` 与 `SetUserData(void*)` / `GetUserData()` 来自 SObject，用来标识动画与携带阶段状态。

## 内置数值类型

`TValueAnimator<T>` 提供 `getValue()` / `setRange(from, to)`，框架注册了以下类型（`SApp.cpp`）：

| 类 | T | XML 标签与属性 |
|---|---|---|
| `SIntAnimator` | `int` | `IntAnimator`，`valueFrom` / `valueTo` |
| `SByteAnimator` | `BYTE` | `byteAnimator`，`valueFrom` / `valueTo` |
| `SFloatAnimator` | `float` | `FloatAnimator`，`valueFrom` / `valueTo` |
| `SColorAnimator` | `COLORREF` | `ColorAnimator`，颜色串 |
| `SSizeAnimator` | `SIZE` | `SizeAnimator` |
| `SPointAnimator` | `POINT` | `PointAnimator` |
| `SRectAnimator` | `RECT` | `RectAnimator` |

公共 XML 属性：`duration` 或 `animateSteps`（每步 10ms）、`repeatCount`、`repeatMode`、`interpolator`。

## 纯数值动画范式

来自 `SOUI/src/control/SSliderBar.cpp`：对象作为成员长期持有，复用前 `end()`，`setRange` 后 `start(GetContainer())`，在 update listener 里读值。

```cpp
// 成员：SAutoRefPtr<SIntAnimator> m_valueAni;
m_valueAni.Attach(new SIntAnimator());
m_valueAni->setDuration(100);
m_valueAni->addUpdateListener(this);
m_valueAni->addListener(this);

// 值变化时
if (m_valueAni->isRunning()) m_valueAni->end();
m_valueAni->setRange(nFrom, nTo);
m_valueAni->start(GetContainer());

// IAnimatorUpdateListener
void CMyCtrl::onAnimationUpdate(IValueAnimator *pAnimator)
{
    if (pAnimator != m_valueAni) return;
    int nValue = m_valueAni->getValue();   // 或 sobj_cast<SIntAnimator>(pAnimator)->getValue()
    // 用 nValue 更新自绘状态，Invalidate()
}
```

要点：

- 复用同一个 animator 前必须 `end()`，否则 `setRange` 影响仍在跑的动画。
- 成员持有用 `Attach(new ...)`；临时对象用 `SAutoRefPtr<IValueAnimator>` 接工厂返回值。
- update listener 里只做轻量计算与 `Invalidate()`；不要同步发网络请求或改控件树。
- 控件销毁前 `end()` 并 `removeAllUpdateListeners()`，避免回调打到已销毁对象。

## 与属性动画的关系

`SPropertyAnimator` 继承 `TValueAnimatorProxy<IPropertyAnimator>`，本质是把数值求值结果写进目标属性。自定义"数值 → 属性"映射时，优先用现成的 `SPropertyAnimator` 工厂；只有没有对应属性（例如驱动着自己的数据模型）才用纯 `SValueAnimator` + update listener。
