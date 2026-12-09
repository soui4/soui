---
name: soui-app-dev
description: SOUI 4 应用开发代码生成 Skill。当用户要求基于 SOUI 框架编写界面代码时使用，包括自定义控件、宿主窗口与对话框、消息与事件映射、XML 布局、资源与皮肤、适配器列表、异步任务，以及应用入口初始化。它生成符合 SOUI 宏体系（DEF_SOBJECT、SOUI_ATTRS、SOUI_MSG_MAP、EVENT_MAP）的代码，C++ 标准不绑定、以用户项目自身约定为准，而非通用 GUI 或 MFC 写法。与维护框架本身的 soui-dev Skill 不同，本 Skill 面向使用框架写业务应用的开发者。
agent_created: true
---

# SOUI 4 应用开发代码生成

## 用途

让生成的代码"一次写对"SOUI 的表达方式。SOUI 不是标准 C++ GUI 库：控件靠宏注册到 XML，属性靠宏表解析，事件靠事件映射表分发，窗口靠宿主类加两套映射表驱动，后台任务靠 `ITaskLoop` + 异步事件回到 UI 线程。把通用 C++ 或 MFC 习惯套进 SOUI 会得到能编译但跑不起来、或根本编译不过的代码。本 Skill 提供这些约定的决策流程和可直接复用的骨架。

区分两个 Skill：

- **本 Skill（soui-app-dev）**：用框架写应用——生成控件、窗口、布局、事件、资源、异步任务代码。
- **soui-dev**：维护框架本身——改 `SOUI/`、`swinx/`、跑 CTest 门禁、刷 API 清单、PR 流程。
- **soui-modules-build**：入口的模块装配与构建形态——`SAppCfg` / `SCOM_MASK` / `SComMgr2`、渲染与解码后端、DLL 与静态 LIB 选择、组件开关与部署。
- **soui-animation**：数值动画与属性动画的完整范式——`SValueAnimator` / `SPropertyAnimator` / `SAnimatorSet` / `SAnimatorGroup`、关键帧、回调与生命周期。
- **soui-objref**：`IObjRef` 引用计数设计与 `SAutoRefPtr` 的所有权判定——自定义接口、工厂返回值/输出参数/借用指针的接管方式、跨 DLL 生命周期。本 Skill 里的 `SAutoRefPtr` 只按本领域用法书写，所有权有疑问时转 soui-objref。

如果用户是在改框架内核或跑验证流程，转到 soui-dev；如果是写业务界面代码，用本 Skill；如果是配 WinMain 模块或 DLL/LIB 构建，转 soui-modules-build；如果要写完整动画代码，转 soui-animation；如果要确认接口指针所有权或自定义引用计数类，转 soui-objref。

## 生成代码前的固定动作

每次生成代码前，先完成以下判断，不要直接开写：

