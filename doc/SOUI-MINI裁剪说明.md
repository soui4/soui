# SOUI_MINI 能力裁剪说明

本文说明 `-DSOUI_MINI=ON` 轻量模式（能力减法）具体裁掉了哪些功能、保留了哪些能力、组件如何按需开启、界面编程时的注意点，以及 `demos/mini-demo` 的体积与交互验证结果。

- 构建开关：根目录 `CMakeLists.txt` 中的 `option(SOUI_MINI ...)`（默认 `OFF`）
- 配置宏：`config/config.h.in` 生成 `#cmakedefine SOUI_MINI` 与 16 个 `#cmakedefine01 SOUI_BUILD_*` 组件开关
- mini 注册器：`SOUI/include/SApp.h`（`SObjectMiniRegister` 声明与 `SObjectAppRegister` 别名）、`SOUI/src/SApp.cpp`（实现）
- 组件开关消费：`components/com-cfg.h`、`components/commgr2.h`、`third-part/CMakeLists.txt`
- 子目录裁剪：`controls.extend/CMakeLists.txt`、`demos/CMakeLists.txt`
- 体积验证 demo：`demos/mini-demo/`

## 1. 目标与实现思路

目标是让 SOUI4 在**全静态单文件**发布时回到接近 SOUI2 的基础功能与体积量级（≤ 1.5 MB），同时不改变默认构建形态。裁剪分四层完成：

1. **CMake 选项收敛**：`SOUI_MINI=ON` 时强制静态内核/静态组件/静态 CRT，并关闭扩展模块开关，无需逐个手工配置；组件开关不再强制覆盖，用户可按需选择。
2. **模块不进入构建**：`controls.extend` 直接 `return()`；`demos` 只加入 `mini-demo`；`third-part` 只加入基础依赖以及用户启用的可选组件对应子目录。
3. **组件可选项 + 按需链接**：基础三件 `imgdecoder-stb`、`render-gdi`、`resprovider-zip` 默认开启；其余组件默认关闭但可以 `-DSOUI_BUILD_xxx=ON` 或在 cmake-gui 勾选。组件全部编为静态库，是否进入 exe 由链接器按引用决定。STB 解码器只保留 PNG/APNG 路径。
4. **注册表由业务层决定 + 链接期回收**：内核 `SObjectDefaultRegister` 的各注册入口不再有 `SOUI_MINI` 分支，始终注册全部内置控件/皮肤/布局/插值器/动画；mini 模式注册哪些内容由业务层在构造 `SApplication` 时传入的注册器决定——框架提供现成的 `SObjectMiniRegister`（直接实现 `ISystemObjectRegister`：32 类基础控件 + 10 皮肤 + 5 布局 + 9 插值器，动画/值动画不注册），与业务层注册自定义控件是同一机制。`SApplication` 构造函数默认参数与框架工厂 `SouiFactory::CreateApp` 经 `SObjectAppRegister` 别名在 mini 下指向 `SObjectMiniRegister`，业务层传入自己的注册器即可覆盖。未注册的类不进对象工厂，配合 MSVC `/GL` + `/LTCG` + `/OPT:REF /OPT:ICF` + `/GR-`（或 GCC/Clang 的 `-ffunction-sections -fdata-sections -Wl,--gc-sections`）把未被引用的代码从最终可执行文件中剔除。

> 注意：mini 模式没有从 `SOUI/CMakeLists.txt` 中删除高级控件的 `.cpp` 源文件，它们仍参与内核静态库编译，但不会被注册、也不会被链接进可执行文件；如需进一步压缩库体积可在确认无符号依赖后自行裁剪源文件列表。

## 2. CMake 开关的自动变化

打开 `SOUI_MINI=ON` 后，以下选项被强制收敛（源码见根 `CMakeLists.txt`）：

