# 事件机制参考

基于 `SOUI/include/event/SEventCrack.h`、`SEvents.h`、`controls.extend/SImageKnob.h/.cpp` 的真实范式。SOUI 事件分两类：**命令事件**（`EVT_CMD`，按钮点击）和**自定义/业务事件**（值改变、状态变化等）。事件从控件发出，沿控件树冒泡，由宿主窗口或容器的事件映射表捕获。

## 命令事件（按钮点击）

最常用。XML 里给按钮设 `name`，窗口类里用 `EVENT_NAME_COMMAND` 绑定无参处理函数：

```cpp
EVENT_MAP_BEGIN()
    EVENT_NAME_COMMAND(L"btn_ok", OnBtnOk)
    EVENT_ID_COMMAND(R.id.btn_cancel, OnBtnCancel)
EVENT_MAP_END2(SHostWnd)

void CMyDialog::OnBtnOk()
{
}
```

- `EVENT_NAME_COMMAND(name, func)` — 按控件 `name`（宽串）。
- `EVENT_ID_COMMAND(id, func)` — 按 uiresbuilder 生成的整型 ID。
- 处理函数签名必须是 `void func()`，无参数。
- 有两个变体：`EVENT_NAME_COMMAND_MAGIC(name, func, magic)` 传一个固定 int 给处理函数；`EVENT_ID_COMMAND_RANGE(min, max, func)` 处理函数收 `int nID`。

## 带事件参数的事件

控件暴露的业务事件（如文本改变、选中变化、自定义事件）处理函数收 `IEvtArgs*`：

```cpp
EVENT_MAP_BEGIN()
    EVENT_NAME_HANDLER(L"edit_url", EventKeyEnter::EventID, OnUrlEnter)
    EVENT_NAME_HANDLER(L"mclv_test", EventItemSelChanged::EventID, OnSelChanged)
    EVENT_HANDLER(EventSwndAnimationStop::EventID, OnAnimationStop)
EVENT_MAP_END2(SHostWnd)

void CMyDialog::OnUrlEnter(IEvtArgs *pEvt)
{
}
```

- `EVENT_NAME_HANDLER(name, eventId, func)` — 限定来源控件 name。
- `EVENT_ID_HANDLER(id, eventId, func)` — 限定来源控件 id。
- `EVENT_HANDLER(eventId, func)` — 不限来源。
- `EVENT_NAME_CONTEXTMENU(name, func)` / `EVENT_ID_CONTEXTMENU(id, func)` — 处理函数签名是 `BOOL func(CPoint pt)`，返回 TRUE 表示取消系统菜单。

常用事件 ID （`SOUI/include/event/SEvents.h`）：`EventCmd::EventID`（即 `EVT_CMD`）、`EventKeyEnter::EventID`、`EventCtxMenu::EventID`、`EventSetFocus::EventID`、`EventItemSelChanged::EventID`、`EventSliderPos::EventID`、`EventSwndStateChanged::EventID` 等。具体控件的专属事件 ID 定义在该控件的头文件里（如 `controls.extend/SChromeTabCtrl.h` 的 `EVT_CHROMETAB_NEW`）。

## 定义自定义事件

控件要暴露自己的事件时，四步缺一不可：

**1. 定义事件结构**（头文件、`SNSBEGIN` 内、类外）：

```cpp
DEF_EVT_EXT(EventMyCtrlValueChanged, EVT_EXTERNAL_BEGIN + 500, {
    float value;
})
```

宏展开出 `EventMyCtrlValueChanged` 类和 `EventMyCtrlValueChanged::EventID` 常量。第二个参数是事件 ID，用 `EVT_EXTERNAL_BEGIN + N`，N 在应用内唯一。大括号里是事件携带的字段，构造时由触发方填。

**2. 构造函数注册事件**：

```cpp
SMyCtrl::SMyCtrl(void)
{
    GetEventSet()->addEvent(EVENTID(EventMyCtrlValueChanged));
}
```

没有这一步，`FireEvent` 的事件不会被分发。

**3. 触发事件**：

```cpp
void SMyCtrl::SetValue(float v)
{
    if (m_value == v)
        return;
    m_value = v;
    EventMyCtrlValueChanged evt(this);
    evt.value = v;
    FireEvent(evt);
}
```

`evt` 的构造函数参数是事件源（控件指针）。事件字段直接赋值。

**4. 使用方订阅**：

```cpp
EVENT_NAME_HANDLER(L"myctrl1", EventMyCtrlValueChanged::EventID, OnValueChanged)

void CMyDialog::OnValueChanged(IEvtArgs *pEvt)
{
    EventMyCtrlValueChanged *pMyEvt = (EventMyCtrlValueChanged *)pEvt;
    float v = pMyEvt->value;
}
```

## 事件订阅（subscribeEvent）

除了映射表，还可以在代码里用 `GetEventSet()->subscribeEvent` 动态订阅，适合测试或运行时绑定：

```cpp
bool OnItem(IEvtArgs *e);
pList->GetEventSet()->subscribeEvent(&EventItemSelChanged::EventID, ...);
```

更常见的写法是成员函数槽：`subscribeEvent(&MyClass::onEvent, this)`，处理函数返回 `bool`（true 表示继续冒泡）。具体签名见 `SOUI/include/event/SEventSet.h` 与 `demos/fun_test/` 里的实际用例。注意订阅后要在对象销毁前退订（`unsubscribeEvent`），避免悬空回调。

## 冒泡与终止

事件默认向上冒泡。`EVENT_*` 宏内部会调用 `pEvt->SetBubbleUp(false)` 阻止继续冒泡（在宏展开里可见）。如果处理函数想让事件继续向上传递，不要在该分支用标准 `EVENT_*` 宏，或手动控制 `pEvt->SetBubbleUp(true)`。

`EVENT_MAP_END()` / `EVENT_MAP_END2(base)` 结尾会把仍在冒泡的事件交给基类的 `_HandleEvent`，返回处理的事件数是否大于 0。

## 常见错误

- 自定义事件忘了 `addEvent` — 事件静默丢失。
- 事件 ID 撞车（多个 `EVT_EXTERNAL_BEGIN + N` 用同一个 N）— 处理函数被错误触发。
- `EVENT_NAME_COMMAND` 里的 name 与 XML 不一致 — 点击无响应，且没有编译错误。
- 命令事件处理函数写成带 `IEvtArgs*` — 宏要求无参，签名不符会编译失败。
- 用 `EVENT_HANDLER(cd, func)` 时 func 签名写成无参 — 需要 `IEvtArgs*` 参数。
- 订阅事件后不退订 — 对象销毁后回调悬空。
