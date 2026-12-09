# swinx 平台适配参考

swinx 是非 Windows 平台上的 **Win32 兼容层**，向 SOUI 4 与 WKE 提供 USER32 / GDI32 / KERNEL32 / OLE32 / OLEAUT32 / SHELL32 等等价符号。Windows 上直接用系统 Win32 API，不编译本模块。涉及 swinx 内部设计以 `swinx/AGENTS.md` 为准；本文是高频条目的速查，不替代全文。

## 分层与登记点

| 层 | 位置 | 职责 |
|---|---|---|
| 声明面 | `include/*.h`（57 个头，`windows.h` 是聚合入口） | 镜像 Win32 SDK 的类型、原型、宏，不放实现 |
| 语义核 | `src/*.cpp`（35 个顶层文件）+ `src/cmnctl32/` | 与平台无关的 Win32 语义 |
| OS 维度 | `src/platform/{posix,linux,cocoa,ios,mobile,freertos,wasm}` | 线程、进程、窗口系统、剪贴板、输入法、无障碍桥 |
| 中立层 | `src/platform/common` | 所有平台共用的 Win32 表面，由所有平台一起编 |
| 绘图维度 | `src/gdi/{cairo,apple}`（+ `src/gdi/freertos/`） | DC、位图、文本、路径、图像编解码 |
| 依赖 | `thirdparty/` | vendor 化、内置构建的第三方栈，不在其中做功能开发 |

OS 维度与绘图维度是**两个正交维度**（窗口系统/进程模型 × 绘图后端），不要混为一谈。

- `common/` 由所有平台一起编（`file(GLOB .../platform/common/*.cpp)`），对 `SConnection` 的契约必须由每个平台的 `SConnection.h` 满足。消息泵只用 9 个方法：`getMsg` / `peekMsg` / `waitMsg` / `waitMutliObjectAndMsg`（注意历史拼写）/ `GetQueueStatus` / `GetKeyboardState` / `GetKeyState` / `GetAsyncKeyState` / `MapVirtualKey`；`sysapi.cpp` 另需 `GetScreen` / `GetScreenWidth` / `GetScreenHeight` / `GetDoubleClickTime`。
- 三个自由函数契约在 `src/SwinxUtils.h`：`swinx_perf_ticks_100ns()`、`swinx_system_metric_scale(int)`、`swinx_ansi_codepage()`。**不能**放进 `extern "C"` 块定义，且必须落在每个 target 都会编译的文件里。
- 按平台选目录靠 `file(GLOB)`，见 `linux.cmake` / `macos.cmake` / `ios.cmake` / `mobile.cmake` / `freeRTOS.cmake` / `wasm.cmake`。**新增源文件必须落在 GLOB 覆盖的目录**，否则不参与编译。例外：`soui-freertos/swinx_test/CMakeLists.txt` 是显式文件清单，往 `common/` 加文件要手工补一行。
- `src/` 下的头是实现细节、不随 `include/` 安装出去；公共头只提供 Win32 兼容面。

## 新增一个 API 的完整链路

缺一即视为未完成：

1. `include/` 对应头声明，与 Win32 SDK 同名同参同返回值。
2. 定义放正确的层：平台无关 → `src/`；OS 相关 → `src/platform/<平台>/`；绘制相关 → `src/gdi/` 的**两个后端**。
3. `python3 doc/tools/api_scan.py` 刷新 `doc/tools/api_scan.json`。
4. 与 Win32 有任何语义取舍，在 `doc/tools/gen_doc.py` 的 `OVERRIDES` 里补人工分级与备注。
5. `python3 doc/tools/gen_doc.py` 重生成 `doc/swinx-API实现清单.md`。
6. `python3 doc/tools/api_scan.py --check` 返回 0（CI `.github/workflows/swinx-api-gate.yml` 跑的就是这条）。
7. 行为可测的补 `demos/fun_test` 用例（下沉/合并 API 时 `soui-freertos/swinx_test` 也要补）。

门禁是**两级**的：`api_scan.json` 是同步表，`api_baseline.json` 是能力下限。两个 JSON 受版本管理，不要手改；只有确认是**有意**收敛能力才用 `--bless`，且必须在 PR 说明原因。

## 四种平台差异收敛形态

按优先级选一种，不要新造第五种，也不要退回散落的 `#ifdef __APPLE__`：

1. **实现下沉**：平台相关实现放 `src/platform/<平台>/`；完全与平台无关却写在平台目录的语义放 `src/platform/common/`，不要每个平台抄一份。
2. **同一符号、分目录实现、链接期解析**：契约集中在 `src/SwinxUtils.h`，各平台给同名同签名实现，调用方零 `#ifdef`。暂不实现的平台保留占位定义。跨 TU 返回类型用 `int` 而非 `BOOL`（Apple Objective-C++ 单元里 `BOOL` 是 `bool`/`signed char`，别处是 `int`）。
3. **把平台能力差异抽象成句柄族**：如 `src/hkl.h` 的 `HKL = 布局索引 + SWINX_HKL_BASE`，避开 Win32 魔法值。
4. **能力门控 + 延迟创建**（OpenGL 专用）：运行期解析、缺库如实失败、上下文延迟到首次 `wglMakeCurrent` 创建。

