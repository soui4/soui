# Scintilla SurfaceFactory 渲染后端重构设计

> 本文档记录 `third-part/Scintilla` 的 `SurfaceFactory` 渲染后端抽象、内置 GDI/Direct2D 实现、
> SOUI `IRenderTarget` 外部后端，以及 `SScintillaView` 从 `HDC` 迁移到原生渲染的设计与实现。
> 默认使用 `SurfaceFactorySOUI` 走 `IRenderTarget` 原生路径；但 Windows 平台下若当前
> SOUI 渲染工厂是原生 GDI（`SRenderFactory_GDI`），则自动回退到 Scintilla 内置 GDI
> Surface 并恢复 `AlphaBackup` / `AlphaRestore` 策略（详见 §6.3）。swinx 实现的 GDI
> 不做此回退，仍保持 `IRenderTarget` 路径。
> 无窗口宿主的其它设计（Host 抽象、输入与通知、光标、滚动条、计时器、自动完成等）仍以 `headless_scintilla_design.md` 为准。

## 1. 背景与目标

### 1.1 旧路径的问题

`SScintillaView` 最初通过 `pRT->GetDC(0)` 取得 SOUI 渲染目标的 `HDC`，再把它交给 Scintilla 的 Win32 GDI `Surface` 绘制。这条路径存在两个本质问题：

- **alpha 通道被清零**：GDI 写 32bpp DIB 时会把 alpha 通道清零。旧实现在绘制前后用 `CGdiAlpha::AlphaBackup` / `AlphaRestore` 整块备份、恢复 alpha，既损耗性能，又与 SOUI 渲染目标自己维护 alpha 的语义冲突。
- **实现与使用强耦合**：Scintilla 的 Win32 平台层、编辑器、视图代码里散布 `USE_D2D` 宏与按 `SC_TECHNOLOGY_*` 索引的工厂表，新增一种后端（例如 SOUI `IRenderTarget`）必须改动消费侧代码。

### 1.2 重构目标

- **实现与使用完全分离**：把后端抽象为接口 `SurfaceFactory`，编辑器、视图、平台消费代码只面向该接口与 `Surface` 虚基类，不出现具体后端类型，也不使用宏隔离后端。
- **内置两种后端**：GDI 与 Direct2D/DirectWrite（仅 Windows），由预编译宏 `SCINTILLA_SURFACE_FACTORY_D2D` 是否定义决定（定义=D2D，未定义=GDI；宿主未注册自己工厂时，`Platform_Initialise` 按该宏创建内置后端（SOUI 构建默认不定义该宏，即 GDI）。
- **外部可注册后端**：宿主通过工厂注册自己的 Surface 实现（SOUI 侧即基于 `IRenderTarget` 的 `SurfaceSOUI`），并在 Scintilla 侧按 COM 引用计数释放。
- **极简生命周期模型**：全局只有一个当前工厂指针；没有工厂 map、没有内置工厂全局变量、没有局部静态工厂对象、没有 `technology` 参数、没有 unregister 接口；工厂继承 `IUnknown`，由 `AddRef` / `Release` 管理生命周期。
- **不损失既有能力**：保留脏矩形局部重绘、字体度量、裁剪、位图/PixMap 绘制、D2D HWND render target 缓存与重建、平台退出期 loader-lock 保护。

## 2. 总体架构

```
┌───────────────────────────── 消费侧（不含具体后端类型） ───────────────────────┐
│  src/Editor.cxx / EditView.cxx / MarginView.cxx / CallTip.cxx                 │
│     AutoSurface → Surface::Allocate() → Surface_Allocate()                    │
│  win32/ScintillaWin.cxx                                                       │
│     PaintToSurface / FullPaintSurface / OnPaintSurface / SCI_SETTECHNOLOGY    │
│  win32/PlatWin.cxx                                                            │
│     FontCached / ListBoxX::Draw / Platform_Initialise / Platform_Finalise     │
└──────────────────────────────────┬────────────────────────────────────────────┘
                                   │ 唯一全局指针 s_pSurfaceFactory
                                   ▼
┌───────────────────────────────────────────────────────────────────────────────┐
│  include/SurfaceFactory.h : class SurfaceFactory : public IUnknown            │
│    GetTechnology / AllocateSurface / CreateFont / GetFontLogFont              │
│    BeginPaint / EndPaint          + SurfaceFactoryBase(AddRef/Release)        │
└──────────┬───────────────────────────┬───────────────────────────┬────────────┘
           │                           │                           │
           ▼                           ▼                           ▼
┌──────────────────────┐  ┌────────────────────────┐  ┌─────────────────────────┐
│ 内置 GDI             │  │ 内置 D2D/DirectWrite   │  │ 外部宿主（SOUI）        │
│ PlatWin.cxx          │  │ SurfaceFactoryD2D.cxx  │  │ SScintillaSurfaceSOUI   │
│ SurfaceFactoryGDI    │  │ SurfaceFactoryD2D      │  │ SurfaceFactorySOUI      │
│ SC_TECHNOLOGY_DEFAULT│  │ SC_TECHNOLOGY_DIRECT.. │  │ SC_TECHNOLOGY_HOST      │
│ SurfaceGDI (HDC)     │  │ SurfaceD2D (ID2D1*)    │  │ SurfaceSOUI (IRender*)  │
└──────────────────────┘  └────────────────────────┘  └─────────────────────────┘
    ↑ 由 SCINTILLA_SURFACE_FACTORY_D2D 是否定义指定（未定义=GDI，定义=D2D）
```

关键契约头：

- `include/SurfaceFactory.h`：`SurfaceFactory` 接口、`SurfaceFactoryBase`、注册/分配 API、Win32 字体助手。
- `include/Platform.h`：`Surface::Allocate()` 声明（无参数）。
- `include/Scintilla.h`：`SC_TECHNOLOGY_HOST = 4`（中性常量，不绑具体宿主名称）。
- `include/ScintillaHeadless.h`：`Scintilla_CreateHeadlessSurface` / `Scintilla_PaintHeadlessSurface`。

