# SVG 与图形资源参考

基于 `SOUI/include/core/Svg.h`、`SOUI/src/core/Svg.cpp`、`third-part/nanosvg/src/nanosvg.h`、`demos/demo/uires/values/skin.xml`。

## SVG 只支持 1.1 子集

SOUI 的 SVG 由 nanosvg（`third-part/nanosvg`）解析，`Svg.cpp` 里调用 `nsvgParse(strSvg, "px", 96.0f)`。**只支持 SVG 1.1 的一个子集**，不是完整 SVG 实现，更不支持 SVG 2。

支持的元素与特性（来自 nanosvg 解析分支）：

- 基本形状：`path`、`rect`、`circle`、`ellipse`、`line`、`polygon`、`polyline`
- 分组与变换：`g`、`transform`（translate/scale/rotate/matrix 等）
- 填充与描边：`fill`、`stroke`、`stroke-width`、`stroke-linejoin`、`stroke-linecap`、`opacity`
- 渐变：线性渐变 `linearGradient`、径向渐变 `radialGradient`、`stop`
- `viewBox` 与尺寸单位（`nsvgParse` 以 "px" / 96 DPI 解析）
- 内联 `style` 属性里的上述绘制属性

不支持或不可依赖：

- SVG 2 新特性
- CSS 样式表（外部/内联 `<style>` 块）、CSS 变量
- 滤镜 `filter`、遮罩 `mask`、`clipPath`
- 文本 `<text>` 的复杂排版（nanosvg 对 text 的支持很有限）
- `<script>`、动画元素 `<animate>`、外部引用 `<use xlink:href>` 等
- 嵌套/svg 内嵌图片

**生成 SVG 资源或建议用户准备素材时，明确说明这些限制**，避免用设计工具导出带滤镜/CSS/SVG2 特性的文件导致渲染不出来。编译开关 `SOUI_ENABLE_SVG`（CMakeLists.txt 默认 ON）；关闭时 SVG 创建函数返回空对象。

## 在 XML 里用 SVG

通过皮肤资源的 `src="svg:资源名"` 引用：

```xml
<imglist name="skin_page_icons" src="svg:page_icons" states="7"/>
<imglist name="skin_tree_icon" src="svg:tree_icons" states="3"/>
```

- `states="N"` 表示这张 SVG 图集有 N 帧（N 个状态/图标），按 `iconIndex` 取帧。
- 使用处：`skin="skin_page_icons" iconIndex="2"`，或用 `src="svg:knob"` 直接指向。
- demo 里 `demos/demo/uires/values/skin.xml` 大量使用这种写法，把原来的位图皮肤换成矢量皮肤。

SVG 资源通常放在 `uires/svg/` 目录，经过资源索引（`uires.idx` / init.xml）注册为 `svg:名称`。

## C++ 侧创建 SVG 对象

`SOUI/include/core/Svg.h` 提供：

```cpp
ISvgObjPtr svg = CreateSvgFromResId(L"svg:xxx");   // 从资源 ID
ISvgObjPtr svg = CreateSvgObj(svgText);             // 从 SVG 文本
ISvgObjPtr svg = CreateSvgFromFile(L"path/to/a.svg"); // 从文件
```

`ISvgObj` 方法有 `GetWidth()` / `GetHeight()` / `Size()` / `GetPtr()`（拿 nanosvg 的 NSVGimage）。一般应用开发不需要直接调用，用 XML 皮肤即可。

## SVG 与位图的选择

| 场景 | 选择 |
|---|---|
| 图标、简单矢量图形、需要多分辨率清晰 | SVG（`svg:`） |
| 复杂照片、位图特效 | PNG（`png:`） |
| 多状态按钮/图标（normal/hover/pressed/disabled） | `imglist` + `states`，源可以是 SVG 或 PNG |
| 需要滤镜/复杂渐变/文字排版 | 位图（SVG 1.1 子集做不了） |

## 常见错误

- 用 SVG 2 或带 CSS/滤镜的 SVG 文件 —— nanosvg 解析不出或渲染缺失。
- 忘记 `SOUI_ENABLE_SVG` 开关 —— 关闭时 SVG 功能不可用。
- `src="svg:xxx"` 的资源名与索引里注册的不一致 —— 图标空白。
- `imglist` 的 `states` 与 SVG 图集实际帧数不符 —— 某些状态取不到帧。
- 把 SVG 当照片用 —— 矢量适合图标，不适合 photographic 图像。