| 选项 | mini 值 | 说明 |
| --- | --- | --- |
| `SOUI_ENABLE_CORE_LIB` | `ON` | 内核编译为静态库 |
| `SOUI_ENABLE_COM_LIB` | `ON` | 组件编译为静态库 |
| `SOUI_SHARED_CRT` | `OFF` | MSVC 使用 `/MT` 静态 CRT |
| `SOUI_EDIT_LITE` | Windows：`OFF`；非 Windows：`ON` | Windows 上 `<edit>` 走常规 `SEdit`→`SRichEdit`，运行时加载系统 `Msftedit.dll`，不编译 `SEditLite.cpp`；非 Windows 无系统 RichEdit，仍用轻量实现 |
| `SOUI_BUILD_RICHEDIT` | `OFF` | 不编译 RichEdit 源码（`richedit41`）；Windows 的系统 RichEdit 由文本服务动态加载 |
| `SOUI_ENABLE_SVG` | `ON` | SVG 皮肤支持：nanosvg 为纯头文件解析库，矢量绘制由渲染器完成（GDI 走 GDI+ `GraphicsPath`），无额外第三方 DLL |
| `SOUI_ENABLE_ACC` | `OFF` | 关闭无障碍（MSAA） |
| `SOUI_ENABLE_SPY` | `OFF` | 关闭 SwndSpy 调试接口 |
| `SOUI_ENABLE_RELOAD` | `OFF` | 关闭 F5 热键重载资源 |
| `SOUI_BUILD_C_API` | `OFF` | 不编译 C 包装层 `soui4_c` |
| `SOUI_BUILD_TOOLS` | `OFF` | 不编译 `tools/` 工具 |
| `SOUI_BUILD_GAMES` | `OFF` | 不编译 `games/` 示例游戏 |

组件开关（默认值，均可被用户覆盖）：

| 选项 | mini 默认 | 说明 |
| --- | --- | --- |
| `SOUI_BUILD_IMGDECODER_STB` | `ON` | 基础组件：图片解码（仅 PNG/APNG） |
| `SOUI_BUILD_RENDER_GDI` | `ON` | 基础组件：GDI 渲染后端 |
| `SOUI_BUILD_RES_ZIP` | `ON` | 基础组件：ZIP 资源提供器（配合 `zlib`/`aupng` 依赖） |
| `SOUI_BUILD_IMGDECODER_WIC` | `OFF` | 可选：WIC 解码 |
| `SOUI_BUILD_IMGDECODER_GDIP` | `OFF` | 可选：GDI+ 解码 |
| `SOUI_BUILD_RENDER_D2D` | `OFF` | 可选：Direct2D 渲染 |
| `SOUI_BUILD_RENDER_SKIA` | `OFF` | 可选：Skia 渲染 |
| `SOUI_BUILD_LOG4Z` | `OFF` | 可选：日志组件 |
| `SOUI_BUILD_TASKLOOP` | `OFF` | 可选：任务循环线程池 |
| `SOUI_BUILD_HTTPCLIENT` | `OFF` | 可选：HTTP 客户端 |
| `SOUI_BUILD_RES_IPC` | `OFF` | 可选：IPC 资源提供器 |
| `SOUI_BUILD_RES_7ZIP` | `OFF` | 可选：7z（及 7zip 资源提供器） |
| `SOUI_BUILD_SCRIPT_LUA` | `OFF` | 可选：Lua 脚本模块 |
| `SOUI_BUILD_TRANSLATOR` | `OFF` | 可选：多语言翻译模块 |
| `SOUI_BUILD_NETWORK` | `OFF` | 可选：网络模块 |
| `SOUI_BUILD_WS` | `OFF` | 可选：WebSocket（libwebsockets） |

16 个 `SOUI_BUILD_*` 会写入生成的 `config.h`（`#cmakedefine01`），`components/com-cfg.h`、`components/commgr2.h` 直接按宏条件编译，不再需要手工改源码。

编译器/链接器优化（仅在 mini 下追加）：

- MSVC：Release 下把 `/O2` 换成 `/O1`、`/Ob2` 换成 `/Ob1`，追加 `/Gy /GL /GR-`，链接 `/INCREMENTAL:NO /OPT:REF /OPT:ICF /LTCG`。
  - `/GR-` 关闭 C++ RTTI：SOUI 的自省与类型转换使用 `DEF_SOBJECT` / `IsClass` / `sobj_cast`，不依赖 `dynamic_cast`/`typeid`；关闭后 `.rdata$r` 中的类型描述符与 complete object locator 被移除，VS2008 x64 实测从 1,571,840 字节降到 1,417,728 字节（-154,112 字节）。在 mini 构建内新增代码请勿使用 `dynamic_cast`/`typeid`。
- 非 MSVC（非 Darwin/iOS）：编译 `-Os -ffunction-sections -fdata-sections`，链接 `-Wl,--gc-sections -s`。

## 3. 被裁掉的功能清单

### 3.1 控件（26 类不再注册）

mini 注册器 `SObjectMiniRegister`（声明在 `SOUI/include/SApp.h`，实现在 `SOUI/src/SApp.cpp`）注册 32 类基础窗口/控件；`SObjectDefaultRegister::RegisterWindows` 本身不再有 mini 分支。以下 26 类不在 mini 注册器内，XML 中写出对应标签会因对象工厂找不到类型而创建失败；业务层如需其中某类，可从 `SObjectMiniRegister` 派生并补充注册：

