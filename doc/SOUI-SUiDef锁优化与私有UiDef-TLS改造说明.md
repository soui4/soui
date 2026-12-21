# SOUI SUiDef 锁优化与私有 UiDef TLS 化改造说明

- **日期**：2026-12-17（2026-12-18 补充第二次 Review 收尾）
- **分支**：`lock_opt`
- **相关提交**：`c81d3352c`（opt global uidef lock，拆锁）、`5cb0d1b29`（opt private uidef.，TLS 化）、swinx `6a484f0`（posted pt / workarea / resize / queue shift 修复）、`3c346adc`（私有路径与 swinx 边界修复）、2026-12-18 收尾提交（锁域文档/注释、皮肤池 TLS 加载隔离与回归用例）
- **改动范围**：`SUiDef.h/.cpp`、`SFontPool.h/.cpp`、`SSkinPool.h/.cpp`、`demos/fun_test/test_uidef_lock.cpp`、`demos/fun_test/test_integration_uidef_multithread.cpp`、`demos/fun_test/mtuires/`、`demos/fun_test/mtuires.zip`、swinx 子模块（dev 分支）
- **验证**：`fun_test` 构建通过（post-build 629 项全过）；`ctest -L '^soui-headless$'` 698 注册 / 697 实跑通过（1 项既有 DISABLED 未跑）；`soui_uidef_tls.*` 5/5 与 `soui_uidef_mt.*` 1/1 通过

---

## 1. 背景与问题

### 1.1 原始症状

输入法（sinstar4）重启时，约 10 个 UI 线程同时重建 UI 资源，全部卡在一把锁上，启动耗时约 10 秒。 workaround 是在输入法层改为"只重建当前显示线程的 UI，其它线程显示时再建"——合理但治标，SOUI 层面的根因未解。

### 1.2 根因

原 `SUiDef` 用**一把递归临界区 `m_cs`** 串行化所有资源查找，且有两处长持锁：

1. **`bPrivate=TRUE` 跨窗口生命周期持锁**：`PushUiDefInfo(p, TRUE)` 把私有 UiDef 追加到全局链表 `m_lstUiDefInfo` 后，额外 `Enter()` 一次且不释放，直到 `PopUiDefInfo(..., TRUE)` 才 `Leave()`。`SHostWnd::EnablePrivateUiDef` 从 `InitFromXml` 一直持有到 `OnDestroy`。一个线程建窗，其余线程连读 `GETSKIN/GETCOLOR` 都进不来。
2. **`Init2` 整段解析持锁**：skin/style/font 全在大锁内构建。

私有 UiDef 的历史来源：提交 `4c765e2ce`（2023，"适配启程输入法多 UI 线程"）。它的"私有"不是数据打标记，而是靠额外持锁制造**访问期排他**——因为 `m_lstUiDefInfo` 是全局链，查找从尾向头取首个命中；两个线程各压自己的私有 UiDef 会互相"串味"，用锁把别人挡在外面。

### 1.3 目标与约束

- 完整保留对外 API 与 `bPrivate` 语义，最小改动。
- 不用读写锁、不加快照（用户明确否决）。
- 拆成多把独立锁，让高频读路径不再互相拖累。
- 消除私有 UiDef 的跨窗口长持锁。

---

## 2. 改造内容

### 2.1 阶段一：一把大锁拆成三把递归临界区（按资源域划分）

`SUiDef` 中 `m_cs` 拆为三把 `SCriticalSection`（均为递归锁，保留同线程重入能力）。锁的职责按**资源域**定义，而不是只列字段：

| 锁 | 资源域 | 保护的数据 | 写入时机 | 对外暴露 |
|---|---|---|---|---|
| `m_csUiDef` | UI 定义域 | ① UiDef 链 `m_lstUiDefInfo` 与 `m_defUiDefInfo`；② 已发布 `IUiDefInfo` 的非 skin/font 资源（`pStylePool`、`templatePool`、`gradientPool`、`namedColor`、`namedString`、`namedDim`、`namedFont`、`objDefAttr`、`xmlCaret`、`defFontInfo`）的发布与访问；③ 主题色 `m_themeColor` | UiDef 链的 `PushUiDefInfo(FALSE)` / `PopUiDefInfo(FALSE)` / `SetUiDef`，`InitThemeColors`；各 UiDef 内部资源仅由 `Init2` 在发布前写入，发布后只读 | — |
| `m_csSkin` | 皮肤域 | 皮肤池注册表 `m_lstSkinPools`、`m_bulitinSkinPool`、每线程“加载中皮肤池”TLS 栈、所有 `SSkinPool` 的 map（含懒创建 Scale 缓存） | `PushSkinPool` / `PopSkinPool`、`PushLoadingSkinPool` / `PopLoadingSkinPool`、`SSkinPool::LoadSkins` / `AddSkin` / `RemoveSkin` / `RemoveAll`、`GetSkin` 写 Scale 缓存 | `GetSkinLock()` |
| `m_csFont` | 字体域 | `SFontPool` 字体缓存 map、`m_defFontInfo` | `_GetFontByDesc` 写缓存、`_SetDefFontInfo` | — |

