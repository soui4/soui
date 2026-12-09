# 常见误用与排查

## 症状 → 原因 → 修正

| 症状 | 最可能的原因 | 修正 |
|---|---|---|
| 对象永远不析构（泄漏） | `new` / 工厂返回值用了默认构造 `SAutoRefPtr<T> x(raw)`，计数从 1 变 2 | 改 `Attach(raw)` 或 `SAutoRefPtr<T> x(raw, FALSE)` |
| 对象提前析构、随后访问崩溃 | 把借用指针（`FindChild*` 等）用 `Attach` / `FALSE` 接管，析构时多 Release | 借用的要延长生命用默认构造（AddRef 一份） |
| Debug 版 `SASSERT(p == NULL)` | 向输出参数传了已持有对象的 `SAutoRefPtr`，触发 `operator&()` 断言 | 传空对象；或先 `.Release()`；或用临时变量接后再 `Attach` |
| 地址错乱、虚函数调用崩溃 | `(IObjRef**)&smartPtr` 强转用于多接口实现类 | 用 `IObjRef *raw = NULL; factory(&raw); smart.Attach(static_cast<IT*>(raw));` |
| 栈上对象一 Release 就崩 | 用 `SAutoRefPtr` 管理栈对象，析构走 `OnFinalRelease` 的 `delete this` | 只管理 `new` 出来的 `IObjRef` 对象 |
| 自定义类无法实例化 | 继承 `SObject` / 接口但没实现 `AddRef/Release/OnFinalRelease` | 继承 `TObjRefImpl<接口>` 或 `TObjRefImpl2<接口, 实现>` |
| 自定义类内存泄漏 | 覆写了 `OnFinalRelease` 但没 `delete this` | 清理依赖后显式 `delete this` |
| 两个对象谁都不释放 | 循环引用：父子/回调双方都 `SAutoRefPtr` 持有对方 | 一侧改裸指针/弱引用；回调对象在销毁路径显式退订 |
| Release 后继续使用 | `Release()` 或 `Detach()` 后仍用原变量 | `Release()` 后变量为 NULL；`Detach()` 后所有权已移交，置 NULL 由实现完成，不要再碰返回值以外的使用 |
| 跨线程偶发崩溃 | 多线程并发读写同一个 `SAutoRefPtr` 实例 | 传值建立独立副本；或加锁；引用计数的原子性不保护指针变量 |
| DLL 卸载后崩溃 | 应用侧仍持有组件接口对象 | 在模块句柄释放前清空所有组件接口的 `SAutoRefPtr` |

## 最核心的两行对照

```cpp
// 拥有：引用算在我头上
SAutoRefPtr<IResProvider> owned(fac.CreateResProvider(RES_FILE), FALSE);
owned.Attach(fac.CreateResProvider(RES_PE));     // 会先 Release 旧对象

// 借用：引用属于别人，我要独立持有就 AddRef
SWindow *borrowed = FindChildByName(L"btn");
SAutoRefPtr<IWindow> kept(borrowed);             // 默认 AddRef，正确
SAutoRefPtr<IWindow> wrong(borrowed, FALSE);     // 错误：多 Release 一次
```

## operator& 的细节

```cpp
SAutoRefPtr<ITranslator> lang;
trans->CreateTranslator(&lang);     // 正确：lang 初始为空

SAutoRefPtr<ITranslator> lang2;
lang2.Attach(existing);
trans->CreateTranslator(&lang2);    // 错误：SASSERT(lang2.p == NULL)
```

`operator&()` 返回的是 `T**`，不是 `SAutoRefPtr<T>*`。因此：

- `&lang` 可以传给接受 `ITranslator**` 的函数。
- 不能把 `&lang` 当成"智能指针自己的地址"用于需要 `SAutoRefPtr*` 的场合。
- `(IObjRef**)&lang` 是常见写法，但只在接口为单继承布局时成立。

如果函数签名只给 `IObjRef**`，安全写法：

```cpp
IObjRef *raw = NULL;
if (comMgr.CreateTranslator(&raw) && raw)
{
    SAutoRefPtr<ITranslator> trans;
    trans.Attach(static_cast<ITranslator *>(raw));
}
```

## Attach / Detach / Release 的边界

- `Attach(p)` 会 `Release()` 当前持有的旧对象。这正是"替换资源"想要的（`m_pImg.Attach(LOADIMAGE2(value))`），但如果你还想继续使用旧对象，必须先自己 AddRef 一份。
- `Detach()` 不 Release，返回裸指针。调用方从此刻起负责 `Release()` 一次。忘记释放就是泄漏。
- `Release()` 是提前触发析构的手段，用于验证生命周期或立刻断开依赖。之后变量为 NULL，`if (ptr)` 为假。
- 三者都不改变对象自身的初始引用计数约定；它们只改变"这份引用由谁持有"。

## 与其他非线程安全字符串的区分

`SStringA/W/T` 的引用计数是普通 `int`，跨线程复制会竞态（`soui-app-dev/references/async-tasks.md`）。`IObjRef` 的 `m_cRef` 用 `Interlocked*`，两者不是一回事：

- `SAutoRefPtr<IBitmapS>` 按值跨线程投递是安全的。
- `SStringT` 跨线程投递必须用 `std::string` / `std::tstring` 替代，在线程边界转换。

不要把这两个结论混用，也不要因为 `SString` 非线程安全就认为所有 SOUI 引用计数都不能跨线程。

## 排查顺序

1. 找到出问题的 `SAutoRefPtr` 变量，标出它的裸指针来源。
2. 对照 `ownership-patterns.md` 判定是"拥有"还是"借用"。
3. 检查构造/赋值/`Attach` 是否与来源匹配（初始 1 vs 0）。
4. 检查是否有 `Release()` / `Detach()` / 容器移除导致的提前释放。
5. 检查接口转换与 `operator&` 强转是否跨越了多继承。
6. 若涉及线程/DLL，再看 `cross-module.md`。
