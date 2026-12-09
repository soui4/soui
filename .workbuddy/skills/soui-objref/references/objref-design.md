# IObjRef 的设计

事实来源：`utilities/include/interface/obj-ref-i.h`、`utilities/include/helper/obj-ref-impl.hpp`、`swinx/include/basetyps.h`、`SOUI/include/interface/sobject-i.h`、`SOUI/include/sobject/Sobject.hpp`、`SOUI/include/core/SWnd.h`、`SOUI/src/core/SWnd.cpp`。

## 接口本身只有三个方法

```cpp
DECLARE_INTERFACE(IObjRef)
{
    STDMETHOD_(long, AddRef)(THIS) PURE;
    STDMETHOD_(long, Release)(THIS) PURE;
    STDMETHOD_(void, OnFinalRelease)(THIS) PURE;
};
```

- `AddRef()` / `Release()` 返回**变化后的引用计数**，不是 `void`。不过应用代码基本不读返回值，只用于判断"是否还活着"时应极为谨慎——返回 0 之后对象已经进入销毁流程。
- `OnFinalRelease()` 是**销毁钩子**。`TObjRefImpl` 的默认实现就是 `delete this`，但它被设计成 `virtual`，允许派生类在真正删除前做清理（例如 `SWindow` 发 `WM_NCDESTROY`）。
- 接口没有虚析构函数声明；销毁完全由 `OnFinalRelease` 负责。因此**不要手写 `delete pInterface`**，也不要指望 `delete` 通过接口指针正确调用派生析构。

`DECLARE_INTERFACE` / `STDMETHOD_` / `PURE` / `THIS` 来自 `swinx/include/basetyps.h` 的 COM 兼容宏层。自定义接口沿用这套宏，可同时在 Windows / Linux / macOS / wasm 上保持 ABI 形态一致。

## TObjRefImpl：标准实现

```cpp
template<class T>
class TObjRefImpl : public T
{
public:
    TObjRefImpl() : m_cRef(1) {}          // 关键：出生即持有 1 个引用
    virtual ~TObjRefImpl() {}

    STDMETHOD_(long, AddRef)(THIS) override
    { return InterlockedIncrement(&m_cRef); }

    STDMETHOD_(long, Release)(THIS) override
    {
        long lRet = InterlockedDecrement(&m_cRef);
        if (lRet == 0) OnFinalRelease();
        return lRet;
    }

    STDMETHOD_(void, OnFinalRelease)(THIS) override { delete this; }

protected:
    LONG m_cRef;
};
```

三个必须记住的事实：

1. **初始计数为 1**。`new CSomeObj` 返回的对象已经带着一个引用，调用方是它的第一个所有者。这就是为什么 `SAutoRefPtr` 接管新建对象要用 `Attach` / `FALSE`，而不是默认构造（默认构造会再 `AddRef` 一次，最终永远减不到 0）。
2. **引用计数更新是原子的**。`InterlockedIncrement/Decrement` 在 Windows 上是系统 API，在非 Windows 平台由 swinx 提供同签名实现（`swinx/include/sysapi.h:111`）。多个线程同时 `AddRef`/`Release` 同一个对象是安全的。
3. **`Release` 减到 0 时同步调用 `OnFinalRelease`，该方法默认 `delete this`**。`Release` 之后不能再碰这个指针。`Release` 的返回值在多线程场景下只对判断"这一个线程观察到的计数"有意义，不要用作业务状态。

`TObjRefImpl` 是模板，基类 `T` 通常是接口（如 `IRenderFactory`）或 `SObject` 体系里的类。它不要求 `T` 有虚析构，因为销毁走 `OnFinalRelease()`。

## TObjRefImpl2：多接口实现类的删除修正

```cpp
template<class T, class T2>
class TObjRefImpl2 : public TObjRefImpl<T>
{
public:
    STDMETHOD_(void, OnFinalRelease)(THIS) override
    { delete static_cast<T2*>(this); }
};
```

用途：当一个实现类同时继承多个接口，`TObjRefImpl<T>` 中的 `this` 可能对应的是子对象 `T` 的地址，而不是完整对象的地址。若 `T` 没有虚析构或继承布局发生偏移，`delete this` 会调用错误的析构甚至传入错误地址。`TObjRefImpl2<T, T2>` 通过显式指定最终派生类型 `T2` 来保证 `delete` 的对象类型正确。

实证：

- `demos/uieditor/SouiRealWndHandler.h`：`class CSouiRealWndHandler : public TObjRefImpl2<IRealWndHandler, CSouiRealWndHandler>`
- `demos/opengl_demo/GLRealWndHandler.h`、`demos/android-demo/.../SouiRealWndHandler.h`：同样写法。
- `controls.extend/SRealWndHandler_Scintilla.h`：`TObjRefImpl2<IRealWndHandler, SRealWndHandler_Scintilla>`。

判断口径：**接口单一、类层次简单**用 `TObjRefImpl<IInterface>`；**多接口继承、或实现类和接口之间没有虚析构保证**用 `TObjRefImpl2<IInterface, CImpl>`。拿不准时优先 `TObjRefImpl2`，它更明确。

## IObject / SObject / IWindow 与 IObjRef 的关系

```cpp
// SOUI/include/interface/sobject-i.h
DECLARE_INTERFACE_(IObject, IObjRef)
{ DEF_OBJ_BASE(IObject, Undef)
#include <interface/SobjectApi.h>
};

// SOUI/include/sobject/Sobject.hpp
typedef SObjectImpl<IObject> SObject;

// SOUI/include/core/SWnd.h
class SOUI_EXP SWindow : public TObjRefImpl<SObjectImpl<IWindow>>
{
    STDMETHOD_(void, OnFinalRelease)(THIS) OVERRIDE;
    ...
};
```

- `IObject` **继承** `IObjRef`，所以所有 SOUI 对象天然具备引用计数接口。
- `SObjectImpl<T>` 负责 RTTI 与 XML 属性分派，**不实现** `AddRef/Release/OnFinalRelease`。因此单独写 `class X : public SObject` 会让类保持抽象，必须再混入 `TObjRefImpl<SObject>` 或 `TObjRefImpl<SObjectImpl<IWindow>>`。
- `SWindow` 覆写了 `OnFinalRelease`（`SOUI/src/core/SWnd.cpp:672`）：先调用 `m_funSwndProc(this, WM_NCDESTROY, 0, 0, NULL)`，再 `delete this`。这是"在最后释放前做清理"的标准范例。
- `IWindow`、`ILvAdapter`、`IAnimator` 等具体接口最终都经由 `IObject` 继承 `IObjRef`；而 `IResProvider`、`IRenderFactory`、`ITranslator`、`ITaskLoop` 等直接继承 `IObjRef`，不带 RTTI 属性系统。两类对象都能用 `SAutoRefPtr` 管理，但只有前者能 `sobj_cast`。

## 为什么不换成 std::shared_ptr

- SOUI 的接口是**二进制接口**：组件 DLL 与应用之间传递的是 `IObjRef*`，调用约定、引用计数实现都在接口约定里。换成 `std::shared_ptr` 就要求双方使用同一 STL/编译器 ABI，破坏模块边界。
- `SWindow` 等对象的销毁有框架自定义流程（`OnFinalRelease` 发 `WM_NCDESTROY`），`shared_ptr` 的默认 `delete` 无法表达。
- 应用自己内部、完全不需要和 SOUI 接口互操作的普通对象，用什么智能指针随项目习惯。判断依据是"这个类型是否实现 `IObjRef`"。
