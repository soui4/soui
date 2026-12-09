# SAutoRefPtr 完整语义

事实来源：`utilities/include/helper/obj-ref-impl.hpp:71-273`。模板定义在头文件里，所有方法内联，因此不存在 DLL 导出/导入问题。文件末尾 `#define CAutoRefPtr SAutoRefPtr` —— 老名字只是别名，不是另一套实现。

## API 速查表

| 成员 | 对引用的动作 | 典型用途 |
|---|---|---|
| `SAutoRefPtr()` | 无，`p = NULL` | 准备接收输出参数 |
| `SAutoRefPtr(T* lp, BOOL bAddRef = TRUE)` | `bAddRef` 为真时 `AddRef()` | `FALSE` 接管工厂/new 的初始引用 |
| `SAutoRefPtr(const SAutoRefPtr& src)` | `AddRef()` | 拷贝、容器元素、函数返回值 |
| `~SAutoRefPtr()` | `Release()` | 作用域结束自动释放 |
| `operator=(T* lp)` | 先 `Release()` 旧值，再 `AddRef()` 新值 | 改用另一个对象 |
| `operator=(const SAutoRefPtr& lp)` | 同上 | 智能指针间赋值 |
| `operator->()` / `operator*()` | 无 | 像裸指针一样访问 |
| `operator T*()` | 无 | 隐式转裸指针传给接口，**不转移所有权** |
| `operator&()` | 无，但 `SASSERT(p == NULL)` | 作为 `T**` 输出参数；返回类型是 `T**` |
| `operator!()` / `operator==(T*)` / `operator!=(T*)` / `operator<(T*)` | 无 | 判空、比较、排序（容器 key） |
| `Release()` | `p` 置空并 `Release()` 旧对象 | 提前结束持有，或测试析构时机 |
| `Attach(T* p2)` | `Release()` 旧对象，**不 AddRef** 新对象 | 接管已经带着引用的对象 |
| `Detach()` | 返回 `p` 并置空，**不 Release** | 把所有权交出去（C API、手工管理） |
| `Get()` | 无 | 显式取裸指针，用于跨接口传递 |
| `CopyTo(T** ppT)` | `AddRef()` 后写到 `*ppT`，返回 `HRESULT` | 实现自己接口的 `Query`-style 输出 |

## 构造：最容易出错的一行

```cpp
// 场景 A：工厂/new 得到的裸指针，初始引用已经是 1
SAutoRefPtr<IResProvider> a(fac.CreateResProvider(RES_FILE), FALSE); // 正确：不 AddRef
SAutoRefPtr<IResProvider> b;
b.Attach(fac.CreateResProvider(RES_FILE));                          // 正确：等价写法
SAutoRefPtr<IResProvider> bad(fac.CreateResProvider(RES_FILE));     // 错误：计数变 2，泄漏

// 场景 B：从别人借来的裸指针，想延长生命
SWindow *pBorrowed = FindChildByName(L"btn_ok");                    // 借用，不 AddRef
SAutoRefPtr<SWindow> keep(pBorrowed);                               // 正确：AddRef，净 +1
SAutoRefPtr<SWindow> wrong(pBorrowed, FALSE);                       // 错误：借来的引用被当成拥有
```

判断口径只有一句：**这个裸指针的引用"算不算在我头上"**。算在我头上 → `Attach` / `FALSE`；不算 → 默认构造（AddRef 一份属于自己的）。

## 赋值与拷贝

```cpp
SAutoRefPtr<IBitmapS> a;
a.Attach(SResLoadFromMemory::LoadImage(data, len));
SAutoRefPtr<IBitmapS> b = a;      // 拷贝构造：AddRef，两个持有者共享一个对象
b = NULL;                         // operator=(T*)：b 释放旧引用并置空
a = b;                            // 智能指针间赋值：同样先 Release 再 AddRef
```

赋值运算符返回 `T*`（不是 `SAutoRefPtr<T>&`），这是老式 COM 智能指针的写法。链式赋值 `a = b = c` 仍然成立，但不要指望返回引用做更复杂的运算符重载。