**锁职责边界**：
- `m_csUiDef` 不只锁 UiDef 链表，还保护 UiDef 域中其他资源的访问；但锁内只做链表/map 遍历、引用计数与值拷贝，耗时的 `SSkinPool::Scale()`、字体创建分别在 `m_csSkin` / `m_csFont` 域内执行。私有 TLS 命中路径完全不取 `m_csUiDef`，只有回退全局 UiDef 链时才短暂串行。
- 已发布的 UiDef 及其内部资源只读是核心契约：`Init2` 在 UiDef 仍只对解析线程可见时写入资源，发布后不再修改；`GetSkin` 第 4 段在释放 `m_csUiDef` 后读取已发布 UiDef 的 `GetSkinPool()` 正依赖此契约。
- `m_themeColor` 不属于“仅 Init2 写入”的资源：`InitThemeColors` 可在运行期改写，归入 `m_csUiDef` 域并在锁内写入。
- `GetUiDef()` 返回借用指针（锁只保护字段读取，不延长生命周期）；可能和 `SetUiDef` 竞争的外部调用方需自行持引用或保证单线程初始化。
- `~SUiDef` 只在单线程收尾前提（所有 UI 线程已退出）下释放皮肤池列表，不再取 `m_csSkin` / `m_csFont`；这是生命周期前提而非遗漏加锁。

**锁序（与实现一致）**：
- `m_csUiDef → m_csFont`：仅嵌套于 `SetUiDef → SetDefFontInfo`。
- `m_csUiDef` 与 `m_csSkin` **当前从不嵌套**：`GetSkin` 先在 `m_csUiDef` 下快照全局 UiDef 列表并释放，再取 `m_csSkin` 查池；`GetFont` 先 `GetFontDesc` 释放锁，再取 `m_csFont`。
- 允许方向为 `m_csUiDef → m_csSkin / m_csFont`，**绝不反向**：持有 `m_csSkin` 或 `m_csFont` 时不得进入 `m_csUiDef`。`SSkinPool` 所有公共 API 经 `CSkinLock` 拿 `GetSkinLock()`（即 `m_csSkin`）；经核对各 `Scale()`/`_LoadSkin()` 实现不回调 `GETSKIN`，因此 `m_csSkin` 锁内不会反向取 `m_csUiDef`，无 ABBA。
- `SetDefFontInfo` 用独占语义承载同步派发的 `UM_UPDATEFONT` 重入。
- `SImagePlayer::_PlayFile` 这类直连 builtin pool 的控件只碰 `m_csSkin`，不再被其他线程的 UiDef 读阻塞。

### 2.2 阶段二：私有 UiDef 改为 TLS 栈

`bPrivate=TRUE` 的实现从"追加全局链 + 额外持锁"改为"压入当前线程私有栈"：

```
SUiDef.cpp 新增：
  static STlsId s_tlsPrivateUiDefs = 0;          // TLS slot，惰性分配
  typedef SList<IUiDefInfo*> SUiDefStack;        // 每线程一个私有 UiDef 栈
  FreePrivateUiDefStack()                         // TLS 析构回调，兜底 Release
  GetPrivateUiDefStack(bCreate)                   // 取/建当前线程栈
  class SUiDefLookup                              // 迭代器：私有栈(尾→头) + 全局栈(尾→头)
```

- `PushUiDefInfo(p, TRUE)`：压入当前线程 TLS 栈 + `AddRef`，**不动全局链、不额外持锁**。
- `PopUiDefInfo(p, TRUE)`：从 TLS 栈弹出 + `Release`，栈空则注销 TLS slot 并 `delete` 栈。
- `bPrivate=FALSE` 行为完全不变（仍走全局链 + `m_csUiDef`）。
- 8 个按名字查找函数统一使用 `SUiDefLookup`：`GetStyle`、`GetTemplate`、`GetTemplateString`、`GetGradient`、`GetColor(str)`、`GetString(str)`、`GetLayoutSize(str)`、`GetFontDesc(str)`；`GetSkin` 与 `GetFont` 走各自的私有优先路径（见 §2.3）。按索引的 `GetColor(int)` 等仍走 `GetUiDef()`，与旧语义一致。
- 查找顺序：**当前线程私有栈优先（最近压入者胜）→ 全局栈回退**。

**收益**：私有性由线程本地存储天然保证——别的线程既看不到你的私有 UiDef，也不会被你建窗期间的长持锁卡住。`bPrivate` 造成 10 秒卡顿的机制被移除。