## 3. 接口契约

### 3.1 `SurfaceFactory`

```cpp
class SurfaceFactory : public IUnknown {
public:
    virtual ~SurfaceFactory() {}

    /// SC_TECHNOLOGY_* value served by this factory.
    /// SC_TECHNOLOGY_HOST identifies a host-provided SurfaceID backend that
    /// only supports headless editors.
    virtual int GetTechnology() const = 0;

    /// Allocate a Surface instance; the caller owns the returned pointer.
    /// Returns 0 when this backend cannot be used in the current environment.
    virtual Surface *AllocateSurface() = 0;

    virtual FontID CreateFont(const FontParameters &fp) = 0;
    virtual bool GetFontLogFont(FontID fid, void *pLogFontW) const = 0;

    virtual SurfaceID BeginPaint(WindowID wid, SurfaceID sid, const PRectangle &rcPaint) = 0;
    virtual bool EndPaint(WindowID wid, SurfaceID sid, SurfaceID paintContext) = 0;
};
```

- `SurfaceFactoryBase` 提供 `QueryInterface`（`IID_IUnknown` / `IID_SurfaceFactory`）、基于 `InterlockedIncrement` / `InterlockedDecrement` 的 `AddRef` / `Release`，初始引用计数 1，归零时 `delete this`。外部可用任意 COM 风格实现，只要在注册后允许 Scintilla `AddRef` 并在替换/退出时 `Release`。
- `SurfaceID` 由后端解释：GDI / D2D 场景为 `HDC` 或 `ID2D1RenderTarget*`；SOUI 场景为 `IRenderTarget*`。`BeginPaint` 返回 0 表示当前不可绘制并中止本次绘制；`EndPaint` 返回 false 表示 render target 丢失、需要丢弃并重绘。
- 三个 Win32 字体助手 `Scintilla_BuildLogFont`、`Scintilla_CreateFontFromLogFont`、`Scintilla_GetFontLogFont` 供外部工厂复用 Scintilla 的 `FontCached` 字体缓存（以 `LOGFONTW` 作为 `FontID` 载体）。

### 3.2 全局 API（均无 `technology` 参数）

```cpp
void Scintilla_RegisterSurfaceFactory(SurfaceFactory *pFactory);
SurfaceFactory *Scintilla_CreateDefaultSurfaceFactory();
SurfaceFactory *Scintilla_GetSurfaceFactory();
Surface *Surface_Allocate();
// Platform.h: Surface::Allocate()
// Scintilla.h: Platform_Initialise(void *) / Platform_Finalise(int) — 静态库显式生命周期
```

`Editor.h` 的 `AutoSurface` 同步去掉 technology 形参；`src/CallTip.cxx`、`Editor.cxx`、`EditView.cxx`、`MarginView.cxx` 中所有带 technology 实参的调用一并收敛。

### 3.3 刻意不设的能力方法

接口曾包含多个「能力查询/通知」虚方法，最终全部移除，职责按下表收敛：

| 已移除方法 | 原职责 | 替代机制 |
| --- | --- | --- |
| `IsAvailable()` | 后端在当前环境是否可用 | 可用性由 `AllocateSurface()` / `CreateFont()` / `BeginPaint()` 返回 0 表达；D2D 在 `AllocateSurface()` 内检查 `LoadD2D()` |
| `IsHeadlessOnly()` | 后端只接受宿主 SurfaceID、不能画 HDC | 由 `GetTechnology() == SC_TECHNOLOGY_HOST` 判定，与 `Scintilla.h` 的中性常量对齐 |
| `OnResize(WindowID)` | 窗口尺寸变化时失效缓存 render target | `SurfaceFactoryD2D::BeginPaint()` 用 `GetPixelSize()` 与客户区尺寸比对，不一致即 `DropHwndTarget()`；`WM_SIZE` 不再调用工厂 |
| `Finalise()` | 平台退出时释放工厂资源 | 放入 `~SurfaceFactoryD2D()`；Scintilla 只调 `Release()`，由引用计数归零触发析构 |
| `Scintilla_IsSurfaceFactoryAvailable()` | 当前工厂是否可用 | 直接判 `Scintilla_GetSurfaceFactory() != NULL` |

这样 `SurfaceFactory` 只保留「分配资源 + 绘制边界」两类真正需要多态的操作。

## 4. 单工厂模型与生命周期

`PlatWin.cxx` 中只有唯一的全局工厂指针：

```cpp
static SurfaceFactory *s_pSurfaceFactory = 0;

static void ReleaseSurfaceFactory() {
    if (s_pSurfaceFactory) {
        s_pSurfaceFactory->Release();
        s_pSurfaceFactory = 0;
    }
}

void Scintilla_RegisterSurfaceFactory(SurfaceFactory *pFactory) {
    if (s_pSurfaceFactory == pFactory)
        return;
    ReleaseSurfaceFactory();
    s_pSurfaceFactory = pFactory;
    if (s_pSurfaceFactory)
        s_pSurfaceFactory->AddRef();
}

Surface *Surface_Allocate() {
    if (s_pSurfaceFactory)
        return s_pSurfaceFactory->AllocateSurface();
    return 0;
}

Surface *Surface::Allocate() {
    if (!s_platformInitialised)
        return 0;
    return Surface_Allocate();
}
```

要点：

