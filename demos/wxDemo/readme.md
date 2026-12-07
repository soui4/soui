# wxdemo：SOUI4 微信 PC 界面重设计

本 demo 用 SOUI4 重新实现一套接近微信 PC 版的界面框架。旧版实现已随本次整理删除（历史提交里仍可找回），仓库中只保留这一套代码。所有图片资源均为 SVG，没有新增 PNG/ICO 等位图资源。

## 分层

```
src/app/        引擎初始化、资源加载、进程入口
src/model/      纯数据对象 + 静态演示数据仓库
src/viewmodel/  会话/消息/联系人/收藏的 UI 状态与操作，监听器广播
src/ui/         主窗口、三个列表适配器；只做事件转发与控件绑定
uires/          XML 布局、颜色/皮肤/字符串、SVG 图集、资源索引
```

关键设计取舍：

- `WxViewModel` 是唯一状态源。适配器、主窗口都通过它读写，避免旧版 `MainDlg` 直接持有六七个适配器并各自维护数据。
- 列表使用 SOUI 的虚拟化 `SListView`。消息列表用三种视图类型（时间/接收/发送）和可变行高；联系人列表用分组头 + 联系人两种视图类型。
- 图标用 SVG 精灵图 + `imglist`/`imgframe`：状态切换靠帧索引，气泡靠九宫格拉伸；高分屏不需要多套切图。
- 界面缩放跟随系统：`uires/uidef/init.xml` 里 `<unit defUnit="dp"/>` 把布局默认单位设为 dp，主窗口用 `SDpiHandler` 在 `WM_INITDIALOG`/`WM_DPICHANGED` 把 host 缩放到系统倍率，设置页只展示当前倍率，不做手工档位。需要注意：手写行高/气泡几何的适配器拿不到已插入的 `SItemPanel` 缩放（此时 `GetScale()` 仍是 100），所以由主窗口通过 `SetScale()` 把倍率推给 `WxMessageAdapter`/`WxContactAdapter`。
- 导航按钮使用 `SetCheck` 触发皮肤的 check 帧，窗口按钮使用三态精灵；不再在每个页面 XML 复制一套按钮。
- 窗口自带 40dp `<caption>` 标题栏：拖拽/双击最大化由 `SCaption` 处理，最小化/最大化/关闭是它的子按钮（`SCaption` 命中按钮时不抢拖动）。标题栏放在 root 最前面的独立行，三栏从 y=40 开始，不再有覆盖层盖住窗口按钮的问题。
- 按钮里放子 `<img>` 必须写 `msgTransparent="1"`，否则点击落在子图上，按钮收不到命令（见 `demos/demo/dlg_main.xml` 的同类写法）。
- 表情用自绘 SVG 精灵（`uires/svg/emoji.svg`，24 帧 × 32px）。swinx 的 CoreText 文本走显式字体、没有 emoji 回退，直接写 😀 会渲染成空心方框，所以输入框里存的是可读的表情码 `[微笑]`；只含表情码的消息由 `WxMessageAdapter` 换成精灵帧画成表情气泡（最多 4 个一行）。
- 搜索、发送消息、工具栏按钮、选择联系人/收藏都走 view model，UI 只负责通知数据变化和刷新。输入框回车发送、`Shift+Enter` 换行：`edit_message` 的 `EventKeyDown` 在 host 上拦截 `VK_RETURN`，需要换行时把事件重新冒泡回去。

## 界面

