# XML 布局参考

基于 `demos/gridctrl_demo/uires/layout/dlg_main.xml`、`demos/demo/uires/xml/page_layout.xml` 等真实范式。SOUI 的界面由 XML 描述，C++ 只负责逻辑。布局顶层是 `SOUI` 元素，里面一个 `root` 作为根控件。

## 最小窗口布局

```xml
<?xml version="1.0" encoding="utf-8"?>
<SOUI name="mainWindow" title="My App" width="800" height="600"
      resizable="1" wndType="appMain">
  <root skin="_skin.sys.wnd.bkgnd" layout="vbox">
    <text size="-2,30" text="标题" font="size:14,bold:1"/>
    <button name="btn_ok" size="120,30" text="确定"/>
    <button name="btn_cancel" size="120,30" text="取消"/>
  </root>
</SOUI>
```

`SOUI` 根元素的常用属性：`name`、`title`、`width`、`height`、`resizable`（1/0）、`wndType`（`appMain` 等）、`bigIcon` / `smallIcon`、`margin`。

## 常用内置控件标签

| 标签 | 说明 |
|---|---|
| `window` | 通用容器/占位窗口，可设 `layout`、`skin`、`colorBkgnd` |
| `text` | 静态文本，`text`、`font`、`colorText`、`align` |
| `button` | 按钮，`text`、`skin` |
| `imgbtn` | 图片按钮，`skin`、`src` |
| `edit` | 单行编辑框 |
| `richedit` | 富文本 |
| `checkbox` / `radio` | 复选/单选 |
| `img` | 图片 |
| `listctrl` / `listview` / `treectrl` / `gridctrl` | 列表类控件 |
| `caption` | 标题栏容器，常用于自绘窗口标题 |

自定义控件的标签来自 `DEF_SOBJECT(基类, L"标签名")` 的第二个参数。XML 里写的标签必须与之一致。

## 布局属性

- `layout="vbox"` / `"hbox"` — 线性布局，子控件按顺序排列。
- `layout=" gravity="center"` 之类组合 — 具体取值查 `include/layout/` 与 demo。
- `size="宽,高"` — 尺寸。`-1` 表示 `wrap_content`，`-2` 表示 `match_parent`（沿对应轴）。例如 `size="-2,30"` 表示宽度撑满、高度 30。**注意：在 `vbox`/`hbox` 里不要把排列轴设成 `-2`（vbox 的高、hbox 的宽），否则子元素独占父容器全长、挤出兄弟控件；占剩余空间用 `0` + `weight`。完整规则见 `references/layout-rules.md`，生成尺寸前必读。**
- `weight="1"` — 在 `hbox`/`vbox` 中分配剩余空间。
- `pos="x,y"` — 绝对定位（配合父容器非布局模式）。
- `padding="5,0,5,0"`、`interval="5"` — 内边距与子控件间隔。
- `visible="0"` / `show="0"` — 初始隐藏。
- `name="btn_ok"` — 控件名，**C++ 里查找和事件绑定的关键**，必须一致。
- `id` — 数字 ID，由 uiresbuilder 管理，配合 `R.id.xxx` 使用。

字符串宽度单位与 DPI 缩放由框架处理，XML 里按逻辑像素写即可。

## 资源引用语法

| 写法 | 含义 |
|---|---|
| `@string/app_name` | 多语言字符串表中的条目 |
| `@color/theme_color` | 颜色表条目 |
| `skin="_skin.sys.btn.close"` | 内置系统皮肤 |
| `skin="skin_btn"` | 自定义皮肤名 |
| `src="ICON_LOGO:16"` | 图片资源，`类型:标识:尺寸` 形式 |
| `font="size:14,bold:1,name:test"` | 内联字体描述 |
| `colorText="#666666"` | 直接写颜色值 |

这些引用最终由资源提供器（ZIP / 文件 / PE 资源）解析，见 `app-init-and-resources.md`。

## 控件名与 C++ 的契约

XML 里三个属性会"C++ 可见"：

- `name` → `FindChildByName2<T>(L"name")`、`EVENT_NAME_COMMAND(L"name", func)`、`EVENT_NAME_HANDLER(L"name", ...)`。
- `id` → `FindChildByID(R.id.xxx)`、`EVENT_ID_COMMAND(R.id.xxx, func)`（需要先 `app.InitXmlNamedID`）。
- `class` 或标签名 → 决定创建哪个控件类，来自 `DEF_SOBJECT` 或内置注册。

生成 XML 时要与 C++ 端一起检查：每个 `EVENT_NAME_*` 的宽串都能在 XML 里找到同名 `name`，每个 `FindChildByName2` 的目标都存在。

## include 复用与多页面

大型窗口用 `<include>` 引入子布局文件：

```xml
<window size="-2,0" weight="1">
  <include src="LAYOUT:page_home" />
</window>
```

页面切换常用 `tabctrl` 容器 + 多个子页面。`MainDlg.h` 里的 `tab_main` / `tab_contents` 两级 tab 就是这种模式。

## 编码

XML 文件写 UTF-8 + BOM，声明 `<?xml version="1.0" encoding="utf-8"?>`。注意仓库里部分历史 XML 无 BOM；改动已有文件时保留其原编码，不要整目录批量加 BOM，避免无关大 diff。

## 常见错误

- 控件 `name` 与 C++ 事件/查找字符串不一致 — 无编译错误，运行时无响应。
- `size="-1,-1"` 与 `size="-2,-2"` 用反 — 一个是按内容、一个是撑满，结果布局错乱。
- 自定义控件标签拼错（与 `DEF_SOBJECT` 不一致）— 控件创建失败，XML 加载报错。
- 用了未注册的皮肤名或资源 ID — 控件显示为空或默认样式。
- XML 里 `id` 与 `resource.h` 的 `R.id` 没同步 — `FindChildByID` 找不到。
