# 事件宏与 ID / name 的匹配

## 宏如何匹配事件来源

`SOUI/include/event/SEventCrack.h` 里的宏本质是 `pEvt->IdFrom()` 或 `pEvt->NameFrom()` 的比较：

```cpp
// ID 版
#define EVENT_ID_COMMAND(id, func) \
    if (SNS::EVT_CMD == uCode && id == pEvt->IdFrom()) { ... func(); ... }

// name 版
#define EVENT_NAME_COMMAND(name, func) \
    if (SNS::EVT_CMD == uCode && pEvt->NameFrom() != NULL && wcscmp(pEvt->NameFrom(), name) == 0) { ... }
```

同理有 `EVENT_ID_HANDLER(id, evtCode, func)` / `EVENT_NAME_HANDLER(name, evtCode, func)`，以及带 magic 参数和范围版本 `EVENT_ID_COMMAND_RANGE(idMin, idMax, func)`。

要点：

- `EVENT_ID_*` 比的是整数 `IdFrom()`，所以要求 XML 控件的 ID 已按 `R.id` 注册成功（见 `named-id-init.md`）。
- `EVENT_NAME_*` 比的是字符串 `NameFrom()`，**逐字符 `wcscmp`，区分大小写**。name 的大小写必须与 XML 完全一致。
- 一个事件可以同时被多条宏匹配；宏内部会 `SetBubbleUp(false)`，除非处理函数主动重新打开冒泡，否则匹配到一条后返回 TRUE，不再继续。
- `EVENT_ID_COMMAND_RANGE` 适合一段连续 ID（如 `eq_band_0`..`eq_band_9`）共用一个处理函数，再用 `pEvt->IdFrom()` 区分。xmusic 用了 `id="100"`..`id="109"` 的 EQ 滑块，但当前写法是逐条 `EVENT_ID_HANDLER(R.id.eq_band_N, ...)`；如果改成连续区间，用 RANGE 更简洁。

## 选择规则

| 场景 | 用 |
| --- | --- |
| XML 里有唯一 name，编译期能拿到常量 | `EVENT_ID_COMMAND(R.id.xxx, ...)` |
| 需要 `switch/case` 或模板参数 | `EVENT_ID_COMMAND(R.ID.xxx, ...)`（生成头支持时） |
| 多个控件共用处理函数，按名称统一匹配 | `EVENT_NAME_COMMAND(R.name.xxx, ...)` |
| name 在运行时才知道 | `EVENT_NAME_HANDLER(name, ...)`，name 用宽串 |
| 一段连续 ID 共用处理 | `EVENT_ID_COMMAND_RANGE(min, max, func)` |
| 不是 EVT_CMD，而是自定义事件 | `EVENT_ID_HANDLER(id, EventXxx::EventID, func)` / `EVENT_NAME_HANDLER(...)` |

## 真实范例

xmusic `MainDlg.h`（ID 版为主）：

```cpp
EVENT_MAP_BEGIN()
    EVENT_ID_COMMAND(R.id.btn_close, OnClose)
    EVENT_ID_HANDLER(R.id.slider_progress, EventSliderPos::EventID, OnProgressChange)
    EVENT_ID_HANDLER(R.id.playlist_all, EventOfPanel::EventID, OnPlaylistEventOfPanel)
    EVENT_ID_COMMAND(R.id.btn_language, OnBtnLanguage)
EVENT_MAP_END()
```

demo `MainDlg.h`（ID + name 混用）：

```cpp
EVENT_ID_COMMAND(R.id.btnSelectGif, OnBtnSelectGIF)
EVENT_NAME_COMMAND(R.name.btn_menu, OnBtnMenu)
EVENT_NAME_COMMAND(R.name.btn_webkit_go, OnBtnWebkitGo)
```

注意混用的原因：这些按 name 订阅的控件往往在运行时创建、或同一 name 会出现多个实例，没有稳定的编译期 ID。

## 与 `CHAIN_EVENT_MAP_MEMBER` 的交互

SoTool 式的模块化（`CHAIN_EVENT_MAP_MEMBER(handler)` 串联多个 Handler）里，各 Handler 都可能有 `R.id.xxx` 同名控件。要限定事件来源页，配合 `EVENT_CHECK_SENDER_ROOT(m_pPageRoot)`；这一层与 ID/name 的选择无关，但漏了会导致"别的页面的按钮也触发本页处理"。详见 `soui-app-dev` 的 `references/module-organization.md`。

## 故障定位

| 现象 | 优先检查 |
| --- | --- |
| `EVENT_ID_*` 不触发，`EVENT_NAME_*` 正常 | 漏 `InitXmlNamedID`，或 `R.id` 与 XML 不同步 |
| `EVENT_NAME_*` 不触发，ID 版正常 | name 大小写不符；事件对象没有 `NameFrom()`；控件在别的窗口 |
| 两种都不触发 | 事件映射表没有 `EVENT_MAP_BEGIN/END` 收尾；`SetMsgHandled` 过早截断；控件树未建立 |
| 一个点击触发多个处理 | 多条宏匹配了同一来源；冒泡未被阻断；`CHAIN_EVENT_MAP_MEMBER` 未隔离页面 |
| 事件偶发触发 | 控件被动态重建，旧指针/旧 ID 缓存；不要在异步回调里使用旧控件指针 |