- 左侧 64dp 深色导航栏：头像、聊天/通讯录/收藏、设置。
- 中间 300dp 列表面板：搜索框、会话列表（时间/预览/未读角标/置顶）、联系人分组列表、收藏列表。
- 顶部 40dp 深色标题栏：应用名 + SOUI 官方交流群号（`@string/qq_group`，229313785 / 385438344，与 LICENSE、`demos/demo` 关于页一致）+ 最小化/最大化/关闭。群号是纯静态文本、不带 `cursor`，不做假链接。
- 右侧内容面板：聊天标题与消息气泡、输入工具栏与富文本输入框、联系人资料卡、收藏详情、设置页（界面缩放/消息通知/关于）。
- 表情输入走 `SMenuEx` 弹出菜单：资源 `uires/menuex/emoji.xml` 用 `<menuRoot>/<menuItem>` 包一个 `tileview`，代码 `LoadMenuU8("smenuex:emoji")` + `TrackPopupMenu(TPM_BOTTOMALIGN, ...)` 弹在输入工具栏「表情」按钮上方，条目由 `WxEmojiMenuAdapter` 填充，点条目把表情码插入输入框。菜单不占聊天页布局，消息列表不再需要让出高度。

  三个必须注意的点（都踩过）：
  1. `SAdapterBase::getView` 拿到的第三个参数就是 `<template>` 节点本身，`InitFromXml` 会把它的子节点展开成条目的内容，所以直接 `InitFromXml(&xmlTemplate)`（跟旧版 `CEmotionTileViewAdapter` 一致）；自己 `first_child()`/`child("名字")` 去猜节点只会拿到空节点、条目全白。框架层不需要任何改动 —— `SMenuExItem::OnPaint` 只画文本/图标/箭头，但子窗口由 `SWindow::DispatchPaint` 在 `_PaintClient` 之后统一递归绘制，菜单项里放 `tileview` 本来就能显示。
  2. `ShowMenu` 是「先发 `WM_INITMENUPOPUP`（填充条目）、再发 `UM_SETSCALE`」，条目会按 100% 布局、按 200% 绘制而被裁切。所以填充前先自己 `SDispatchMessage(UM_SETSCALE, GetScale(), 0)` 把缩放推下去。
  3. 条目高亮 `colorHover`/`colorSelected` 是 `SItemPanel` 的属性，要写在条目节点上，写在 `<template>` 上不生效。
- 消息框换成自定义模板 `uires/xml/msgbox.xml`，`WxApp::LoadResources()` 在 `AddResProvider` 之后调 `SetMessageBoxTemplateResId(_T("XML:MSGBOX"))` 注册；皮肤全部来自本工程 svg（`skin_msgbox_bg` 九宫格圆角白卡、`skin_msgbox_close` 4 态、`skin_msgbox_icon` 5 帧、`skin_msgbox_btn_primary`/`skin_msgbox_btn` 4 态），所以弹窗和主界面同一套圆角、描边、品牌绿与 PingFang。

  模板里有 5 条由 `SOUI/src/control/SMessageBox.cpp` 硬编码的约定，改模板时不能动：控件名必须是 `msgtitle`/`msgtext`/`msgicon`/`btnSwitch`/`button1st..3rd`；`btnSwitch` 必须是 `tabctrl` 且 3 个 page 依次表示 1/2/3 个按钮；关闭按钮必须保持 `id=2`（IDCANCEL）才能走到 `EndDialog`；根节点必须带 `minSize`，否则注册直接被拒；`buttonText` 子节点提供各按钮文案与 accel。

  另外两个容易踩的布局坑：内容区必须用 `weight="1"` 而不是 `size="-2,0"`（后者是「等于父高」不是「剩余高度」，会把按钮行顶出可视区）；`<page>` 必须显式写 `layout="hbox"`，否则 page 默认走 soui 布局、只认 `pos`，`size` 不生效、按钮不显示。
- 搜索框右侧的「+」和「添加朋友」按钮是 24×24 三态横条（`svg/plus.svg`、`svg/contact_add.svg` 均 72×24），皮肤用 `imglist states="3"`。原来写成单帧 `imgframe`，所以整按钮在任何状态都是同一张图、悬停没有任何反馈。
- 配色：微信绿 `#07C160`、发送气泡 `#95EC69`、深色导航栏 `#2E2E2E`、浅灰内容区 `#F5F5F5`。
- 布局尺寸统一写 dp（不带单位即 dp）。Retina 屏上 1dp = 1pt，系统倍率 200% 时窗口按 1040×720dp 输出 2080×1440 像素。

## 资源约定