### 2.3 后续收尾：惰性获取 `m_csUiDef` + 注释订正

Review 后追加两项收敛改动：

1. **`m_csUiDef` 改为惰性获取**。8 个按名字查找函数共用 `SUiDefLookup`，此前调用方无条件先拿 `m_csUiDef`，再遍历"私有栈 + 全局栈"。但 TLS 化后私有栈是线程本地的、无需加锁，且它正是 UI 线程建窗时命中率最高的路径。改造为：
   - `SUiDefLookup` 先看私有栈（无锁）；只有在私有栈耗尽、需要遍历全局链时，才第一次 `Enter(m_csUiDef)` 并持有到析构。
   - 8 个按名字查找函数（`GetStyle/GetTemplate/GetTemplateString/GetGradient/GetColor(str)/GetString(str)/GetLayoutSize(str)/GetFontDesc(str)`）删去开头的独占锁，把锁交给 lookup 惰性持有。
   - **`GetSkin` 私有优先且不再持 `m_csUiDef`**：`GetSkin` 分四段——(1) 在 `m_csSkin` 下查当前线程的“加载中皮肤池”TLS 栈；(2) 在 `m_csSkin` 下查全局皮肤池注册表；(3) 在 `m_csSkin` 下查当前线程私有 UiDef 的皮肤池（命中路径完全不碰 `m_csUiDef`，也不跨 `Scale()` 持它）；(4) 未命中时在 `m_csUiDef` 下快照全局 UiDef 列表（AddRef）后立即释放 `m_csUiDef`，再在 `m_csSkin` 下逐个 `GetSkin`。两把锁不同时嵌套，维持 `m_csUiDef → m_csSkin` 的全局锁序。
   - **`GetFont` 私有优先且不再持 `m_csUiDef`**：先通过 `GetFontDesc`（惰性 lookup，私有命中不取 `m_csUiDef`，返回后其锁已释放）解析字体描述，再取 `m_csFont` 调用 `SFontPool::_GetFontByDesc`。`_GetFontByDesc` 不回调 `SUiDef`；`GetDefFontInfo` 只取 `m_csFont`（`m_defFontInfo` 仅在 `m_csFont` 下写）。
   - 按索引的 `GetColor(int)` / `GetString(int)` / `GetLayoutSize(int)` / `GetFontDesc(int)` 仍取 `m_csUiDef`，但在已持锁时直接读 `m_defUiDefInfo`（不再经 `GetUiDef()` 二次加锁）。
   - **净效果**：**所有**按名字查找（含 `GetSkin`/`GetFont`）的私有命中路径都不占 `m_csUiDef`，N 个 UI 线程解析各自私有资源真正并发；只有回退到全局 UiDef 时才短暂串行（`GetSkin` 的全局段也不在持 `m_csUiDef` 时执行 `Scale()`），而全局链写操作集中在初始化期。

2. **`SUiDef` 私有栈增加编译器 TLS 快路径**。`STls::Get` 每次要拿进程级 `g_tls_mutex` 并线性遍历按 tid 存的 `g_tls_list`，高频资源查找代价过高；且旧实现按 tid 查表，线程退出未 `Cleanup` 时新线程复用同一 tid 可能读到残留栈。现新增 `SOUIDEF_TLS`（MSVC `__declspec(thread)` / GCC·Clang `__thread`）缓存当前线程栈指针：
   - 查找直接读线程局部变量，不再进入 `STls::Get`/全局锁；
   - 该缓存是活动栈的权威来源，新线程（即使复用 tid）从 NULL 开始，不会读到上一线程残留的私有栈；
   - `STls` 仅作为清理登记：`Push` 同步 `STls::Set`，栈清空/析构回调时同步清缓存，线程退出前调用 `STls::Cleanup()` 仍会释放未弹出的栈；
   - 未识别编译器时退回原 `STls::Get` 路径（`SOUIDEF_NO_COMPILER_TLS`）。

3. **`SSkinPool` 注释订正**。原注释称"GETSKIN from within Scale is legal"与实现不符——核对所有 `Scale()` 实现只做数据复制/图片缩放，不回调 `GETSKIN`。新增注释明确这是**必须维持的约束**（`GetSkin` 持 skin 锁跨 `Scale()`，若回调 `GETSKIN` 会反转成 skin→UI-def 锁序，有 ABBA 风险）。

---

## 3. 关键正确性论证