- **内置后端由预编译宏指定，无全局/局部静态工厂对象**：`SurfaceFactoryDefault.cxx` 是唯一按 `SCINTILLA_SURFACE_FACTORY_D2D` 派发的编译单元，使用 `#if defined(_WIN32) && defined(SCINTILLA_SURFACE_FACTORY_D2D)` 判断：宏已定义（CMake 选项 `ON`）返回 `Scintilla_CreateBuiltinD2DFactory()`，否则（未定义 / CMake 选项 `OFF`，含非 Windows）返回 `Scintilla_CreateBuiltinGDIFactory()`；该宏只判断「是否定义」，不解析数值，`-DSCINTILLA_SURFACE_FACTORY_D2D=0` 仍视为定义并选中 D2D。两个创建函数按需 `new`，不保存静态实例。`Platform_Initialise` 仅在 `s_pSurfaceFactory == 0` 时调用它，因此宿主先注册工厂时不会创建内置后端；需要强制内置 GDI 时，宿主可直接调用 `Scintilla_CreateBuiltinGDIFactory()` 并注册（`SScintillaView::Init()` 在 Windows GDI 渲染后端下即如此）。
- **引用计数即所有权**：注册时 `AddRef()`，替换旧工厂与 `Platform_Finalise` 时 `Release()`。`SurfaceFactoryBase::Release()` 归零触发虚析构，工厂自有资源在析构中释放，无需 `s_ownsSurfaceFactory` 或 unregister 接口。
- **外部注册范式**（内部函数 `SScintillaSurfaceSOUI_RegisterFactory()`，业务层入口为 `SScintillaView::Init()`）：
  ```cpp
  SurfaceFactorySOUI *pFactory = new SurfaceFactorySOUI;
  ::Scintilla_RegisterSurfaceFactory(pFactory);
  pFactory->Release(); // 注册内部已 AddRef，释放外部初始引用
  ```
- **静态库显式生命周期契约**：`STATIC_BUILD` 下没有 `DllMain`，Scintilla 内部既不隐式初始化、也不注册 `atexit` 清理钩子。外部必须在创建任何编辑器、Surface 或 Font 之前主动调用公共 C API `Platform_Initialise(hInstance)`（或 `Scintilla_RegisterClasses(hInstance)`），并在所有编辑器销毁后主动调用 `Platform_Finalise(0)`（或 `Scintilla_ReleaseResources()`）。
- **未初始化即创建失败**：`Font::Create`、`Surface::Allocate` 与 `ScintillaWin::CreateHeadless` 均检查 `s_platformInitialised`（内部查询函数 `Platform_IsInitialised()`），未初始化时直接失败返回，不再隐式初始化 `crPlatformLock` 或内置工厂。
- **平台终结无条件释放**：`Platform_Finalise` 先调用 `ReleaseSurfaceFactory()` 释放并清零 `s_pSurfaceFactory`，再销毁光标、注销列表框窗口类并删除 `crPlatformLock`；`Platform_Initialise` 幂等，支持「初始化 → 终结 → 再初始化」循环。
- **渲染后端标识**：`IRenderFactory::Name()`（见 `SOUI/include/interface/SRender-i.h`）返回静态 ASCII 名称：`"gdi"`（Windows 原生与 swinx GDI）、`"skia"`、`"d2d"`；对应 C API 为 `soui_IRenderFactory_Name`。`SScintillaView::Init()` 在 Windows 下用 `Name() == "gdi"` 判定是否走内置 GDI 回退：先 `Platform_Initialise`，必要时用 `Scintilla_CreateBuiltinGDIFactory()` 替换已创建的内置 D2D 工厂，避免对 `render-gdi` 产生静态类型依赖。
- **SOUI 侧调用点**：业务层通过 `SScintillaView` 的静态成员函数显式管理生命周期——创建控件前调用 `SScintillaView::Init()`，所有控件销毁后调用 `SScintillaView::Finalise()`（内部转调 `Platform_Finalise(0)`）。`Init()` 在 Windows 下通过 `IRenderFactory::Name()`（`LPCSTR`，如 `"gdi"` / `"skia"` / `"d2d"`）识别当前渲染后端：为 `"gdi"` 时先 `Platform_Initialise`，再确保当前工厂为内置 GDI：若宏已定义导致 `Platform_Initialise` 创建了 D2D 内置工厂，则调用 `Scintilla_CreateBuiltinGDIFactory()` 并注册替换；否则先注册宿主工厂再 `Platform_Initialise`，避免创建内置后端。例如 `demos/demo/demo.cpp` 在消息循环前 Init、结束后 Finalise；`demos/wasm-demo/soui_main.cpp` 在 `SCtrlsRegister::RegisterCtrls(app)` 前按 `SOUI_WASM_HAS_SCINTILLA` 调用 `SScintillaView::Init()`（wasm 标签关闭时整个实例消失，与 `SApplication` 一样无 Finalise 路径）。`SScintillaView::OnCreate` 不再隐式注册，未调用 `Init()` 时引擎创建直接失败。
- **wasm 与 A/W 兼容**：`SurfaceFactoryBase` 使用 `::InterlockedIncrement/Decrement`（wasm 由 swinx 的 `sysapi.h` 提供，`SurfaceFactory.h` 显式 include `<windows.h>` 以拿到声明）；`SScintillaSurfaceSOUI.cpp` 用 `ConvertTextW()`（`S_CA2W`）把 Scintilla 的 UTF-8 / `m_codePage` 字节整段转成 `SStringW`，直接调用 `IRenderTarget` 的 W 版文字接口，因此不依赖 `TCHAR` / `LPCTSTR`，在 wasm 的 MBCS（`SOUI_USE_UNICODE=OFF`）构建下同样无需中间转换（见 §6.1）。

## 5. 内置后端实现

### 5.1 GDI（`PlatWin.cxx`）

`SurfaceFactoryGDI : SurfaceFactoryBase`，`GetTechnology()` 返回 `SC_TECHNOLOGY_DEFAULT`。`BeginPaint` 直接使用传入的 `HDC`，若 `sid == 0` 则对 `wid` 调 `::GetDC` 并在 `EndPaint` 中 `::ReleaseDC`。`SurfaceGDI` 实现 `Surface` 的全部绘制接口；`FontCached` 创建的 `FormatAndMetrics` 持有 `HFONT` 与 `LOGFONTW`。