1. **确认目标产物落在哪一类**：自定义控件 / 宿主窗口或对话框 / 事件处理 / XML 布局 / 应用入口与资源 / 列表适配器 / 异步任务。按下面"场景路由"读对应 reference。
2. **确认控件与属性的注册闭环**：凡是新增控件类，必须同时给出 `DEF_SOBJECT` 的标签名、XML 里对应的标签、以及应用入口的 `RegisterWindowClass`（自定义窗口）或 `SCtrlsRegister`/工厂注册（扩展控件）。缺任一项，XML 里写这个标签就会失败。
3. **确认事件闭环**：按钮点击这类命令用 `EVENT_NAME_COMMAND` / `EVENT_ID_COMMAND`；自定义业务事件用 `DEF_EVT_EXT` + `addEvent` + `FireEvent` + `EVENT_NAME_HANDLER`。函数签名要与宏要求一致（无参 / 带 `IEvtArgs*` / 带 `CPoint`）。
4. **确认 C++ 标准口径**：**应用开发不绑定任何 C++ 标准**。按用户项目的构建配置与既有代码风格生成，用户用 C++03 / 11 / 14 / 17 / 20 都可以，不要主动套用框架维护期的 C++03 禁项（框架自身要兼容 VS2008，那是 soui-dev 的约束）。真正不能改的是 SOUI 的 API 形态：`STDMETHOD_` / `SCONST` / `THIS` / `OVERRIDE` / `BOOL` / `SAutoRefPtr` 等照原文保留，不要把 `SAutoRefPtr` 换成 `std::unique_ptr`，也不要把 `STDMETHOD_` 改写成 C++11 语法。若用户项目启用了 `ENABLE_STDFUNCTOR`，可用 `StdRunnable` + `std::function`/lambda 投递任务；未启用时自行派生 `SRunnable`。
5. **确认编码**：生成的 `.cpp`/`.h`/`.xml` 文件用 UTF-8 + BOM（swinx 子模块例外，见 soui-dev）。
6. **确认布局尺寸**：这是最高频错误。任何 `size` / `width` / `height` 里的 `-1` / `-2` 都要先读 `references/layout-rules.md` 的"符号速查与陷阱"，确认是 wrap_content 还是 match_parent、以及在排列轴还是交叉轴。不确定就写具体 dp 值。
7. **确认异步路径**：常规后台任务（扫描、解码、转码、下载）用单个 `ITaskLoop` + `STaskHelper::post` 往返 `GetMsgLoop()`，不要上 NotifyCenter；只有多任务去重/优先级/统计、多模块观察同一份任务状态时才用数据中心化方案。跨线程传递的字符串一律 `std::string` / `std::tstring`，**不要传 `SStringA/W/T`**。详见 `references/async-tasks.md`。

> **最重要的一个坑**：`size="-1,-1"` 是按内容（wrap_content），`size="-2,-2"` 是撑满父容器（match_parent）。在 `vbox`/`hbox` 里**不要把排列轴设成 `-2`**（vbox 的高度、hbox 的宽度）——它会独占父容器全长，把兄弟控件挤出可视区。想让子元素吃掉剩余空间用 `weight="1"` 并把排列轴尺寸设为 `0`。详见 `references/layout-rules.md`。

## 场景路由

| 用户要什么 | 先读 | 可复用模板 |
|---|---|---|
| 自定义控件：继承 SWindow、画自己的界面、加属性 | `references/custom-control.md` | `assets/templates/custom_control.h` / `.cpp` |
| 宿主窗口、模式对话框、窗口生命周期、消息映射 | `references/window-and-dialog.md` | `assets/templates/host_dialog.h` / `.cpp` |
| 按钮点击、自定义事件、事件订阅、冒泡 | `references/events.md` | 嵌入上面模板 |
| **弹出菜单与 tooltip**：SMenuEx、menuRoot、tip 布局 | `references/menus-and-timers.md` | — |
| **定时器**：宿主 `MSG_WM_TIMER` 与控件 `MSG_WM_TIMER_EX` 两套机制、`ITimer` 边界 | `references/timers.md` | — |
| **布局规则**：size/pos/padding/weight/gravity/各布局容器、`-1`/`-2` 陷阱 | `references/layout-rules.md`（先读） | `assets/templates/window_layout.xml` |
| XML 资源引用语法、控件标签、include | `references/xml-layout.md` | `assets/templates/window_layout.xml` |
| 应用入口、资源加载、注册自定义类、命名 ID | `references/app-init-and-resources.md` | `assets/templates/app_init.cpp` |
| 列表/树/tile/comboview、MVC 适配器、数据绑定 | `references/list-and-adapter.md` | — |
| **控制代码分模块**：多个 Handler 分管功能页、事件表串联 | `references/module-organization.md` | — |
| **SVG 图形**：`src="svg:xxx"`、SVG 1.1 子集限制 | `references/svg-and-graphics.md` | — |
| **动画**：补间动画 XML、属性动画、AnimatorSet 编排、插值器 | `references/animation.md` | — |
| **异步任务（默认）**：单个 worker、`STaskHelper::post` 往返 UI、进度回调、取消 | `references/async-tasks.md`（先读） | `assets/templates/async_worker.h` / `.cpp` |
| **异步任务（数据中心化）**：多任务去重/优先级/统计、NotifyCenter 事件 | `references/async-tasks.md` | `assets/templates/async_task_center.h` / `.cpp` |
| 容易踩的坑、命名与类型细节 | `references/pitfalls.md` | — |

