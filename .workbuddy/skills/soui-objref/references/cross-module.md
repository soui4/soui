# DLL / LIB 边界上的引用计数

## 为什么接口指针天然适合跨模块

组件以 DLL 交付时（`render-skia`、`imgdecoder-*`、`translator`、`TaskLoop` 等），对外只暴露一个工厂：

```cpp
// 组件侧（components/render-skia/render-skia.cpp:3967）
SOUI_COM_C BOOL SOUI_COM_API SCreateInstance(IObjRef **ppRenderFactory)
{
    *ppRenderFactory = new SRenderFactory_Skia;   // 在组件模块内 new
    return TRUE;
}

// 应用侧
SAutoRefPtr<IRenderFactory> render;
comMgr.CreateRender_GDI((IObjRef**)&render);
```

对象在组件模块内 `new`，最终也在组件模块内销毁：`Release()` 减到 0 时调用虚函数 `OnFinalRelease()`，而它的实现（`TObjRefImpl<T>::OnFinalRelease` → `delete this`）编译在定义实现类的那个模块里。因此 **`new` / `delete` 始终配对在同一模块的堆上**，应用侧不需要知道实现类的大小或布局。

这就是 SOUI 不用 `std::shared_ptr` 跨模块传递对象的原因：`shared_ptr` 的控制块由创建方分配，但删除器/ABI 需要双方一致；`IObjRef*` 只约定三个虚方法，编译器与标准库实现无关。

## 应用侧的正确做法

- 只持有**接口指针**（`IRenderFactory*`、`ITranslator*`、`ITaskLoop*`），用 `SAutoRefPtr<接口>` 管理。
- 不跨模块传递 `SAutoRefPtr` 对象本身。它虽然全内联、无导出问题，但把模板实例从一个模块传到另一个模块会让双方的生命周期假设耦合；传裸接口指针更清晰。
- 不在应用侧 `delete` 组件对象，不手写 `Release()` 后再手工 `delete`。`Release()` 就是唯一的释放入口。
- 组件卸载前必须把所有 `SAutoRefPtr` 释放掉，否则 DLL 被卸载后虚表失效，下一次 `Release()` 会崩溃。`SComMgr2` / DLL 加载器持有模块句柄，应用对象应先于模块句柄析构。

## 静态 LIB 形态

`LIB_SOUI_COM` 下 `SOUI_COM_API` / `SOUI_COM_C` 定义为空（`utilities/include/sdef.h:38-48`），`SCreateInstance` 就是普通 C++ 函数，所有对象在同一个模块内。引用计数语义完全相同，只是不需要考虑模块卸载顺序。

`SComMgr2` 的静态分支直接调用各命名空间的 `SCreateInstance(IObjRef**)`；DLL 分支取导出的 C 符号后调用。两条路径都返回带 1 个引用的裸接口指针，应用侧的 `SAutoRefPtr` 写法一致。详见 `soui-modules-build/references/component-mask.md`。

## 引用计数的原子性与跨线程

`TObjRefImpl` 用 `InterlockedIncrement/Decrement`，非 Windows 平台由 swinx 提供同签名实现。这意味着**多个线程同时对同一个对象 AddRef/Release 是安全的**，跨模块也一样（只要两边链接到同一套原子实现）。

但要注意：

- 原子性只覆盖 `m_cRef` 的增减，不覆盖对象内部业务状态。
- `SAutoRefPtr` 变量本身不是线程安全对象。跨线程共享同一个智能指针实例会同时修改它的 `p` 成员，仍然需要锁或改为传值。
- 跨线程传裸接口指针时，接收方应尽快用默认构造（AddRef）建立自己的持有；发送方在投递后释放自己的引用是安全的。

## 故障定位

| 现象 | 可能原因 | 检查点 |
|---|---|---|
| 程序退出时 DLL 卸载后崩溃 | 应用侧仍持有组件接口对象 | 确认所有 `SAutoRefPtr<组件接口>` 在模块句柄释放前析构 |
| 静态 LIB 正常、DLL 形态泄漏 | 组件工厂重复 `AddRef` | `SCreateInstance` 应只 `new`，不 `AddRef` |
| 跨模块调用 `Release` 立即崩 | 应用侧拿到了借用指针却用 `Attach`/`FALSE` | 回看 `ownership-patterns.md` 的来源判定 |
| 地址随机崩溃、虚表错乱 | 用 `(IObjRef**)&ptr` 强转多接口实现类 | 改用 `IObjRef* raw` 中间变量 + `static_cast` |
| Debug 版 `SASSERT(p == NULL)` | 输出参数传了已持有对象的 `SAutoRefPtr` | 传空对象，或先 `.Release()` |
