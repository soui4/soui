---
name: soui-layout-ids
description: 为 SOUI 4 应用处理布局控件命名与查找：用 uiresbuilder 从 uires.idx 生成 R.name.xxx / R.id.xxx / R.ID.xxx，在应用初始化时把 name→ID 表注册进 SOUI，并按场景选择 FindChildByName / FindChildByID / FindChildByNamePath / FindChildByClass。当任务涉及控件的 name/id 属性、resource.h、R.name/R.id/R.ID、uiresbuilder、uires.idx、InitXmlNamedID、STR2ID、FindChild*、EVENT_ID_COMMAND 与 EVENT_NAME_COMMAND 的区别时使用。与 soui-app-dev 配合：本 Skill 只管"命名与定位"，通用界面代码生成交给 soui-app-dev。
agent_created: true
---

# SOUI 布局命名与控件定位

## Overview

SOUI 控件在 XML 里只有 `name` / `id` 属性，C++ 里却能用 `R.id.btn_close` 直接引用——中间隔着一条由 `uiresbuilder` 生成、由 `InitXmlNamedID` 注册、由 `OnAttrName` 在 XML 加载时兑现的链路。这条链路任何一环缺失，现象都是"代码编译得过，但 FindChild 返回 NULL / 事件不响应"，极难定位。

本 Skill 把这条链路和"什么时候用哪种 FindChild"固化成可检查的流程。

## 三个必须闭环

1. **生成闭环**：`uires.idx`（手工维护）→ `uiresbuilder` → `resource.h`（`R.name` / `R.id` / `R.ID` / `UIRES`）。新增/改名/删除控件后不重新生成，`R` 常量就是旧的。
2. **加载闭环**：一个编译单元定义 `INIT_R_DATA` → 入口 `DoConfig` 之后、创建任何窗口之前调用 `app.InitXmlNamedID(...)` → XML 的 `name` 通过 `STR2ID` 变成与 `R.id` 一致的整数 ID。
3. **定位闭环**：按"唯一性 + 是否编译期已知 + 作用范围"选择 FindChild 家族成员，并在控件树建好之后（OnInitDialog / OnInit / 事件回调）才查找。

## 生成前的固定动作

1. **确认资源索引由谁维护**：`uires.idx` 必须手写，`uiresbuilder` 只读它；`uiresImporter` 只能回写图片等类型节点，不碰 `<LAYOUT>` 里的逐条登记。
2. **确认控件有 `name`**：`uiresbuilder` 只扫描带 `name` 属性的节点。只有 `id="401"` 而没有 `name` 的控件不会进入 `R`。
3. **确认命令带 `idtable`**：不加会在新增控件后重排所有 ID，破坏跨模块契约并触发全量重编译。
4. **确认 `INIT_R_DATA` 只定义一次**：**当前版本**在应用入口 `.cpp` 的 `#include "resource.h"` 之前写 `#define INIT_R_DATA`，其余编译单元只 include、走 `extern`。`ROBJ_IN_CPP` 是**老版本**生成头里自带的实例化宏（cpp 里直接写 `ROBJ_IN_CPP`），不要在新工程里用它；仓库里 uieditor 的注释和工具 README 仍残留这个旧说法，别被误导。
5. **确认加载时序**：`InitXmlNamedID` 必须在 `DoConfig` 之后（资源提供器就绪）、创建窗口之前。
6. **确认 `name` 长度**：`SNamedID` 的 `MAX_NAME` 是 50 字符，`wcscpy_s` 会截断超长名；用短小稳定的标识符。
7. **确认查找时机**：构造函数里控件树尚未建立，禁止 FindChild；放到 `OnInitDialog` / `OnInit` / 事件回调，或在子控件创建完成后再找。

## 场景路由

| 任务 | 必读参考 | 可复制模板 |
| --- | --- | --- |
| 配置 `uires.idx`、运行 uiresbuilder、理解 `.rc2` / `resource.h` / `R.js` 产物 | `references/uiresbuilder.md` | `assets/templates/uires.idx` |
| 区分 `R.name` / `R.id` / `R.ID` / `UIRES`，决定代码里用哪个 | `references/r-constants.md` | `assets/templates/named_id_usage.h` |
| 入口注册 name→ID、理解 `STR2ID` 与 XML 加载时序、排查查找失败 | `references/named-id-init.md` | `assets/templates/resource_init.cpp` |
| 选择 FindChild API、查找范围与深度、列表项内查找、动态名称 | `references/findchild-guide.md` | `assets/templates/findchild_patterns.cpp` |
| `EVENT_ID_*` 与 `EVENT_NAME_*` 的选择、事件来源匹配 | `references/event-matching.md` | 同上 |
| 生成物被覆盖、ID 重排、忘记注册、重复定义等故障 | `references/pitfalls.md` | — |

