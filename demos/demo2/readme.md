# demo2 —— 用纯 C 语言使用 SOUI（capi 宏版）

本示例演示**不写一行 C++**，直接通过 SOUI 的 C 接口完成一个完整应用：
创建应用、加载资源、定义界面、响应事件、操作控件，并用 C 实现自定义控件和列表适配器。

## 这一版改了什么

- **全部调用改成 capi 宏**：统一使用 `<interface/capi/soui-capi.h>` 提供的
  `Interface_Method(obj, ...)` 写法，例如 `ISouiFactory_CreateApp(...)`、
  `IWindow_SetWindowText(...)`、`IRenderTarget_FillRectangle(...)`、
  `ILvDataSetObserver_onChanged(...)`；不再直接写 `obj->lpVtbl->Method(obj, ...)`。
- **全新浅色仪表盘 UI**：介绍卡片 + 操作栏 + 列表卡片 + 交互卡片 + 状态栏；
  圆角白卡片、青色强调色、扁平滑块、带状态徽标的三列列表项、可点击自绘控件。
- **补全了旧版缺失的环节**：旧版只实现了 `ILvAdapter` 却没有挂到 `IListView`，列表始终是空的；
  新版在绑定事件时创建适配器并挂接，由窗口统一释放，Add / Clean 能真正刷新列表。
- **恢复自绘非客户区（沿用 master 的方案）**：`dlg_main.xml` 的 `<ncpainter system="false">`
  让 `SNcPainter` 接管 `WM_NCCALCSIZE` / `WM_NCPAINT` / `WM_NCHITTEST`，标题栏与边框由 SOUI
  自己画；`sysid_icon` / `sysid_title` / `sysid_min` / `sysid_max` / `sysid_restore` /
  `sysid_close` 是 SOUI 内建 ID，按钮事件由 `SHostWnd` 转成 `WM_SYSCOMMAND`，拖标题栏移动、
  拖八边形边框缩放也都由 `SNcPainter` 处理。这条路**只在真 Win32 上成立**：`SNcPainter`
  依赖 `WM_NCCALCSIZE` / `WM_NCPAINT` 的非客户区模型，而 swinx 平台（X11 / Wayland /
  macOS / 移动端）从不投递 `WM_NCCALCSIZE`、NC 尺寸恒为 0，所以
  `SNcPainter::InitFromXml` 在这些平台直接忽略 `<ncpainter>`，宿主改用
  `WS_OVERLAPPEDWINDOW`，标题栏和边框由窗口管理器提供（X11 靠 `_MOTIF_WM_HINTS` 的
  decorations，它只认 `WS_CAPTION`）。Windows 侧按 `WS_POPUP | WS_CAPTION` 创建，
  `WS_CAPTION` 用来保留系统菜单和双击最大化，再由 `WM_NCPAINT` 盖掉原生标题栏。
  标题与图标来自 XML 的 `title` / `bigIcon` /
  `smallIcon`；`minsize="860,560"` 仍是窗口最小尺寸。
- **非客户区配色跟着浅色主题走**：4dp 边框 + 38dp 标题栏，激活/非激活两套背景和标题色；
  三个系统按钮用 `imgbtn` + 自制浅色扁平图标（`uires/image/nc_btn_*.png`，三态横排：
  normal 灰 / hover 青 / push 深青，关闭按钮 hover 变红），与 master 的 imgbtn 方案一致。
  XML 的 `width="932" height="574"` 在 Windows 上是**窗口外框**尺寸（含边框与标题栏），
  内容区由 `SHostWnd` 扣掉 NC 尺寸后得到；swinx 平台上窗口内没有 NC，它就是客户区尺寸。
- **去掉模块级全局工厂**：对话框通过 `DemoDialogCtx` 把主窗口指针传给消息回调和按钮事件槽。
- **主窗口保持 `translucent="0"` 且不闪**：X11 后端的窗口画布改成**服务端后备存储** ——
  帧先画进一块 X pixmap，帧结束用**一条** `xcb_copy_area` 把脏矩形搬上窗口。整帧只有这一个
  请求改动窗口像素，合成器不可能看到"只清了屏、还没画控件"的中间态。客户端内存零增长、
  没有客户端拷贝，改动只在 `swinx/src/platform/x11/`，其它平台与 SOUI 宿主层不受影响。
  swinx 侧 GetDC/ReleaseDC 配对提交、`SendExposeEvent` 不 flush 让提交语义更干净（保留，
  但不是消除闪烁的前提）。