### 5.2 Direct2D / DirectWrite（`SurfaceFactoryD2D.cxx`）

D2D 专用符号与 `d2d1.h` / `dwrite.h` 完全隔离在本编译单元，`PlatWin.cxx` 与 `ScintillaWin.cxx` 不再包含 D2D 头或调用 `PlatWin_RegisterD2DFactory` / `PlatWin_FinaliseD2D`。

- `SurfaceFactoryD2D : SurfaceFactoryBase`，`GetTechnology()` 返回 `SC_TECHNOLOGY_DIRECTWRITE`；`LoadD2D()` 惰性加载 `d2d1.dll` / `dwrite.dll` 与 COM 工厂，不可用时 `AllocateSurface()` / `CreateFont()` / `BeginPaint()` 均返回 0。
- `BeginPaint` 按 `sid` 选择绘制目标：`sid != 0`（调用方 HDC）时创建/复用 `ID2D1DCRenderTarget`，用 `BindDC` 绑定到该 HDC（对应 master 的 `SC_TECHNOLOGY_DIRECTWRITEDC` 路径），绑定矩形取 `wid` 客户区、无可用客户区时退回以原点为起点的 `rcPaint` 范围；`sid == 0` 时使用缓存的 `ID2D1HwndRenderTarget`（`D2D1_PRESENT_OPTIONS_RETAIN_CONTENTS`，保留 master `SC_TECHNOLOGY_DIRECTWRITERETAIN` 的局部重绘行为）。目标尺寸变化或 `EndPaint` 遇到 `D2DERR_RECREATE_TARGET` 时仅丢弃对应的缓存目标并返回 false，无需外部 `OnResize` 通知；向 `IRenderTarget` 绘制仍须注册宿主工厂。
- `CreateFont` 仅在 `CreateTextLayout`、`GetLineMetrics` 均成功且 `lineCount > 0` 时读取 `lineMetrics[0]` 设置行距与字体度量，避免失败路径读取未初始化栈内存。
- **资源释放内聚**：`~SurfaceFactoryD2D()` 调用 `DropHwndTarget()`、`DropDCTarget()` 与 `ReleaseSharedD2D()`，释放 `defaultRenderingParams`、`customClearTypeRenderingParams`、`pIDWriteFactory`、`pD2DFactory`、`hDLLDWrite`、`hDLLD2D`。此前多个 D2D 工厂共享全局 COM 指针却各自 `Finalise()`，首个工厂提前 `FreeLibrary` 导致退出崩溃；改为析构内聚释放后，在全局仅维护一个 D2D 工厂的使用方式下已消除。注意共享 COM 指针仍为文件级静态变量，若宿主同时创建/长期保留多个 `SurfaceFactoryD2D` 实例，仍存在先析构者提前释放共享资源的问题（见 §10）。

### 5.3 编译期选择（`CMakeLists.txt`）

`SCINTILLA_SURFACE_FACTORY_D2D` 有 CMake 选项与预编译宏两层含义，不能混用：

- **CMake 选项**（仅 Windows，默认 `OFF`）：`-DSCINTILLA_SURFACE_FACTORY_D2D=ON|OFF`。为 `ON` 时通过 `target_compile_definitions(Scintilla PUBLIC SCINTILLA_SURFACE_FACTORY_D2D)` 定义同名编译宏；为 `OFF` 时不定义。`PUBLIC` 让依赖 `Scintilla` 的测试目标也能用 `#if defined(SCINTILLA_SURFACE_FACTORY_D2D)` 判断当前内置后端。
- **预编译宏**：存在性开关，不解析数值。`SurfaceFactoryDefault.cxx` 用 `#if defined(_WIN32) && defined(SCINTILLA_SURFACE_FACTORY_D2D)` 判断：定义（含 `-DSCINTILLA_SURFACE_FACTORY_D2D=0`）即选中内置 D2D/DirectWrite；未定义才选中内置 GDI（Windows 与非 Windows/swinx 均是）。因此要选 GDI 必须**不定义**该宏，不能用 `=0`；非 Windows 下不要手动定义该宏（`USE_D2D` 不会启用，D2D 工厂退化为空实现）。
- `Platform_Initialise` 在宿主未注册工厂时总会创建一个内置后端，不存在「未定义宏就不创建内置工厂」的行为。
- SOUI 主构建保持选项 `OFF`（不定义宏），内置后端为 GDI；且 `SScintillaView::Init()` 在 Windows GDI 渲染后端下会主动切回内置 GDI，因此即使该选项为 `ON` 也不会让 `render-gdi` 走 D2D。

## 6. SOUI 原生后端与 `SScintillaView`

### 6.1 `SurfaceSOUI`（`controls.extend/SScintillaSurfaceSOUI.cpp`）

`SurfaceSOUI` 把 Scintilla `Surface` 虚方法翻译为 SOUI `IRenderTarget` 调用，覆盖文本、直线/矩形/圆角/椭圆/多边形、位图与 RGBAImage、裁剪、字体度量等。所有坐标在 `PRectangle` 与 `CRect` 间转换；绘制期间保存并还原 `IRenderTarget` 的 font、brush、pen、text color；`PopClip` 后调用 `FlushCachedState()` 失效缓存。

#### A/W 文字接口契约

`SOUI/include/interface/SRender-i.h` 把 `IRenderTarget` 的文字 API 拆成显式 A/W 两版，在 vtable 末尾追加新槽位，旧调用点通过 `UNICODE` 宏映射保持源码兼容（C API 同步生成 `soui_IRenderTarget_*A/W`）：

