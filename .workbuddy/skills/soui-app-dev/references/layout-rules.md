# 布局规则细则

基于 `SOUI/include/interface/slayout-i.h`、`SOUI/src/core/SLayoutSize.cpp`、`SOUI/src/layout/*.cpp` 与 demo 的真实布局。生成任何 `size` / `width` / `height` / `pos` 之前先读本文。

## 符号速查与陷阱（最高频错误）

`SLayoutSize` 用float记录尺寸，几个特殊值定义在 `SOUI/include/interface/slayout-i.h`：

| 值 | 常量 | 语义 | 字符串写法 |
|---|---|---|---|
| `-1` | `SIZE_WRAP_CONTENT` | 按内容自适应 | `wrapContent` |
| `-2` | `SIZE_MATCH_PARENT` | 撑满父容器 | `matchParent` 或 `full` |
| `-3` | `SIZE_UNDEF` | 未定义/无效 | — |
| `>=0` | `SIZE_SPEC` | 指定尺寸 | 数字，带单位 |

`size="宽,高"` 两个值分别对应 X 和 Y。**关键是分清楚某个轴是"排列轴"还是"交叉轴"**：

- `vbox`（垂直排列）：**排列轴 = 高（第二个值）**，交叉轴 = 宽（第一个值）。
- `hbox`（水平排列）：**排列轴 = 宽（第一个值）**，交叉轴 = 高（第二个值）。

### 陷阱：排列轴上的 `-2`

SOUI 的线性布局算法（`SLinearLayout::LayoutChildren`）对 match_parent 的处理是：

```cpp
if (pLinearLayoutParam->IsMatchParent(Horz))
    szChild.cx = rcParent.Width();     // -2 → 直接取父容器全长
else if (pLinearLayoutParam->IsSpecifiedSize(Horz))
    szChild.cx = layoutSize.toPixelSize(nScale);
```

然后在排列轴上累加所有子元素的尺寸得 `offset`。所以在 `vbox` 中给某个子元素设 `height="-2"`，它直接拿到整个父容器高度；再加上兄弟控件的高度，`offset` 远超父容器，后续元素被推到可视区外。这就是"窗口里给子窗口一个 -2 导致布局显示出错"的根因。

**正确做法**：想在 `vbox` 里让某个子元素吃掉剩余高度，用 `weight` 并把排列轴尺寸设为 `0`；想在 `hbox` 里吃掉剩余宽度同理。

```xml
<!-- vbox：标题固定高 + 内容区吃掉剩余高度 -->
<window layout="vbox">
  <text size="-2,30" text="标题"/>            <!-- 交叉轴 -2 撑满宽度，安全 -->
  <window size="-2,0" weight="1" layout="vbox"/>  <!-- 排列轴 0 + weight，正确 -->
  <button size="120,30" text="确定"/>
</window>

<!-- hbox：左侧固定宽 + 右侧吃掉剩余宽度 -->
<window layout="hbox">
  <img size="40,40" src="ICON:16"/>
  <text size="0,-2" weight="1" text="剩余宽度"/>  <!-- 排列轴 0 + weight -->
</window>
```

对照 demo 里的真实写法（`demos/demo/uires/xml/dlg_main.xml`、`page_morectrl.xml`）：

```xml
<tabctrl name="tab_contents" size="-2,0" weight="1" .../>   <!-- vbox 内 -->
<window size="0,-2" weight="1.5" skin="skin_card" .../>      <!-- hbox 内 -->
```

规律：**交叉轴用 `-2` 撑满，排列轴用 `0` + `weight` 分配剩余空间**。多个带 weight 的子元素按权重比例瓜分 `父尺寸 - 其他子元素固定尺寸之和`；`weight="1.5"` 与 `weight="1"` 就是 1.5:1。

### `-1` 的正确用法

`-1`（wrap_content）让控件按自身内容决定尺寸，在排列轴和交叉轴都安全：

```xml
<button size="-1,-1" text="确定"/>   <!-- 宽高都按内容 -->
<text size="-2,-1" text="自适应高度的一行文字"/>  <!-- 宽撑满，高按内容 -->
```

`GetDesiredSize` 由控件类型决定内容尺寸：text 按字体和文本长度，img 按图片尺寸，button 按文本加内边距。自定义控件要正确实现 desired size，否则 `-1` 算出来是 0。

### 判断口诀

生成 `size` 时逐轴自问：

