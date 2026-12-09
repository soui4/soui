# 异步任务范式

主参考：`/Users/jianxionghuang/work/xmusic` 的 `src/MainDlg.cpp`、`src/BatchConvertDlg.cpp`。数据中心化方案参考 `demos/wallpaper`。

## 先选方案，不要一律上 NotifyCenter

| 场景 | 选哪个 | 典型例子 |
|---|---|---|
| **常规后台任务**（默认）：扫描目录、解码、转码、单个下载、元数据提取 | 单个 `ITaskLoop` + `STaskHelper::post` 往返消息循环 | xmusic：专辑图提取、文件夹扫描、歌词下载、MP3 转换 |
| 多任务并发，需要统一去重/优先级/取消/统计/缓存，多个界面或模块都要观察同一份任务状态 | 自建 TaskCenter + 自定义 `SRunnable` + `SNotifyCenter::FireEventAsync` | wallpaper：壁纸图库任务实验室 |
| UI 动画、延时提示、周期刷新 | `SetTimer` 或 SOUI 动画，不开线程 | 见 `animation.md` |

**默认走第一种**。它只需一个 worker 对象、两个函数（后台函数 + UI 回传函数），不需要自定义事件类、不需要注册通知中心、不需要自己管事件 ID。只有确实需要"数据中心化"时才引入 NotifyCenter。

---

## 一、xmusic 常规范式（默认）

### 1. 持有 worker 与取消标志

```cpp
// 窗口头文件
SAutoRefPtr<ITaskLoop> m_pTaskLoop;
std::atomic_bool m_bEnded;      // 取消/退出标志，worker 与 UI 都会读
```

```cpp
// OnCreate —— static 保证组件管理器比 worker 活得久
static SComMgr2 comMgr;
comMgr.CreateTaskLoop((IObjRef **)&m_pTaskLoop);
if (m_pTaskLoop)
    m_pTaskLoop->start("background worker", Low);   // 线程优先级 High / Normal / Low
```

`SComMgr2` 析构会卸载组件 DLL，所以它必须比 `ITaskLoop` 后析构；用函数内 `static` 或类成员声明在 worker 之前都可以。

### 2. 投递任务，再从 worker 回到 UI 线程

```cpp
// UI 线程：先把 SString 转成 std 字符串（见"跨线程字符串"一节）
std::string utf8Path = S_CT2A(item.filePath, CP_UTF8).c_str();
STaskHelper::post(m_pTaskLoop, this, &CMyDlg::DoWorkInBackground,
                  utf8Path, false);                  // 末尾 false = 不等待

// 后台线程
void CMyDlg::DoWorkInBackground(const std::string &utf8Path)
{
    if (m_bEnded)
        return;
    bool ok = DoHeavyWork(utf8Path.c_str());
    // 回到 UI 线程更新控件
    STaskHelper::post(GetMsgLoop(), this, &CMyDlg::OnWorkFinished, utf8Path, ok);
}

// UI 线程
void CMyDlg::OnWorkFinished(const std::string &utf8Path, bool ok)
{
    if (!m_hWnd || m_bEnded)
        return;
    SStringT path = S_CA2T(utf8Path.c_str(), CP_UTF8);
    // 这里才能碰控件
}
```

关键点：

- `STaskHelper::post(ITaskLoop*, pObj, &Class::Method, args..., false)` 把成员函数和参数复制进 `SFunctorN`，由 worker 线程执行。最后一个 `false` 是 `waitUntilDone`，在 UI 线程必须传 `false`，否则界面卡死。
- `STaskHelper::post(GetMsgLoop(), pObj, &Class::Method, args...)` 把结果投回 UI 消息循环，处理函数运行在 UI 线程。这是最常用、也最不容易错的回传方式。
- 参数按**值**复制到任务对象里，所以 `std::string` / `std::tstring` / POD / `std::shared_ptr` 都适合；最多支持 9 个参数。项目启用 `ENABLE_STDFUNCTOR` 时还支持 lambda 形式。
- 后台函数里只读自己的参数与原子标志，不要写 UI 成员；结果全部通过回传函数带到 UI 线程。

### 3. 进度回调