## capi 宏怎么用

每个接口指针都有 `lpVtbl`，capi 宏把 C++ 风格的 `p->Method(...)` 映射成 C 可用的
`IMethod(p, ...)`；接口仍用引用计数管理，用完必须 `Release()`。

`soui-capi.h` 是总入口，但其中 `sipcobj-capi.h` 引用的底层接口是 C++ 专用的。
demo2 不使用 IPC，所以在 `soui_app.h` 里先定义 `__SIPCOBJ_CAPI_H__` 跳过这一段，
其余接口头都是 C 兼容的。

只有两处 capi 尚未提供宏，保留了直接虚表调用，并已在代码注释中标明：
`IListView::GetAdapter` 与 `IListView::SetAdapter`。
`IStringW` 也不在 capi 覆盖范围内，属性处理器和 `getItemDesc` 保留了该接口的直接调用。

## 为什么 `translucent="0"` 不再闪

**根因：一帧不是原子呈现。**

`translucent="0"` 时，`SHostWnd::_UpdateHostSurface()` 原来用 `CreateRenderTarget2(hwnd)`，
绘制直接落在窗口画布上。一帧 940×620 的重绘是几十到几百条 X 请求，X server 逐条执行，
通常要几毫秒；合成器（本机是 Wayland 会话 + GNOME Shell/Mutter，demo 是 XWayland 客户端）
按 vsync 采样窗口内容。采样点落在这一批请求中间，屏幕上就会出现"刚清完屏、控件还没画"的
半成品 —— 看鼠标 hover 和拖滑块时最明显。

判断依据很简单：`ClearRect(rcInvalid, 0)` 画的黑色在同一帧后续绘制中一定会被完全覆盖，
拖完静止后抓帧也确认没有黑块残留；但把 `ClearRect` 屏蔽掉，闪烁确实变轻了。最终帧一样、
观感却不同，只能是**中间态被显示过**。

实测（真实拖动 slider/滚动条，同时以 ~24 fps 抓窗口内容）：

| 状态 | 采样帧数 | 抓到"整行黑"的帧 | 最暗帧平均亮度（170×40 采样带） |
| --- | --- | --- | --- |
| 直绘窗口（基线） | 144 / 138 / 150 | 400 / 5760 / 400 个纯黑像素 | 212 / **39** / 212 |
| **服务端 pixmap + 一次 `CopyArea`（当前）** | 145 / 137 / 152 | **0 / 0 / 0** | 224（= 静止帧） |

### 修复：在 X11 后端让一帧只提交一次

要点：**一次原子的提交需要一块"不可见"的画布**，但它不必在客户端。把窗口画布的 cairo surface
从窗口 drawable 改绑到一块同尺寸、同深度的 X pixmap，帧结束时一条 `xcb_copy_area` 搬过去：

```cpp
// SConnection::CreateWindowSurface()：服务端 pixmap 当画布
bs->pixmap = xcb_generate_id(connection);
xcb_create_pixmap(connection, bs->depth, bs->pixmap, win, wid, hei);
surf = cairo_xcb_surface_create(connection, bs->pixmap, visual, wid, hei);

// SConnection::commitCanvas()：一帧一条请求
cairo_surface_flush(surface);              // deferred_clear / fallback image 落地
xcb_copy_area(connection, bs->pixmap, bs->window, bs->gc, ..., rcDst);
flush();
```

- 客户端内存零增长：pixmap 在 X server（XWayland）里，窗口像素本来就在那儿（每窗口 +2.3 MB 记在 X server 账上）；
- 每帧成本是一条服务端 `CopyArea`（实测 36 µs @ 940×620、106 µs @ 1920×1200）；每帧客户端 CPU
  与直绘持平（≈1.7 ms），客户端 RSS 不变（106.4 MB）；
