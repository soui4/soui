# XML UI 资源参考

SOUI 的 UI 资源主要用 XML 表达。修改 XML 时要同时检查引用它的代码、资源索引和相应演示，不能只改 XML 本身。

## 资源目录与类型

示例资源在 `demos/demo/uires/` 下按用途分目录：

| 目录 | 内容 |
|---|---|
| `uidef/` | UI 定义，如 `init.xml` |
| `anim/` | 动画，如 `alpha_in.xml`、`scale_out.xml`、`xxl_fx_ring.xml` |
| `skin/` | 皮肤资源 |
| `layout/` | 窗口布局 |
| `color/` / `string/` | 颜色与字符串表 |

XML 经资源提供器加载，形成资源索引，再由控件树消费。核心链路是：**资源提供器 → 资源管理器 → XML 解析 → 控件创建与属性应用**。

## 编码口径（注意与总则的差异）

- 根目录 `AGENTS.md` 要求文本资源 `*.xml` 保存为 **UTF-8 + BOM**，改写时保留原有 BOM。
- 实测现状：`demos/demo/uires/` 下现有的 XML（含 `uidef/init.xml` 与各 `anim/*.xml`）首字节均为 `3c 3f 78`，即 `<?x`，**无 BOM**。
- 处理原则：
  - 新增 XML 按根 `AGENTS.md` 的 BOM 要求写。
  - 修改既有 XML 时**保留该文件原有编码**，不要顺手给整目录文件加 BOM——会造成无关的大 diff。
  - 批量改 XML 后用 `scripts/check_bom.py` 核对预期，并在 PR 里说明编码处理。
  - 这一差异与 swinx 子模块的"新文件无 BOM"不是同一条规则，别混用。

## XML 与代码的契约

扩展控件的类通过宏声明 XML 可见性（见 `controls.extend/SCheckBox2.h`）：

- `DEF_SOBJECT(BaseClass, L"tag")` — 声明 XML 标签名，标签名是资源里写的值。
- `SOUI_ATTRS_BEGIN()` / `SOUI_ATTRS_END()` + `ATTR_CUSTOM(L"attr", OnAttrX)` — 声明 XML 属性到处理函数的映射。
- `SOUI_MSG_MAP_BEGIN()` / `SOUI_MSG_MAP_END()` + `MSG_WM_*` — 声明消息到处理函数的映射。

因此改动标签名或属性名时，必须同步：XML 资源、引用该控件的代码、资源索引（若有）、以及对应演示。只改其中一处会留下静默失效的绑定。

## 修改 XML 的检查清单

1. 找到所有引用该 XML 的 C++ 代码（资源名字符串、`FindObjectByName` 一类调用）。
2. 确认资源索引是否需要更新（`demos/demo/uires/` 下的资源通常按目录约定装载，检查初始化文件）。
3. 确认标签名、属性名与控件的 `DEF_SOBJECT` / `ATTR_*` 声明一致。
4. 确认引用它的 demo 能展示改动效果。
5. 跑无窗口 E2E（资源到控件树和状态变化）验证资源能正确加载：`ctest --test-dir build -L '^soui-headless$' --output-on-failure`。
6. 涉及渲染结果、鼠标输入、窗口事件派发时，无头测试覆盖不到：按风险补 `soui-gui` 用例或记录人工操作步骤与预期结果，并标注未自动覆盖的风险。

## 无窗口 E2E 的能力边界

当前无窗口核心 E2E（`test_e2e_*.cpp`，标签 `soui-headless`）验证的是资源到控件树和状态变化，**不能**当作画面或输入验收。XML 改动的视觉正确性仍需 GUI 烟测或人工确认。CI 的 `.github/workflows/gui-smoke.yml` 目前不是 Required Checks，通过也不代表覆盖视觉像素或全部窗口事件。
