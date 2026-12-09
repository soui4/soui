---
name: soui-objref
description: 为 SOUI 4 应用或组件编写引用计数对象、自定义接口、接口指针持有代码时使用，重点覆盖 IObjRef 的 AddRef/Release/OnFinalRelease 契约、TObjRefImpl/TObjRefImpl2 实现、初始引用计数为 1 的语义、SAutoRefPtr/CAutoRefPtr 的 Attach/Detach/CopyTo/operator&/输出参数/容器/返回值用法、借用指针与拥有指针的区分、跨 DLL 边界的生命周期，以及常见误用排查。当用户提到 IObjRef、SAutoRefPtr、CAutoRefPtr、TObjRefImpl、引用计数、AddRef、Release、OnFinalRelease、Attach、Detach、接口指针、组件工厂、自定义接口时触发。范式来自 SOUI 源码、utilities/include/helper/obj-ref-impl.hpp、demos 与 games 客户端。
agent_created: true
---

# SOUI IObjRef 与 SAutoRefPtr：所有权与生命周期

## 用途

SOUI 的接口指针走自有的 COM 风格引用计数（`IObjRef`），既不是 `std::shared_ptr` 也不是裸 `new/delete`。绝大多数"对象提前析构""内存泄漏""调试版断言失败""DLL 边界崩溃"都源自同一件事：**没有分清这个指针是借用的还是拥有的，以及初始引用计数是多少**。

本 Skill 固化 `IObjRef` 的设计与 `SAutoRefPtr` 的完整语义，给出可复制的模板和排查表。事实来源：`utilities/include/interface/obj-ref-i.h`、`utilities/include/helper/obj-ref-impl.hpp`、`swinx/include/basetyps.h`、`SOUI/include/interface/`、`components/`、`demos/`、`games/`。

## 与相邻 Skill 的边界

- 本 Skill 只管**引用计数设计与接口指针持有方式**：`IObjRef` / `TObjRefImpl` / `SAutoRefPtr` / 自定义接口 / 跨模块生命周期。
- `soui-app-dev`：控件、窗口、事件、布局、资源、异步任务。其中出现 `SAutoRefPtr` 时按本 Skill 判断所有权；异步跨线程的 `SString` 非线程安全问题见 `soui-app-dev/references/async-tasks.md`。
- `soui-animation`：动画对象的 `Attach(new ...)` / `FALSE` 构造场景在这里解释"为什么这样写"，动画本身的编排与清理仍归动画 Skill。
- `soui-modules-build`：`SCreateInstance` / `SComMgr2` 的组件装配与 DLL/LIB 构建形态在这里解释"接口指针跨 DLL 怎么活"，构建开关归模块 Skill。
- `soui-dev`：框架自身引用计数实现的修改、swinx 原子操作、门禁流程。

## 生成前的固定动作

1. **判定指针来源**：先确定要处理的指针是「新建拥有」（`new`、`CreateXxx()` 返回裸指针、组件工厂输出）还是「借用」（`FindChild*`、`GetContainer()`、`SelectObject` 返回的旧对象、各种 `GetXxx()` 查询）。来源决定了要不要 `Attach`，详见 `references/ownership-patterns.md`。
2. **确认初始引用计数**：`TObjRefImpl` 构造函数把 `m_cRef` 置为 **1**。因此 `new` 出来的对象和工厂返回的对象已经自带一个引用，用 `SAutoRefPtr` 接管时必须用 `Attach(p)` 或 `SAutoRefPtr<T> p(raw, FALSE)`，**不能**用默认 `SAutoRefPtr<T> p(raw)`。
3. **确认输出参数形态**：接口工厂通常写 `IObjRef**` 或 `T**`。传 `&smartPtr` 可行是因为 `operator&()` 返回 `T**`；它带有 `SASSERT(p == NULL)`，**必须传空对象**，不要传已经持有指针的 `SAutoRefPtr`。
4. **确认是否需要自定义类**：业务类要被 `SAutoRefPtr` 管理，必须实现 `IObjRef`。标准做法是继承 `TObjRefImpl<IMyInterface>`；多接口实现类用 `TObjRefImpl2<IMyInterface, CMyClass>`。见 `references/custom-classes.md`。
5. **确认线程边界**：引用计数本身用 `InterlockedIncrement/Decrement` 是原子的，但**同一个 `SAutoRefPtr` 实例不是线程安全的**。跨线程只传裸接口指针并在各自线程独立托管，或用消息投递。见 `references/pitfalls.md`。
6. **确认 DLL 边界**：组件以 DLL 形态交付时，`new` 与 `delete` 都发生在组件模块内部（`OnFinalRelease` 是虚函数）；应用侧只持有接口指针，不要跨模块传递 `SAutoRefPtr` 对象或混用堆。见 `references/cross-module.md`。

## 场景路由

