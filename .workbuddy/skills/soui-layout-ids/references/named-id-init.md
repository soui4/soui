# name→ID 注册与 XML 加载时序

## 完整链路

```
uires.idx + 布局 XML
  → uiresbuilder 扫描 name/id → resource.h: R.name[] / R.id[]
  → 一个 .cpp 定义 INIT_R_DATA → 全局 R / UIRES 实例
  → 应用入口：cfg.DoConfig(&app)
  → 应用入口：app.InitXmlNamedID((LPCWSTR*)&R.name, (int*)&R.id, n)
  → 创建宿主窗口 → SHostWnd 加载布局 XML
  → SWindow::OnAttrName → m_nID = STR2ID(name)
  → 控件 GetID() == R.id.<name>
```

## 1. 定义全局 R / UIRES

**当前版本（新工程一律用这个）**：入口 `.cpp` 里先定义 `INIT_R_DATA`，再 include 生成头：

```cpp
#define INIT_R_DATA
#include "resource.h"
```

其余编译单元直接 `#include "resource.h"`，走 `extern` 声明。这样 `R` / `UIRES` 的本体只在这一个编译单元输出。

**老版本**：生成头自带 `ROBJ_IN_CPP` 宏（展开为 `const _R R; const _UIRES UIRES;`），cpp 里直接写：

```cpp
#include "resource.h"
ROBJ_IN_CPP
```

工具源码 `residbuilder.cpp` 里仍保留 `ROBJ_DEF` 常量，但当前生成的头已不再输出它；当前生成的是 `#ifdef INIT_R_DATA` 分支。**注意两个常见误导源**：`tools/src/uiresbuilder/README.md` 里的 `ROBJ_IN_CPP` 段落，以及 `demos/uieditor/SouiEditor.cpp:18` 的注释"ROBJ_IN_CPP是resource.h中定义的宏"——后者下一行实际就是 `#define INIT_R_DATA`。只有接手明确是老版本生成物的工程才用 `ROBJ_IN_CPP`。

**只能有一个编译单元实例化**。重复定义会链接报重定义；一处都不定义会报 `undefined symbol R / UIRES`。

真实入口写法：`demos/demo/demo.cpp:51`、`demos/WidgetsGallery/main.cpp:6`、`demos/SoTool/SoTool.cpp:17`、`demos/wallpaper/SouiWallPaper.cpp:6`、`demos/dpidemo/dpidemo.cpp:6`、`demos/fundholdings/main.cpp:11` 全部是 `#define INIT_R_DATA`。fundholdings 还特别说明：其 `resource.h` 的 `#ifdef INIT_R_DATA` 块位于 include guard 之外，所以在 PCH 之后重新 include 并打开宏仍会展开。

## 2. 注册 name→ID 表

所有桌面 demo 用的都是同一行：

```cpp
app.InitXmlNamedID((const LPCWSTR *)&R.name, (const int *)&R.id,
                   sizeof(R.id) / sizeof(int));
```

变体：`theApp->InitXmlNamedID(...)`（wallpaper / dpidemo）、`m_theApp->InitXmlNamedID(...)`（ipcdemo）、`app->InitXmlNamedID(...)`（fundholdings wasm）。参数完全一致。

为什么能这样传：`struct _R::_name` 和 `_id` 是连续排布的同类成员，`&R.name` / `&R.id` 可当数组首地址；长度取 `sizeof(R.id)/sizeof(int)`。**这要求生成物未被手改、name 与 id 数量一致**。

底层实现（`SOUI/src/SApp.cpp:834`）：

```cpp
void SApplication::InitXmlNamedID(const LPCWSTR *pNames, const int *nIds, int nCount)
{
    m_namedID.Init3(pNames, nIds, nCount, TRUE);
}
```

`SNamedID::Init3`（`SOUI/src/res.mgr/SNamedValue.cpp:216`）把名字拷进 `NAMEDVALUE.strName[MAX_NAME+1]`（`MAX_NAME = 50`），`bSorted=TRUE` 表示调用方保证按名字排好序，内部跳过 qsort。查表用 `bsearch`，找不到时 `String2Value` 返回 `SIntParser::GetNullValue()` = **0**。

