# soui4_c — SOUI 的二进制 C ABI 重导出层

SOUI 原有的 `SOUI/include/interface/capi/` 头文件保留宏 API，并直接合并进了对应的
`SOUI_CAPI` 二进制 C ABI 函数声明；构建工具、实现和自检放在
`capi-export/tools/`。Windows 生成 `soui4_c.dll` + `soui4_c.lib`。
它把 SOUI 的 COM 式 C++ 接口按方法逐个重导出为扁平 `extern "C"` 函数，供其他语言
（C、C#、Python ctypes、Rust 等）或独立 C 运行库调用。

## 文件结构

| 路径 | 说明 |
| --- | --- |
| `../../SOUI/include/interface/capi/*-capi.h` | 原接口宏 + 生成的 C ABI 函数声明（标记块），保持 C89 风格注释、固定宽度类型、不依赖 windows.h |
| `../../SOUI/include/interface/capi/soui-capi.h` | 原总入口 + 公共类型/回调/版本接口及基础接口声明 |
| 构建目录 `generated/<name>-capi.cpp` | 配置时由脚本生成的接口方法包装实现，与 `interface/capi/<name>-capi.h` 一一对应（不入库） |
| `../../SOUI/include/interface/capi/soui_capi_support.{h,cpp}` | 内部辅助：UTF-8 与原生宽字符转换、结构体值转换、TLS 返回串缓冲 |
| `../../SOUI/include/interface/capi/soui_capi_global.cpp` | 版本、组件加载、全局 C 入口（`CreateSouiFactory` 等） |
| `../../SOUI/include/interface/capi/soui_capi_prelude.h` | 生成的头文件包含清单（SOUI 接口头） |
| `generate_capi.py` | 生成器：解析接口头、将导出函数声明合并进 `interface/capi` 对应头，并生成全部包装实现 |
| `selftest/soui_capi_selftest.c` | 跨平台纯 C 自检 |
| `../../demos/capi-demo/` | 纯 C 示例：创建 App、加载资源、宿主窗口、C 回调并运行消息循环 |

```c
#include <interface/capi/soui-capi.h>
```

`interface/capi/` 原有宏内容保持不变，生成器只添加 `#include "soui-capi.h"` 与
首尾带 `BEGIN/END SOUI C ABI EXPORT DECLARATIONS (generated)` 标记的声明块；
原 `capi/` 未覆盖的接口并入对应同类文件（基础接口进 `soui-capi.h`，
网络/WebSocket 进 `SHttpClient-capi.h`，滤镜进 `SRender-capi.h` 等），不再生成额外头文件。

## 导出规模

- 解析 `SOUI/include/interface` 与 `utilities/include/interface` 下 151 个接口：
  2472 个接口自己声明的方法 + 28 个未在派生接口中重复声明的继承方法 = 每个接口
  按完整方法集合生成 2500 个包装；另加 9 个全局入口（`soui_capi_version`、
  `soui_component_load`、`soui_CreateSouiFactory`、`soui_SMessageBox` 等）。
- 公共头共声明 2509 个 `SOUI_CAPI` 符号；`soui4_c.dll` 的 PE 导出表与之逐一对应
  （可用 `dumpbin /EXPORTS build/bin/soui4_c.dll` 验证，无非 `soui_` 导出）。

## 约定

- 接口指针映射为不透明句柄：`IWindow *` → `soui_IWindow *`；引用计数语义不变，
  创建/返回句柄归调用方，用完调用对应的 `soui_IXxx_Release`（或
  `soui_IObjRef_Release((soui_IObjRef *)h)`）。
- 函数统一使用 `extern "C"`、`SOUI_CAPI_CALL`（Windows 下 `__cdecl`）。
- 宽字符（`LPCWSTR`/`LPCTSTR`/`const wchar_t *`）输入参数在公共 ABI 中统一为
  UTF-8 `const char *`，包装内转换为 SOUI 的宽字符串。
- 返回宽字符串的接口（`LPCWSTR`/`LPCTSTR`/`BSTR`/`wchar_t *`）返回线程局部
  的 UTF-8 缓冲（每线程 8 个 4KB 槽轮换），在下一次同线程取字符串前有效。
- 宽字符输出缓冲参数（`TCHAR *`/`LPTSTR`/`wchar_t *` 配原有 `int` 长度参数，或
  `wchar_t buf[N]`）在公共 ABI 中变为 UTF-8 `char *` 缓冲：原长度参数按字节容量解释；
  固定数组参数在最前追加 `soui_uint32 <name>_cap`。输出超出容量时截断并保证 NUL 结尾。
- `char *` / `LPCSTR` 参数与返回值保持原样透传（不额外做编码转换）。
- `BSTR` 输入由公共 `const char *` UTF-8 分配临时 BSTR，调用后释放；`BSTR *` 输出
  为 `void **`（调用方获得原生 BSTR）。
- 未知结构体指针（`LOGFONT *`、`SCROLLINFO *` 以外未建模的 `void *` 形态）以
  `void *` / `const void *` 透传；`POINT`/`RECT`/`SIZE`/`GUID`/`MSG`/`fPoint`/
  `SCROLLINFO` 以及 WebSocket 选项结构体在公共头中有等价布局定义（`soui_rect` 等）。
- 字符串、接口回调（`FunCallback` 等）使用公共头中的 `soui_*` 回调 typedef；
  含宽字符串参数或无法安全改签名的回调（`FunCreateObject`、`EnumResCallback`、
  `EnumFileCallback`）以 `void *` 透传原始函数指针。