容器用法在 demo 里很常见：

```cpp
typedef SMap<IWindow *, SAutoRefPtr<IValueAnimator> > MovingCardMap;   // games/*/utils.cpp
std::map<SStringW, SAutoRefPtr<IWindow> > m_mapWidgets;                 // games/*/SGameTheme.h
SList<SAutoRefPtr<SSpriteCard> > cards;                                 // games/upgrade/client
```

SAutoRefPtr 提供拷贝构造和拷贝赋值，符合 C++03 容器元素要求；没有移动语义，插入/返回时靠 `AddRef`/`Release` 配对或 NRVO，不会有语义问题。

函数返回 `SAutoRefPtr<T>` 是安全且常见的写法（`games/junqi/client/utils.h` 的 `MoveSprite` 等）：局部对象 `AddRef`，返回时拷贝（或 NRVO），局部析构 `Release`，最终调用方得到恰好一份引用。

## operator&：输出参数的双刃剑

```cpp
SAutoRefPtr<ITranslator> lang;                  // p == NULL
trans->CreateTranslator(&lang);                // &lang 的类型是 ITranslator**，函数写入对象
```

`operator&()` 的实现：

```cpp
T** operator&()
{
    SASSERT(p == NULL);   // 已持有对象时调试版直接断言
    return &p;
}
```

规则：

- **只在空对象上用 `&`**。若已持有对象，先 `.Release()` 或用一个新的局部变量接输出，再 `Attach` 到目标。
- 返回的是 `T**`，所以 `&smartPtr` 不等于"取智能指针对象的地址"。需要取智能指针自身地址时（极少见）要绕开重载。
- 组件工厂常写 `BOOL CreateXxx(IObjRef **ppObj)`，因此会看到 `(IObjRef**)&renderFactory`。这依赖单继承下接口指针布局兼容；对多接口实现类不安全，改用中间变量：

```cpp
IObjRef *raw = NULL;
if (comMgr.CreateTaskLoop(&raw) && raw)
{
    SAutoRefPtr<ITaskLoop> loop;
    loop.Attach(static_cast<ITaskLoop *>(raw));   // 按实际接口转换，不 C 风格强转智能指针地址
}
```

## Release / Attach / Detach 的区别

| 方法 | 旧对象 | 新对象/返回 | 使用场景 |
|---|---|---|---|
| `Release()` | `Release()` 并置空 | 无 | 提前结束持有；`pLoop.Release()` 后立刻验证析构 |
| `Attach(p)` | `Release()` 并置空 | 直接保存 `p`，不 AddRef | 接管新建/工厂返回的引用 |
| `Detach()` | 置空，不 Release | 返回原指针，调用方负责 | 把所有权交给 C API 或手工管理 |

实证：

- `demos/dpidemo/dpidemo.cpp:31`：`sysResProvider.Attach(souiFac.CreateResProvider(RES_PE));`
- `games/cnchess/client/wasm/cnchess_main.cpp:503`：`g_pTheme.Attach(new SGameTheme());`
- `demos/WidgetsGallery/fluent/FluentTheme.h:428`：`m_chrome.Detach();`（解绑时把引用交出去）
- `demos/wasm-demo/soui_main.cpp:1567`：`pLoop.Release();`（测试里主动触发析构以验证注册表清理）

`Attach` 内部会先释放旧对象，所以"替换资源"可以一步完成：

```cpp
m_pImg.Attach(LOADIMAGE2(value));   // 旧图 Release，新图接管；games/upgrade/client/SSpriteCard.cpp:69
```

## 与其他智能指针的差异

- 没有 `reset()`，对应的是 `Release()` / `Attach()`。
- 没有 `use_count()`；`AddRef()` 的返回值只反映瞬时计数。
- 没有 `get_deleter()`；删除逻辑在对象自己的 `OnFinalRelease()` 里。
- 没有 `operator bool()`，但有 `operator T*()`，所以 `if (ptr)` / `!ptr` 可用。
- 不能管理数组，没有 `SAutoRefPtr<T[]>` 特化；数组请用 SOUI 容器或应用自己的智能指针。