```cpp
STDMETHOD_(HRESULT, DrawTextA)(THIS_ LPCSTR pszText, int cchLen, LPRECT pRc, UINT uFormat) PURE;
STDMETHOD_(HRESULT, DrawTextW)(THIS_ LPCWSTR pszText, int cchLen, LPRECT pRc, UINT uFormat) PURE;
STDMETHOD_(HRESULT, TextOutA)(THIS_ int x, int y, LPCSTR lpszString, int nCount) PURE;
STDMETHOD_(HRESULT, TextOutW)(THIS_ int x, int y, LPCWSTR lpszString, int nCount) PURE;
STDMETHOD_(HRESULT, MeasureTextA)(THIS_ LPCSTR pszText, int cchLen, SIZE *psz) PURE;
STDMETHOD_(HRESULT, MeasureTextW)(THIS_ LPCWSTR pszText, int cchLen, SIZE *psz) PURE;
STDMETHOD_(HRESULT, MeasureTextExA)(THIS_ LPCSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount DEF_VAL(NULL)) PURE;
STDMETHOD_(HRESULT, MeasureTextExW)(THIS_ LPCWSTR pszText, int cchLen, int *pDx, SIZE *psz, int *pCharCount DEF_VAL(NULL)) PURE;
#ifdef UNICODE
#define MeasureText MeasureTextW
#define MeasureTextEx MeasureTextExW
#else
#define MeasureText MeasureTextA
#define MeasureTextEx MeasureTextExA
#endif
```

- `A` 版输入按本机 ANSI 代码页（CP_ACP；POSIX/wasm 为 UTF-8）解释，`cchLen` / `nCount` 以字节计；`W` 版在 Windows 为 UTF-16、POSIX/wasm 为 UTF-32，长度以 `WCHAR` 计。`cchLen < 0` 时按 `strlen` / `wcslen` 计算。
- `MeasureTextExA/W` 的 `pDx` 按 **Unicode 码点**（UTF-16 代理对算 1 个字符）给出每个字符的累计结束宽度，`pCharCount` 返回实际写出的字符数（≤ `cchLen`）。因为一个字符可能占多个输入单元（ANSI/DBCS 多字节、UTF-16 代理对），`pDx` 缓冲区容量仍按 `cchLen` 项要求，但只有前 `*pCharCount` 项有效；`pDx`、`psz`、`pCharCount` 均可为 `NULL`。
- `MeasureTextA/W` 统一委托 `MeasureTextExA/W(pszText, cchLen, NULL, psz, NULL)`，只测量原始文本，不解析 `&` 助记符、不处理 `\n` / `\r`；保证 `cchLen < 0`、空串与 `psz == NULL` 的口径一致，避免 D2D `DrawText(DT_CALCRECT)` 剥离 `&` 的问题。

`SurfaceSOUI` 文本处理：

- `ConvertTextW()` 按 `m_unicodeMode` 与 `m_codePage` 把 Scintilla 的 UTF-8 或 DBCS 字节流整段一次转成 `SStringW`（`m_unicodeMode ? CP_UTF8 : (m_codePage ? m_codePage : CP_ACP)`），绘制直接调用 `TextOutW`，测量直接调用 `MeasureTextW` / `MeasureTextExW`。不再依赖 `TCHAR` / `LPCTSTR` 与 `S_CW2T` 中转，因此同时兼容 wasm 的 MBCS 构建；非 BMP 字符也不会因代理对拆成两个 `TCHAR` 导致宽度与光标错位。
- 字体经 `LOGFONTW` 桥接：`SurfaceFactorySOUI::CreateFont` 用 `Scintilla_BuildLogFont` + `Scintilla_CreateFontFromLogFont` 纳入 Scintilla 字体缓存，`GetFontLogFont` 回读 `LOGFONTW` 供 `pRT` 选择对象。

**`MeasureWidths` 累计位置语义与批量测量**（修复过多语法分段代码行字符重叠的关键缺陷）：

```cpp
// 修正前：写入单字符宽度，Scintilla 期望累计结束位置 → 字符重叠
positions[i + k] = sz.cx - prevWidth;
// 当前：整段转成宽串，一次 MeasureTextExW 返回每个 Unicode 字符的累计结束位置
const SStringW text = ConvertTextW(s, len);
m_pRT->MeasureTextExW(text, text.GetLength(), &dx[0], NULL, &nChars);
```

三个渲染后端 `MeasureTextExA/W` 的实现（W 版逐字符宽度来源及 A 版衔接方式）：

| 后端 | 文件 | A 版衔接 | W 版逐字符宽度来源 |
| --- | --- | --- | --- |
| GDI（Windows 原生） | `components/render-gdi/win/render-gdi.cpp` | 单次 `::GetTextExtentExPointA`，按 DBCS/ANSI 字符跨度就地压缩 `lpDx` | 单次 `::GetTextExtentExPointW`（`nMaxExtent=0x7FFFFFFF`），按 UTF-16 代理对跨度就地压缩为每 Unicode 字符取最后一个码元的累计值 |
| GDI（swinx / POSIX） | `components/render-gdi/linux/render-gdi.cpp` | `::GetTextExtentExPointA` 按 UTF-8 字节测量并压缩 `lpDx` | `S_CW2A(..., CP_UTF8)` 转 UTF-8 后复用 A 版，保证 W 版与 A 版及实际绘制口径一致 |
| Skia | `components/render-skia/render-skia.cpp` | Windows 用 `S_CA2W(..., CP_ACP)` 转宽串复用 W 版；POSIX/wasm 直接按 `kUTF8_TextEncoding` 测量 | `MeasureText_Skia` 直接把 `WCHAR` 流喂给 `SkPaint::getTextWidths`，逐字符 advance 累加即总宽（与 `measureText` 同源，无需二次测量或中间转换） |
| D2D | `components/render-d2d/render-d2d.cpp` | `S_CA2W(..., CP_ACP)` 转 UTF-16 后复用 `MeasureTextExW` | 同一个 `IDWriteTextLayout` 上 `GetMetrics` 取总宽/行高、`GetClusterMetrics` 按 cluster 内 Unicode 字符数分摊；累计宽度保留浮点后统一 `ceil`，与 GDI/Skia 首字符光标口径一致 |