第三方库（编码器、下载器）常在 worker 线程调进度回调。回调里只做两件事：检查取消标志、把进度投回 UI：

```cpp
static bool OnProgress(float progress, void *userData)
{
    CMyDlg *pDlg = static_cast<CMyDlg *>(userData);
    if (!pDlg || pDlg->m_bEnded)
        return false;                      // 返回 false 中止底层任务
    STaskHelper::post(pDlg->GetMsgLoop(), pDlg, &CMyDlg::UpdateProgress, progress);
    return true;
}
```

xmusic 把窗口指针和项 ID 打包成 `std::pair<窗口*, int>` 作为 `userData`，在回调里取回来。回传函数的签名用 POD（id、float、int）即可。

### 4. 批量结果

扫描目录这类会产生大量结果的场景，不要一条一条投回 UI。xmusic 每收集 100 项投一次：

```cpp
std::shared_ptr<SArray<MusicItem> > batch = std::make_shared<SArray<MusicItem> >();
// worker 线程填充 batch ...
if (batch->GetCount() >= 100)
{
    std::shared_ptr<SArray<MusicItem> > copy = batch;
    batch = std::make_shared<SArray<MusicItem> >();
    STaskHelper::post(GetMsgLoop(), this, &CMyDlg::AddItems, copy);
}
// 循环结束后投递剩余部分
```

投递后 worker 不再修改那批数据（所有权移交），这样 UI 线程消费时没有并发写。如果批次里含 `SString` 成员，必须遵守这个"交出后不再碰"的约束；更稳妥的做法是把字符串字段先转成 `std::string` 再投递。

### 5. 取消与退出

```cpp
// UI 线程退出
m_bEnded = true;                 // 先置标志，worker 和进度回调会检查
ShowWindow(SW_HIDE);             // xmusic 的做法：避免 stop() 阻塞时界面卡住
if (m_pTaskLoop)
{
    m_pTaskLoop->stop();
    m_pTaskLoop = NULL;
}
```

- 回传函数在入口检查 `m_hWnd` 和取消标志——任务可能在窗口销毁过程中才回传。
- `stop()` 会等待正在运行的任务结束；不要在 UI 线程做可能长时间阻塞的操作而不先隐藏窗口。
- 如果只需要停止某类任务而不是整个 worker，用原子标志让 worker 自行退出，不要频繁 `stop()` / 重建 loop。

---

## 二、跨线程字符串：必须用 std::string / std::tstring

这是硬性规则，不要因为 xmusic 某些地方用了 `SStringT` 就照抄。

**原因**：`SStringA/W/T` 共享 `TStringData`，其引用计数 `nRefs` 是普通 `int`，`AddRef()` / `Release()` 直接 `nRefs++` / `nRefs--`，没有原子操作和锁；写时复制的 `Lock()` / `Unlock()` 也不是跨线程同步原语。多个线程同时复制、赋值或释放同一个 `SString` 会竞态。

**规则**：

| 位置 | 可以 | 不可以 |
|---|---|---|
| 单一线程内部（UI 线程算一个线程，worker 算另一个） | 随意用 `SStringA/W/T` | — |
| 跨线程边界（投递参数、回传结果、事件字段、回调 userData） | `std::string`（UTF-8）、`std::tstring`（TCHAR）、POD、`std::shared_ptr` | `SStringA/W/T` 的值、引用、`c_str()` 指针、含它们的结构体 |

投递前在 UI 线程转换：

```cpp
std::tstring path = someSStringT.c_str();                 // SStringT -> std::tstring
std::string  utf8 = S_CT2A(someSStringT, CP_UTF8).c_str(); // SStringT -> UTF-8 std::string
STaskHelper::post(m_pTaskLoop, this, &CMyDlg::DoWork, utf8, false);
```

回到 UI 线程再转回去：

```cpp
void CMyDlg::OnWorkFinished(const std::string &utf8Path)
{
    SStringT path = S_CA2T(utf8Path.c_str(), CP_UTF8);      // 或 SStringA(utf8Path.c_str())
    // 此处才能 SetWindowText / 拼 XML 属性
}
```

其他要点：