| 被裁控件（类名） | XML 标签/用途 |
| --- | --- |
| `SRootWindow` | 根窗口容器（宿主内部根节点由框架自行创建） |
| `SAnimateImgWnd` | `animateimg` 动画图片控件 |
| `STreeCtrl` | `tree` 树控件 |
| `SHeaderCtrl` | `header` 列表表头 |
| `SListCtrl` | `listctrl` 传统列表控件 |
| `SHotKeyCtrl` | `hotkey` 热键输入框 |
| `SSpinButtonCtrl` | `spinbutton` 数值微调框 |
| `SMCListView` | `mclistview` 大数据列表视图 |
| `STileView` | `tileview` 磁贴视图 |
| `STreeView` | `treeview` 树视图 |
| `SCalendar` | `calendar` 日历 |
| `SDateTimePicker` | `datetimepicker` 日期时间选择 |
| `SFrame` | `frame` 分组框架 |
| `SStackView` | `stackview` 堆栈视图 |
| `SStackPage` | `stackpage` 堆栈页 |
| `SRichEdit` | `richedit` 标签（XML 不直接注册；Windows 下 `<edit>` 内部由 `SEdit`→`SRichEdit` 实现，运行时加载系统文本服务） |
| `SComboEdit` | `comboedit` 可编辑下拉框 |
| `SSwitch` | `switch` 开关 |
| `SSearchDropdownList` | 搜索下拉列表 |
| `SToolBar` | `toolbar` 工具栏 |
| `SDockBar` | `dockbar` 停靠栏 |
| `SRebar` | `rebar` 伸缩条 |
| `SKeyboardSpacer` | 软键盘占位控件 |
| `SModalRoot` / `SModalView` | 模态窗口根/视图 |
| `SActiveX` | ActiveX 宿主（仅 Windows） |

> 完整模式注册 58 个类，mini 保留 32 个（含 `SListView`，用于 MVC 演示），差值为 26。`SListView` 依赖的 `SViewBase`、`SItemPanel`、`SListViewItemLocator`、`SAdapterBase` 均在 mini 内核中可用。

### 3.2 皮肤（3 种不再注册）

| 被裁皮肤 | 用途 |
| --- | --- |
| `SSkinGradation2` | 二型渐变皮肤 |
| `SSKinGroup2` | 二型分组框皮肤 |
| `SSkinTreeLines` | 树控件连线皮肤 |

### 3.3 布局（5 种不再注册）

| 被裁布局 | 用途 |
| --- | --- |
| `SAnchorLayout` | 锚点布局 |
| `SFlowLayout` | 流式布局 |
| `SHFlowBox` | 横向流式布局容器 |
| `SVFlowBox` | 纵向流式布局容器 |
| `SFrameLayout` | 层叠/框架布局 |

### 3.4 插值器（18 种不再注册）

完整模式注册 27 种插值器；mini 仅保留 9 种基础插值器：

- 保留：`SLinearInterpolator`、`SAccelerateInterpolator`、`SDecelerateInterpolator`、`SAccelerateDecelerateInterpolator`、`SAnticipateInterpolator`、`SAnticipateOvershootInterpolator`、`SBounceInterpolator`、`SCycleInterpolator`、`SOvershootInterpolator`
- 裁掉：`SQuadIn/Out/InOut`、`SCubicIn/Out/InOut`、`SSineIn/Out/InOut`、`SExpoIn/Out/InOut`、`SBackIn/Out/InOut`、`SQuintIn/Out/InOut` 共 18 种。

### 3.5 动画与值动画（全部不再注册）

mini 注册器 `SObjectMiniRegister::RegisterAnimation()` 与 `RegisterValueAnimator()` 为空实现；内核 `SObjectDefaultRegister` 的对应函数已恢复为全量注册（不再按 mini 跳过）：

- 动画（6）：`SAnimation`、`SAnimationSet`、`SAlphaAnimation`、`SScaleAnimation`、`SRotateAnimation`、`STranslateAnimation`
- 值动画（7）：`SIntAnimator`、`SByteAnimator`、`SFloatAnimator`、`SColorAnimator`、`SPointAnimator`、`SSizeAnimator`、`SRectAnimator`

影响：通过对象工厂按名称创建的动画/值动画（XML `<animation>`、`animate="1"` 等）在 mini 下不可用；控件内部直接 `new` 的补间逻辑不受工厂注册影响（如 `SSliderBar` 的数值/手柄过渡、`SCheckBox`/`SRadioBox` 的悬停动画仍可工作）。如果确实需要 XML/工厂动画，业务层可从 `SObjectMiniRegister` 派生，在派生类的 `RegisterAnimation()`/`RegisterValueAnimator()` 中注册所需动画类（动画类源码仍在内核库中编译），并自行承担体积。

