# 构建与测试参考

本文件把"构建成功 ≠ 测试通过"落成可执行入口。所有验证都要在交接记录里写清命令、用例数、结果与未覆盖范围。详细规则以根目录 `AGENTS.md` 的"本地构建与验证"一节为准。

## 配置与构建

- 支持的配置只有 `Debug` / `Release` / `RelWithDebInfo`（`__cmake/global.cmake` 的 `CMAKE_CONFIGURATION_TYPES`），不要在根 `CMakeLists.txt` 再用普通变量覆盖。
- 初始化子模块：`git submodule update --init --recursive`。
- 桌面平台常规流程：
  ```
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
  cmake --build build --config Debug --parallel
  ```
  macOS 可按 `README.zh-CN.md` 用 Ninja。大仓库可先构建受影响目标，再跑完整验证。
- 安装规则统一 `bin/$<CONFIG>` / `lib/$<CONFIG>`；不要退回「一个目标两条 `install()` + `CONFIGURATIONS Release/Debug`」的写法，否则 RelWithDebInfo 能编译但装不出东西。MSVC 的 PDB 由根 `CMakeLists.txt` 的 `SOUI_INSTALL_PDB`（默认 ON）装到 `bin/<CONFIG>`。

## fun_test 与 CTest 门禁

`demos/fun_test` 用 Google Test，全部 `test_*.cpp` 编进单一 `fun_test` 目标；启用 demo 构建后可构建它。

- Linux/macOS 桌面构建默认在 `fun_test` 完成后自动跑 `--gtest_filter=-window.*` 的全套非交互测试。PR 快速构建用 `-DSOUI_FUN_TEST_POST_BUILD=OFF` 关闭该动作，再显式执行基础 CTest。
- Windows 或需要复跑时，从构建输出目录手动运行 `fun_test`，使用同一过滤条件。
- **基础验证入口**（构建 `fun_test` 后）：
  ```
  ctest --test-dir build -L '^soui-headless$' --output-on-failure
  ```
  当前注册 615 个用例：561 单元 + 1 集成 + 12 无窗口 E2E + 41 控件无头用例；其中 `swinx_misc.is_dbcs_lead_byte_codepage_dependent` 带 `DISABLED_` 前缀不执行，实跑 614。
- 单独复跑：`ctest --test-dir build -R '^soui_matrix\.'`。

### 按文件名分层注册

| 文件名 | CTest 组 | 标签 |
|---|---|---|
| `test_integration_*.cpp` | 集成 `soui-integration` | `soui-headless` |
| `test_e2e_*.cpp` | 无窗口核心 E2E `soui-e2e` | `soui-headless` |
| 其余 `test_*.cpp` | 单元 `soui-unit` | `soui-headless` |
| `test_gui_*.cpp` | `soui-gui` | 无（默认不注册） |
| `test_gdi.cpp` / `test_soui.cpp` | `soui-interactive` | 无（默认不注册，不进门禁） |

新增用例须沿用文件名规则，并核对 `ctest -N -L '^soui-headless$'` 的注册结果；参数化用例不能只依赖源码扫描，要单独核验。

### CTest 假通过的三种来源

1. `gtest_add_tests` 扫源码文本而非预处理结果：`#ifndef _WIN32` 包住的平台专属用例在 Windows 上仍注册成条目，但二进制里没有；`--gtest_filter` 匹配 0 条时 gtest 返回 0、CTest 报 Passed。此类用例的通过证据只能来自真正编译到它的平台。
2. 注释掉的 `//TEST(...)` 同样被注册成空跑条目，彻底删除要整行删。
3. `#ifdef` 各分支用例名不得重复，尤其避免 `DISABLED_foo` 与 `foo` 并存——CTest 剥掉 `DISABLED_` 前缀会导致配置期重名。

## 可选验证入口

- **GUI 烟测**：需桌面显示环境，配置 `-DSOUI_ENABLE_GUI_SMOKE=ON`，构建 `fun_test` 后跑 `ctest --test-dir build -L '^soui-gui$' --output-on-failure`；Linux CI 用 Xvfb。当前不是 Required Checks，不证明视觉像素正确或全部窗口交互。默认门禁的 615 个无头用例不受影响。
- **交互演示**：`window.soui` / `window.gdi` 由 `-DSOUI_ENABLE_INTERACTIVE_TESTS=ON` 控制，默认关闭，不得加入门禁。
- **network_test**：`components/network/test` 由 `SOUI_BUILD_NETWORK_TEST` 控制，默认关闭。
- **valgrind**（swinx 内存/GDI 生命周期）：必须加 `--child-silent-after-fork=yes`，否则 Memcheck 跟随 `fork()` 会逐字节重复报假 `definitely lost`。主进程基线：`definitely lost: 0`、`indirectly lost: 0`，`possibly lost: 336` 是 glibc dtv，非泄漏。

## swinx API 面门禁

动了 swinx 声明或实现就要先不带参数刷新清单，再重生成文档：

```
python3 swinx/doc/tools/api_scan.py
python3 swinx/doc/tools/gen_doc.py
python3 swinx/doc/tools/api_scan.py --check
```

CI 由 `.github/workflows/swinx-api-gate.yml` 执行同一检查，只初始化 swinx 一个子模块。`api_scan.json` 是同步表，`api_baseline.json` 是能力下限；两个 JSON 都受版本管理，不要手改，只有确认有意收敛能力才用 `--bless` 并在 PR 说明。

## 按行为选择验证层级

- 纯函数、尺寸/矩阵计算、状态转换、控件自身规则 → 快速单元测试，核心函数用例放 `demos/fun_test/`（如 `test_soui_core_unit.cpp`）。
- 资源提供器、XML 与控件创建、组件间接口 → 只在交互本身是风险点时写集成测试，尽量用真实资源和组件。
- 核心 E2E 用少量稳定用例覆盖重要跨模块路径；无窗口 E2E 只验证资源到控件树和状态，不能当画面或输入验收。
- 渲染、鼠标输入、窗口事件派发 → 需可运行的 GUI 自动化；暂时无法自动化时记录环境、步骤与预期结果，并明确未覆盖风险。
- 缺陷修复优先在能重现缺陷的最低层级加回归测试；新增用例要能在回归引入时失败，不按三层凑数量。

## 提交前自检

1. 对照验收标准与计划检查 diff：边界条件、回归、线程与资源生命周期、平台条件编译、测试遗漏、无关修改、依赖变更。
2. 让 AI Review 给出可定位的问题和证据，其判断不能替代测试。
3. 跑适用的构建与测试；失败时读日志、定位、修复、重跑。
4. 记录命令、用例数、结果、未覆盖平台或场景，以及 AI 与人工 Review 的处理结论。