1. **引用计数**：`Push` 时 `AddRef`、`Pop` 时 `Release`；栈空 `Pop` 先 `STls::Set(id, NULL, NULL)` 注销析构回调再 `delete pStack`，避免 `Cleanup` 时二次释放。`FreePrivateUiDefStack` 对每个残留项 `Release`。`SHostWnd` 侧 `m_privateUiDefInfo` 是 `SAutoRefPtr`，析构路径 `EnablePrivateUiDef(FALSE)` → `count 归零 → Pop`，配对完整。
2. **无 ABBA**：私有栈访问不加全局锁；`SUiDefLookup` 的私有部分是线程私有的，全局部分由调用方持有的 `m_csUiDef` 保护。锁序单向。
3. **`Init2` 包内互引**：`Init2` 仍以 `Push(this, TRUE)/Pop(this, TRUE)` 把正在解析的 UiDef 放到查找链前端，使同包内 skin/style/color 能互相引用；现在放在解析线程自己的 TLS 栈，语义保留。
4. **TLS 生命周期**：`SApplication::~SApplication` 调用 `STls::Cleanup()`，触发 `FreePrivateUiDefStack` 兜底释放（见 §5.3 的边界说明）。热路径使用编译器 TLS 缓存，未 `Cleanup` 的旧 tid 残留不会污染新线程；`STls` 仍负责登记未弹出的栈以便清理。
5. **皮肤池加载隔离**：`SSkinPool::LoadSkins` 在加载期间把池压入调用线程的“加载中皮肤池”TLS 栈（`PushLoadingSkinPool` / `PopLoadingSkinPool`），不再临时写入全局 `m_lstSkinPools`。同线程 `GetSkin` 优先查该栈，保持同包/同池皮肤互引；其他线程看不到半成品私有皮肤池，避免跨线程提前解析或与 `m_csSkin` 串行。加载结束/栈空时释放池引用并清理 TLS 槽，`STls::Cleanup()` 兜底释放残留项。

---

## 4. 验证记录

| 项 | 命令 | 结果 |
|---|---|---|
| 构建 | `cmake --build build --target fun_test --config Debug` | 通过 |
| 新用例 | `./build/bin/fun_test --gtest_filter='soui_uidef_tls.*'` | 5/5 通过（含 2026-12-18 新增皮肤池加载隔离用例） |
| 多 UI 线程用例 | `./build/bin/fun_test --gtest_filter='soui_uidef_mt.*'` | 1/1 通过，连跑 10/10 稳定，约 3.7–4.5s/次 |
| 无头门禁 | `ctest --test-dir build -L '^soui-headless$' --output-on-failure -j 4` | 697/698 通过，0 失败（1 项既有 DISABLED） |
| BOM | `check_bom.py SOUI/src/res.mgr/SUiDef.cpp demos/fun_test/test_uidef_lock.cpp` | 通过 |

原 3 个用例：`private_uidef_is_thread_local`（跨线程隔离）、`private_push_does_not_block_other_thread`（持私有 UiDef 时主线程读取 <1s 完成）、`private_uidef_precedes_global_on_owner`（私有优先 + Pop 后回退全局）；后补 `all_named_lookups_prefer_private_then_fallback` 覆盖 string/font/color；2026-12-18 新增 `private_skin_pool_hidden_from_other_threads_while_loading` 覆盖私有皮肤池加载隔离（修复前失败、修复后通过）。

### 4.1 多 UI 线程启动用例（simulate isserver3）

新增 `test_integration_uidef_multithread.cpp` / `soui_uidef_mt.ten_ui_threads_create_hosts_and_child`，并配套 ZIP 资源包 `mtuires.zip`（源码目录 `mtuires/`，含 `uires.idx`、`uidef/init.xml`、全局 `values/string|color`，以及 3 个在 `<SOUI>` 内联声明私有 string/color/skin 的 layout）。流程：

1. 主线程建一个 `SApplication`，从 ZIP 加载全局 UiDef 与资源；
2. 同时启动 10 个 UI 线程，每个线程建自己的 SOUI 消息循环，创建 2 个真实 `SHostWnd`（A/B，均不显示）；每个窗口的私有 UiDef 由自己的 layout 节点生成；
3. 屏障等待 20 个窗口全部存活，主线程在此时做一次全局资源读取（旧实现会在此卡约 10 秒）；
4. 通过 `SouiTest::mouseClick` 点击 A 的按钮，`EVENT_NAME_COMMAND` 处理器创建子 `SHostWnd`，把第三个私有 UiDef 压到该线程 TLS 栈顶；
5. 10 个线程**并行**分别销毁 child → B → A，每步断言 `@string/thread_owner`、`@color/thread_mark` 按 TLS 栈回退到正确值；这同时是 swinx X11 并发销毁回归。