### 3.6 组件与第三方库

- **默认组件**：mini 下只默认开启 `IMGDECODER_STB`、`RENDER_GDI`、`RES_ZIP`（另有无条件依赖 `Usp10`），其余组件默认 `OFF`。打开 `-DSOUI_BUILD_xxx=ON` 或 cmake-gui 勾选即可启用。
- `components/com-cfg.h`：
  - `#pragma comment(lib, ...)` 全部按 `SOUI_BUILD_xxx` 条件包裹：未启用的组件不会被链接；
  - `SComMgr` 在 mini 下保留全部 `Create*` 方法，但方法体按 `SOUI_BUILD_xxx` 条件编译——未启用时直接 `return FALSE`，不产生任何符号引用；`GetRenderModule()` 返回 `NULL`。
- `components/commgr2.h`：mini 下 `SCOM_MASK` 由 16 个 `SOUI_BUILD_*` 宏按位组合，`SComMgr2` 静态分支与 `com-cfg.h` 保持一致；未启用组件的 `Create*` 分支内联为 `return FALSE`。
- `third-part/CMakeLists.txt`：mini 分支始终加入 `zlib`、`pbl_aupng`、`stdint`，并按开关条件加入对应子目录：
  - `SOUI_BUILD_RES_7ZIP` → `7z`
  - `SOUI_BUILD_SCRIPT_LUA` → `lua-54`
  - `SOUI_BUILD_RENDER_SKIA` → `skia`
  - `SOUI_BUILD_WS`（以及非 Windows 的 `SOUI_BUILD_HTTPCLIENT`）→ `openssl-cmake`
  - 非 Windows 的 `SOUI_BUILD_HTTPCLIENT` → `libcurl`
  - `SOUI_BUILD_WS` → `libwebsockets`
  - `sqlite3`、`jsoncpp`、`Scintilla`、`richedit41`、`Detours`、`smiley`、`gtest` 不进 mini 构建。
- `controls.extend/CMakeLists.txt`：直接 `return()`，不编译扩展控件库 `ExtendCtrls`（如 `SGridCtrl`、图表、表格等扩展控件全部不可用）。
- `demos/CMakeLists.txt`：只构建 `demos/mini-demo`，其余演示与 `fun_test` 不参与。
- C 包装层（`capi-export/soui4_c`）、`tools/`、`games/` 均关闭。

> 按需链接的实测口径（VS2008 x86）：
> - 默认配置：`mini-demo.exe` = 1,127,424 字节（SVG 支持 + 圆角皮肤全部换 SVG 九宫格后的当前基线）。
> - 仅打开 `SOUI_BUILD_TASKLOOP=ON`：`taskloop.lib` 已生成，但 demo 未引用，exe 体积与默认配置完全一致（零增量）。
> - 仅打开 `SOUI_BUILD_LOG4Z=ON`：`log4z.lib` 已生成，且 `SAppCfg::DoConfig` 的日志分支会引用 `SComMgr2::CreateLog4z`，链接器按引用将其链入，exe 变为 1,081,856 字节（+58,880）。
> 因此“不影响体积”指未启用的组件不编译、启用但未被代码引用时不链接；一旦开启的组件被实际代码路径引用（如日志组件被 `SAppCfg` 引用），会按其真实体积计入。

### 3.7 图像解码、渲染与编辑框能力

- **渲染**：默认唯一后端为 `render-gdi`（纯 GDI）；用户可自行开启 `RENDER_SKIA`/`RENDER_D2D`（会显著增加体积并引入对应第三方依赖）。
- **图片格式**：`components/imgdecoder-stb` 在 mini 下编译时定义
  `STBI_NO_JPEG STBI_NO_BMP STBI_NO_PSD STBI_NO_TGA STBI_NO_GIF STBI_NO_HDR STBI_NO_PIC STBI_NO_PNM STBI_NO_WEBP`，即只保留 **PNG/APNG**：
  - APNG 由 `pbl_aupng` 解码（支持多帧与帧延时）；
  - 普通 PNG 由 `stbi_load_from_memory` 解码；
  - 写回只保留 PNG（`stbi_write_png`），TGA/BMP/JPG 写回返回 `E_NOTIMPL`。
