# 命名与定位的高频故障

按"症状 → 根因 → 排查顺序"排列，方便直接对照。

## 生成阶段

| 症状 | 根因 | 处理 |
| --- | --- | --- |
| 代码里写 `R.id.btn_new` 编译报"没有成员" | 新增控件后没重新跑 uiresbuilder；或控件 XML 没有 `name` 属性 | 给控件加 `name`，重跑带 `idtable` 的生成命令 |
| `R.id.xxx` 值莫名全变了 | 没加 `idtable`，新增控件导致后续 ID 重排 | 构建命令加 `idtable`，并统一 CI/本地的生成方式 |
| 手改 `resource.h` 后下次构建丢失 | 它是生成物，PRE_BUILD 无差别覆盖 | 改 `uires.idx` 和布局 XML，不改生成物 |
| 链接报 `R` / `UIRES` 重复定义 | 当前版本：多个 `.cpp` 都 `#define INIT_R_DATA`；老版本：多处写了 `ROBJ_IN_CPP` | 只在入口 cpp 实例化一次，其余 include 走 extern；新工程用 `INIT_R_DATA`，别用老版 `ROBJ_IN_CPP` |
| 链接报 `R` / `UIRES` 未定义 | 没有任何编译单元实例化 | 在一个 cpp 中按生成头实际提供的宏定义一次 |
| `R.ID.xxx` 不存在 | 当前生成头是旧版，只有运行期 `R.id.*` | grep 生成头里有没有 `}ID;`；没有就用 `R.id` |
| uiresbuilder 解析失败退出码 2 | `uires.idx` 根节点不是 `<resource>`，或 XML 非法/非 UTF-8 BOM | 校验索引与布局 XML 编码 |

## 注册阶段

| 症状 | 根因 | 处理 |
| --- | --- | --- |
| 所有 `FindChildByID(R.id.*)` 返回 NULL，name 查找正常 | 漏调 `InitXmlNamedID`，`STR2ID` 返回 0 | 在 `DoConfig` 后、建窗口前注册 |
| 部分 ID 查找失败 | `R.name` / `R.id` 两表长度不一致（手改过生成物） | 重新生成，不要手改 |
| 超长 name 的控件查不到 | `SNamedID::MAX_NAME = 50`，`wcscpy_s` 截断 | 缩短 name |
| 首屏窗口 ID 正常，弹窗/动态窗口 ID 为 0 | 动态窗口在注册前创建，或运行期才拼 name | 注册提前；动态 name 只能用 name 查找/事件 |
| `InitXmlNamedID` 后 `DoConfig` | 顺序颠倒，资源提供器尚未就绪 | 严格按 demo：`DoConfig` → `InitXmlNamedID` → 建窗口 |

## XML 写法

| 错误写法 | 后果 | 正确写法 |
| --- | --- | --- |
| `id="btn_ok"`（字符串名当 ID） | OnAttrID 走 `_wtoi` 得 0；uiresbuilder 也 `atoi` 得 0 | 只写 `name="btn_ok"`，让工具分配 |
| `id="401"` 但没写 `name` | uiresbuilder 不扫描无 name 节点，`R` 里没常量 | 补 `name="btn_eq_reset" id="401"` |
| 同一窗口内两个控件用相同 `name` 且要按 ID 区分 | `mapNameID` 只登记第一次，ID 相同 | 用不同 name，或改用 name/path 查找 |
| name 大小写混用 | `EVENT_NAME_*` 用 `wcscmp`，区分大小写 | 全项目统一小写下划线风格 |
| XML 非 UTF-8 BOM 且含非 ASCII name | tinyxml 解析失败或 name 乱码 | 保存为 UTF-8 + BOM |

## 查找与生命周期

| 症状 | 根因 | 处理 |
| --- | --- | --- |
| 构造函数里 find 恒为 NULL | 控件树尚未建立 | 移到 `OnInitDialog` / `OnInit` / 事件回调 |
| 找到的不是想要的那个 | 查找根太大，多个同名控件 | 用 `pItem->FindChildByID` 或 `FindChildByNamePath` |
| 列表项里取到的总是第一项 | 从窗口根查找项模板内的重复 ID | 以 `pItem` 为根 |
| 异步任务回来后控件指针失效 | 窗口已关闭/控件被重建 | 回 UI 线程后重新查找，不跨生命周期缓存指针 |
| `FindChildByName2<T>` 返回 NULL 且有日志 | 类型不符（不是 `T::GetClassName()`） | 核对控件的 `class` 属性与模板参数 |
| 浮动停靠栏里的控件找不到 | 逻辑子树但物理宿主在其他容器 | 用 `AddDetachedChild` 注册后再查 |
| 窄串 name 含中文查找失败 | `LPCSTR` 重载按 UTF-8 转宽串 | 传宽串或 `_T()` / `L"..."` |

## 事件匹配

| 症状 | 根因 | 处理 |
| --- | --- | --- |
| `EVENT_ID_*` 不触发但 `EVENT_NAME_*` 正常 | ID 没注册或不同步 | 见"注册阶段" |
| `EVENT_NAME_*` 不触发 | name 大小写不符；`NameFrom()` 为空 | 核对 XML 与宏参数 |
| 点击触发多个处理函数 | 多条宏匹配、冒泡未阻断、模块化未隔离页面 | `EVENT_CHECK_SENDER_ROOT(m_pPageRoot)` 限定来源 |
| `switch (id) case R.id.xxx` 编译失败 | `R.id` 不是常量表达式 | 改用 `R.ID.xxx` |
| 跨模块硬编码 ID 数字后升级错乱 | ID 重排或模块版本不同步 | 用 `R.id` / `R.ID` 常量，构建带 `idtable` |