一次任务常跨多个场景（例如"写一个带自定义控件的窗口"要读 custom-control + window-and-dialog + events + layout-rules）。按依赖顺序读，不必一次全读。涉及尺寸一律先读 layout-rules；涉及后台任务一律先读 async-tasks。

当前 Skill 未成体系覆盖的领域：`components/SIpcObject`、`httpclient`/`network`、`ScriptModule-LUA` 的绑定细节、MSAA/无障碍、拖放与手势识别。遇到这类需求，先读对应源码与 demo 实证再生成，不要套通用 C++/GUI 写法；若成为高频任务，再拆成独立 reference。

## 生成代码的硬性规则

### 宏体系不可替换

- **控件注册**：`DEF_SOBJECT(基类, L"标签名")`，标签名是 XML 里写的字符串。
- **属性表**：`SOUI_ATTRS_BEGIN()` 到 `SOUI_ATTRS_END()`，用 `ATTR_INT` / `ATTR_BOOL` / `ATTR_STRINGT` / `ATTR_COLOR` / `ATTR_CUSTOM` 等宏；复杂属性写 `HRESULT OnAttrX(const SStringW&, BOOL bLoading)` 再用 `ATTR_CUSTOM` 挂上。
- **消息表**：`SOUI_MSG_MAP_BEGIN()` 到 `SOUI_MSG_MAP_END()`，用 `MSG_WM_PAINT_EX` / `MSG_WM_LBUTTONDOWN` / `MSG_WM_TIMER_EX` 等宏。绘制函数是 `void OnPaint(IRenderTarget *pRT)`。
- **事件表**：`EVENT_MAP_BEGIN()` 到 `EVENT_MAP_END2(基类)`；宿主窗口常用 `EVENT_MAP_END2(SHostWnd)`。
- **宿主窗口消息表**：`BEGIN_MSG_MAP_EX(类名)` 到 `END_MSG_MAP()`，以 `CHAIN_MSG_MAP(基类)` 和 `REFLECT_NOTIFICATIONS_EX()` 收尾。
- **命名空间**：所有 SOUI 类型声明包在 `SNSBEGIN` / `SNSEND` 之间，不要手写 `namespace SOUI {}`。

### 查找子控件

- `FindChildByName2<T>(L"name")` — 按 XML `name` 属性查找并转型，最常用。
- `FindChildByID(R.id.xxx)` / `FindChildByID2<T>(R.id.xxx)` — 按 uiresbuilder 生成的整型 ID 查找。
- 返回值可能为 `NULL`，使用前判空。
- 类型不匹配时 `sobj_cast` 比 C 风格强转安全。

### 消息继续传递

宿主窗口的 `OnCreate` / `OnSize` / `OnDestroy` 等若只处理一部分逻辑，要调用 `SetMsgHandled(FALSE)` 让基类继续处理（或用 `SHostWnd::OnXxx(...)` 显式转发）。漏掉会导致窗口样式、布局、DPI 行为不正常。

### 字符串与类型

- `SStringT` 是 TCHAR 串，`SStringW` 是宽串；XML 属性名和控件名一律用宽串字面量 `L"..."`。
- 宽窄转换用 `S_CW2T` / `S_CT2W` 等宏，不要手写 `WideCharToMultiByte`。
- 布尔用 `BOOL` / `TRUE` / `FALSE`，不用 C++ `bool` 表达 SOUI 状态（内部 `bool` 字段除外）。
- `HRESULT` 属性处理返回 `S_OK` / `E_FAIL`。