| 用户要什么 | 先读 | 可复制模板 |
|---|---|---|
| `IObjRef` 三个方法、初始计数、原子实现、`OnFinalRelease`、`IObject`/`SObject` 关系 | `references/objref-design.md` | — |
| `SAutoRefPtr` 全部 API 语义：`Attach`/`Detach`/`Release`/`CopyTo`/`operator&`/比较/容器/返回值 | `references/autoref-semantics.md` | `assets/templates/autoref_usage.cpp` |
| 判断"该 Attach 还是该直接接住"：new、工厂返回、输出参数、借用指针、旧渲染对象 | `references/ownership-patterns.md` | `assets/templates/autoref_usage.cpp` |
| 写自己的引用计数类/接口，`TObjRefImpl` 与 `TObjRefImpl2` 怎么选，覆写 `OnFinalRelease` | `references/custom-classes.md` | `assets/templates/refcounted_interface.h`、`assets/templates/onfinalrelease_override.h` |
| `sobj_cast` / 接口间转换后如何保持引用 | `references/custom-classes.md` | `assets/templates/sobj_cast_usage.cpp` |
| DLL/LIB 边界、`SCreateInstance`、跨模块生命周期与堆归属 | `references/cross-module.md` | — |
| 泄漏、提前析构、断言、`&` 取错地址、循环引用、跨线程竞态排查 | `references/pitfalls.md` | — |
| games 客户端的真实持有范式 | `references/games-patterns.md` | — |

一次任务常跨多个场景（例如"写一个回调接口并让任务异步持有着它"要读 custom-classes + ownership-patterns + pitfalls）。按依赖顺序读，不必一次全读。

## 高频硬规则

- **初始引用计数是 1，不是 0**。`new` / `CreateXxx()` / `SCreateInstance` 得到的对象已经拥有 1 个引用；用 `Attach(p)` 或构造第二参 `FALSE` 接管，用默认构造会多 AddRef 一次导致泄漏。
- **借用指针禁止 `Attach` / `FALSE` 接管**。`FindChildByName` / `FindChildByID` / `GetContainer` / `GetLayoutParam` 返回不 AddRef 的裸指针，树持有其生命周期；`Attach(借用指针)` 会在析构时多 Release 一次，导致对象被提前销毁。需要延长生命时应用默认构造（AddRef 一次）而不是 `Attach`。
- **`SAutoRefPtr` 的 `operator&()` 返回 `T**` 而非 `SAutoRefPtr*`**，且断言 `p == NULL`。输出参数写法只适用于空的新建对象；已持有对象时先 `Release()` 或改用临时变量 + `Attach`。
- **`(IObjRef**)&ptr` 强转只对单继承布局安全**。多接口实现类用 `TObjRefImpl2` 时不要强转，改用中间 `IObjRef*` 变量再 `static_cast` 回目标接口。
- **`CAutoRefPtr` 是 `SAutoRefPtr` 的兼容别名**（`#define CAutoRefPtr SAutoRefPtr`），语义完全相同；不要当成另一套实现。
- **不要管理栈对象**。栈上对象没经过 `TObjRefImpl` 的 `new`，`Release()` 到 0 会执行 `OnFinalRelease()` 里的 `delete this`，直接崩溃。
- **同一个 `SAutoRefPtr` 实例不可跨线程并发读写**。引用计数的原子性只保护 `AddRef`/`Release` 对对象自身的更新，不保护智能指针变量本身。
- **转换接口后重新托管**。`sobj_cast<T>` / `static_cast` 得到的是裸指针；若需要独立持有，用默认构造或 `CopyTo` 建立新引用，不要 `Attach` 一个借来的转换结果。
- **自定义接口用 `DECLARE_INTERFACE_` / `STDMETHOD_` / `PURE`**，不要写普通 `virtual` 后自行实现引用计数；实现端继承 `TObjRefImpl<IMyInterface>` 并按需覆写 `OnFinalRelease`。

## 交付自检

- [ ] 每个 `SAutoRefPtr` 的来源已标注：新建拥有 / 工厂输出 / 借用。
- [ ] `new` 与工厂返回的对象用 `Attach` 或 `FALSE` 构造接管，没有默认构造重复 AddRef。
- [ ] 输出参数传入的 `SAutoRefPtr` 是空对象；强转 `IObjRef**` 处确认过接口为单继承布局。
- [ ] `FindChild*` 等借用指针没有 `Attach`；需要延寿时用默认构造 AddRef。
- [ ] 自定义类继承 `TObjRefImpl` 或 `TObjRefImpl2`，`OnFinalRelease` 有正确的清理与 `delete`。
- [ ] 跨线程没有共享同一个 `SAutoRefPtr` 实例；跨 DLL 只传接口指针，不传智能指针对象。
- [ ] 检查过循环引用（父子互相 `SAutoRefPtr` 持有）与提前 `Release()` 后的空指针使用。
- [ ] 说明哪些行为需要 GUI 或多线程运行验证，未验证的如实标注。
