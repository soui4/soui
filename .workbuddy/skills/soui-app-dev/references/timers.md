# 定时器：宿主窗口与 DUI 控件两套机制

SOUI 应用里最常见的两条定时器路径是**宿主窗口定时器**（原生 `WM_TIMER`）和 **DUI 控件定时器**（`SWindow` 转发）。二者底层都用 `::SetTimer`，但 ID 编码、回调签名和生命周期完全不同，写反了会"编译过、回调不进"。另有一个事件槽辅助层 `ITimer/STimerGenerator`，用于 RichEdit/Lua 等无窗口场景，不要和前两者混用。

## 选型速查

| 场景 | 机制 | 启动 / 停止 | 映射宏与回调 |
|---|---|---|---|
| 宿主窗口级轮询、超时、定时投递（对话框/主窗口） | 宿主定时器 | `SNativeWnd::SetTimer(id, ms, NULL)` / `KillTimer(id)`，或 `::SetTimer(m_hWnd, ...)` | 宿主 `BEGIN_MSG_MAP_EX` 里 `MSG_WM_TIMER(OnTimer)`；`void OnTimer(UINT_PTR idEvent)` |
| DUI 控件内部自刷新（时钟、进度、自绘控件） | 控件定时器 | 控件成员 `SetTimer(char id, ms)` / `KillTimer(char id)` | `SOUI_MSG_MAP_BEGIN()` 里 `MSG_WM_TIMER_EX(OnTimer)`；`void OnTimer(char cTimerID)` |
| 无窗口/脚本/富文本计时器，回调走 `IEvtSlot` | `ITimer` + `STimerGenerator` | `SouiFactory::CreateTimer(slot)` → `StartTimer(ms, repeat, data)` → `KillTimer()` | 事件槽 `Run(EventTimer)`；`uID` / `uData` |

## 一、宿主窗口定时器

`SNativeWnd::SetTimer` 是对 `::SetTimer(m_hWnd, ...)` 的薄封装（`SOUI/src/core/SNativeWnd.cpp:846`）：

```cpp
UINT_PTR SNativeWnd::SetTimer(UINT_PTR nIDEvent, UINT nElapse,
                              void (CALLBACK *lpfnTimer)(HWND, UINT, UINT_PTR, DWORD) = NULL)
{
    if (!IsWindow()) return 0;
    return ::SetTimer(m_hWnd, nIDEvent, nElapse, (TIMERPROC)lpfnTimer);
}
```

要点：

- **窗口句柄必须已存在**。在 `OnInitDialog` / `OnCreate` 之后调用；构造函数里调用返回 0，定时器根本没建起来。
- 回调签名是 `void OnTimer(UINT_PTR idEvent)`，在宿主的 `BEGIN_MSG_MAP_EX` 中用 `MSG_WM_TIMER(OnTimer)`。多个定时器共用一个回调，按 `idEvent` 分支。
- 同一消息表里只处理部分逻辑时调用 `SetMsgHandled(FALSE)`，让 `CHAIN_MSG_MAP(SHostWnd)` 继续处理，见 `demos/demo/MainDlg_Animation.cpp`。
- 一次性定时器在回调里先 `KillTimer(idEvent)` 再做动作，避免重入；周期性定时器在 `OnDestroy`/`OnClose` 里成对停止。
- 也可以直接 `::SetTimer(m_hWnd, id, ms, NULL)`（`demos/fundholdings/MainDlg.cpp` 的用法），与 `SNativeWnd::SetTimer` 等价，但要自己保证 `m_hWnd` 有效。
- 第三个参数 `TIMERPROC` 是原生回调路径，传了它消息就不走消息映射；SOUI 应用通常留空，统一走 `MSG_WM_TIMER`。
- `WM_TIMER` 是低优先级、可被合并的消息，**不是精确定时源**。动画交给动画时间线，后台计时交给任务循环，不要拿它做帧调度。

范例（`demos/demo/MainDlg_Animation.cpp`）：

```cpp
#define TIMER_QUIT 1000
SNativeWnd::SetTimer(TIMER_QUIT, 3000, NULL);

// BEGIN_MSG_MAP_EX(CMainDlg) 里：MSG_WM_TIMER(OnTimer)
void CMainDlg::OnTimer(UINT_PTR idEvent)
{
    SetMsgHandled(FALSE);
    if (idEvent == TIMER_QUIT) {
        SNativeWnd::KillTimer(idEvent);
        PostQuitMessage(-3);
    }
}
```

## 二、DUI 控件定时器

`SWindow::SetTimer(char id, UINT uElapse)`（`SOUI/src/core/SWnd.cpp:979`）把控件句柄与 `char` ID 打包成 `STimerID`：

```cpp
if (!GetContainer()) return FALSE;
STimerID timerID(m_swnd, id);
return (BOOL)::SetTimer(GetContainer()->GetHostHwnd(), DWORD(timerID), uElapse, NULL);
```

宿主收到 `WM_TIMER` 后（`SOUI/src/core/SHostWnd.cpp:1170`）：