**该用例捕获到一个真实缺陷**：`SUiDefLookup` 在 `GetSkin` 路径（`pLock == NULL`，调用方已持 `m_csUiDef`）仍把 `m_bGlobalLocked` 置真，析构时对空指针调用 `Leave()`；原先的模型测试总是命中私有资源、不会走到全局回退分支，所以没暴露。现已把"是否已初始化全局遍历"（`m_bGlobalStarted`）与"是否持锁"（`m_bGlobalLocked`）拆开，见 `SUiDef.cpp` 的 `SUiDefLookup`。

**平台注记**：测试还调用 `SHostWnd::SetHideLocalUiDef(FALSE)`，使私有 UiDef 存活到窗口销毁（这是 IME 的用法；SOUI 默认在解析完成后就弹出）。X11 并发销毁曾因 swinx 的锁序反转挂死，现已修复（§5.8），用例不再串行化任何阶段。


---

## 5. Review 发现（按严重度排序）

> 说明：以下问题为本次整体 review 的结论，代码当前均已通过测试门禁；标注为"需处理"的是建议在合入前修正的项，其余为已知边界/后续优化点。

### 5.1 【已确认，非误提交】`swinx` 子模块变更

早期版本把 `swinx` 指针变更记为"会话开始时的环境预置、与锁优化无关"，并建议还原 `bcd799b`。**实际核对后并非误提交**：本分支的 swinx 变更包含多 UI 线程用例依赖的真实修复（X11 `WM_DESTROY` 跨窗口锁死锁、队列鼠标坐标重算、X11/Apple 事件与窗口行为修复等），窗口并发销毁用例在 `bcd799b` 上会挂死。

处理：保留 `swinx` 的 `dev` 分支提交（当前指针指向 `6a484f0`，包含二次 Review 修复），并在合并 `lock_opt` 前把 `swinx dev` 同步合入 `swinx master`（或按子模块发布流程先合上游），避免主仓长期依赖子模块开发分支尖端。**不再建议还原子模块指针**。

### 5.2 【已修复】测试只覆盖 `GetColor`，其余查找函数无隔离验证

原 review 发现：9 个函数共用 `SUiDefLookup`，但断言只走 `GetColor`。

**处理**：新增用例 `all_named_lookups_prefer_private_then_fallback`，直接用公开 `SNamedValue::Init(SXmlNode)` 注入 string/font/color，验证 `GetString(L"@string/...")`、`GetFontDesc(L"@font/...")`、`GetColor(L"@color/...")` 三类的"全局命中 → 私有覆盖 → Pop 后回退"全过程。`GetStyle/GetSkin/GetTemplate/GetGradient/GetLayoutSize` 由同构的 `SUiDefLookup` 路径与门禁间接覆盖（其资源池需经 `Init2` 建池，单独注入不便，未纳入该用例）。

### 5.3 【边界】`STls::Cleanup` 必须与线程生命周期配对，否则残留私有栈延迟释放

TLS 栈的兜底释放依赖 `SApplication::~SApplication` 调用 `STls::Cleanup()`（源码中唯一的生产调用点）。若某线程存在未配对的 `Push(TRUE)` 且该线程直接退出而没有走 `SApplication` 析构路径，栈内 `IUiDefInfo` 的 `Release` 会延迟到进程级清理，观察上表现为"引用未及时归零"。

**现状**：正常路径（窗口 `OnDestroy` → `EnablePrivateUiDef(FALSE)` → `Pop`）配对完整；接口注释（`SUiDef.h`）已明确该契约；`PopUiDefInfo` 失败会输出告警日志。热路径已改用编译器 TLS 缓存，即使旧线程未清理导致 tid 被复用，新线程也不会读到旧栈（从 NULL 开始）；但未清理的栈本身仍会泄漏到 `Cleanup`，因此非 SApplication 管理的临时线程若使用私有 UiDef，仍需在退出前显式调用 `STls::Cleanup()`（测试中 worker 已这样做）。

### 5.4 【已知边界】`Init2` 自引用现在依赖"解析线程 == 使用线程"

`Init2` 的 `Push(this, TRUE)` 压入**解析线程**的 TLS 栈。旧实现压全局链 + 持全局锁，因此即使 `Init2` 在 A 线程构建、在 B 线程使用，构建期的自引用也不会串。新实现下，若存在跨线程构建/使用 UiDef 的用法，构建期的私有可见性只在 A 线程成立。

**现状**：SOUI 窗口树遵循单线程亲和性，`SHostWnd::_InitFromXml` 与其 `Init2` 在同一 UI 线程，不受影响。
**处理**：已在 `SUiDef.h` 的 `PushUiDefInfo`/`PopUiDefInfo` 接口注释补充"私有 UiDef 及 `Init2` 自引用须在同一线程完成；线程退出前需 `STls::Cleanup()`"。

### 5.5 【部分改善】拆锁后的收益边界——全局 `m_csUiDef` 上的读仍互斥

用户明确否决读写锁方案，故 `m_csUiDef` 仍是独占递归临界区。但经 §2.3 惰性化后：