`SurfaceSOUI::MeasureWidths` 一次把整段 UTF-8/DBCS 转成 `SStringW`，一次 `MeasureTextExW` 取回逐字符累计位置与 `nChars`，再按源字节字符边界（`UTF8CharBytes` / `::Platform::DBCSCharLength`）把 `dx[字符序号]` 回填到 `positions`，不再逐字符前缀调用 `MeasureText`，也不在 `SurfaceSOUI` 侧维护字符宽度缓存。回归用例 `measure_widths_returns_cumulative_positions` 与 `measure_text_ex_matches_measure_text_on_gdi_skia_d2d` 验证 UTF-8 中文 3 字节、英文 1 字节映射，以及三个后端 `pDx` 与 `MeasureText` 的一致性（含 `&`、`&&`、空串与 `psz == NULL`）。

### 6.2 `SurfaceFactorySOUI` 与 headless 入口

```cpp
class SurfaceFactorySOUI : public ::SurfaceFactoryBase {
public:
    virtual int GetTechnology() const { return SC_TECHNOLOGY_HOST; }
    virtual ::Surface *AllocateSurface() { return new SurfaceSOUI(this); }
    // CreateFont / GetFontLogFont / BeginPaint / EndPaint ...
};
```

`BeginPaint` 直接返回宿主传入的 `sid`，`EndPaint` 恒 true。业务层先调用 `SScintillaView::Init()` 注册渲染后端并初始化平台，`SScintillaView::OnCreate` 按当前工厂技术选择 `Scintilla_CreateHeadlessSurface(m_host)`（宿主工厂，`GetTechnology() == SC_TECHNOLOGY_HOST`）或 `Scintilla_CreateHeadless(m_host)`（Windows GDI 回退的内置工厂）；前者会把 `sci->technology` 设为 `SC_TECHNOLOGY_HOST` 后 `InvalidateStyleData()`，确保样式字体落地时即由宿主工厂创建。

`Scintilla_PaintHeadlessSurface(m_sci, pSurfaceContext, &rcLocal)` 把 `pSurfaceContext` 原样作为 `SurfaceID` 传入 `BeginPaint` 与 `Surface::Init`，不再把 `IRenderTarget*` 伪装进 `PAINTSTRUCT.hdc`。

### 6.3 `SScintillaView::OnPaint`：双路径

外层统一按 `PushClipRect` + `GetClipBox`（`GetClipBox` 已返回逻辑坐标，不再减 viewport 原点，直接与客户区求交）得到脏矩形 `rcPaint`，再转为控件局部坐标 `rcLocal`；内部分两条路径：

- **宿主 IRenderTarget 路径**（当前工厂 `GetTechnology() == SC_TECHNOLOGY_HOST`，含 Skia、swinx GDI、wasm 等）：
  ```cpp
  POINT ptOldOrg;
  pRT->OffsetViewportOrg(rcClient.left, rcClient.top, &ptOldOrg);
  Scintilla_PaintHeadlessSurface(m_sci, pRT, &rcLocal);
  pRT->SetViewportOrg(ptOldOrg);
  ```
  不获取 `HDC`，不调用 `AlphaBackup` / `AlphaRestore`；alpha 由 `IRenderTarget` 后端维护。`OffsetViewportOrg` 叠加客户区偏移，不会抵消分层离屏缓存已有的视口原点。
- **Windows 原生 GDI 回退路径**（当前工厂非 `SC_TECHNOLOGY_HOST`，即 §4 中 `Init()` 注册的内置 GDI Surface）：
  ```cpp
  HDC hdc = pRT->GetDC(0);
  CGdiAlpha::AlphaBackup(hdc, &rcPaint, ai); // 须在 SetViewportOrgEx 之前
  SetViewportOrgEx(...);
  SetGraphicsMode(hdc, GM_COMPATIBLE);
  Scintilla_PaintHeadless(m_sci, hdc, &rcLocal);
  SetGraphicsMode(hdc, nOldMode);
  SetViewportOrgEx(...);
  CGdiAlpha::AlphaRestore(ai);
  pRT->ReleaseDC(hdc, &rcClient);
  ```
  `SRenderTarget_GDI` 每次绘制都会构造 `DCBuffer` 合成 alpha，把 `IRenderTarget` 调用拆成多次后性能显著劣于直接 HDC 绘制；回退路径恢复 master 的绘制与 alpha 保护策略，保证原生 GDI 后端下不退化。

## 7. 消费侧绘制路径与技术判定

- `ScintillaWin::PaintToSurface(sid, rcPaint, wid, allowAbandon)` 统一封装一次绘制：取当前工厂 → `BeginPaint` → `AutoSurface surfaceWindow(paintContext, this)` → `Paint(surfaceWindow, rcPaint)` → `surfaceWindow->Reset()` → `EndPaint`；`EndPaint` 返回 false 且 `allowAbandon` 时 `DropGraphics(false)` 并置 `paintAbandoned`。`WndPaint`、`FullPaint`、`OnPaintSurface`、`WM_PRINTCLIENT`、`CTWndProc WM_PAINT` 均走当前工厂。
- `SCI_SETTECHNOLOGY` 按当前唯一工厂判定：`pFac->GetTechnology() == requested && (requested != SC_TECHNOLOGY_HOST || (host_ && !host_->IsNative()))`，既避免原生窗口误切到仅适用于 headless 的宿主后端，也允许 headless 编辑器切换。
- `ListBoxX::Draw` 与 CTWndProc `WM_PAINT` 对宿主后端以 `GetTechnology() != SC_TECHNOLOGY_HOST` 守卫，因为这两处只有真实 `HDC`。
- `FontCached` 与 `ListBoxX::Draw` 均已去掉 `IsAvailable` / `IsHeadlessOnly` 调用，直接依据工厂返回值判空。