- `WPARAM`/`LPARAM` 等指针宽度整数为固定宽度 `soui_uintptr`/`soui_intptr`；注意
  `SResProviderFiles::Init` 这类通过 `WPARAM` 传原生字符串指针的接口需传原生宽字符串
  指针的数值（见示例 `L"uires"`）。
- 枚举类型在公共头中为 `typedef soui_int32 soui_<原类型名>`，并生成带
  `SOUI_<枚举类型>_<成员>` 前缀的数值宏常量。
- 每个接口按它自己声明的 + 继承得到的方法都生成包装，所以派生句柄（如
  `soui_IWindow *`）可以直接调用继承来的 `soui_IWindow_Release`
  等基接口方法；也可以强转到基接口句柄（如 `soui_IObject *`）调用基接口包装。

## 构建与验证

在本机（Windows x64 / MSVC 2022 / Debug）：

```powershell
# 配置（首次或 CMakeLists 变化后自动重配）
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug `
      -DSOUI_BUILD_GAMES=OFF -DSOUI_BUILD_TOOLS=OFF
cmake --build build --target demo2
cmake --build build --target soui4_c
cmake --build build --target capi-demo
```

已实际执行：

- `cmake --build build --target demo2`：原有纯 C demo2 构建通过（938 个目标）。
- `cmake --build build --target soui4_c`：生成 `build/bin/soui4_c.dll`。
- `cmake --build build --target capi-demo`：生成 `build/bin/capi-demo.exe`。
- `build/bin/capi-demo.exe --smoke`：创建工厂/组件/App/资源/宿主窗口，运行消息循环，
  1.5 秒后自动 `WM_CLOSE`，退出码 0。

重新生成绑定（修改接口头或 `generate_capi.py` 后）：

```powershell
python capi-export/tools/generate_capi.py
```

注意：头文件声明块与 `capi/soui_capi_prelude.h` 随仓库提交，手动运行上面的命令可刷新；
CMake 配置时会用 `generate_capi.py --impl-dir <build>/generated --no-headers` 在构建目录
自动生成实现文件，无需把生成代码入库。生成器只依赖 Python 3 标准库。

## 静态库（`.lib` / `.a`）

默认的 `soui4_c` 是共享库，Windows 下的 `soui4_c.lib` 只是 DLL 导入库。
要产出静态归档，在配置时加 `-DSOUI_BUILD_C_API_STATIC=ON`：

```powershell
# 仅把 C 包装层编成静态库（仍依赖 soui4/utilities4 动态库）：
cmake -S . -B build-static -G Ninja -DCMAKE_BUILD_TYPE=Debug `
      -DSOUI_BUILD_C_API_STATIC=ON `
      -DSOUI_BUILD_GAMES=OFF -DSOUI_BUILD_TOOLS=OFF

# 完全静态 C API（包装层 + 内核 + 组件都进静态库，消费方无需 SOUI DLL）：
cmake -S . -B build-static -G Ninja -DCMAKE_BUILD_TYPE=Debug `
      -DSOUI_BUILD_C_API_STATIC=ON `
      -DSOUI_ENABLE_CORE_LIB=ON -DSOUI_ENABLE_COM_LIB=ON `
      -DSOUI_BUILD_GAMES=OFF -DSOUI_BUILD_TOOLS=OFF

cmake --build build-static --target soui4_c capi-demo --parallel
build-static\bin\capi-demo.exe --self-test
```

- Windows 输出 `bin/soui4_c.lib`（静态归档）；非 Windows 输出 `bin/libsoui4_c.a`。
- 静态归档不会定义 `SOUI_CAPI_EXPORTS`；公共头通过 `SOUI_CAPI_STATIC` 让
  `SOUI_CAPI` 展开为空。链接 CMake 目标 `soui4_c` 会自动继承该定义；
  手动链接 `soui4_c.lib/.a` 时需自行传 `-DSOUI_CAPI_STATIC`（MSVC：`/DSOUI_CAPI_STATIC`）。
- 完全静态模式下，组件以静态库编入（`SOUI_ENABLE_COM_LIB=ON`），
  `soui_component_load` 的动态 `LoadLibrary` 路径没有对应 DLL；此时请直接使用
  `CreateSouiFactory`/静态组件工厂（`capi-demo.exe --self-test` 只验证最小静态链接）。
- `SOUI_BUILD_C_API_STATIC=ON` 但内核仍为共享时，得到的是“静态包装层 + 动态内核”，
  运行时依旧需要 `soui4.dll`/`utilities4.dll`。
- 跨平台纯 C 自检目标：`soui_capi_selftest`（`EXCLUDE_FROM_ALL`，CI 显式构建）。
  静态构建后可复制到隔离目录运行，例如：

  ```bash
  cmake --build build-static --target soui4_c soui_capi_selftest --parallel 4
  cp build-static/bin/soui_capi_selftest /tmp/ && (cd /tmp && ./soui_capi_selftest)
  ```

  它只验证版本接口与 `soui_CreateSouiFactory`/释放，不依赖窗口系统或资源 DLL；
  Windows 下 `capi-demo.exe --self-test` 额外验证静态可执行文件链接。

## 已知边界

- 未做 ABI 版本化函数表/`.def` 白名单：当前仅 1 个 ABI 版本（`soui_capi_version() == 1`），
  后续只应新增符号，不修改既有签名或结构体布局。
- 未在本机构建 32 位/x86、Linux/macOS 产物；非 Windows 路径使用
  `-fvisibility=hidden` + `SOUI_CAPI` 可见性属性导出，仍建议在目标平台跑导出符号检查。
- 未为其他语言生成绑定文件；公共头本身可被 cbindgen/ctypes/Clang 解析。