- ✅ 已解决：私有 UiDef 跨窗口长持锁（10 秒卡顿主因）、皮肤/字体操作与 UiDef 读互相阻塞、直连皮肤池的控件并发。
- ✅ 已改善：**所有按名字查找（含 `GetSkin`/`GetFont`）命中私有 UiDef 时完全不占 `m_csUiDef`**；`GetSkin` 的全局回退段也不在持 `m_csUiDef` 时执行 `Scale()`，N 个 UI 线程可并发解析各自私有资源，全局回退只短暂串行 UiDef 栈遍历/快照。
- ❌ 仍存在：多个线程**回退到全局 UiDef 链**时，仍会在 `m_csUiDef` 上串行（该路径集中在启动/资源初始化期，运行期较少）。

这是 `bPrivate` 隔离语义 + "不要读写锁"约束下接受的设计取舍，不是缺陷。如需全局读读也并发，只能回到读写锁/快照路线，与当前要求冲突。

### 5.6 【已修复】`SSkinPool` 注释与实现的措辞

原注释称"GETSKIN from within Scale is legal"与实现不符。`SSkinPool.h/.cpp` 已改为明确表述：`GetSkin()` 持 skin 锁跨 `Scale()`，因此 `Scale()` **不得**回调 `GETSKIN`（否则反转锁序触发 ABBA），并说明单一递归锁的设计理由。

### 5.7 【已修复】`GetSkin` 私有未命中后回退全局时空指针崩溃

多 UI 线程用例在 `GetSkin(L"skin_btn_b", 100)` 时稳定崩溃，栈为 `SUiDefLookup::~SUiDefLookup → SCriticalSection::Leave`。根因：`GetSkin` 显式持有 `m_csUiDef`/`m_csSkin`，给 lookup 传 `pLock=NULL`；但 `Next()` 在私有栈耗尽时无条件执行 `m_bGlobalLocked = TRUE`（即使 `m_pLock == NULL`），析构便对空指针 `Leave()`。模型测试都在私有资源命中时返回，未走该分支。

**处理**：新增 `m_bGlobalStarted` 标记全局遍历是否已初始化；只在 `m_pLock != NULL` 时 `Enter()` 并置 `m_bGlobalLocked`。`pLock==NULL` 路径不再置锁标记，析构不触碰锁；同时避免每次 `Next()` 重置全局游标导致死循环。

### 5.8 【已修复】swinx X11 后端多线程并发 `DestroyWindow` 挂死

10 线程同时销毁窗口时全部卡在 `SHostWnd::OnDestroy → DestroyTooltip → SNativeWnd::DestroyWindow` 的 `WM_DESTROY` 后处理。栈显示每个线程都持有**自己窗口**的 `CountMutex`，却在 `EnumWindows(Enum4DestroyOwned, hWnd)` 里经 `IsApplicationWindow → WndMgr::fromHwnd` 和回调的 `GetParent` 去锁**别的线程**的窗口，形成 ABBA：T1 持 A 等 B，T2 持 B 等 A。与 UiDef 锁无关。

**处理**：在 `swinx/src/wnd.cpp` 的 `CallWindowProcPriv` 中，对 `WM_DESTROY` 的跨窗口遍历先用 `FreeLock()` 放下当前窗口的递归锁，`EnumWindows` 返回后 `RestoreLock()` 再访问 `wndObj`；后续子节点销毁与 `WM_NCDESTROY` 仍在自己的窗口锁下完成。用例随之去掉全部 `s_destroyLock`，创建与销毁均 10 线程并行，连跑 10/10 通过。

### 5.9 【已修复】二次 Review 发现项（2026-12-17）

对 `lock_opt`（含 `swinx` 子模块）相对 `master` 的完整差异做静态审查后发现并修复：

