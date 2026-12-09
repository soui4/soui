# 高分屏单位：px / dp / dip / sp 与 SLayoutSize

## 单位体系

`SOUI/include/core/SLayoutSize.h` 定义：

```cpp
namespace LayoutSize_Unit {
static const LPCWSTR kUnit_Px = L"px";
static const LPCWSTR kUnit_Dp = L"dp";
static const LPCWSTR kUnit_Dip = L"dip";   // dp 的别名
static const LPCWSTR kUnit_Sp = L"sp";
}
```

- `px`：物理像素，不随缩放变化。
- `dp` / `dip`：密度无关像素，按 `scale/100` 换算成像素。100% 时 dp 与 px 数值一致。
- `sp`：缩放像素，语义上用于字体，SOUI 里同样参与单位换算。
- `-1` = wrap_content、`-2` = match_parent，这两个符号值与单位无关。

## 默认单位 `SLayoutSize::defUnit`

源码默认 `SLayoutSize::defUnit = px`（`SOUI/src/core/SLayoutSize.cpp:18`）。两种改法：

### 方式 A：入口代码设置（xmusic / wallpaper / fundholdings 用）

```cpp
// demos/wallpaper/SouiWallPaper.cpp
// XML 中的尺寸按 dp 解析，配合 SDpiHandler 在高分屏上整体缩放，
// 100% DPI 时 dp 与 px 数值一致，不改变原有观感。
SLayoutSize::defUnit = SOUI::dp;
```

放在 `_tWinMain` 开头、创建窗口之前。`demos/fundholdings/wasm/fundholdings_main.cpp:342` 也这么做。

### 方式 B：在 init.xml 配置（全局域时生效）

`SOUI/src/res.mgr/SUiDef.cpp:135`：

```cpp
if (bGlobalDomain) {
    SXmlNode xmlUnit = root.child(KNodeDefUnit);
    if (xmlUnit) {
        SStringW strUnit = xmlUnit.attribute(L"defUnit").as_string(L"px");
        Unit unit = SLayoutSize::unitFromString(strUnit);
        if (unit != unknow) SLayoutSize::defUnit = unit;
    }
}
```

XML 写法：

```xml
<UIDEF>
  <defUnit defUnit="dp"/>
  ...
</UIDEF>
```

**注意**：`defUnit` 是全局可变状态。同一个进程里如果加载了不同来源的 uidef，可能互相影响。需要严格控制的尺寸，在 XML 里显式写单位。

## 显式单位优先

```xml
<text size="100dp"/>   <!-- 总是按 dp -->
<text size="100px"/>   <!-- 总是物理像素，不随缩放 -->
<text size="100"/>     <!-- 取 defUnit，随全局设置变化 -->
```

WidgetsGallery 的 `FluentPopup.h` 注释指出：动画里的位移若依赖 `defUnit`，在 px-authored 的 demo 里会只移动 4 像素。正确写法：

```cpp
SValueDescription x, y;
x.value.setSize(fromX, dp);   // 显式指定，不继承 defUnit
y.value.setSize(fromY, dp);
```

## dp 如何随 scale 换算

`SLayoutSize::toPixelSize(scale)` 做换算；控件的 layout param、字体、skin 都用它。链路：

```
host.SetScale(150, ...)
  → 控件树收到 UM_SETSCALE → SWindow::OnScaleChanged
  → 布局时 SLayoutSize(dp).toPixelSize(GetScale()/100)
```

所以**只设 defUnit=dp 不设窗口 scale，等于没缩放**（100% 解析）。反过来**只 SetScale 而 XML 写死 px，界面也不会放大**。两者必须配合。

## 与 -1/-2 的关系

`size="-2,-1"` 这类符号值在解析时不带单位，走 `SIZE_MATCH_PARENT` / `SIZE_WRAP_CONTENT` 逻辑。它们与 dp/px 无关。线性布局排列轴上的 `-2` 陷阱见 `soui-app-dev/references/layout-rules.md`——本 Skill 不改变那条规则。

## 常见错误

- 把 `defUnit` 设成 dp 后，某些写死 px 意图的 skin 尺寸（如边框宽度 1px）也跟着放大，看起来过粗。解决：那些地方显式写 `1px`。
- 在非高分屏项目里设了 dp 但没接 `SDpiHandler`，界面按 100% 显示正常，但换到高分屏不会放大。
- 动画/绘制里自己算像素，没走 `SLayoutSize`，缩放后位置错乱。用 `toPixelSize(scale)` 或显式 `setSize(v, dp)`。

## 模板

`assets/templates/dpi_window.xml` 展示了 dp 尺寸、显式 px、符号值、weight 混用的写法。
