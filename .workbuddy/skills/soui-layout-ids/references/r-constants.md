# R.name / R.id / R.ID / UIRES 的区别

四组常量都来自同一份 `resource.h`，用途完全不同。选错不会必然编译失败，但会产生"能跑但事件不触发/查找失败"的隐蔽问题。

## 速查表

| 写法 | 类型 | 值 | 典型用途 |
| --- | --- | --- | --- |
| `UIRES.LAYOUT.dlg_main` | `const TCHAR*` | 资源逻辑名，如 `"dlg_main"` | `SHostWnd` 构造、`LoadLayout`、`GETUIDEF` |
| `R.name.btn_ok` | `const wchar_t*` | `"btn_ok"` | `EVENT_NAME_COMMAND`、`FindChildByName2<T>`、动态拼接的 name |
| `R.id.btn_ok` | `int`（运行期变量） | 65536 等 | `EVENT_ID_COMMAND`、`FindChildByID2<T>`、函数参数、运行时比较 |
| `R.ID.btn_ok` | enum 常量（编译期） | 65536 等 | `switch/case`、数组维度、模板参数、宏参数 |

## UIRES：资源逻辑名

`UIRES.LAYOUT.dlg_main` 给的是布局 XML 的逻辑名，不是文件路径。真实用法：

```cpp
SHostWnd mainWnd(UIRES.LAYOUT.dlg_main);
```

桌面端资源编进 PE/ELF/Mach-O 后，运行期由资源提供器按 `"LAYOUT:dlg_main"` 这类逻辑名解析；移动端直接读 assets/rawfile 里的 `uires.idx`。

## R.name：字符串名

`R.name.xxx` 是 XML `name` 属性的字符串常量。它存在的意义是**按名字匹配事件/查找控件**，尤其是编译期无法知道 ID 的场景：

```cpp
EVENT_NAME_COMMAND(R.name.btn_menu, OnBtnMenu)
EVENT_NAME_HANDLER(R.name.btn_menu, EventOfPanel::EventID, OnPanelEvent)

SWindow *p = FindChildByName(R.name.btn_menu);
SEdit *pEdit = FindChildByName2<SEdit>(R.name.edit_username);
```

xmusic 的标签编辑器里 name 是运行时拼出来的（`GetEditText(const TCHAR* ctrlName)`），这类场景只能走 `FindChildByName2<T>`，没有对应的 `R` 常量可用。

注意：不同窗口可以有同名控件，列表项模板里更是大量重复。`R.name` 只保证"名字一样"，不保证唯一。

## R.id：运行期整数 ID

`R.id.xxx` 是结构体成员访问，值在 `resource.h` 里初始化。它是最常用的控件标识：

```cpp
EVENT_ID_COMMAND(R.id.btn_close, OnClose)
EVENT_ID_HANDLER(R.id.slider_progress, EventSliderPos::EventID, OnProgressChange)

SWindow *pBtn = FindChildByID(R.id.btn_maximize);
SProgress *pBar = FindChildByID2<SProgress>(R.id.progress_mp3_convert);
```

`xmusic` 的 `MainDlg.h` 有 80+ 处 `EVENT_ID_COMMAND(R.id.xxx, ...)`，`BatchConvertDlg.cpp` 大量使用 `FindChildByID2<T>` 从列表项模板里取控件——这是最常见也最推荐的应用范式。

**它不是常量表达式**：不能写 `case R.id.btn_ok:`，不能作为数组维度或模板实参。

## R.ID：编译期枚举

新版 uiresbuilder 在 C++ 下额外生成 `_R::ID` 匿名 enum，值与 `R.id.*` 一致但可用于常量表达式：

```cpp
switch (nID) {
case R.ID.btn_close:   OnClose();   break;
case R.ID.btn_min:     OnMin();     break;
}

SWindow *p = FindWnd(R.ID.btn_max);
EVENT_ID_COMMAND(R.ID.btn_query, OnQuery)
```

`demos/fundholdings` 是全套使用 `R.ID.*` 的范例，包括事件宏、`FindWnd(int id)` 和 `FindCtrl<T>(int id)` 辅助函数。老工程（如 xmusic 当前提交的 `resource.h`）可能没有 `R.ID`——**先 grep 生成头里有没有 `}ID;`**，没有就用 `R.id`，别臆造。

## 三者如何保持同步

`ParseLayout` 从同一次扫描生成 `R.name` / `R.id` / `R.ID`；入口 `InitXmlNamedID` 把 `R.name` + `R.id` 两张平行表注册进 `SNamedID`；XML 加载时 `OnAttrName` 在 `m_nID == 0` 时调用 `STR2ID(name)`，让控件的整数 ID 等于 `R.id.<name>`。所以：

- XML 只写 `name="btn_close"` → 运行时 `GetID() == R.id.btn_close`。
- XML 写显式 `id="401" name="btn_eq_reset"` → `R.id.btn_eq_reset == 401`，运行时 OnAttrID 先设为 401，OnAttrName 不再覆盖，保持一致。
- 漏了 `InitXmlNamedID` → `STR2ID` 返回 0，所有只有 name 的控件 ID 变成 0，`FindChildByID(R.id.xxx)` 全部落空，但 `FindChildByName` 仍可用（它按字符串直接找）。

## 选择顺序（给代码生成的决策规则）

1. 需要资源路径 → `UIRES.*`。
2. 需要编译期常量 → `R.ID.*`（若生成头支持）。
3. 需要按 ID 订阅事件/查找唯一控件 → `R.id.*`。
4. name 在编译期未知、或要按名字统一处理多个同名控件 → `R.name.*` / 字符串字面量。
