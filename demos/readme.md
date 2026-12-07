demos 目录包含介绍如何使用 SOUI 的主要示例。

## 入门示例

- `demo` —— 主演示程序，宫格首页 + 分区页展示绝大多数控件、布局与效果。「基础控件」分区的「编辑器及热键」分组新增「代码编辑器」页，演示无原生 HWND 的 Scintilla 编辑器（行号、自动完成、C++ 语法高亮）。
  若干原本独立的简单示例已合并为分区内的内嵌页面：
  - 「布局」分区包含 soui 绝对布局、线性布局、网格布局、模板布局、帧布局（原 framelayout_demo）与流式布局（原 flowlayout_demo）
  - 「基础控件」分区的 mclistview 页覆盖原 mclistview_demo
  - 「基础控件」分区的「发光按钮」页即原 lightbutton_demo（SLightButton 完整演示）
  - 「动画」分区的「布局动画」页即原 propanimator_demo（布局属性动画与 AnimatorSet 演示）
- `demo2` —— 纯 C 语言使用 SOUI C 接口的分层教学示例，详见 `demos/demo2/readme.md`。
- `WidgetsGallery` —— 控件画廊，集中展示各类控件的视觉样式。

## 专项示例

- `dpidemo` —— DPI 适配
- `gridctrl_demo` / `hellocharts_demo` —— 表格 / 图表扩展控件
- `fun_test/test_scrollview_mvc.cpp` —— MVC 列表滚动复用的回归用例；wasm 演示的 MVC 页提供 500 行数据示例。旧的独立 `scrollview_mvc_demo` 目录当前不在仓库中。
- `opengl_demo` / `ipcdemo` —— OpenGL / IPC
- `perf_demo` —— Linux 后端性能对比
- `wallpaper` / `fundholdings` —— 依赖 httpclient 的完整小应用
- `SoTool` / `uieditor` / `wxDemo` —— 工具与编辑器
- `fun_test` —— Google Test 单元测试/集成测试/无窗口 E2E
- `android-demo` / `ohos-demo` / `wasm-demo` —— 各平台移植示例