- `uires/uires.idx` 是资源索引源文件，新增资源必须同步登记。
- `uires/svg/*.svg` 无 BOM（NanoSVG 按 C 字符串解析）；`.cpp/.h/.xml/.idx` 使用 UTF-8 + BOM。
- 精灵图帧宽 = 图片宽度 / `states`，例如 `avatar_bgs.svg` 为 8 帧 × 40px，`composer_icons.svg` 为 8 帧 × 24px。

## 构建与验证

需要打开 `SOUI_ENABLE_SVG`（默认开启）：

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target wxDemo --config Debug --parallel
./build/bin/wxDemo                 # 启动界面
./build/bin/wxDemo --self-test     # 无界面检查 view model 行为
```

`--self-test` 覆盖会话数量与默认选中、未读清零、发送追加消息、会话搜索、联系人分组选择与收藏选择、表情码解析与表情消息发送；返回 0 表示通过。

UI 检查入口：

| 参数 | 作用 |
| --- | --- |
| `--settings` | 直接打开设置页 |
| `--emoji` | 启动后弹出表情菜单（截图用） |
| `--emoji-test` | 构建同一个菜单、打印条目数（`items=24`），再走与点击相同的监听器插入两个表情并发送 |
| `--close-test` | 启动 700ms 后 `FireCommand()` 触发标题栏关闭按钮，验证窗口真的退出 |
| `--hover-test` | 把 `btn_add` / `btn_add_contact` 依次推进 hover、pushdown，验证 3 态皮肤（本机合成鼠标事件被系统权限拦截，只能这样驱动 `ModifyState`） |
| `--msgbox` | 弹出 3 按钮消息框（`MB_ABORTRETRYIGNORE \| MB_ICONWARNING`），对应模板 btnSwitch 页 2 |
| `--msgbox-yesno` | 2 按钮消息框（`MB_YESNO \| MB_ICONQUESTION`），对应页 1 |
| `--msgbox-ok` | 1 按钮消息框（`MB_OK \| MB_ICONINFORMATION`），对应页 0 |

macOS 构建产物为 `build/bin/wxDemo.app`，自测入口是
`./build/bin/wxDemo.app/Contents/MacOS/wxDemo --self-test`。该 bundle 按 `demos/demo` 的配置接入 `logo.icns` 应用图标、`Info.plist` 的 `NSHighResolutionCapable`/`NSHighResolutionMainMenuCapable` 高分屏声明，并把 `uires` 与 `soui-sys-resource` 拷进 `.app`，可脱离源码目录运行。`wxDemo_uires` 目标每次构建都会把 `uires/` 同步进 bundle，只改 XML/SVG 不必等重新链接。Linux 从源码目录加载 `uires`，Windows 优先当前目录下的 `uires`，找不到时回退到 PE 资源。系统皮肤仍由 `soui-sys-resource` 提供。

Windows 下目标会嵌入 `__cmake/dpi_aware.manifest`（PerMonitorV2），`SDpiHandler` 才能在 `WM_INITDIALOG` 拿到真实 DPI。

## 当前范围与后续扩展点

已覆盖：三栏布局、切换导航、会话搜索与选择、未读清零、发送消息（Enter 发送 / Shift+Enter 换行）、工具栏演示消息、联系人分组与搜索、联系人资料联动、收藏搜索与详情联动、设置页（跟随系统缩放、消息通知、关于）、搜索无结果空状态、caption 标题栏与窗口按钮（关闭按钮会真正退出）、SMenuEx 表情弹出菜单与表情气泡、搜索框 「+」/「添加朋友」按钮的 3 态皮肤、自定义 msgbox 模板（1/2/3 按钮页 + 5 种图标）。

未覆盖：真实网络通信、截图/传真/音视频、拖放文件、托盘、主题切换、表情分区与最近使用。表情菜单的「最近使用」和分组需要额外的持久化，当前只有一组常用表情。这些入口在 XML 和事件映射中已保留，可以沿同一条「事件 → view model → 数据变化 → 适配器刷新」链路继续实现。