- **SVG**：`SOUI_ENABLE_SVG=ON`（可改回 OFF），`<imglist src="svg:xxx"/>` 皮肤可用；nanosvg 解析 XML 资源中的 SVG 文本，GDI 渲染器经 GDI+ 反走样矢量绘制并按 scale 光栅化缓存，高分屏下无锯齿。导入表会因此增加 `gdiplus.dll`（系统组件）。
- **资源提供器**：默认保留 PE 资源、文件资源、ZIP 资源（`resprovider-zip`）；7z/IPC 资源提供器可按组件开关启用。
- **编辑框**：
  - Windows 上 `SOUI_EDIT_LITE=OFF`，`<edit>` 走常规 `SEdit`→`SRichEdit`（无窗口 RichEdit 文本服务），`SRichEdit::InitTextService()` 运行时 `LoadLibrary("Msftedit.dll")` 并取 `CreateTextServices`，因此导入表中不会出现 `msftedit.dll`；支持 `cueText`、`vcenter`、`padding`、`colorText`、`readOnly`、`multiLines` 等属性。
  - 非 Windows 平台 mini 下 `SOUI_EDIT_LITE=ON`，仍由 `SEditLite` 提供纯文本编辑，不依赖系统 RichEdit。
  - `SOUI_BUILD_RICHEDIT=OFF` 表示不编第三方 `richedit41` 源码，与上面的系统 RichEdit 文本服务不冲突。

### 3.8 体积之外的行为差异

- `SOUI_ENABLE_RELOAD=OFF`：不再响应 F5 热重载资源/皮肤。
- `SOUI_ENABLE_SPY=OFF`：不再提供 SwndSpy 注入与调试。
- `SOUI_ENABLE_ACC=OFF`：不提供 MSAA 无障碍树与接口。
- C API、UIAutomation 相关工具与测试目标在 mini 下不可用。

## 4. 保留的能力清单

| 分类 | mini 保留内容 |
| --- | --- |
| 基础窗口/控件（32 类） | `SWindow`、`SPanel`、`SStatic`、`SButton`、`SImageWnd`、`SProgress`、`SImageButton`、`SHrLine`、`SCheckBox`、`SIconWnd`、`SRadioBox`、`SRadioGroup`、`SLink`、`SGroup`、`SScrollView`、`SRealWnd`、`SToggle`、`SCaption`、`STabCtrl`、`STabPage`、`SSplitPane`、`SSplitWnd`、`SSplitWnd_Col`、`SSplitWnd_Row`、`SSliderBar`、`SScrollBar`、`SListBox`、`SListView`（MVC 列表）、`SEdit`（Windows：系统 RichEdit；非 Windows：Lite）、`SComboBox`、`SComboView`、`SMenuBar` |
| MVC 支持 | `SAdapterBase`/`ILvAdapter`、`SItemPanel` 行面板与 `<template>` 行模板回收复用、`SListView::SetAdapter/GetAdapter/EnsureVisible/SetSel/GetSel`、`notifyDataSetChanged()`、`EventLVSelChanged` 选中事件 |
| 内置皮肤（10 种） | `SSkinImgList`、`SSkinImgCenter`、`SSkinImgFrame`、`SSkinImgFrame2`、`SSkinButton`、`SSkinGradation`、`SSkinScrollbar`、`SSkinColorRect`、`SSkinShape`、`SSKinGroup` |
| 布局（5 种） | `SouiLayout`、`SLinearLayout`、`SHBox`、`SVBox`、`SGridLayout` |
| 插值器（9 种） | Linear、Accelerate、Decelerate、AccelerateDecelerate、Anticipate、AnticipateOvershoot、Bounce、Cycle、Overshoot |
| 渲染/解码/资源 | `render-gdi`（含 GDI+ 矢量 SVG 绘制）；STB（PNG/APNG 解码 + PNG 写回）；`resprovider-zip`（PE/文件/ZIP 资源）；nanosvg（SVG 皮肤） |
| 基础框架能力 | XML 布局与样式类、命名字体/颜色/字符串/尺寸、`SSkinShape` 矢量形状（矩形/圆/环/多边形、圆角、描边、实心、阴影）、按钮/复选框/单选框/滑块/进度条等状态皮肤、`SHostWnd` 消息循环、`<caption>` 标题栏拖动与双击最大化、`<tabctrl>` 页签切换、事件映射、`SWindow::SetWindowText`/`IProgress::SetValue` 等标准接口、`utilities4` 基础工具 |

## 5. 编写 mini 界面时的注意点