另一条重载 `InitXmlNamedID(const SNamedID::NAMEDVALUE *pNamedValue, int nCount, BOOL bSorted)` 给需要非排序表的场景用，应用代码一般不需要。

## 3. 时序约束

- **必须在 `DoConfig` 之后**：`DoConfig` 建立资源提供器，之后布局资源才可解析。demo 的注释明确写了这一点。
- **必须在创建任何窗口之前**：`SHostWnd` 构造时就加载布局、解析 name/id。晚注册的后果是首批窗口 ID=0。
- 与资源/皮肤加载的相对顺序：demo 在 `InitXmlNamedID` 之后才 `SetMessageBoxTemplateResId` / `LoadDefSkin`，但那是因为资源解析依赖 DoConfig，不是依赖 namedID；保持 demo 顺序最稳妥。

典型入口片段（`demos/fundholdings/main.cpp`）：

```cpp
if (!cfg.DoConfig(&app)) return -1;
app.InitXmlNamedID((const LPCWSTR*)&R.name, (const int*)&R.id, sizeof(R.id) / sizeof(int));
app.EnableNotifyCenter(TRUE);
// ... 之后才创建窗口
```

## 4. XML 侧如何兑现

`SWindow` 的属性映射里 `ATTR_CUSTOM(L"id", OnAttrID)` 与 name 属性各自处理：

- `OnAttrID`（`SOUI/src/core/SWnd.cpp:3916`）：
  - `IDOK` / `IDCANCEL` / `IDCLOSE` / `IDHELP` 等固定系统 ID → 用 Win32 常量值。
  - 其他 → 先 `SNcPainter::toNcBuiltinID`，再 `_wtoi`。
  - **不做 name→ID 的字符串查表**。
- `OnAttrName`（同文件 3943 附近）：
  - `m_strName = strValue;`
  - `if (m_nID == 0) m_nID = STR2ID(strValue);`

`STR2ID` 就是 `SApplication::getSingleton().Str2ID(str)` → `m_namedID.String2Value(str)`。所以：

- 只写 `name="btn_close"`：ID 从注册表来，等于 `R.id.btn_close`。
- 写 `id="401" name="btn_eq_reset"`：OnAttrID 先置 401，OnAttrName 因 `m_nID != 0` 不覆盖，`R.id.btn_eq_reset` 由 uiresbuilder 扫描时 `atoi("401")` 得到 401 —— 一致。
- 写 `id="btn_close"` 这种字符串：OnAttrID 得到 0，随后若没有 name 仍是 0；若有 name，OnAttrName 会用 STR2ID 补上，但 uiresbuilder 那边 `atoi("btn_close")` = 0，两边对不上。**不要这样写**。

## 5. 忘记注册的故障表现

| 症状 | 原因 |
| --- | --- |
| `FindChildByID(R.id.xxx)` 返回 NULL | XML 控件 ID 全是 0（STR2ID 找不到返回 0） |
| `EVENT_ID_COMMAND(R.id.xxx, ...)` 完全不触发 | 事件 `IdFrom()` 是 0，与 `R.id.xxx` 不等 |
| `FindChildByName(R.name.xxx)` 正常 | name 查找不依赖注册表，直接按字符串匹配 |
| `EVENT_NAME_COMMAND(R.name.xxx, ...)` 正常 | 按 `NameFrom()` 字符串匹配，不依赖注册表 |

这个"ID 路径全坏、name 路径正常"的组合是判断漏注册的决定性证据。反过来，如果 `R.id` 查找失败但 `R.name` 也失败，问题多半在控件树还没建好（在构造函数里 find）或查找根/深度不对。

## 6. 运行时增删控件的注意点

动态 `CreateChildren` / `InitFromXml` 创建的子控件同样走 `OnAttrName` → `STR2ID`，所以注册表必须在**所有**窗口创建前就绪。运行期才拼出来的 name（如 `edit_track_3`）没有预生成常量，只能 `FindChildByName2<T>`；如果它需要按 ID 订阅事件，要么预先在 XML 里写好所有 name，要么改用 `EVENT_NAME_*`。
