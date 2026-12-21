# SOUI SUiDef 锁改造后续提交 Code Review

- **Review 日期**：2026-12-18
- **Review 范围**：在前一轮 SUiDef 锁拆分 / 私有 UiDef TLS 改造与多 UI 线程 `SHostWnd` 集成测试之后，用户新提交的一批改动。
- **Review 方式**：只读审查（未修改源码、未重启此前挂起的后台测试进程）。

## 0. 审查对象

主仓库提交：

| 提交 | 日期 | 说明 |
| --- | --- | --- |
| `3c346adc3` | 2026-12-17 | fix review findings: private UiDef fast paths and swinx platform edge cases |
| `c8972d487` | 2026-12-17 | 修复字符串跨线程 COW 共享导致的引用计数竞争 |
| `79d629e37` | 2026-12-18 | 修复私有 UiDef 皮肤池加载期跨线程可见并完善锁域说明 |
| `7fd96d770` | 2026-12-18 | fix build |

`swinx` 子模块提交：

| 提交 | 日期 | 说明 |
| --- | --- | --- |
| `bf3f6383` | 2026-12-17 | fix dead lock for destroywindow |
| `6a484f03` | 2026-12-17 | fix posted mouse pt tracking and platform resize/workarea edge cases |

涉及文件：`SOUI/src/res.mgr/SUiDef.cpp/.h`、`SFontPool`、`SSkinPool`、`utilities` 字符串 COW（`sstringa.cpp` / `sstringw.cpp` / `sstringdata.h` / `sstringdata.cpp`）、`demos/fun_test` 测试，以及 `swinx` 的 `src/wnd.cpp`、`src/uimsg.cpp/.h`、`src/platform/{x11,wayland,cocoa,ios}`、`posix/sysapi.cpp`。

## 1. 结论摘要

| 级别 | 问题 | 位置 | 状态 |
| --- | --- | --- | --- |
| **P0** | 当前 HEAD 在 Linux 构建失败：`GetExitCodeThread` 无声明/实现 | `demos/fun_test/test_uidef_lock.cpp:337` | 阻断 |
| **P1** | Wayland 滚轮 `MSG::pt` 由客户端坐标误当屏幕坐标 | `swinx/src/uimsg.cpp:204-208` | 回归风险 |
| **P1** | iOS/Cocoa 新增 queue mutex → window lock 反序，存在 ABBA 死锁 | `swinx/src/platform/ios/SConnection.mm:622-653`、`cocoa/SConnection.mm:829-851` | 死锁风险 |
| **P2** | 多 UI 线程测试“20 窗口共存”屏障无效（手动重置事件第一个线程即返回） | `demos/fun_test/test_integration_uidef_multithread.cpp:274-275` | 测试缺口 |
| **P2** | 字符串 COW 跨线程修复不完整，`Release/AddRef` 仍非原子 | `utilities/src/string/sstringdata.cpp:60-71` | 并发缺口 |
| **P3** | `SFontPool::_GetFont` 是不持锁的 dead helper，建议删除或补锁 | `SFontPool` | 维护建议 |

锁改造主线本身（SUiDef 锁拆分、私有 UiDef 栈、皮肤池加载期可见性、WM_DESTROY 解锁、GetWorkArea/resize 边界修复）经核对基本自洽。

> **验证说明**：由于当前 HEAD 构建失败（见 §2），无法把它作为有效版本跑门禁；此前记录的 `696/697` 结果是旧二进制的结果，不能证明这一版通过。

---

## 2. P0：当前 HEAD 在 Linux 构建失败

### 位置

`demos/fun_test/test_uidef_lock.cpp:336-338`

```cpp
ASSERT_EQ(WaitForSingleObject(th, 5000), WAIT_OBJECT_0);
DWORD exitCode = 1;
GetExitCodeThread(th, &exitCode);
EXPECT_EQ(exitCode, (DWORD)0);
```

### 问题

`GetExitCodeThread` 在 swinx 中**没有声明也没有实现**（全仓 grep 无结果）。本地 Linux 编译 `fun_test` 报：

```
error: 'GetExitCodeThread' was not declared in this scope
```

