# 常见陷阱与命名细节参考

生成 SOUI 应用代码时最容易错的地方。每一条都对应仓库里实际出现过的写法。

## C++ 标准口径

**应用开发不绑定 C++ 标准。** 按用户项目的构建配置与现有代码风格生成：C++03、C++11、C++14、C++17、C++20 都可以，不要主动套用框架维护期的禁项。主仓库按 C++03 写、要兼容 VS2008，那是 `soui-dev`（维护框架）的约束，不是 SOUI 应用开发者的约束。仓库根目录在非 Windows 平台设置 `CMAKE_CXX_STANDARD 11`；`demos/wallpaper` 就用 `std::string` / `std::map` / `std::vector` 等标准容器组织异步任务代码。

真正需要保留的是 SOUI 自己的 API 形态，与 C++ 标准无关：

- `STDMETHOD_` / `SCONST` / `THIS` / `CTHIS` / `OVERRIDE` 是 SOUI 宏，照原文写，不要改成 `override`、`const` 等 C++11 关键字形式。
- `BOOL` / `TRUE` / `FALSE` 表达 SOUI 状态；`HRESULT` 属性处理返回 `S_OK` / `E_FAIL`。
- `SAutoRefPtr<T>` 是 SOUI 接口指针的持有方式，**不要**换成 `std::unique_ptr` / `std::shared_ptr`——SOUI 接口用的是自己的引用计数（`AddRef`/`Release`）。用户自己的普通对象用什么智能指针随项目习惯。
- 事件订阅统一用 `Subscriber(&Class::Method, this)`，这个工厂函数两种配置都可用。`ENABLE_STDFUNCTOR` 为 1 时（C++11 及以上自动开启）才额外有 `StdRunnable` / `std::function` 版本的任务对象；未开启时后台任务自行派生 `SRunnable`。这与"用户用哪个 C++ 标准"无关，取决于该宏的实际取值。

gtest 的 `ASSERT_NE(ptr, NULL)` 在 C++03 下会编译失败——这条只在给框架仓库写测试时相关（走 `soui-dev`），应用代码不必据此降级。

## 编码

- 生成的 `.cpp` / `.h` / `.xml` 用 UTF-8 + BOM。
- 改写已有文件时保留其原编码/行尾，不要整目录批量转换。
- swinx 子模块是新文件无 BOM + LF，但那属于框架维护，不是应用代码。

## 字符串

- `SStringT` / `SStringW` 是 SOUI 字符串类，不是 `std::string`；拼接用 `+` 或 `Format`。
- XML 属性名、控件名、事件名一律宽串：`L"btn_ok"`。
- 宽窄转换用 `S_CW2T` / `S_CT2W` 等宏，不要手写 `WideCharToMultiByte` / `MultiByteToWideChar`。
- `_T("...")` 用于 TCHAR 字面量。
- `GETSTRING` 返回 `SStringW`，设置文本给控件时可能要 `S_CW2T` 转换。

## 跨线程字符串

- `SStringA` / `SStringW` / `SStringT` **不是线程安全的**：共享数据 `TStringData::nRefs` 是普通 `int`，`AddRef()` / `Release()` 用非原子的 `nRefs++` / `nRefs--`，写时复制的 `Lock()` / `Unlock()` 也没有跨线程同步。
- 跨线程边界（投递参数、回传结果、事件字段、回调 userData）一律用 `std::string`（UTF-8）或 `std::tstring`（TCHAR）；进入 UI 线程后再转回 `SString*`。
- 不要保存 `SString.c_str()` 指针跨线程使用；`std::string u8 = S_CT2A(s, CP_UTF8).c_str();` 是安全的，因为构造时立即复制内容。
- 常规后台任务用 `STaskHelper::post(m_pTaskLoop, ...)` + `STaskHelper::post(GetMsgLoop(), ...)` 往返，不要默认上 NotifyCenter；只有多任务去重/统计/多模块观察同一状态时才走数据中心化。详见 `references/async-tasks.md`。

## 控件生命周期

- 构造函数里控件树还没建好，**不要** `FindChildByName`。查找放到 `OnInitDialog` / `OnCreate` 之后。
- `OnDestroy` 里按初始化的逆序释放资源：适配器、`new` 出来的 ItemData、手动 `new` 的绑定器、COM/GDI+ 等。
- 适配器对象作为窗口类成员或堆对象，不能是绑定函数里的局部变量。
- 接口指针用 `SAutoRefPtr` 持有，避免手动 `Release`。

## 消息映射

- 两套表都要有：事件映射表（`EVENT_MAP_*`）处理 DUI 事件，宿主消息表（`BEGIN_MSG_MAP_EX`）处理原生消息。
- 宿主消息表以 `CHAIN_MSG_MAP(基类)` + `REFLECT_NOTIFICATIONS_EX()` 收尾。
- 只处理部分逻辑的 `OnCreate` / `OnSize` / `OnDestroy` 要 `SetMsgHandled(FALSE)`，否则基类行为丢失。
- 自定义消息用 `MESSAGE_HANDLER(uMsg, func)`。

## 事件

- 自定义事件四步：定义（`DEF_EVT_EXT`）、注册（`addEvent`）、触发（`FireEvent`）、订阅（`EVENT_*_HANDLER`）。漏 `addEvent` 事件静默丢失。
- 事件 ID 用 `EVT_EXTERNAL_BEGIN + N`，N 应用内唯一。
- `EVENT_NAME_COMMAND` 的处理函数无参；`EVENT_NAME_HANDLER` 的处理函数收 `IEvtArgs*`。签名写反会编译失败。
- `EVENT_NAME_*` 里的 name 必须与 XML 的 `name` 完全一致（宽串、大小写）。
- 动态 `subscribeEvent` 要在对象销毁前退订。

## XML 与资源

- 自定义控件标签来自 `DEF_SOBJECT` 的第二个参数，拼错就创建失败。
- `size="-1,-1"` 是按内容，`-2` 是撑满，别用反。**更重要**：在 `vbox`/`hbox` 里把排列轴（vbox 的高、hbox 的宽）设成 `-2` 会让子元素独占父容器、挤出兄弟控件；应改成 `0` + `weight="1"`。详见 `references/layout-rules.md`。
- `@string/` / `@color/` / `skin=` / `src=` 的引用要在资源提供器里存在，否则显示默认样式。
- 用 `R.id.xxx` 前必须 `app.InitXmlNamedID(...)`。

## 验证边界

- 构建通过不等于功能正确。无头测试只覆盖资源到控件树和状态变化，不验证画面与输入。
- 渲染、鼠标输入、窗口事件派发需要 `soui-gui` 烟测或人工操作；没有工具时记录操作环境、步骤、预期结果，并如实标注未自动覆盖。
- 生成代码后说明哪些行为需要 GUI 人工验证，不要声称已验证像素。
