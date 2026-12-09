# 自定义引用计数类与接口

## 定义接口

用 SOUI/swinx 的 COM 风格宏，不要写普通 `virtual` 后自己实现引用计数：

```cpp
#include <interface/obj-ref-i.h>

#undef INTERFACE
#define INTERFACE IMyCallback
DECLARE_INTERFACE_(IMyCallback, IObjRef)
{
    STDMETHOD_(void, OnResult)(THIS_ int code, LPCWSTR message) PURE;
    STDMETHOD_(BOOL, IsCancelled)(THIS) SCONST PURE;
};
```

- `DECLARE_INTERFACE_(名字, 基接口)`：C++ 下展开为 `interface DECLSPEC_NOVTABLE 名字 : public 基接口`。
- `STDMETHOD_(返回类型, 方法名)(THIS_ 参数...)`：展开为带正确调用约定的虚函数。
- `PURE`：`= 0`。`THIS`：C++ 下为空，C 下为 `INTERFACE FAR *This`。
- 基接口按需要选 `IObjRef`（纯引用计数）或 `IObject`（带 RTTI/XML 属性）。不要重复声明 `AddRef` / `Release`，`IResProvider-i.h` 里重复声明只是历史遗留，新接口不必照抄。

这些宏定义在 `swinx/include/basetyps.h`，跨 Windows / Linux / macOS / wasm 保持同一 ABI 形态。

## 实现类

```cpp
#include <helper/obj-ref-impl.hpp>

class CMyCallback : public TObjRefImpl<IMyCallback>
{
public:
    CMyCallback(...) { ... }

    STDMETHOD_(void, OnResult)(THIS_ int code, LPCWSTR message) override
    { ... }

    STDMETHOD_(BOOL, IsCancelled)(THIS) SCONST override
    { return m_bCancelled; }

private:
    BOOL m_bCancelled;
};
```

直接用即可，不需要手写 `AddRef` / `Release` / `OnFinalRelease`。构造后 `m_cRef = 1`，交给 `SAutoRefPtr` 时用 `Attach`/`FALSE`。

**多接口实现类**改用 `TObjRefImpl2`：

```cpp
class CMyHandler : public TObjRefImpl2<IMyHandler, CMyHandler>,
                   public ITimerListener
{
    ...
};
```

第二个模板参数必须是实现类自身，这样 `OnFinalRelease` 执行 `delete static_cast<CMyHandler*>(this)` 时地址正确。

## 覆写 OnFinalRelease

只在"销毁前必须做额外动作"时覆写，并且**必须自己调用 delete**：

```cpp
STDMETHOD_(void, OnFinalRelease)(THIS) override
{
    if (m_pLoop) m_pLoop->stop();       // 清理依赖
    UnsubscribeEvents();                // 退订回调，避免悬空 this
    delete this;                        // 不可省略
}
```

框架范例：`SWindow::OnFinalRelease`（`SOUI/src/core/SWnd.cpp:672`）先 `m_funSwndProc(this, WM_NCDESTROY, 0, 0, NULL)` 再 `delete this`。

常见错误：

- 覆写后忘了 `delete this` → 对象永远不释放。
- 在 `OnFinalRelease` 里调用会 `AddRef` 自己的代码 → 计数从 0 变 1，销毁流程被打断。
- 在 `OnFinalRelease` 里访问已经被释放的依赖对象 → 清理顺序要按"先退订/停止，再 delete"。

## 与 SObject 体系混用

`IObject` 继承 `IObjRef`，但 `SObjectImpl<IObject>` 不实现引用计数。要让一个 SOUI 对象既能被 XML 创建、又能被 `SAutoRefPtr` 管理，必须混入 `TObjRefImpl`：

```cpp
class CMyObject : public TObjRefImpl<SObject>
{
    DEF_SOBJECT(TObjRefImpl<SObject>, L"myobject")
    ...
};
```

框架内 `SWindow` 的做法是 `TObjRefImpl<SObjectImpl<IWindow>>`；`games/*/LobbyHandler.h` 是 `TObjRefImpl<SObject>, public IConnListener2` 这类多接口混合。`controls.extend/propgrid/SPropertyItemBase.h` 展示了 `TObjRefImpl<IPropertyItem>` + `DEF_SOBJECT` 的组合。

判断口径：

- 纯接口回调、资源、组件 → 继承 `TObjRefImpl<IImmyInterface>`。
- 需要 RTTI / XML 属性 / `sobj_cast` → 基类混入 `SObjectImpl<IObject>`（通常直接用 `SObject`）后再套 `TObjRefImpl`。
- 两种都需要且有多接口 → `TObjRefImpl2` 或显式实现，确保 delete 的类型正确。

## sobj_cast 与接口转换后的托管

`sobj_cast<T>` 只对 `IObject` 体系有效，靠 `IsClass(T::GetClassName())` 做运行时检查，失败返回 NULL：

```cpp
IObject *pObj = ...;                       // 借用或已持有，取决于来源
IWindow *pWin = sobj_cast<IWindow>(pObj);  // 返回裸指针，不 AddRef
if (pWin)
{
    SAutoRefPtr<IWindow> keep(pWin);       // 若需要独立持有：默认构造 AddRef
    ...
}
```

- `sobj_cast` 本身不改变引用计数。转换结果仍然只是裸指针。
- 若 `pObj` 是借用指针且要把 `pWin` 保存下来，用默认构造（AddRef 一份）；若 `pObj` 来自 `SAutoRefPtr` 且只是临时使用，直接使用 `pWin` 即可。
- 不要把 `sobj_cast` 的结果 `Attach` 到新的 `SAutoRefPtr`，除非你确定这个引用的所有权已经移交（极少数场景）。

`static_cast` / C 风格转换在非 `IObject` 接口间使用（例如 `IObjRef*` 转回 `ITaskLoop*`）。转换同样不 AddRef，托管规则不变。

## 组件工厂写法

组件 DLL/静态 LIB 统一导出：

```cpp
SOUI_COM_C BOOL SOUI_COM_API SCreateInstance(IObjRef **ppObj)
{
    *ppObj = new CMyComponent;   // 初始引用计数为 1
    return TRUE;
}
```

- 不要在这里调用 `AddRef()`；`new` 已经给了 1。
- 调用方用 `SAutoRefPtr<IMyComponent>` 接住后自动管理。
- `SOUI_COM_C` / `SOUI_COM_API` 在 `LIB_SOUI_COM` 下为空，在 DLL 形态下提供导出/C 链接，见 `soui-modules-build/references/build-static-shared.md`。