- 缩放时 `ResizeSurface()` 换 pixmap 并把旧内容的重叠部分搬过去，未重画的区域不会闪黑；
- 改动只在 `swinx/src/platform/x11/SConnection.{h,cpp}`，`shostwnd.cpp` 保持原来的
  `CreateRenderTarget2(hwnd)`，`render-gdi`/`sdc`/`wnd.cpp` 一行未改。

用 `LD_PRELOAD` hook libxcb 实证（一次真实拖拽）：窗口上 RENDER 操作 **0 条**（604 条全在
pixmap 上），到窗口的 `xcb_copy_area` 35 条 = 提交 35 次 —— 一帧一条。

### 曾经走错的四个方向（已回退）

1. **只在 flush 时机上做文章**：`GetDC/ReleaseDC` 配对延迟提交 + 去掉 `SendExposeEvent` 的
   `xcb_flush()`。每帧确实只剩一次 flush，但 `flush` 只决定"何时把请求交给 server"，
   不决定"何时被看到"，所以闪烁照旧。
2. **屏蔽不透明窗口上的透明清除**：`ClearRect(...,0)` 在 24 位窗口上确实是 `PictOpClear`，
   屏蔽后中间态由黑变背景色，症状变轻、机制没变。该 cairo 补丁已回退，vendor cairo 保持原样。
3. **SOUI 宿主层离屏画布**：让 `translucent="0"` 也画在客户端离屏 RT 上，由 presenter 每帧
   一次全帧 `BitBlt`。效果达标，但客户端多一块与窗口等大的缓冲区、每帧多一次客户端拷贝，
   而且改的是平台无关的 `shostwnd.cpp`，对所有平台生效 —— 已回退。
4. **把整窗 pixmap 做在 swinx 里但不保留内容**：缩放后不重画就闪黑；现在换 pixmap 时保留重叠内容解决。

更完整的排查记录见 `swinx/doc/FLICKER_DEBUG.md`。

## 教学路线（建议按顺序阅读）

| 文件 | 讲什么 |
| --- | --- |
| `demo2.c` | 主流程：初始化 → 建窗口 → 绑事件 → 消息循环 → 清理，五步串起全部能力 |
| `soui_app.c` / `.h` | 加载渲染工厂与图片解码器、创建 `IApplication`、加载系统/用户资源、`InitXmlNamedID`；也是 capi 宏的统一入口 |
| `soui_customctrl.c` / `.h` | 纯 C 自定义控件 `<testCtrl>`：`SetUserData` + `SetSwndProc` + `SetAttrHandler` + `SetCreateObjectCallback`；用 `IRenderTarget_*` 宏画底色、描边、进度条和文字，点击可刷新 |
| `soui_window.c` / `.h` | 创建 `IHostWnd`（自绘非客户区的宿主样式）、查找子控件、`CreateFuncSlot` 订阅事件、按名订阅 |
| `soui_controls.c` / `.h` | 菜单（`IMenu`/`IMenuEx`）、模式对话框、列表适配器增删、滑块事件、原生 `HWND` 互操作 |
| `TestLvAdapter.c` / `.h` | 纯 C 实现的 `ILvAdapter`：手写虚函数表 + 引用计数 + 观察者通知 + 三列模板填充 |

界面布局在 `uires/xml/dlg_main.xml`（主窗口）与 `dlg_test.xml`（对话框）中：主窗口 XML 的
`<ncpainter>` 节点就是非客户区演示，子节点用 `id="sysid_*"` 而不是 `name=`，所以不需要
重新生成 `res/resource.h`。字符串/颜色/皮肤在 `uires/values/`（NC 相关皮肤是
`skin_active` / `skin_inactive` / `demo_nc_border`，按钮图皮肤是 `demo_nc_btn_*`），
默认样式在 `uires/uidef/init.xml`，资源索引是 `uires/uires.idx`；新增的 4 张按钮图在
`uires/image/nc_btn_*.png` 并登记到 `uires.idx` 的 `IMG` 段，`res/resource.h` 与
`res/soui_res.rc2` 由 `uiresbuilder` 生成（在 `demos/demo2/` 下跑
`../../tools/uiresbuilder.exe -i uires/uires.idx -p uires -r ./res/soui_res.rc2 -h ./res/resource.h idtable`），
提供 `R.id`/`R.name`/`UIRES` 常量。