1. **只使用已注册类型**：XML 里出现第 3 节列出的被裁控件/皮肤/布局/插值器/动画，会在资源加载时报“找不到对象类型”或创建失败。设计阶段请直接按第 4 节清单选型。
2. **GDI 下的 `SSkinShape` 渐变**：`SRenderTarget_GDI::CreateGradientBrush()` 返回 `E_NOTIMPL`，因此 `<shape>` 内的 `<gradient>` 刷子在 GDI 下不会绘制；请使用 `<solid>` + `<stroke>`，或改用 `<gradation>`（`DrawGradientRect` 可用）。`mini-demo` 的标题栏、卡片、进度填充、体积卡均采用“实心 + 描边”。
3. **命名字体引用必须带 `@font/` 前缀**：字体在 `values:font` 中定义为 `<f12b value="..."/>` 后，布局与样式类中要写 `font="@font/f12b"`；直接写 `font="f12b"` 会被当成字体描述串解析并回落到默认字体（表现是所有文字都变成同一字号）。
4. **多态图片皮肤的资源名要对齐**：`uires.idx` 的 `name` 与 `.rc` 中资源标识必须一致（`mini-demo` 中为 `skin_check`/`skin_radio`/`skin_slider_thumb`）；`<imglist states="8" checkAsPushdown="0"/>` 用于 8 帧复选/单选精灵（normal/hover/push/disable × 未选/选中），滑块手柄使用 `states="4"`。多帧精灵在 SVG 中按水平逐帧排列（总宽 = 单帧宽 × states）。
10. **SVG 资源**：`uires.idx` 用独立的 `<svg>` 资源类型节，皮肤写 `src="svg:名字"`；SVG 文件必须**无 BOM**（`nsvgParse` 直接解析字节流），且不要写 XML 声明。仓库内置的 nanosvg 已扩展支持 `<text>`（GDI 渲染器经 GDI+ 绘制文本节点），但文字外观依赖运行环境字体，需要固定观感时仍建议用矢量路径。SVG 皮肤自带按 scale 的光栅化缓存，DPI 缩放时自动重光栅化。
11. **圆角矩形皮肤用 SVG 九宫格替代 `colorrect`/`shape`/`button`**：GDI 的 `FillSolidRoundRect` 画圆角无反走样，`cornerRadius` 越大锯齿越明显；mini-demo 已把页签、卡片、chip、cell、按钮、编辑框底、进度/滑块轨道等全部换成 `<imgframe src="svg:xxx" margin="l,t,r,b" states="N"/>`（GDI+ 矢量绘制）。注意 `margin` 只有 `<imgframe>` 支持，`<imglist>` 是整图拉伸；多态精灵在 SVG 中按水平逐帧排列；帽区 margin 取 `cornerRadius+1` 以上才能保住圆角。
5. **`sliderbar` 的轨道皮肤**：`SSliderBar`（`<sliderbar>`）是带手柄的进度控件（`DEF_SOBJECT(SProgress, L"sliderbar")`），`bkgndSkin` 轨道皮肤必须带 `<size>`（例如 `<size width="6" height="6"/>`）以提供轨道高度；交互值通过 `EventSliderPos`（`EVT_SLIDER_POS`）事件回传。
6. **编辑框**：Windows mini 的 `<edit>` 是常规系统 RichEdit（运行时加载 `Msftedit.dll`），`skin`/`padding`/`vcenter`/`text`/`cueText` 均可用；非 Windows mini 的 `<edit>` 为纯文本 `SEditLite`。`<edit>` 的文本编辑区为无窗口文本服务，键盘输入经宿主焦点窗口转发。
7. **`<caption>` 标题栏**：宿主窗口需无系统边框（如 `WS_POPUP | WS_CLIPCHILDREN`），XML 的 `<SOUI>` 上加 `wndType="appMain" appWnd="1" resizable="1"`；`SCaption` 负责按住拖动与双击最大化/还原（依赖 `WS_THICKFRAME`/`WS_MAXIMIZEBOX`），内部子控件若是按钮等可交互控件不会触发拖动。关闭按钮使用 `<button id="1" .../>` 并在宿主 `EVENT_MAP_BEGIN()` 中写 `EVENT_ID_COMMAND(1, OnClose)`，`OnClose()` 里 `PostMessage(WM_CLOSE)`。关闭按钮皮肤已换成四态 SVG `imgframe`（`skin_btn_close`），不再有 GDI 描边问题。
8. **`<tabctrl>` 页签**：`tabSkin` 四态映射为 normal/hover/pushdown(选中)/disable（mini-demo 用四态 SVG `imgframe`），文字颜色用 `colorText/colorTextHover/colorTextPush/colorTextDisable`；`tabHeight`/`tabWidth` 取 `-1` 为 wrapContent（按文字 + `textPadding` 计算）、`-2` 为 matchParent；`frameSkin` 画页面区背景（`mini-demo` 复用 `skin_card`）。不要给 mini 的 `tabctrl` 配 `animateSteps`，避免依赖动画过渡路径。
9. **`<listview>` 的 MVC 写法**：XML 中 `listview` 只是壳，必须代码里 `SetAdapter(new CMiniLvAdapter)` 后 `Release()`；模板节点内子控件用绝对 `pos`/`size`（模板 layout 不传给回收面板）；适配器 `getView` 中仅当 `pItem->GetChildrenCount()==0` 时 `InitFromXml(&xmlTemplate)`，再按 `item_*` 名字填值；行选中色用 `pItem->SetColor(CR_INVALID, RGBA(r,g,b,255))` 自定义（默认选中色为深蓝）；改数据后调用 `static_cast<SAdapterBase*>(pLv->GetAdapter())->notifyDataSetChanged()`，滚动定位用 `EnsureVisible(index)`，选中事件是 `EventLVSelChanged`（`iOldSel`/`iNewSel`），不是 `EventItemSelChanged`（后者用于多选模式）。