1. **`GetSkin`/`GetFont` 仍无条件占 `m_csUiDef`**：已改为 §2.3 所述的私有优先路径——`GetSkin` 三段式（全局池 / 私有栈仅持 `m_csSkin` / 全局栈快照后释放 `m_csUiDef` 再 `GetSkin`），`GetFont` 先 `GetFontDesc` 惰性解析再 `m_csFont` 下调 `SFontPool::_GetFontByDesc`；`GetDefFontInfo` 仅取 `m_csFont`。私有命中路径不再占 `m_csUiDef`，`Scale()` 不再在持 `m_csUiDef` 时执行。
2. **TLS 路径并非无锁且依赖 tid 查表**：新增 `SOUIDEF_TLS` 编译器 TLS 缓存当前线程私有栈（`SUiDef.cpp` 顶部），查找不再进入 `STls::Get` 的全局锁与线性链表；新线程复用 tid 从 NULL 开始，不会读到旧线程残留栈；`STls` 仅作 `Cleanup` 登记。线程退出前 `STls::Cleanup()` 的契约不变。
3. **私有 UiDef 语义与失败诊断**：`SUiDef.h` 的 `PushUiDefInfo`/`PopUiDefInfo` 注释补充"私有 UiDef 与 `Init2` 自引用须同线程完成、线程退出前 `STls::Cleanup()`"；`PopUiDefInfo(bPrivate)` 失败路径输出 `SSLOGW` 告警且不改变栈。
4. **swinx 修复（提交 `6a484f0`，`dev` 分支）**：
   - `src/uimsg.h/.cpp` 新增 `ComputePostedMsgPt`/`FillPostedMsgPt`，按 Win32 `MSG::pt` 契约从消息类型与 `lParam` 推导屏幕坐标（客户区鼠标消息经 `ClientToScreen`、滚轮取 `lParam`、`WM_MOUSELEAVE` 取当前光标、其余清零）；X11 `postMsg(HWND,...)` 与各后端 `postMsg2`（X11/Cocoa/iOS/Wayland）改用之，修复 `PostMessageA` 投递鼠标消息时 `pt` 取当时光标、窗口移动后重算错位的问题；iOS `postMsg` 一并统一。
   - Wayland `SConnection::GetWorkArea` 在 `GetMonitorWorkRect` 失败时写入整屏兜底矩形；posix `SPI_GETWORKAREA` 改用零初始化局部 `RECT` 再回拷，避免栈垃圾值。
   - X11 固定尺寸 `ConfigureNotify` 重发目标尺寸增加 `resizeRejects` 预算（默认 3 次，`SetWindowSize` 重置），耗尽后按实际尺寸派发 `WM_SIZE`，避免 WM 拒绝尺寸时 Configure↔configure 死循环且应用收不到真实尺寸。
   - `ShiftQueuedMouseClientCoords` 先跳过非客户区鼠标消息，再按上次窗口缓存后代判定与窗口矩形，避免拖动时 O(queue) 重扫层级锁；不再逐条重新 `GetWindowRect`。
   - 移除 `src/platform/cocoa/SConnection.mm` 意外新增的 UTF-8 BOM（符合 swinx 手写源无 BOM 约定）。

### 5.10 【已修复】锁域职责与皮肤池加载泄漏（2026-12-18 收尾）

二次 Review 按“锁按资源域划分”重新审视拆锁实现，处理了文档/注释与一处并发可见性缺陷：

1. **三把锁的职责文档与注释按资源域重写**：`SUiDef.h`、`SUiDef.cpp`、`SSkinPool.h/.cpp` 及 §2.1 明确 `m_csUiDef` 是 UI 定义域锁（UiDef 链 + 已发布 UiDef 的非 skin/font 资源 + `m_themeColor`），`m_csSkin` 是皮肤域锁（注册表 + 加载栈 + 池 map，经 `GetSkinLock()` 共享），`m_csFont` 是字体域锁；纠正此前“`m_csUiDef → m_csSkin` 一直嵌套”的表述，明确当前二者不嵌套、仅允许 `uiDef → skin/font` 且禁止反向。
2. **修复私有 UiDef 皮肤池经全局注册表泄漏**：`SSkinPool::LoadSkins` 原先通过 `PushSkinPool` 把仍在加载的池临时加入全局 `m_lstSkinPools`，私有 UiDef 执行 `Init2` 加载 `<skin>` 时该半成品池会被其他 UI 线程的 `GetSkin` 命中。现改为线程本地“加载中皮肤池”TLS 栈（`SUiDef::PushLoadingSkinPool/PopLoadingSkinPool`），`GetSkin` 先查本线程加载栈，再查全局注册表；同线程同池皮肤互引保留，其他线程不可见，`STls::Cleanup()` 兜底释放。新增回归用例 `soui_uidef_tls.private_skin_pool_hidden_from_other_threads_while_loading`（通过 `SetCreateObjectCallback` 在第二个皮肤创建处阻塞，验证加载中主线程 `GetSkin` 返回 NULL 且工作线程同线程自引用成功；修复前用例失败，修复后通过）。
3. **显式化隐式锁与接口契约**：`GetColor` 回退读取 `m_themeColor` 时显式加 `m_csUiDef`；`GetColor(int)` / `GetString(int)` / `GetLayoutSize(int)` / `GetFontDesc(int)` 在已持锁时直接使用 `m_defUiDefInfo`，去掉 `GetUiDef()` 二次加锁；`SUiDef.h` 补充 `GetUiDef()` 借用指针契约与皮肤池加载栈接口说明；`Init2` / `~SUiDef` / `GetSkin` 第 4 段补充“发布后只读”“单线程析构”注释。