> 界面控件（`txt_status`、`txt_count` 等）都通过 `FindIChildByName` 按名字查找，
> 不依赖 `R.id`；只有新增的按钮图走了 `IMG` 资源登记并重新生成了 `resource.h`。

## 构建与运行

在仓库根目录：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target demo2 --parallel
./build/bin/demo2          # Linux / macOS
build\bin\demo2.exe       # Windows
```

程序启动后：

- 顶部 **Standard menu / Skinned menu**：分别弹出普通菜单与 SOUI 自绘菜单，选中项显示到状态条；
- **Modal dialog**：打开模式对话框，演示 `IHostDialog`、`SetMsgHandler` 与两个按钮的事件回调；
- **Flash window**：调用原生 `FlashWindow` 抖动宿主窗口；
- **Add / Clean**：通过 C 实现的 `ILvAdapter` 增删条目，列表和数量标签同步刷新；
- **滑块**：拖动后位置实时显示在右侧文本；
- **C API READY** 卡片：点击后计数并自绘刷新；
- 标题栏在 Windows 上由 SOUI 自绘（Linux / macOS 用窗口管理器自带的标题栏）：拖动标题栏
  移动、双击标题栏最大化、拖窗口四边/四角缩放；最小化 / 最大化（还原）/ 关闭按钮有
  hover 反馈，窗口失活时标题栏和标题文字会变浅（仅自绘平台）。

## 非客户区的验证

构建已通过（Windows x64 / Debug）。标题栏绘制、拖动、按钮 hover 属于 GUI 行为，
没有纳入自动门禁，按下面步骤人工确认。下面第 1～4 步针对 **Windows 自绘标题栏**；
**Linux / macOS** 走窗口管理器装饰，只需确认「窗口有一条标题栏、能拖动、最小化 /
最大化 / 关闭都生效」，且不应出现第二条标题栏：

1. 启动后只有**一条**标题栏，显示 `SOUI C API Demo` 和 16×16 图标，右侧三个扁平按钮可见；
2. 依次点最小化 / 最大化 / 还原 / 关闭都生效，最大化后按钮图标从方框换成还原双框；
3. 按住标题栏空白处可拖动窗口，双击标题栏切换最大化，拖窗口四边和四角可缩放；
4. 切到别的窗口再切回来，标题栏底色的深浅和标题文字颜色跟着变化；鼠标悬停按钮时
   出现 hover 色，关闭按钮变红；点击右侧自绘控件 `C API READY` 后，中间文字变成
   `C API N clicks` 并触发进度条自绘刷新（文字颜色必须带 alpha=0xFF，否则 DrawText 全透明）。

## 资源加载说明

- Debug / 非 Windows：从 `uires/` 目录按文件加载（`SetDefaultDir()` 切到源码目录）；
- Windows Release：资源打包进 PE，通过 `RES_PE` 提供器加载；
- 系统命名资源（皮肤、系统图标）从 `soui-sys-resource` 加载。

## 平台差异

- Windows：`_tWinMain` 入口，COM 组件可静态链接；
- Linux / macOS：提供 `main()` 适配入口，COM 组件以 `.so`/`.dylib` 动态加载，资源从文件读取。

## 为使用 capi 宏而做的接口头修正

为了让 C 代码能直接包含 capi 总入口，修正了两处 SOUI 头文件问题：

1. `SOUI/include/interface/capi/sapp-capi.h` 删除了一行误留的 `STDMETHOD_(...,GetScriptFactory)`，
   否则多个 C 文件包含后会重复定义全局符号；
2. `SOUI/include/interface/shostwnd-i.h` 为 C 模式下的 `IHostDialog` 补上
   `Attach` / `Detach` 两个虚表槽位，否则 `IHostDialog_DoModal` / `EndDialog`
   在 C 侧会错位调用到错误的方法。