1. 这个轴要按内容自适应吗？→ `-1`（wrapContent）
2. 这个轴是**交叉轴**且要撑满父容器吗？→ `-2`（matchParent/full）
3. 这个轴是**排列轴**且要吃掉剩余空间吗？→ `0` + `weight="N"`
4. 这个轴是**排列轴**且要固定尺寸吗？→ 具体数值，如 `30`、`100dp`
5. 不确定 → 写具体 dp 值，不要猜 `-2`

绝不写 `size="-2,-2"` 给 `vbox`/`hbox` 的直接子控件（除容器本身作为页面根、或明确希望占满且无兄弟的场景）。

## 布局容器类型与适用场景

| 布局 | 设置方式 | 适用场景 |
|---|---|---|
| `frame`（默认） | 不设 `layout` 或 `layout="frame"` | 子控件用 `pos` 绝对定位，或只有少量子控件 |
| `vbox` | `layout="vbox"` | 垂直表单、列表式页面、标题+内容+底栏 |
| `hbox` | `layout="hbox"` | 水平工具条、图标+文字行、按钮组 |
| `vbox`/`hbox` + `weight` | 配合 `weight` | 需要按比例分配剩余空间 |
| `anchor` | `layout="anchor"` | 控件相对父容器边缘/百分比定位，属性动画改位置常用 |
| `grid` | `layout="grid"` | 网格排布 |
| `flow` | `layout="flow"` | 自动换行流式布局 |

demo 的窗口根容器典型结构：`SOUI > root(layout="vbox") > caption + 内容区(weight=1) + 状态栏`。见 `demos/demo/uires/xml/dlg_main.xml`。

## 尺寸单位

`SLayoutSize` 的 `Unit`：`px`（像素）、`dp`/`dip`（设备无关像素）、`sp`（缩放像素）。默认单位由 `SLayoutSize::defUnit` 决定。XML 里可以写 `100`、`100dp`、`50%` 等；带单位时用 `SLayoutSize(100.0f, dp)` 这样的形式在 C++ 里构造。

DPI 缩放由框架按控件的 `scale` 处理，XML 里按逻辑像素写即可。属性动画里改尺寸用 `SLayoutSize` 数组（见 `animation.md`）。

## 其他关键属性

### pos（位置）

`pos="x,y"` 两点式，或 `pos="x1,y1,x2,y2"` 四点式（左右上下边距）。四点式里 `-2` 有专门含义：`pos="0,0,-2,-2"` 表示宽高都 match_parent（源码 `SouiLayoutParam::OnAttrPos` 会把这种写法转成 match_parent）；`posRight` 为负尺寸时转成 wrap_content。

### gravity（对齐）

`gravity="center"` / `left` / `right` / `top` / `bottom` 等，可用 `|` 组合（如 `center` 在 vbox 里是水平居中）。容器上有默认 gravity，子控件可单独设覆盖。

### padding / interval / margin

- `padding="左,上,右,下"`：容器内边距，子控件布局区会内缩。
- `interval="N"`：线性布局子控件间距。`interval="-1"`（wrap_content）表示均分剩余空间；`interval="-2"`（match_parent）表示首尾也留同样间距（`SLinearLayout::LayoutChildren` 会 `DeflateRect` 父区域）。
- `margin="左,上,右,下"`：控件外边距（部分容器支持）。

### extend_left / extend_right / extend_top / extend_bottom

扩展边距，参与 desired size 计算。属性动画的 `LayoutProperty::EXTEND_LEFT` 等可改这些值（`SLinearLayoutParam::SetAnimatorValue`）。

## 修改布局的验证顺序

1. 先确认每个子控件所在容器的 layout 类型，找出排列轴。
2. 逐轴套用上面的判断口诀检查 `size`。
3. `weight` 只在线性布局里有意义；frame/anchor 里写 weight 无效。
4. 改完用 GUI 实际观察——无头 CTest 只验证资源到控件树，不验证像素和布局结果。
5. 布局问题在 `OnInitDialog` 之后调用 `UpdateLayout()` 可强制重排（动态创建子控件后常需要）。

## 常见错误清单

- 把 `-2` 当成"按内容"或把 `-1` 当成"撑满" —— 正好相反。
- 在 `vbox` 里给子控件 `height="-2"` —— 独占父高，兄弟被挤出。
- 在 `hbox` 里给子控件 `width="-2"` —— 同理，独占父宽。
- 想让控件占满交叉轴却忘了设父容器为线性布局 —— frame 里 `-2` 行为不同。
- 用 `weight` 却没把排列轴尺寸设为 `0` —— 固定尺寸和 weight 叠加，结果比预期大。
- `size="-2,0" weight="1"` 写在 frame 容器里 —— weight 无效，高度为 0，控件不可见。
- 动态创建子控件后没 `UpdateLayout()` —— 新控件尺寸为 0。