```cpp
STimerID sTimerID((DWORD)idEvent);
if (sTimerID.bSwndTimer) {
    SWindow *pSwnd = SWindowMgr::GetWindow((SWND)sTimerID.swnd);
    if (pSwnd) pSwnd->SSendMessage(WM_TIMER, sTimerID.uTimerID, 0);
    else ::KillTimer(m_hWnd, idEvent);   // 控件已销毁，自动清掉
}
```

要点：

- 回调签名是 `void OnTimer(char cTimerID)`，在控件的 `SOUI_MSG_MAP_BEGIN()` 里用 `MSG_WM_TIMER_EX(OnTimer)`；写成 `UINT_PTR` 会拿到错误 ID。
- **必须在控件已挂到容器之后调用**：`GetContainer()` 为空时直接返回 `FALSE`。放到 `OnCreate` / `OnInit` 之后，不要放构造函数。
- ID 是 `char`，取值空间小；用 enum 或常量，不要和同一控件里的其他定时器撞号。不同控件之间由 `m_swnd` 区分，不冲突。
- 控件被销毁后宿主会自动 `KillTimer`，但仍建议在 `OnDestroy` 主动停止，避免销毁过程中回调访问已失效成员。
- 控件定时器把消息投递到控件树，**不要**在 `SHostWnd` 的 `MSG_WM_TIMER` 里试图处理它——那是宿主定时器路径。

范例（`demos/demo/clock/sclock.cpp`）：

```cpp
int SClock::OnCreate(void *)
{
    SetTimer(TIMER_REFRESH, 200);   // char id + 毫秒
    return 0;
}

void SClock::OnTimer(char cTimerID)
{
    Invalidate();
}

// SOUI_MSG_MAP_BEGIN() 里：MSG_WM_TIMER_EX(OnTimer)
```

## 三、辅助层：ITimer / STimerGenerator（不是前两套的替代品）

`SouiFactory::CreateTimer(IEvtSlot *pSlot)` 创建 `STimer`，`StartTimer(nElapse, bRepeat, uData)` 最终走 `STimerGenerator::SetTimer`，内部是进程级 `::SetTimer(NULL, 0, nElapse, _TimerProc)`（`SOUI/src/helper/STimerGenerator.cpp`）：

- 单次定时器触发后自动 `ClearTimer`；重复定时器保持到 `KillTimer()` 或应用退出。
- 回调通过 `IEvtSlot::Run(EventTimer)`，`EventTimer.uID` 是生成的 ID、`uData` 是 `StartTimer` 传的用户数据。
- 典型用户是 `SRichEdit`（`Subscriber(&SRichEdit::OnTimeout, this)`）和 Lua 脚本绑定；框架内改用事件槽是为了无窗口对象也能收定时事件。
- 事件槽对象的生存期由调用方负责；用 `SAutoRefPtr<ITimer>` 持有 timer，并在对象销毁前 `KillTimer()`，否则裸 slot 悬空。
- 这一层不经过控件树，也不做 DPI/布局处理，**不要用它在 DUI 控件里做周期刷新**。

## 生命周期与线程规则

- 所有三套机制的回调都在 UI 线程/宿主消息循环里执行；耗时 I/O 必须投递到 `ITaskLoop`，回投 UI 线程后再更新控件，见 `async-tasks.md`。
- 定时器回调里若捕获控件裸指针，窗口销毁后指针失效：宿主路径在 `OnDestroy` 里 `KillTimer`；控件路径在 `OnDestroy` 里 `KillTimer(char)` 并清引用。
- 一次性定时器在回调开头先停；周期定时器在页面隐藏时可停、显示时再启，避免无谓重绘。
- 定时器 ID 用常量/enum 并写注释，避免多处魔法数字难排查。

## 故障定位

| 症状 | 原因 |
|---|---|
| `SetTimer` 返回 0 / `FALSE`，回调不进 | 宿主 `IsWindow()` 为 FALSE，或控件 `GetContainer()` 为空（调用太早） |
| 编译过但回调收不到 ID | 消息映射用了 `MSG_WM_TIMER_EX` 却写 `UINT_PTR` 参数，或用了 `MSG_WM_TIMER` 却写 `char` 参数 |
| 定时器触发后控件状态错乱 | 窗口销毁后未停定时器，回调访问失效指针 |
| 多个定时器互相覆盖 | 同一宿主用了相同 ID；DUI 控件用了相同 `char` ID |
| 动画卡顿/不匀 | 用 `WM_TIMER` 做帧调度；改用 `IValueAnimator` 时间线，见 `soui-animation` Skill |

## 生成检查清单

- [ ] 宿主定时器在窗口句柄有效后启动，使用 `MSG_WM_TIMER` + `void(UINT_PTR)`。
- [ ] DUI 控件定时器在控件入树后启动，使用 `MSG_WM_TIMER_EX` + `void(char)`。
- [ ] 两套定时器都在销毁路径成对停止；一次性定时器在回调内先停。
- [ ] 回调里没有耗时 I/O 或跨线程控件操作；ID 用常量且无冲突。
- [ ] 没有把 `ITimer` 事件槽机制误用作控件刷新。