## 8. 测试与验证

### 8.1 测试目标与文件

| 目标/文件 | 作用 |
| --- | --- |
| `third-part/Scintilla/test/test_scintilla_soui_surface.cpp` | SOUI `IRenderTarget` 桥接的 gtest 源文件，与 Win32/VLD 测试一起集中在 Scintilla 测试目录、不集中在 `fun_test`；当前未注册到 CMake 目标，需按需独立编译 `SScintillaSurfaceSOUI.cpp` 后运行 |
| `third-part/Scintilla/test/SurfaceLeakTest.cpp` | 纯 Win32 API 窗口程序 `ScintillaSurfaceLeakTest`（MSVC x64 Debug），先断言未初始化时创建失败，再经 `Scintilla_RegisterClasses` 初始化，按编译宏切换内置 GDI/D2D 后端，多轮创建、UTF-8 语法着色、绘制、缩放、滚动、重着色、销毁，最后调用 `Scintilla_ReleaseResources()`；自带 SEH 崩溃栈回溯 |
| `third-part/Scintilla/test/run_vld_test.ps1`、`vld.ini.in` | 配置 VLD 2.5.1 并校验报告含 `No memory leaks detected.` |

`test_scintilla_soui_surface.cpp` 的 9 条用例：

1. `paints_through_render_target_without_zeroing_alpha`：半透明底绘制后 alpha 未被清零。
2. `measure_widths_returns_cumulative_positions`：累计宽度位置正确（UTF-8 中英混排）。
3. `factory_registry_dispatches_builtin_and_host_backends`：宿主/内置工厂技术 ID、`QueryInterface/AddRef/Release`、Surface 与字体分配。
4. `external_factory_is_released_by_scintilla_on_replace`：外部 IUnknown 工厂在替换时由 Scintilla 释放引用。
5. `creation_fails_before_explicit_platform_initialise`：未显式初始化时 Surface/Font/headless 创建均失败，显式初始化后恢复成功。
6. `measure_text_ex_matches_measure_text_on_gdi_skia_d2d`：GDI / Skia / D2D 三个后端的逐字符累计宽度单调递增、末位等于 `MeasureText` 总宽（通过 A/W 宏映射调用）；覆盖含 `&` 的原始文本测量（`&&` 宽于 `&`）、空串与 `psz == NULL` 边界。
7. `get_clip_box_returns_logical_coords_with_viewport_origin`：三个后端在非零 viewport 原点下 `GetClipBox` 均返回逻辑坐标。
8. `view_init_falls_back_to_builtin_gdi_on_windows_gdi_render_factory`：Windows 原生 GDI 渲染后端下 `SScintillaView::Init()` 回退到内置 GDI Surface。
9. `view_init_uses_host_surface_on_skia_render_factory`：Skia 渲染后端下 `SScintillaView::Init()` 保持 `SC_TECHNOLOGY_HOST` 宿主 Surface。

### 8.2 验证命令与结果

```bash
cmake --build build --parallel
ctest --test-dir build -L '^soui-headless$' --output-on-failure

# MSVC x64 Debug，分别覆盖 D2D 与 GDI 内置后端（VLD 选项默认 OFF，需显式打开）
cmake -S . -B build-vld -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Debug -DSCINTILLA_SURFACE_FACTORY_D2D=ON -DSCINTILLA_SURFACE_TEST_USE_VLD=ON
cmake --build build-vld --config Debug --parallel
powershell third-part/Scintilla/test/run_vld_test.ps1
cmake -S . -B build-vld -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Debug -DSCINTILLA_SURFACE_FACTORY_D2D=OFF -DSCINTILLA_SURFACE_TEST_USE_VLD=ON
cmake --build build-vld --config Debug --parallel
powershell third-part/Scintilla/test/run_vld_test.ps1
```

结果（静态库显式生命周期契约下的最终复验）：

- MinGW 全量构建通过；CTest `soui-headless` 705 注册 / 704 实跑全过（1 条原有 `DISABLED_`）。
- MSVC x64 Debug（CMake 选项 `SCINTILLA_SURFACE_FACTORY_D2D=ON`）：`run_vld_test.ps1` → `VLD: PASS (0 leaks)`。
- MSVC x64 Debug（CMake 选项 `SCINTILLA_SURFACE_FACTORY_D2D=OFF`）：`run_vld_test.ps1` → `VLD: PASS (0 leaks)`。
- 验证完成后 `build-vld` 恢复 SOUI 构建配置 `-DSCINTILLA_SURFACE_FACTORY_D2D=OFF`、`-DSCINTILLA_SURFACE_TEST_USE_VLD=OFF`。

### 8.3 过程中定位并修复的关键缺陷

- `MeasureWidths` 返回单字符宽度导致多语法分段代码行字符重叠，见 §6.1。
- 直接使用 Scintilla Surface 时 `crPlatformLock` 未初始化崩溃：最终改为静态库强制外部主动调用 `Platform_Initialise`，未初始化时创建直接失败，避免隐式初始化掩盖宿主生命周期问题。
- 单独运行 gtest 用例时 headless 需设置 `SCI_SETCODEPAGE(SC_CP_UTF8)`，否则含中文样本按 ANSI 解析触发 D2D 断言。
- 多个 D2D 工厂共享全局 COM 指针导致退出期 `0xC0000005`，通过单全局工厂指针与析构内聚释放修复。
- VLD 曾报告 factory map 节点残留，删除 map 后消除；D2D `DIRECTWRITEDC` 绑定区域、`ReleaseDC` 窗口句柄、HWND target 缓存与尺寸检测亦在测试中一并校正。
- 静态库链接下当前 SurfaceFactory 未清理：`Scintilla_ReleaseResources()` 的既有调用点位于 `ExtendCtrls` 的 `ScintillaWnd.cpp`，纯 headless 程序不引用 `CScintillaWnd` 时该目标文件不参与链接。最终不引入 `atexit` 兜底，改为强制外部主动调用 `Platform_Initialise` / `Platform_Finalise`，并由 SOUI 侧与测试/demo 显式落地，见 §4。
- D2D `MeasureText` 走 `DrawText(DT_CALCRECT)` 剥离 `&` 助记符，与 `MeasureTextEx` 口径不一致：三个后端统一拆分为显式 A/W 两版，`MeasureTextA/W` 委托 `MeasureTextExA/W(..., NULL, psz)`，只测量原始文本；`SurfaceSOUI` 统一转宽串走 W 版，见 §6.1。