## 6. mini-demo 展示的能力与体积

`demos/mini-demo` 是一个 760×600（dp 单位）的无系统边框单文件全静态程序，界面同时承担“可视化能力边界”“tab/MVC 演示”和“体积 HUD”三项职责，并带 DPI 缩放支持：窗口创建前动态开启 `SetProcessDPIAware`，按系统 DPI（或 `MINI_DEMO_SCALE` 环境变量覆盖，取值 50–400）计算 scale，`SHostWnd::SetScale(scale, rect)` 重排；UIDEF 用 `<unit defUnit="dp"/>` 让全部无单位布局尺寸随 scale 缩放，字体经 `SDpiAwareFont` 自动放大，SVG 皮肤按 scale 光栅化保持矢量清晰：

| 界面元素 | 验证/展示的 mini 能力 |
| --- | --- |
| 顶部 `<caption>` 标题栏 + 右侧 `×` 关闭按钮 | `SCaption` 拖动/双击最大化；关闭按钮 `id=1` 经 `EVENT_ID_COMMAND(1, OnClose)` 退出，进程正常返回 0 |
| 标题栏 Logo、标题、chip 标签 | `SSkinImgList`（SVG 单帧 Logo：渐变圆角方块 + 矢量 S4）、`SSkinShape` 圆角/描边/半透明 `rgba()`、`@font/*` 命名字体 |
| `<tabctrl name="tab_main">` 三页签 | `STabCtrl` + `STabPage`：基础控件 / MVC 列表 / 组件选项；`tabSkin` 为四态 SVG `imgframe`，`frameSkin` 为 SVG 卡片皮肤 |
| 页签 1“基础控件” | 四态按钮（主/幽灵/禁用）、状态条、复选/单选 SVG 八态精灵（含禁用项）、`sliderbar`（SVG 手柄）+`progress` 联动、`SSkinColorRect` 编辑框（Windows 为系统 RichEdit） |
| 页签 2“MVC 列表” | `<listview name="mvc_lv">` + `CMiniLvAdapter : SAdapterBase`：12 行演示数据（GDI/STB/ZIP/系统 RichEdit/caption/tabctrl/listview/滑块/Lua/Skia/7z/HTTP），每行是头像+名称+开关说明+进度条+状态 5 个控件；点击行显示浅靛蓝选中高亮并更新 `mvc_status`；“打乱顺序”调用 `notifyDataSetChanged()`，“追加一行”后 `EnsureVisible` 滚到底部并选中新行（上限 16 行） |
| 页签 3“组件选项” | 12 个可选组件卡片，展示 `-DSOUI_BUILD_xxx=ON` 的组件开关清单与“按需链接”说明 |
| 右侧“Mini 能力覆盖”卡片 | 静态说明保留能力（32 类控件、caption/tabctrl/MVC、5 布局、10 皮肤、GDI/PNG/ZIP、系统 RichEdit 与组件按需链接） |
| 右下“当前可执行文件体积”卡片 | 运行时用 `GetModuleFileNameW` + `GetFileAttributesExW` 读取自身 exe 大小，显示 x86/x64、MiB 数值、与 1.50 MiB 预算的比例进度条 |

体积与验证记录（2027-01-02，全部为 Release 全静态单文件、默认组件配置）：

| 工具链 / 架构 | 文件大小 | 约合 | 导入的 DLL | `--smoke` |
| --- | --- | --- | --- | --- |
| VS2022 17.14 x64（CMake 4.2.1） | 1,467,392 字节 | 1.40 MiB | 仅系统 DLL | 退出码 0 |
| VS2008 SP1 x86（CMake 3.18.4） | 1,127,424 字节 | 1.08 MiB | 仅系统 DLL | 退出码 0 |
| VS2008 SP1 x64（CMake 3.18.4） | 1,515,008 字节 | 1.45 MiB | 仅系统 DLL | 退出码 0 |