该调用由 `79d629e37` 引入；`7fd96d770`（fix build）只修了 `_snprintf`，漏了这里。当前 HEAD 因此无法构建 fun_test，所有门禁结论都不适用于这一版。

### 建议修复

删掉 `exitCode` 检查：

```cpp
ASSERT_EQ(WaitForSingleObject(th, 5000), WAIT_OBJECT_0);
EXPECT_TRUE(ctx.ok);
```

`WaitForSingleObject(th, 5000)` 已确保 worker 结束，`ctx.ok` 已传递其成功状态，两者足够。若确实要保留该断言，则需在 swinx 实现该 API 并刷新 API 门禁文件（本次刷新门禁被沙箱策略拦截，未运行；本次改动仅在函数体内，未改声明或 API 签名）。

---

## 3. P1：Wayland 滚轮坐标原点回归

### 位置

`swinx/src/uimsg.cpp:204-208`

```cpp
else if (message == WM_MOUSEWHEEL || message == WM_MOUSEHWHEEL)
{
    pt.x = GET_X_LPARAM(lp);
    pt.y = GET_Y_LPARAM(lp);
}
```

### 问题

本次重构把原 `postMsg` 中对滚轮坐标的 `ClientToScreen` 转换统一删除，改为一律把滚轮 `lParam` 当屏幕坐标。但各后端 producer 的坐标空间并不一致：

- **Wayland** 的滚轮事件发的是 **surface-local 坐标**：`swinx/src/platform/wayland/framebuffer.cpp:1352/1354` 使用 `seat->fx / seat->fy`，`SConnection.cpp:4341-4347` 原样 `MAKELPARAM`，未转换为屏幕坐标。
- **X11 / Cocoa** 的 producer 发的是屏幕坐标，与当前统一处理一致。

因此在 Wayland 上，对 `rc` 原点非 0 的窗口（popup、CSD 内容窗等），滚轮 `MSG::pt` 会少加窗口原点，导致命中/滚动错位。

### 建议

不要对滚轮坐标一刀切：

- 方案 A：让 Wayland producer 发滚轮事件时就把 `seat->fx/fy` 转成屏幕坐标（与 X11/Cocoa 对齐），再统一按屏幕坐标处理；
- 方案 B：按 backend 分别处理 `FillPostedMsgPt`，Wayland 分支对滚轮消息补 `ClientToScreen`。

### 验证

在 Wayland 会话下，对原点非 0 的 popup 窗口发送滚轮事件，检查 `MSG::pt` 是否与 `GetCursorPos()` 一致。

---

## 4. P1：iOS/Cocoa 新增 queue mutex → window lock 反序（ABBA）

### 位置与代码

`swinx/src/platform/ios/SConnection.mm:622-653`：

```cpp
void SConnection::postMsg(HWND hWnd, UINT message, WPARAM wp, LPARAM lp) {
    std::unique_lock<CountMutex> lock(m_mutex);
    Msg *pMsg = new Msg;
    ...
    FillPostedMsgPt(pMsg, hWnd);   // 持 m_mutex 时锁窗口/父链
    m_msgQueue.push_back(pMsg);
    ...
}
void SConnection::postMsg2(...) {
    std::unique_lock<CountMutex> lock(m_mutex);
    ...
    pMsg->pt = ComputePostedMsgPt(message, hWnd, lp);  // 同样在锁内
    ...
}
```

`swinx/src/platform/cocoa/SConnection.mm:829-851`：

```cpp
void SConnection::postMsg2(...) {
  std::unique_lock<CountMutex> lock(m_mutex);
   ...
    pMsg->pt = ComputePostedMsgPt(message, hWnd, lp);  // 锁内锁窗口
   ...
}
```

### 问题

反向锁序已经存在：`swinx/src/wnd.cpp:1864` 的 `PostMessageA` 先拿 `WndObj`（窗口锁），再调 `conn->postMsg()` 拿 `m_mutex`；跨线程 `SendMessageA` 同理。于是：

- 路径 A：窗口锁 → `m_mutex`（`PostMessageA`）
- 路径 B：`m_mutex` → 窗口锁（`postMsg` / `postMsg2` 内计算坐标）

