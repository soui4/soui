# 所有权来源：该 Attach 还是该 AddRef

写每一行 `SAutoRefPtr` 之前先回答："这个裸指针的引用算不算在我头上？"

## 四种来源

| 来源 | 初始引用 | 正确接管 | 典型例子 |
|---|---|---|---|
| `new` 一个 `TObjRefImpl` 派生类 | 1 | `Attach(p)` 或 `SAutoRefPtr<T> x(p, FALSE)` | `new SGameTheme`、`new SAnimatorGroup` |
| 工厂/查询函数返回裸指针 | 1 | 同上 | `fac.CreateResProvider(...)`、`SPropertyAnimator::ofXxx(...)`、`CreateAnimationByName(...)`、`LoadImage(...)` |
| `T**` / `IObjRef**` 输出参数 | 1（写入时已带） | 传空 `SAutoRefPtr` 的 `&` | `CreateRender_GDI((IObjRef**)&render)`、`CreateTranslator(&lang)`、`pRT->CreatePen(..., &pen)` |
| 查询/查找返回借用指针 | 0（不 AddRef） | 需要独立持有时用**默认构造** `SAutoRefPtr<T> x(pRaw)` | `FindChild*`、`GetContainer()`、`GetLayoutParam()`、`GetRenderTarget()` |

前三类是"拥有"，最后一类是"借用"。把借用指针当拥有（`.Attach()` / `FALSE`）会在智能指针析构时多 `Release` 一次，导致对象被提前销毁；把拥有指针当借用（默认构造）会多 `AddRef` 一次，导致泄漏。

## 新建与工厂返回

```cpp
// games 客户端：成员持有主题对象
SAutoRefPtr<SGameTheme> theme(new SGameTheme(), FALSE);
m_pTheme.Attach(theme);

// 资源提供者：工厂返回已带引用
m_pSkinPool.Attach(SUiDef::CreateSkinPool(TRUE));
SAutoRefPtr<IResProvider> provider(fac.CreateResProvider(RES_FILE), FALSE);

// 动画：工厂返回已带引用
SAutoRefPtr<IAnimation> pAni(SApplication::getSingletonPtr()->CreateAnimationByName(nodeName), false);
SAutoRefPtr<IValueAnimator> animator(SPropertyAnimator::ofFloat(pTarget, WindowProperty::SCALE, values, 2), FALSE);

// 图片
m_pImg.Attach(LOADIMAGE2(value));
```

`FALSE` 与 `Attach` 是同一语义的两种写法：告诉智能指针"这个引用已经算我的了，不要再 AddRef"。

实证位置：`games/junqi/client/main.cpp:76`、`games/*/SGameTheme.cpp:10`、`demos/dpidemo/dpidemo.cpp:31,57`、`games/junqi/client/utils.cpp:86,109-113`、`games/upgrade/client/SSpriteCard.cpp:69,129`。

## 输出参数

组件工厂与渲染接口普遍用输出参数返回"带引用的新对象"：

```cpp
SAutoRefPtr<IRenderFactory> render;
SAutoRefPtr<IImgDecoderFactory> imgDec;
comMgr.CreateRender_GDI((IObjRef**)&render);
comMgr.CreateImgDecoder((IObjRef**)&imgDec);

SAutoRefPtr<ITranslator> lang;
trans->CreateTranslator(&lang);

SAutoRefPtr<IPenS> pen, oldPen;
pRT->CreatePen(PS_SOLID, color, 10, &pen);
pRT->SelectObject(pen, (IRenderObj**)&oldPen);
```

要点：

- 传入 `&smartPtr` 时它必须是空的。`operator&()` 带 `SASSERT(p == NULL)`，调试版会直接断言。
- `SCreateInstance` 的实现是 `*ppObj = new Xxx;`（`components/render-skia/render-skia.cpp:3967`），`new` 出的对象初始计数为 1，所以输出参数得到的已经是"拥有的引用"。
- 强转 `(IObjRef**)&render` 依赖接口为单继承布局；多接口实现类改用中间变量，见 `autoref-semantics.md`。

## 借用指针

SOUI 里大量查询函数返回裸指针且**不 AddRef**，对象生命由窗口树/资源池/应用单例持有：

```cpp
SWindow *pBtn = FindChildByName(L"btn_ok");         // 借用
IWindow *pParent = pBtn->GetParent();                // 借用
ILayoutParam *pParam = pBtn->GetLayoutParam();      // 借用
SApplication *pApp = SApplication::getSingletonPtr(); // 单例，不参与引用计数
```

处理口径：

- 在同一个 UI 事件回调内临时使用 → 直接裸指针，不需要智能指针。
- 需要跨作用域/异步保存 → 用默认构造 `SAutoRefPtr<IWindow> keep(pBtn)`（AddRef 一份自己的），不要用 `Attach(pBtn)`。
- 绝对不要 `keep.Attach(pBtn)` 后再 `keep.Release()`：这会把树持有的那份引用也减掉。

实证：`SOUI/src/core/SWnd.cpp:1354` 的 `FindChildByName` 直接 `return pRet;`，没有任何 AddRef。

## 渲染对象的"旧值"模式

`SelectObject` 类接口会把旧对象写到输出参数并 AddRef，因此用 `SAutoRefPtr` 接住是安全的，作用域结束自动恢复引用：

```cpp
SAutoRefPtr<IPenS> pen, oldPen;
pRT->CreatePen(PS_SOLID, color, 10, &pen);
pRT->SelectObject(pen, (IRenderObj**)&oldPen);
... 绘制 ...
pRT->SelectObject(oldPen, NULL);    // 显式恢复
// oldPen 出作用域 Release，pen 出作用域 Release
```

实证：`demos/demo/clock/sclock.cpp:27-38`、`demos/fundholdings/SFundWidgets.cpp:51-52`、`demos/SoTool/STabCtrlEx.cpp:423`。这里 `oldPen` 的来源本质上是"带引用的新持有"，不是纯借用。

## 成员持有 vs 局部变量

- **局部变量**：只需要在当前函数存活的对象，用 `SAutoRefPtr` 局部变量即可，出作用域自动释放。动画临时期、渲染对象、临时资源都属此类。
- **成员持有**：需要跨事件/跨页面存活的对象（主题、动画集、TaskLoop、网络连接）用成员 `SAutoRefPtr`，并在窗口销毁路径显式清理（`end()` + `Release()` 或从容器移除）。
- **容器持有**：`std::map<SStringW, SAutoRefPtr<IAnimation> >` 这类映射表是 games 的常用做法，容器析构会逐项 `Release`；清理映射项时要确认没有别处仍持有裸指针。

## 跨异步边界

`SAutoRefPtr<IBitmapS>` 这类引用计数接口指针可以随 `STaskHelper::post` 回投到 UI 线程（`soui-app-dev/references/async-tasks.md` 明确说明它不同于 `SString` 的非原子引用计数）。注意：

- 传参时按值传 `SAutoRefPtr` 会 `AddRef` 一次，线程各自持有独立副本，安全。
- 不要用同一个 `SAutoRefPtr` 变量在 worker 与 UI 线程并发读写。
- 退出路径先置取消标志再 `stop()`，让回投事件里的智能指针自然析构。