- `S_CT2A` 等宏返回临时 `SStringA`，`std::string u8 = S_CT2A(...).c_str();` 是安全的——构造 `std::string` 时立即复制内容；但**不要把 `.c_str()` 指针保存下来跨线程用**。
- `std::string` 里的 UTF-8 与 `SStringA` 的字节串含义一致；`std::tstring` 与 `SStringT` 的字符类型一致，转换只在边界发生。
- `IBitmapS` 这类 SOUI 接口指针用 `SAutoRefPtr` 持有后随 `STaskHelper::post` 回传是可以的（引用计数接口有自己的 AddRef/Release 规则），它不属于 `SString` 字符串问题。

---

## 三、需要数据中心化时：TaskCenter + NotifyCenter

当任务数量多、生命周期长、多个界面或模块都要观察同一份任务状态（队列深度、进度、缓存命中、失败重试）时，才用 wallpaper 的方案。模板见 `assets/templates/async_task_center.h` / `.cpp`。

三层结构：

| 层 | 职责 |
|---|---|
| 应用层 `CTaskCenter` | worker 池、投递、去重、取消、缓存、统计；`SCriticalSection` 保护共享状态 |
| `SRunnable` 子类 | worker 线程执行 HTTP/解码；所有状态值拷贝；`clone()` 必须完整复制 |
| `DEF_EVT_EXT` + `SNotifyCenter::FireEventAsync` | 结果异步投回 UI 线程 |

必须同时做到：

- exe 里用 `DEF_EVT_EXT`，不是 `DEF_EVT`（后者带 `SOUI_EXP`，在 exe 中展开成 dllimport）。
- 应用入口 `EnableNotifyCenter(TRUE)` 并对每个事件 `addEvent(EVENTID(...))`，否则事件静默丢失。
- worker 里 `new EventXxx` → 填字段 → `FireEventAsync(evt)` → `evt->Release()`（内部已 AddRef）。
- 事件字段里的字符串同样遵守上一节规则：用 `std::string`，不要塞 `SStringA/W/T`。
- `postTask(&task, FALSE, priority)` 的 `FALSE` 是异步投递；`TRUE` 会等任务跑完。优先级 `High=1`、`Normal=0`、`Low=-1`。
- `cancelTask(id)` 只删排队任务，已开始的继续跑完；UI 状态要区分排队/运行/取消，结果到达时按当前状态判断是否还有效。
- 先登记 pending 再 `postTask`，防止任务在返回前就被取走。
- `SComMgr` 必须比 `ITaskLoop` 后析构，否则 `FreeLibrary` 后虚表悬空。
- 进度回调要节流（wallpaper 用 120ms / 5%），统计用 UI 定时器轮询 `snapshot()`，不要每条进度都发事件。

---

## 四、常见错误

- 用 `STaskHelper::post(m_pTaskLoop, ..., true)` 在 UI 线程等待任务完成 —— 界面卡死。
- 在 worker 函数里 `FindChildByName` / `SetWindowText` / `SetAdapter` —— 跨线程操作控件。
- 把 `SStringT` / `SStringA` 直接作为 `post` 参数或事件字段跨线程传 —— 引用计数竞态；改用 `std::string` / `std::tstring`。
- 保存 `SString.c_str()` 指针跨线程使用 —— 源对象可能已释放或写入时复制导致指针失效。
- 取消时只调 `stop()` 不置原子标志 —— 正在运行的任务仍会回传并改 UI。
- 回传函数不检查 `m_hWnd` / 取消标志 —— 窗口销毁过程中收到结果。
- 从 worker 直接调 `FireEventSync` —— 它断言当前是主线程。
- 数据中心化场景忘记 `EnableNotifyCenter` 或 `addEvent` —— 事件静默丢失。
- 不知道 `SComMgr2` 的生命周期要求，让它在 worker 之前析构。

## C++ 标准说明

本页的 `std::atomic_bool`、`std::shared_ptr`、lambda 形式都是应用自己的选择，不是 SOUI 要求。项目用 C++03 时可以换成 `volatile`/锁口径和函数对象；`STaskHelper::post` 的成员函数重载不依赖 C++11，最多 9 个参数。SOUI 侧的 `ITaskLoop` / `IMessageLoop` / `SAutoRefPtr` / `STaskHelper` 不随标准变化。