两个线程并发时形成 ABBA 死锁。`FillPostedMsgPt` / `ComputePostedMsgPt` 内部经 `WndMgr::fromHwnd` 锁窗口及其父链。X11/Wayland 是先算好 `pt` 再调用 `postMsg(Msg*)`，没有这条新增边。

### 建议

把 `FillPostedMsgPt` / `ComputePostedMsgPt` 移到获取 `m_mutex` **之前**。iOS 的 `postMsg` / `postMsg2`、Cocoa 的 `postMsg2` 是本次新增风险；Cocoa 的 `postMsg` 原本已有该隐患，建议一并修正。

---

## 5. P2：多 UI 线程测试的“20 窗口共存”屏障无效

### 位置

`demos/fun_test/test_integration_uidef_multithread.cpp:274-275`：

```cpp
InterlockedIncrement(ctx->pCreated);
SetEvent(ctx->hAllCreated);
```

### 问题

`hAllCreated` 是手动重置事件，每个 worker 都调用 `SetEvent`，主线程 `:370-376` 的一次 `WaitForSingleObject` 在**第一个**线程到达时就返回。`created` 计数器只用于失败日志。

因此“10 线程 / 20 窗口同时存活”这个核心前提并未真正被测试保证——旧实现下第一个线程持锁时其余线程根本到不了这里，但测试也可能“通过”。

### 建议修复

```cpp
if (InterlockedIncrement(ctx->pCreated) == kUiThreads)
    SetEvent(ctx->hAllCreated);
```

---

## 6. P2：字符串 COW 跨线程修复不完整

### 位置

`utilities/src/string/sstringdata.cpp:60-71`：

```cpp
void TStringData::Release() {
    SASSERT(nRefs != 0);
    if (--nRefs <= 0)
        soui_mem_wrapper::SouiFree(this);
}
void TStringData::AddRef() {
    SASSERT(nRefs > 0);
    nRefs++;
}
```

### 问题

`c8972d487` 只在 copy/assign/`Copy` 的**源缓冲区**侧判断 `tid`，但 `TStringData::Release/AddRef` 仍是非原子操作，且 `_ReleaseData` 也不检查 `tid`。

对“全局只读字符串复制到线程局部”这一场景有效；但如果 `SStringW/A` 对象本身跨线程销毁或赋值，仍会触碰另一个线程创建的 refcount。

### 建议

把 refcount 改成原子操作，或明确禁止 `SString` 对象跨线程迁移（文档化 + 断言）。

---

## 7. P3：低风险项

- `SFontPool::_GetFont` 仍是不持 `m_csFont` 的 dead helper，建议删除或补锁，避免后续调用者重新引入竞争。
- `GetSkin` 的全局 UiDef 快照、加载中皮肤池 TLS、`WM_DESTROY` 解锁、`GetWorkArea` / resize 边界修复均已核对，逻辑正确。

---

## 8. 已确认正确的改动

- **私有 UiDef fast paths / 锁域说明**：私有命中路径无需获取全局锁，全局回退才惰性加锁，逻辑自洽。
- **皮肤池加载期跨线程可见性**：加载中的私有皮肤池放入 TLS，避免半构建池被其他线程读取。
- **`WM_DESTROY` 解锁**：跨窗口遍历前释放当前窗口锁，消除 ABBA 死锁，且子节点销毁与 `WM_NCDESTROY` 仍保留原锁语义。
- **异步投递消息坐标跟踪**：引入 `FillPostedMsgPt` / `ComputePostedMsgPt` 统一处理投递消息坐标，方向正确；但 iOS/Cocoa 存在 §4 锁序问题、Wayland 存在 §3 坐标原点问题。

---

## 9. 建议处理顺序

1. **先修 P0**：删除 `GetExitCodeThread` 检查（或补 swinx API），恢复构建。
2. **修两处 P1**：Wayland 滚轮坐标原点；iOS/Cocoa 把坐标计算移出 mutex。
3. **补 P2 测试屏障**：让“20 窗口共存”前提真正成立，然后重跑多 UI 线程用例。
4. **评估 P2 COW**：决定是否原子化 refcount 或明确跨线程约束。
5. 完成后重新跑 `ctest -L '^soui-headless$'` 与 BOM / 编码检查，再作为有效版本合入。