- 三套产物导入表均仅含系统 DLL（`KERNEL32/USER32/GDI32/GDIPLUS/IMM32/MSIMG32/SHLWAPI/SHELL32/ole32`；`GDIPLUS` 为 SVG 矢量绘制所需），不含 `MSVCR90`/`MSVCP90`/`VCRUNTIME` 等 CRT 运行库，不含第三方 DLL，也不静态导入 `msftedit.dll`（RichEdit 文本服务在运行时 `LoadLibrary`，实测进程模块列表中存在 `Msftedit.dll`）；`SetProcessDPIAware` 为运行时动态加载，不新增导入。
- `--smoke` 三套退出码均为 0；点击关闭按钮后进程正常退出（返回码 0），不是被强杀。
- 三套产物均截图核对：标题栏/关闭按钮（SVG Logo 矢量清晰）、页签四态与切页、复选/单选 SVG 精灵、MVC 行模板渲染与选中高亮、追加行滚动到新行、系统 RichEdit 输入、按钮计数、滑块/进度联动与 HUD 数值（`1.08 MiB / x86`、`1.45 MiB / x64`、`1.40 MiB / x64`）均正常。DPI 验证：系统 125% DPI 下窗口自动放大为 950×750 且布局/字体/SVG 整体缩放无锯齿；`MINI_DEMO_SCALE=150` 时窗口 1140×900 缩放正确；`MINI_DEMO_SCALE=100` 下全交互脚本（页签/列表/编辑框/关闭按钮退出 rc=0）复跑通过。
- VS2008 x64 在加 `/GR-` 前为 1,571,840 字节（1.499 MiB，贴线），加 `/GR-` 后为 1,417,728 字节（1.35 MiB）；注册器改为业务层选择后 +31 KB（VS2008 链接器 `.reloc` 节零填充松弛）；开启 SVG 支持后再 +67 KB（nanosvg 解析与 GDI+ 矢量路径），圆角皮肤换 SVG 九宫格后再 +6 KB，x64 余量约 0.055 MiB，仍在 1.50 MiB 预算内。
- 未覆盖：Windows x86/x64 之外的平台（Linux/macOS/wasm/FreeRTOS/Android/OHOS）未在本轮做 mini 全静态体积与界面实测；这些平台会命中根 CMake 的非 MSVC `-Os/-ffunction-sections/--gc-sections` 分支，且非 Windows 仍使用 `SEditLite`，需在对应 SDK 环境单独验证。可选组件中的 Skia/7z/Lua/libwebsockets/libcurl/openssl 本轮仅验证了 `LOG4Z`/`TASKLOOP` 的编译与链接口径，未逐一验证所有可选组件在 VS2008 下的完整编译（开启后需自行确认第三方依赖与编译器版本要求）。

## 7. 如何调整或扩展 mini 范围

- **关闭 mini**：去掉 `-DSOUI_MINI=ON`（或设为 `OFF`）即可恢复默认完整构建，其他配置方式不受影响。
- **启用某个可选组件**：直接 `cmake -S . -B build -DSOUI_BUILD_xxx=ON`，或在 cmake-gui 中勾选对应的 `SOUI_BUILD_*` 缓存项；`config.h` 会生成对应宏，`com-cfg.h`/`commgr2.h`/`third-part/CMakeLists.txt` 自动跟随，无需再改源码。
- **补回某个控件/皮肤/布局/插值器**：在 `SOUI/src/SApp.cpp` 对应函数的 `#ifdef SOUI_MINI` 分支中补一行 `objFactory->TplRegisterFactory<...>();`，链接器会自动带入所需代码（会相应增加体积）。
- **补回动画**：从 `SObjectMiniRegister` 派生一个注册器，在派生类的 `RegisterAnimation()`/`RegisterValueAnimator()` 中注册所需动画类；`_InitApp()` 的注册调用已统一，不按 mini 跳过。
- **继续压体积**：可评估把 PNG 精灵改为更少颜色/更小尺寸（`mini-demo` 的 4 张精灵已用 128 色调色板 PNG 压缩到合计约 5.6 KB）、进一步精简 `mini.cpp` 的演示内容、或在确认符号无引用后在 `SOUI/CMakeLists.txt` 排除高级控件/矩阵等源文件。当前已采用的 `/GR-` 是单项收益最大的开关（VS2008 x64 约 -150 KB）。