### 资源引用语法（写在 XML 里）

- 字符串：`@string/name`；颜色：`@color/name`；皮肤：`skin="_skin.sys.xxx"` 或自定义 skin 名。
- 图片：`src="ICON_LOGO:16"` 这类 `资源类型:名称` 形式；SVG 用 `src="svg:名称"`（仅 1.1 子集，见 svg-and-graphics.md）。
- 内置控件标签：`window` / `text` / `button` / `imgbtn` / `edit` / `checkbox` / `radio` / `listctrl` 等；自定义控件标签来自 `DEF_SOBJECT`。

### 后台任务的线程边界

- 常规任务用 `STaskHelper::post(m_pTaskLoop, this, &Class::WorkerMethod, args..., false)` 投递，再用 `STaskHelper::post(GetMsgLoop(), this, &Class::UiMethod, args...)` 回 UI 线程。worker 线程只做 I/O、解码、计算，**不碰任何控件**。
- 不要默认上 `SNotifyCenter::FireEventAsync`；它只适合需要多任务去重/优先级/统计、多模块观察同一份任务状态的数据中心化场景。走那条路时，exe 里用 `DEF_EVT_EXT`（不是 `DEF_EVT`），入口 `EnableNotifyCenter(TRUE)` + `addEvent(EVENTID(...))`。
- **跨线程字符串一律 `std::string` / `std::tstring`**。`SStringA/W/T` 的引用计数是非原子 `int`，跨线程复制会竞态；只在单一线程内部使用，边界处转换。
- 窗口退出时先置原子取消标志，再 `stop()` 任务循环；需要时退订动态事件、`KillTimer`，最后销毁窗口。详见 async-tasks.md。

## 资源使用方式

- 先按"场景路由"读一个 reference，再复制对应模板到目标目录、改类名和标签名。
- 模板里的 `SFooCtrl` / `L"foo"` 等是占位符，生成时替换成用户实际命名。
- 生成 XML 时，控件的 `name` 属性要与 C++ 里 `FindChildByName2` / `EVENT_NAME_*` 用的字符串完全一致——这是最常见的静默失效点。
- 涉及行为验证时，参考 soui-dev 的验证流程（构建 + `ctest -L '^soui-headless$'`）；GUI 表现需人工或 `soui-gui` 烟测，不要声称已验证像素。

## 交付前自检

- [ ] 每个新增控件类都有 `DEF_SOBJECT`，且 XML 标签名与之一致。
- [ ] 自定义窗口类在应用入口注册（`RegisterWindowClass`），扩展控件走工厂注册。
- [ ] 事件处理函数签名与所用宏匹配；自定义事件已 `addEvent`。
- [ ] 宿主窗口消息表以 `CHAIN_MSG_MAP` 加 `REFLECT_NOTIFICATIONS_EX()` 收尾，需要继续传递的分支调用了 `SetMsgHandled(FALSE)`。
- [ ] XML 里的 `name` / `id` 与 C++ 查找和事件绑定字符串完全一致。
- [ ] 代码符合用户项目自身的 C++ 标准（不强制 C++03），SOUI 宏与类型照原文保留；文件带 UTF-8 BOM。
- [ ] 异步任务：默认走 `STaskHelper::post` 往返；worker 不碰控件；跨线程字符串是 `std::string`/`std::tstring` 而非 `SStringA/W/T`；退出前先置取消标志再 `stop()`。若用 NotifyCenter，事件已 `addEvent`、通知中心已 `EnableNotifyCenter`。
- [ ] 若用了菜单/定时器：自绘菜单走 `SMenuEx` + `menuRoot` 且传 scale；定时器用对消息映射宏并在销毁时成对停止。
- [ ] 说明哪些行为需要 GUI 人工验证，未验证的如实标注。
