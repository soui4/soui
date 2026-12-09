# 平台差异细则与 swinx 边界

## 应用开发者要知道的 swinx 事实

swinx 是非 Windows 平台上的 Win32 兼容层，向 SOUI 4 提供 USER32/GDI32/KERNEL32/OLE32 等等价符号。**Windows 上直接用系统 Win32 API，不编译 swinx。**

应用在非 Windows 上写 `GetModuleHandle`、`SetCurrentDirectory`、`GetWindowRect`、`AddFontResource` 等 Win32 风格调用是正常做法，swinx 会解析。但要注意：

- **不是所有 Win32 API 都等价**。语义取舍、显式拒绝的桩、后端不对称项登记在 `swinx/doc/swinx-API实现清单.md`。用一个陌生 API 前先查清单。
- **显式拒绝优于静默降级**：能力不存在时 swinx 返回失败并置 `ERROR_CALL_NOT_IMPLEMENTED`，不应假设"调用成功只是没效果"。
- **A/W 口径**：`char*`（A 版）按 UTF-8 处理；`wchar_t` 宽度由 `-DWCHAR_SIZE` 决定（POSIX 是 4、Windows 是 2）。不要写 `sizeof(wchar_t) == 2` 的假设，不要把 `WCHAR` 当 `uint16_t`。
- **错误码不等价**：`SetLastError`/`GetLastError` 是线程 `errno` 代理，与 Win32 错误码表不一一对应。依赖具体 `ERROR_*` 数值的代码要在注释里说明，或改判成功/失败。

## 平台能力差异（会影响应用逻辑）

| 能力 | Windows | macOS/iOS | Linux | Android/OHOS | wasm | FreeRTOS |
|---|---|---|---|---|---|---|
| 原生窗口/输入 | Win32 | Cocoa/UIKit 桥 | X11/xcb | `g_platformAPI` 宿主桥 | 浏览器事件 | 裸机 |
| 渲染后端 | GDI/Skia | Skia（cairo/apple GDI 后端） | Skia/cairo | Skia | Skia | 部分不可用 |
| 字体 | 系统字体 | CoreText | fontconfig | 宿主 | 浏览器/打包 | 受限 |
| 定时器 | `SetTimer` | 同左（swinx 派发） | 同左 | `g_platformAPI.window.setTimer` | 自驱入队 | 自驱入队 |
| 音频 `PlaySound` | 系统 | posix 线程/ALSA | posix 线程/ALSA | `g_platformAPI.audio` | wasm 专用 | 不编译 |
| 模态对话框 | 正常 | 正常 | 正常 | 宿主桥 | 正常 | **已知缺口：可能永不返回** |
| DPI 缩放 | manifest + WM_DPICHANGED | NSHighResolutionCapable + 系统 DPI | swinx `GetDpiForWindow` | 宿主报告 | 帧缓冲档位 | 固定 100 |

细节见 `swinx/AGENTS.md` §8（后端对称性与 SetTimer 派发契约）、§2（四种平台差异收敛形态）。

## 什么时候要碰 swinx（通常不）

应用开发者一般**不修改** swinx。以下情况才涉及，且必须按 `swinx/AGENTS.md` 走完整链路：

- 新增一个 Win32 兼容 API：声明面 `include/*.h` → 语义核 `src/*.cpp` 或 `src/platform/<平台>/` → 两个 GDI 后端对称 → 刷新 `api_scan.json` → 重生成文档 → `api_scan.py --check` → 补用例。
- 新增源文件：必须落在某个 `.cmake` 的 GLOB 覆盖目录里，否则不参与编译。
- 涉及 `platform/common/`：所有平台一起编，对 `SConnection` 的 9 个消息泵方法和 4 个度量方法有契约要求，少一个方法编译期就失败。

**swinx 是 Git 子模块**：改动在子模块内提交，主仓库只更新指针。不要把它当主仓库普通文件改。

## 条件编译的最佳实践

1. **优先收敛到平台目录**，不要在公共代码里堆 `#ifdef`。这是 swinx 的首选形态。
2. 应用侧无法下沉时，用**同一符号、分平台实现**（公共头声明，各平台源文件给出同名同签名实现，CMake GLOB 选择），调用方零 `#ifdef`。
3. 占位定义也要保留——某平台暂不实现时返回明确失败，不要删掉函数让链接期出错。
4. 条件编译的守卫要完整：`#if defined(_WIN32) && !defined(__MINGW32__)` 而非只 `#ifdef _WIN32`，因为 MinGW 也定义 `_WIN32` 但没有 MSVC 的运行时/资源机制。
5. 跨平台类型边界用 `S_CW2T` / `S_CT2W` / `S_CA2T` / `S_CT2A`，不要memcpy UTF-16 和 UTF-32。

## 资源索引的跨平台一致性

`resource.h` / `uires.idx` 由 uiresbuilder 生成，在所有平台共用。新增资源（图片、skin、语言包、布局）后重新生成，确认：
- `R.id.*` / `R.string.*` 数组在入口 `InitXmlNamedID` 注册
- Apple bundle / Windows PE / Linux 文件目录三处都能解析资源 ID
- 资源路径的相对关系（`kPath_SysRes`、`kPath_AppRes`）按平台设置正确

## 验证纪律

- 每个目标平台单独构建——一个平台编译通过不代表其他平台通过。
- `gtest_add_tests` 扫源码文本，`#ifndef _WIN32` 包住的用例在 Windows 上仍会注册，但二进制里没有，`--gtest_filter` 匹配 0 条时 gtest 返回 0、CTest 报 Passed——这类用例的通过证据只能来自真正编译到的平台（根 `AGENTS.md` 明确写了这点）。
- GUI 行为（像素、真实输入、窗口事件派发）无头测试覆盖不到，需人工或 GUI 烟测，并如实标注未覆盖范围。