## 语义口径三条硬约定

- **A/W 与编码**：`char*` 一律按 **UTF-8** 处理，不走 ANSI/GBK 双轨；`wchar_t` 宽度由 `-DWCHAR_SIZE=__SIZEOF_WCHAR_T__` 注入。**代码里不要假设 `sizeof(wchar_t)`**，也不要把 `WCHAR` 当 `uint16_t`。
- **错误码**：`SetLastError` / `GetLastError` 是线程 `errno` 代理，与 Win32 错误码表**不等价**。依赖具体 `ERROR_*` 数值要写注释或改判成功/失败。
- **显式拒绝优于静默降级**：能力不存在就返回失败并 `SetLastError(ERROR_CALL_NOT_IMPLEMENTED)`，或按 Win32 语义给固定失败值；吞掉请求、假装成功、返回伪造值都比失败更糟。与 Win32 的偏差就地写清"为什么这样取舍"和"哪个调用方依赖它"。

## 句柄与生存期

- 内核对象句柄统一包成 `_Handle`（`src/handle.h`），引用计数回收；同步对象走 `_SynHandle`；GDI 对象存活计数是 `GetGuiResources(GR_GDIOBJECTS)` 的唯一数据源，**新增对象族必须同时接上计数**。被 DC / 图标引用的位图用 `RefGdiObj` 而非裸持有。
- **析构顺序契约**：`SConnMgr::~SConnMgr` 必须是「连接 → `CloseHandle(m_hHeap)` → `SwinXFontFallbackShutdown()` → `cairo_debug_reset_static_data()` → `FcFini()`」。
- **leak-on-purpose 是规约**：会被静态析构路径访问、且跨 DSO 存在弱定义的单例，堆上分配且永不析构。新增这类单例必须写明"为什么不能析构"。
- **守卫式析构会自锁**：用自身容器判定能否释放时，先把容器整体 `swap` 到局部变量再逐项释放。
- 进程级状态放函数局部 `static`，不放命名空间全局对象（FreeRTOS 端不跑 `__libc_init_array`，带构造函数的全局对象不会初始化）。

## 后端对称性

`src/gdi/{cairo,apple}` 与 `src/platform/*` 是同名符号、链接期解析，`api_scan.py` 不检查对称性。新增 GDI / 平台 API 时**两个后端都要给定义**（没有能力就给显式拒绝的桩），只在一个后端定义 = 另一个平台链接错误。已知不对称项：`AddFontMemResourceEx` / `RemoveFontMemResourceEx` 仅有 apple 后端。

- `SetTimer` 带 `TIMERPROC` 时回调由 `PeekMessage`/`GetMessage` 内部调用，`WM_TIMER` 不进入可派发流。六种后端分两类形态：自驱入队（linux/cocoa/ios/wasm/freertos）在 `peekMsg` 扫描里识别并放锁调 `proc`；转发宿主桥（mobile）由 `g_platformAPI.window.setTimer` 记下 `proc`。队列规则与分支只能写一处。
- `GetMessage` 与 `PeekMessage` 的差别是"等"，别压平：能睡的后端 `getMsg` 拿不到就进 `waitMsg`；不能睡的（wasm，阻塞会冻住页面）才 `return peekMsg(...)`。
- freertos 已知缺口：`PostThreadMessageA` 是空桩 + `PostMessageA(NULL,...)` 进不了队列，模态对话框会卡死；不要靠给 `GetMessage` 加超时绕过。
- `PlaySound` 只支持 `SND_FILENAME`、一律异步。通道三种：posix 播放线程、mobile 转发宿主、wasm 读 wav 交页面 WebAudio（`#if !defined(__EMSCRIPTEN__)` 守卫要留，去掉会静默退回"不出声"）、freertos 不编译。

## 测试与提交

- 用例落在 `demos/fun_test/`，按文件名分层注册；下沉/合并 API 时 `demos/fun_test` 与 `soui-freertos/swinx_test` 两边都补。
- 平台专属断言用 `#ifndef _WIN32` 包住；注意 gtest 扫源码文本导致的假通过（见 `cpp03-compat.md`）。
- 新增空实现/语义桩不补用例，但必须在清单登记。
- **swinx 是 Git 子模块**：改动在子模块内提交，主仓库只更新指针并说明原因与兼容性。
- 提交前自检顺序：`api_scan.py --check` → `gen_doc.py` 重生成且 diff 只含预期条目 → 构建 `fun_test` 跑 `-L '^soui-headless$'` → 涉及内存/GDI 生命周期按 `swinx/AGENTS.md` §7 跑一轮 valgrind（必须加 `--child-silent-after-fork=yes`）。