## 9. 关键文件索引

| 文件 | 职责 |
| --- | --- |
| `third-part/Scintilla/include/SurfaceFactory.h` | `SurfaceFactory` / `SurfaceFactoryBase` 接口、IID、全局注册与分配 API、字体助手 |
| `third-part/Scintilla/include/Platform.h` | `Surface::Allocate()` 无参声明、`AutoSurface` 相关平台契约 |
| `third-part/Scintilla/include/ScintillaHeadless.h` | `Scintilla_CreateHeadlessSurface` / `Scintilla_PaintHeadlessSurface` |
| `third-part/Scintilla/win32/PlatWin.cxx` | 单全局工厂指针、注册/释放、`SurfaceFactoryGDI`、`SurfaceGDI`、字体与平台初始化 |
| `third-part/Scintilla/win32/SurfaceFactoryGDI.h` | `Scintilla_CreateBuiltinGDIFactory()` 声明 |
| `third-part/Scintilla/win32/SurfaceFactoryD2D.h` | `Scintilla_CreateBuiltinD2DFactory()` 声明 |
| `third-part/Scintilla/win32/SurfaceFactoryD2D.cxx` | D2D/DirectWrite 工厂与 Surface 实现、共享资源内聚释放 |
| `third-part/Scintilla/win32/SurfaceFactoryDefault.cxx` | 仅按 `SCINTILLA_SURFACE_FACTORY_D2D` 是否定义选择内置后端（未定义=GDI，定义=D2D） |
| `third-part/Scintilla/win32/PlatWinInternal.h` | GDI/D2D 共享的 `FormatAndMetrics` 与文本缓冲工具 |
| `third-part/Scintilla/win32/ScintillaWin.cxx` | 绘制路径收口、技术判定、headless Surface 入口、移除 `USE_D2D` 分支 |
| `third-part/Scintilla/src/{Editor.h,Editor.cxx,EditView.cxx,MarginView.cxx,CallTip.cxx}` | 去掉 `Surface::Allocate` / `AutoSurface` 的 technology 参数 |
| `third-part/Scintilla/CMakeLists.txt` | 内置后端选项、VLD 泄漏测试目标 |
| `SOUI/include/interface/SRender-i.h`、`SOUI/include/interface/capi/SRender-capi.h` | `IRenderTarget` 显式 A/W 文字接口（`TextOutA/W`、`DrawTextA/W`、`MeasureTextA/W`、`MeasureTextExA/W`）、`IRenderFactory::Name()` 与对应 C API |
| `components/render-{gdi,skia,d2d}/` | 三个渲染后端的 `MeasureTextA/W`、`MeasureTextExA/W` 与 `TextOutA/W` 实现 |
| `controls.extend/SScintillaSurfaceSOUI.h/.cpp` | SOUI `IRenderTarget` Surface（`ConvertTextW` 统一走 W 版）、`SurfaceFactorySOUI` 与内部注册函数 `SScintillaSurfaceSOUI_RegisterFactory()` |
| `controls.extend/SScintillaView.h/.cpp` | DUI 控件入口：静态 `Init()` / `Finalise()` 生命周期接口（Windows GDI 回退判定）、`OnCreate` 按当前工厂创建 headless 引擎、`OnPaint` 双绘制路径 |
| `demos/demo/demo.cpp`、`demos/wasm-demo/soui_main.cpp` | 业务层生命周期入口：桌面端 Init/Finalise，wasm 端按 `SOUI_WASM_HAS_SCINTILLA` 条件 Init |
| `demos/fun_test/CMakeLists.txt` | 原 SOUI Surface 用例已从 `fun_test` 迁出至 `third-part/Scintilla/test/` |

## 10. 已知边界与未覆盖场景

- `SurfaceFactoryD2D` 的 `pD2DFactory` / `pIDWriteFactory` / DLL 句柄仍是编译单元级静态共享状态，析构时无条件 `ReleaseSharedD2D()`；当前依赖「全局仅一个 D2D 工厂」的使用约定，多个 D2D 工厂并存并先后销毁时会提前释放其它实例仍在使用的共享资源。
- Skia / D2D / GDI 三个渲染工厂的 `MeasureTextEx` 与绘制帧耗时已在 `bench_scintillaview.cpp` 中量化（详见 `scintillaview_performance_comparison.md`），但半透明窗口/容器、IME 组合态、选区高亮、光标视觉与 D2D 原生视觉仍未在自动化中覆盖，需在 demo 的「基础控件 → 编辑器及热键 → 代码编辑器」页人工核对。
- VLD 自动报告发生在 CRT 静态析构之后，Scintilla 上游静态容器（如 `Catalogue` / `CaseConvert`）不会被误判为泄漏；脚本以 `No memory leaks detected.` 作为最终判定。
- `include/ScintillaHeadless.h` 文件头注释仍提及"渲染到 HDC"，其实际 API 已同时覆盖 `HDC` 与宿主 Surface 两条路径；后续可按需同步注释。