### 5.11 【已修复】第三次 Review 收尾（2026-12-18 后续提交）

对 `doc/SOUI-SUiDef锁改造后续提交REVIEW-2026-12-18.md` 逐项复核确认（报告结论均属实），并处理如下：

1. **P0 Linux 构建阻断**：`demos/fun_test/test_uidef_lock.cpp` 使用了 swinx 未声明/未实现的 `GetExitCodeThread`。`WaitForSingleObject` 已保证 worker 结束、`ctx.ok` 已携带其结果，删除多余退出码断言，Linux 侧恢复可编译。
2. **P1 Wayland 滚轮坐标**：`SWINX_WL_EVT_AXIS` 的 `ev->c/ev->d` 是 focus surface 局部坐标，而 `WM_MOUSEWHEEL/WM_MOUSEHWHEEL` 的 Win32 契约要求 `lParam` 与 `MSG::pt` 均为屏幕坐标（`ComputePostedMsgPt` 据此按屏幕坐标读取）。在 Wayland producer 侧先 `normalizeWlToplevelOrigin` 再 `ClientToScreen`，把转换后的屏幕坐标写入 `lParam`，与 X11/Cocoa producer 对齐；非零 `rc` 原点的 popup/CSD 窗口滚轮命中恢复正确。
3. **P1 iOS/Cocoa `m_mutex → 窗口锁` ABBA**：`PostMessageA` 先持目标窗口锁（`WndObj`）再调用 `conn->postMsg` 取队列锁 `m_mutex`；而 `postMsg`/`postMsg2` 原先在 `m_mutex` 内调用 `ComputePostedMsgPt`/`ClientToScreen` 获取窗口锁。已将 `MSG::pt` 计算移到取 `m_mutex` 之前（含 Cocoa 原先手写的坐标计算，统一改用 `ComputePostedMsgPt`），消除反向锁序。
4. **P2 多 UI 线程测试屏障**：`hAllCreated` 是手动重置事件，原先每个 worker 都 `SetEvent`，主线程在第一个线程到达时即返回，未真正验证 20 个窗口共存。改为 `InterlockedIncrement(...) == kUiThreads` 时才 `SetEvent`，主线程现在会等待全部 10 个线程到达屏障后再做全局读取检查。
5. **P2 字符串 COW 残余边界**：`tid` 深拷贝修复覆盖“跨线程复制全局/其他线程字符串”的实际崩溃路径；`TStringData::AddRef/Release` 保持非原子（SString 热路径开销），并把“缓冲区不得被两个线程并发共享、对象跨线程迁移仅在该对象持有唯一引用时安全”的契约补充到 `sstringdata.h` 注释。对象本身跨线程共享属于既有的“`SStringW/A` 非线程安全、跨线程传递应使用 `std::string`”约束，不通过原子引用计数改变语义。
6. **P3 死代码**：删除 `SFontPool::_GetFont`（无调用方且在未持 `m_csFont` 时调 `_GetFontByDesc`），避免后续误用。

**验证**：`fun_test` 构建通过（post-build 629/629 通过）；`soui_uidef_tls.*` + `soui_uidef_mt.*` 6/6 通过；`ctest --test-dir build -L '^soui-headless$' --output-on-failure -j 4` 698 注册 / 697 通过 / 1 既有 DISABLED；`python swinx/doc/tools/api_scan.py --check` 通过。Windows 环境无法运行 Wayland/iOS/Cocoa 额外验证，相关平台修复仅完成代码构建与静态核对。

---

## 6. 结论

改造逻辑自洽、引用计数配对完整，UiDef 与 swinx 两条锁路径均无 ABBA，测试门禁全绿（698 条注册、697 条通过、1 条既有 DISABLED）。核心目标（消除私有 UiDef 跨窗口长持锁导致的 10 秒卡顿）已达成，且对外 API 与 `bPrivate` 语义未变。新增的多 UI 线程 `SHostWnd` 集成用例在 10 线程、20 宿主窗口 + 10 个子窗口规模下**全阶段并行**通过，并额外发现/修复了 **§5.7** 的 `GetSkin` 空指针崩溃和 **§5.8** 的 swinx X11 并发销毁死锁；**§5.10** 进一步消除了私有皮肤池加载期间经全局注册表对其他线程的短暂可见。

Review 发现的所有项目均已处理：**§5.1** 已核实为 `swinx dev` 上的必要修复（指针保留并在合入前同步到 `swinx master`）；**§5.2–§5.4、§5.6–§5.9** 的测试、注释、诊断、锁边界与 swinx 平台修复均已落地；`GetSkin`/`GetFont` 私有路径与 TLS 快路径使"私有命中不占 `m_csUiDef`"对所有资源类型成立；**§5.10** 的皮肤池 TLS 加载栈与锁域说明同步完成。