一次任务常跨多份（例如"给新窗口加按钮并绑定点击"要读 uiresbuilder + r-constants + named-id-init + event-matching）。按需读，不必一次全读。

## 高频硬规则

- **`R.id.xxx` 是运行期值，`R.ID.xxx` 是编译期常量**。事件宏和 FindChild 两者都能用；但 `switch/case`、数组维度、模板参数、`case` 标签只能写 `R.ID.xxx`（`R.id` 不是常量表达式）。`fundholdings` 全程用 `R.ID.*`，`xmusic` 用 `R.id.*`，两者都正确，别混到需要常量的地方。
- **`R.name.xxx` 是字符串名**，只在 `EVENT_NAME_*` / `FindChildByName*` / 动态拼接 name 时用；不要拿它当 ID 传给 `FindChildByID`。
- **XML 里优先只写 `name`，不要写字符串形式的 `id`**。`OnAttrID` 对非 `IDOK`/`IDCANCEL` 之类的字符串会走 `_wtoi` 得到 0。让 `uiresbuilder` 按 `name` 分配 ID，再由 `STR2ID` 在运行时兑现。
- **ID 查找优先于 name 查找**：整数比较且有 finder 缓存；只有名称在编译期不可知（动态拼接、模板项）时才用 name 查找。
- **查找范围决定正确性**：从窗口根找用 `GetRoot()->FindChildByID`，在列表项/分页内找用 `pItem->FindChildByID`，同名控件用 `FindChildByNamePath(L"page/btn_ok")` 或限定 `nDeep`。
- **`name` 重复不是错误**：列表模板里同名控件常见，事件用 `EVENT_NAME_*` 可以统一处理，但要靠 `pEvt->IdFrom()` / 控件树上下文区分来源。
- **不要手改 `resource.h` / `.rc2`**：它们是生成物，下次构建无差别覆盖。要改就改 `uires.idx` 和布局 XML，再重新生成。

## 线程与生命周期

- `FindChildByID/ByName` 返回的是窗口树内的裸指针，窗口销毁后失效；不要跨生命周期缓存，异步任务回 UI 线程后重新查找。
- 后台线程不要碰控件树，也不要调用 FindChild；先在 UI 线程定位并发回操作，或把操作封装成投递到 UI 线程的回调。
- `AddDetachedChild` 注册的窗口在逻辑子树里可被 `FindChildByID/ByName` 找到，但不占布局空间；找不到时先确认它是否已经注册。

## 交付自检

- [ ] 新增/改名控件后已重新运行 `uiresbuilder`，命令含 `idtable`。
- [ ] `INIT_R_DATA` 只在一个编译单元定义（当前版本写法；老版本才是 `ROBJ_IN_CPP`）。
- [ ] `InitXmlNamedID` 位于 `DoConfig` 之后、创建窗口之前，且第三个参数是 `sizeof(R.id)/sizeof(int)`。
- [ ] XML 里需要按 ID 访问的控件都有 `name`，且长度不超过 50 字符。
- [ ] 事件宏与常量匹配：ID 用 `EVENT_ID_*` + `R.id/R.ID`，name 用 `EVENT_NAME_*` + `R.name`。
- [ ] 需要编译期常量的地方用的是 `R.ID.xxx`。
- [ ] FindChild 调用在控件树建立后；使用了正确的查找根和必要的深度/路径限定。
- [ ] 查找结果判空，`FindChildByID2<T>` / `FindChildByName2<T>` 在类型不符时返回 NULL 并写日志。
- [ ] 没有手改生成物，`.rc2` / `resource.h` 与 `uires.idx` 同步。

## 与其他 Skill 的边界

- `soui-app-dev`：生成界面代码、控件、事件、XML 布局、资源、列表适配器等通用应用代码。
- `soui-layout-ids`（本 Skill）：只负责命名 ID 的生成、注册与控件定位决策。
- `soui-i18n`：`@string` / `GETSTRING` / 语言包；本 Skill 只处理控件 name/id，不处理字符串翻译。
- `soui-modules-build`：入口里 `SAppCfg` / `SCOM_MASK` / 资源后端与 DLL/LIB 形态的配置；本 Skill 只规定 `InitXmlNamedID` 在启动链路中的位置。
- `soui-dev`：维护框架本身、swinx、门禁与构建流程。
