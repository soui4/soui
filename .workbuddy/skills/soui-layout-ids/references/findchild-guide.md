# FindChild 家族：什么时候用哪一种

所有 API 都定义在 `SOUI/include/core/SWnd.h`，实现在 `SOUI/src/core/SWnd.cpp`。它们都是**从调用者开始向下搜索**，不是全局搜索。

## 决策表

| 场景 | 首选 | 理由 |
| --- | --- | --- |
| 唯一控件，name 已在 XML 里固定 | `FindChildByID2<T>(R.id.xxx)` | 整数比较 + finder 缓存，带类型校验与失败日志 |
| 只要 `SWindow*`，不关心具体类型 | `FindChildByID(R.id.xxx)` | 最轻量，xmusic 里 49 处 |
| 需要编译期常量（switch/case、模板） | `FindChildByID2<T>(R.ID.xxx)` | `R.ID` 是 enum，值相同 |
| name 运行时才知道（拼接、参数传入） | `FindChildByName2<T>(name)` | 没有编译期 ID 可用 |
| 多个同名控件，需要按层级区分 | `FindChildByNamePath(L"page/btn_ok")` | 逐级 FindChildByName，避免歧义 |
| 只关心类型，不关心 name/id | `FindChildByClass<T>()` | 直接按 `IsClass` 匹配 |
| 从深层子控件回到窗口根再找 | `GetRoot()->FindChildByID(...)` | 明确范围，避免误找子树外的同名控件 |
| 在列表项 / 分页模板内找控件 | `pItem->FindChildByID(R.id.xxx)` | 以项面板为根，避免命中别的项 |
| 只想找直接子级，不递归 | `FindChildByID(id, 1)` / `FindChildByName(name, 1)` | `nDeep=1` 只匹配一层 |

## API 签名与语义

```cpp
SWindow *FindChildByID(int nID, int nDeep = -1);
template<class T> T *FindChildByID2(int nID, int nDeep = -1);

SWindow *FindChildByName(LPCWSTR strName, int nDeep = -1);
SWindow *FindChildByName(LPCSTR  strName, int nDeep = -1);
template<class T> T *FindChildByName2(LPCWSTR pszName, int nDeep = -1);
template<class T> T *FindChildByName2(LPCSTR  pszName, int nDeep = -1);

SWindow *FindChildByNamePath(LPCWSTR pszName);   // "A/B/C"
SWindow *FindChildByNamePath(LPCSTR  pszName);
template<class T> T *FindChildByClass(int nDeep = -1) const;
```

- `nDeep = -1`：不限深度；`nDeep = 1`：只查直接子级；`nDeep = 0`：直接返回 NULL。递归时每下一层递减。
- `FindChildByID2<T>` / `FindChildByName2<T>`：先用基类版本找，再 `IsClass(T::GetClassName())` 校验；失败返回 NULL 并打一条 `SSLOGW`，比自己写 `(T*)` 强转安全。
- `FindChildByName` 的 `LPCSTR` 重载内部用 `S_CA2W(pszName, CP_UTF8)` —— 窄串按 **UTF-8** 解释。ASCII 名安全；含中文必须用宽串或 `_T()` 宏。
- `FindChildByNamePath` 按 `/` 分割后逐级调用 `FindChildByName(..., -1)`，任一级找不到就返回 NULL。它不做 ID 查找。
- `FindChildByClass<T>` 先遍历直接子级，再递归；对"找第一个某类型控件"很方便，但不保证唯一。

## 搜索范围与缓存

`FindChildByID` / `FindChildByName` 先问容器的 `ISwndFinder`（`GetContainer()->GetSwndFinder()`）要缓存，命中后还要校验结果仍是自己的后代且 ID/name 匹配，否则删缓存重查。所以：

- **结果随控件树变化自动失效**，不需要手动刷缓存；但把控件从一棵树移到另一棵树后，建议重新查找而不是长期持有旧指针。
- 用 `AddDetachedChild(pWnd)` 注册的窗口（逻辑上属于当前窗口、物理上宿主在别的容器，例如浮动停靠栏）也能被 `FindChildByID/ByName` 找到，且不占布局空间。找不到这类窗口时先确认是否注册过。
- 查找返回的是窗口树里的裸指针，窗口销毁后失效；异步回调里一律重新查找。

## 查找时机

**构造函数里不要 FindChild。** `SHostWnd` 派生类的构造函数执行时，XML 控件树还没建立，查找必然返回 NULL。正确时机：

- `OnInitDialog(IEvtArgs *)`：宿主窗口初始化完成后的首选位置。
- `OnInit(...)` 或业务模块自己的 `OnInit(SWindow *pRoot)`：拿到页根节点后查找该页内的控件。
- 事件回调内：需要时才查，查完即用，不缓存跨生命周期。
- 列表项：`CAdapter::getView` 里创建/复用 item 面板之后，用 `pItem->FindChildByID(...)` 找项内控件；xmusic 的 `BatchConvertDlg.cpp` 就是这么写的。

## 真实范式摘录

xmusic（`FindChildByID` / `FindChildByID2<T>` 为主）：

```cpp
// MainDlg.h：按 ID 切换按钮可见性
FindChildByID(R.id.btn_restore)->SetVisible(TRUE);
FindChildByID(R.id.btn_maximize)->SetVisible(FALSE);

// BatchConvertDlg.cpp：从列表项模板里取控件
SWindow *pIndex = pItem->FindChildByID(R.id.txt_index);
SProgress *pBar = pItem->FindChildByID2<SProgress>(R.id.progress_mp3_convert);

// TagEditorDlg.cpp：运行时才知道 name
SEdit *pEdit = FindChildByName2<SEdit>(ctrlName);
```

demo（`EVENT_NAME` + 按名字定位）：

```cpp
EVENT_NAME_COMMAND(R.name.btn_menu, OnBtnMenu)
```

fundholdings（用 `R.ID` 常量 + 自封装辅助）：

```cpp
SWindow *FindWnd(int id);
template <class T> T *FindCtrl(int id) {
    SWindow *p = FindWnd(id);
    return (p && p->IsClass(T::GetClassName())) ? (T *)p : NULL;
}
if (SFundWatchTabs *p = FindCtrl<SFundWatchTabs>(R.ID.watch_tabs)) { ... }
```

## 常见错误

- 用 `FindChildByID(R.name.btn_ok)`：类型都不对（`R.name` 是字符串），编译器往往会报，但宏或 `void*` 场景下可能漏掉。
- 在构造函数里查找，得到 NULL 后以为 ID 没注册。
- 从窗口根找列表项里的控件：`R.id` 在项模板里重复，找到的是第一项；应以 `pItem` 为根。
- 同名控件用 `FindChildByName` 全局找：结果取决于控件树顺序，不稳定；用路径或限定根。
- 把窄字符串字面量当 UTF-8 之外的编码传进去：含非 ASCII 时 `S_CA2W(..., CP_UTF8)` 会解错，改用宽串。
- 不判空就直接 `->`：`FindChildByID2<T>` 返回 NULL 是正常路径（控件被隐藏/动态移除/类型不符）。
