# SOUI4 构建指南

SOUI4 是一个轻量级的跨平台客户端开发框架，核心编译后体积约 1MB，支持 Windows、Linux 和 macOS 平台。

## 环境准备

### Windows

1. **CMake**：版本 3.16 或更高，从 [CMake 官网](https://cmake.org/download/) 下载
2. **Git**：用于克隆项目及子模块
3. **编译器**：
   - Visual Studio 2019 或更高版本，或
   - MinGW-w64 (推荐使用 MSYS2 提供的版本)
4. **可选工具**：
   - Visual Studio Code 或 Visual Studio
   - Python (用于某些辅助脚本)

### Linux

1. **基础构建工具**：
   ```bash
   # Ubuntu/Debian
   sudo apt install cmake git build-essential libxcb1-dev libxcb-render0-dev libgl1-mesa-dev freeglut3-dev uuid-dev libasound2-dev pkg-config
   
   # CentOS/RHEL/Fedora
   sudo yum install cmake git  build-essential libxcb-devel xcb-util-renderutil-devel mesa-libGL-devel libuuid-devel pkg-config
   ```

2. **可选工具**：
   - Ninja (更快的构建系统)

### macOS

1. **基础构建工具**：
   ```bash
   # 安装 Homebrew (如果尚未安装)
   /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
   
   # 安装必要工具
   brew tap homebrew/core && brew tap homebrew/cask
   brew install cmake ninja pkgconf glfw3 glew
   ```

## 获取源码

```bash
git clone https://gitee.com/setoutsoft/soui4.git
cd soui4
git submodule update --init
```

> **注意**：确保子模块正确初始化，特别是 swinx 子模块，否则 Linux/macOS 构建会失败。

## CMake 配置选项

所有选项都在根 `CMakeLists.txt` 或 `__cmake/component-options.cmake` 中通过 `option()` 定义，配置后可在 `CMakeCache.txt` 中查看和修改；修改后重新运行配置即可生效。

### 构建目标与库形态

| 参数 | 默认 | 作用 |
| --- | --- | --- |
| `SOUI_BUILD_DEMOS` | ON | 构建 `demos/` 下的示例程序（包含 `demo2`、`capi-demo` 等） |
| `SOUI_BUILD_GAMES` | ON | 构建 `games/` 下的游戏示例 |
| `SOUI_BUILD_TOOLS` | ON | 构建 `tools/` 下的工具，例如 `uiresbuilder` |
| `SOUI_BUILD_C_API` | ON | 构建 C ABI 重导出库 `soui4_c` |
| `SOUI_BUILD_C_API_STATIC` | OFF | 将 `soui4_c` 编译为静态库而不是动态库；ON 时公共头使用 `SOUI_CAPI_STATIC` 定义，不再标记 `dllimport`（CMake 目标自动传播该宏） |
| `SOUI_ENABLE_CORE_LIB` | OFF | ON 时将 `soui4`、`utilities4`、`swinx` 编译为静态库（`LIB_CORE`）；OFF 时为动态库（`DLL_CORE`） |
| `SOUI_ENABLE_COM_LIB` | OFF | ON 时将各组件（渲染/图片解码/资源提供器/脚本等）编译为静态库（`LIB_SOUI_COM`）；OFF 时为动态库（`DLL_SOUI_COM`） |

### 编译工具链与 ABI

| 参数 | 默认 | 作用 |
| --- | --- | --- |
| `CMAKE_BUILD_TYPE` | Release | 构建配置：`Debug` / `Release` / `RelWithDebInfo` |
| `SOUI_SHARED_CRT` | ON | MSVC 下使用 `/MD`（共享 CRT）；OFF 时使用 `/MT`，跨 DLL 传 CRT 对象时需全链路一致 |
| `SOUI_USE_UNICODE` | Windows ON，其他平台 OFF | 是否定义 `UNICODE`/`_UNICODE` |
| `SOUI_WCHAR_AS_DEFAULT` | ON | 与 `wchar_t` 作为内部字符类型相关的 ABI 开关；关闭时会影响内部字符处理设置 |
| `SOUI_XP_TOOLSET` | ON | 允许 XP 工具集/兼容配置（按编译器与平台裁剪） |
| `SOUI_ENABLE_SPECTRE` | OFF | 启用 Spectre 缓解编译选项 |
| `SOUI_INSTALL_PDB` | ON | MSVC 构建时将 DLL/EXE 的链接期 PDB 安装到 `bin/<CONFIG>` |
| `SOUI_BUILD_WS` | 子模块存在时 ON | 构建 WebSocket 模块；缺 `third-part/libwebsockets` 时自动 OFF |
| `SOUI_BUILD_RICHEDIT` | Windows OFF，其他平台 ON | 是否编译源码内的 `richedit41` |
| `SOUI_EDIT_LITE` | OFF | 使用轻量自实现 `<edit>` 替代 RichEdit 编辑控件（开启后自动关闭 `SOUI_BUILD_RICHEDIT`） |
| `SOUI_ENABLE_RELOAD` | OFF | 启用宿主窗口 F5 重载布局调试热键（库侧开关） |
| `SOUI_ENABLE_SVG` | ON | 启用 SVG 支持 |
| `SOUI_ENABLE_ACC` | OFF | 启用无障碍/MSAA 支持 |
| `SOUI_ENABLE_SPY` | OFF | 启用 `SWndSpy` 窗口调试能力（仅 Windows） |
| `SOUI_MINI` | OFF | 能力减法模式：对标 SOUI2 基础功能，关闭扩展能力，面向单文件全静态小体积发布（详见下文） |

### 组件开关

下列组件开关默认均为 ON，可用 `-DSOUI_BUILD_<名称>=OFF` 关闭对应模块（`components/CMakeLists.txt` 会按平台裁剪）：

- 图片/渲染：`IMGDECODER_STB`、`IMGDECODER_WIC`、`IMGDECODER_GDIP`、`RENDER_GDI`、`RENDER_D2D`、`RENDER_SKIA`
- 资源/系统：`RES_IPC`、`RES_7ZIP`、`RES_ZIP`、`LOG4Z`、`TASKLOOP`、`NETWORK`、`WS`
- 脚本/翻译/HTTP：`SCRIPT_LUA`、`TRANSLATOR`、`HTTPCLIENT`

### 常用形态组合

```powershell
# 默认形态：内核 DLL + 组件 DLL；C API 为 soui4_c.dll + 导入库 soui4_c.lib
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release

# 仅 C 包装层静态：仍依赖内核/组件 DLL
cmake -S . -B build-capi-static -G Ninja -DCMAKE_BUILD_TYPE=Release `
      -DSOUI_BUILD_C_API_STATIC=ON

# 全静态：C 包装层 + 内核 + 组件都进入静态库
cmake -S . -B build-static -G Ninja -DCMAKE_BUILD_TYPE=Release `
      -DSOUI_BUILD_C_API_STATIC=ON `
      -DSOUI_ENABLE_CORE_LIB=ON -DSOUI_ENABLE_COM_LIB=ON
```

C API 库的详细用法、导出约定和静态链接注意事项见 `capi-export/tools/README.md`。

### SOUI_MINI 轻量模式（能力减法）

全静态发布时，默认配置会把 SOUI4 的全部扩展能力（Skia/D2D 渲染、7z/Lua/网络/WebSocket/HTTP/日志/任务循环/IPC/翻译、扩展控件库、Scintilla、C API 等）一并链入，单文件体积偏大。`-DSOUI_MINI=ON` 由 CMake 统一做减法，只保留对标 SOUI2 的基础能力；组件开关同时放开给用户按需选择：

| 分类 | mini 模式默认保留 | mini 模式默认关闭（可选开启） |
| --- | --- | --- |
| 内核 | `soui4` 基础窗口/布局/皮肤/资源管理，基础控件（`window`/`panel`/`static`/`button`/`edit`/`image`/`progress`/`check`/`radio`/`link`/`scroll`/`caption`/`tabctrl`/`listview`/`split`/`combobox`/`menubar` 等 32 类，经业务层传入的 mini 注册器 `SObjectMiniRegister` 注册） | SOUI4 新增的高级控件（`dockbar`/`rebar`/`toolbar`/`switch`/`modalview`/`stackview` 等）、复杂列表/树/日期控件、ActiveX、MSAA、F5 重载、XML 动画 |
| 组件 | `imgdecoder-stb`（仅 PNG/APNG 解码）、`render-gdi`、`resprovider-zip` | `SOUI_BUILD_*` 可选组件：`IMGDECODER_WIC`/`GDIP`、`RENDER_SKIA`/`D2D`、`RES_7ZIP`/`IPC`、`SCRIPT_LUA`、`TRANSLATOR`、`LOG4Z`、`TASKLOOP`、`HTTPCLIENT`、`NETWORK`、`WS` |
| 编辑框 | Windows：常规 `<edit>` 走系统 RichEdit（`SEdit`→`SRichEdit`，运行时加载 `Msftedit.dll`） | 非 Windows：`SOUI_EDIT_LITE=ON`，使用轻量 `SEditLite` |
| 扩展 | `utilities4`、PE/文件/ZIP 资源加载、命名字体/皮肤/样式表 | `controls.extend`（`ExtendCtrls`）、`soui4_c`、tools、games、除 `mini-demo` 外的 demos、未启用组件对应的第三方库 |

打开 `SOUI_MINI` 后 CMake 会自动收敛以下选项（无需手工逐项指定）：`SOUI_ENABLE_CORE_LIB=ON`、`SOUI_ENABLE_COM_LIB=ON`、`SOUI_SHARED_CRT=OFF`（MSVC `/MT`）、`SOUI_BUILD_RICHEDIT=OFF`、`SOUI_ENABLE_SVG/ACC/SPY/RELOAD=OFF`。Windows 下 `SOUI_EDIT_LITE=OFF`（走系统 RichEdit），非 Windows 强制 `SOUI_EDIT_LITE=ON`。组件开关默认为 `IMGDECODER_STB`/`RENDER_GDI`/`RES_ZIP` 开启，其余 13 项默认关闭但可覆盖；开关值通过生成的 `config.h` 导出为 `SOUI_BUILD_*` 宏，驱动 `com-cfg.h`/`commgr2.h` 的 `#pragma comment(lib)`、`SComMgr`/`SComMgr2` 与 `SCOM_MASK`，并在 `third-part/CMakeLists.txt` 中按条件加入 `7z`/`lua-54`/`skia`/`openssl-cmake`/`libcurl`/`libwebsockets`。组件均为静态库，链接器按引用抽取：未启用不编译，启用但未被代码引用不进入 exe（VS2008 x86 实测 `TASKLOOP=ON` 时体积与默认完全一致；`LOG4Z=ON` 时因 `SAppCfg` 引用 `CreateLog4z` 而按需链入，约 +58 KB）。MSVC 额外启用 `/O1 /Ob1 /Gy /GL /GR-` 与链接 `/INCREMENTAL:NO /OPT:REF /OPT:ICF /LTCG`（`/GR-` 关闭 C++ RTTI，SOUI 用自省 `IsClass`/`sobj_cast` 不依赖 RTTI），非 MSVC 启用 `-Os -ffunction-sections -fdata-sections -Wl,--gc-sections -s`。

```powershell
# MSVC x64：单文件全静态构建 mini-demo 并验证体积
cmake -S . -B build-mini -G "Visual Studio 17 2022" -A x64 -DSOUI_MINI=ON
cmake --build build-mini --config Release --target mini-demo
Get-Item build-mini/bin/Release/mini-demo.exe | Select-Object Length
# 可选运行自检（创建完整窗口树后自动关闭，正常退出码 0）
build-mini/bin/Release/mini-demo.exe --smoke
# 可选：按需开启组件（示例）
cmake -S . -B build-mini -DSOUI_MINI=ON -DSOUI_BUILD_TASKLOOP=ON
```

实测（Release / `/MT` / 单文件静态 / 默认组件配置）：

| 工具链 / 架构 | `mini-demo.exe` 体积 | 约合 | 导入表 | `--smoke` |
| --- | --- | --- | --- | --- |
| VS2022 17.14 x64（CMake 4.2.1） | 1,467,392 字节 | 1.40 MiB | 仅系统 DLL | 退出码 0 |
| VS2008 SP1 x86（CMake 3.18.4） | 1,127,424 字节 | 1.08 MiB | 仅系统 DLL | 退出码 0 |
| VS2008 SP1 x64（CMake 3.18.4） | 1,515,008 字节 | 1.45 MiB | 仅系统 DLL | 退出码 0 |

三套产物均低于 1.5 MB，导入表仅含系统 DLL（无 `MSVCR90`/`MSVCP90`/`VCRUNTIME`，无第三方 DLL；`gdiplus.dll` 为 SVG 矢量绘制所需；不静态导入 `msftedit.dll`——RichEdit 文本服务在运行时加载）。体积会随编译器版本与配置略有浮动；MinGW 下静态链接 libstdc++ 时由于 CRT 较大，体积会高于 MSVC。

`mini-demo` 界面（760×600，dp 单位，无系统边框）用于直观展示 mini 模式的能力边界：顶部 `<caption>` 标题栏（含 SVG Logo、标题、chip 标签与 `×` 关闭按钮，支持拖动与双击最大化/还原，关闭按钮 `id=1` 由宿主 `EVENT_ID_COMMAND(1, OnClose)` 响应），主体为 `<tabctrl>` 三页签——「基础控件」（四态按钮、复选/单选 SVG 8 态精灵、滑块/进度联动、系统 RichEdit 编辑框）、「MVC 列表」（`<listview>` + `SAdapterBase` 适配器，行模板填充头像/名称/说明/进度/状态，支持选中高亮、打乱顺序、追加一行并滚动到新行）与「组件选项」（12 个可选组件说明）；右侧为能力覆盖卡片与运行时读取自身 exe 体积的 HUD（与 1.50 MiB 预算对比），底部为能力/组件说明条。图片资源全部为 SVG（nanosvg + GDI+ 矢量绘制，高分屏无锯齿）；支持 DPI 缩放——启动前动态开启 `SetProcessDPIAware`，按系统 DPI 调用 `SHostWnd::SetScale` 重排，可用环境变量 `MINI_DEMO_SCALE`（50–400）覆盖系统 DPI 验证。x86/x64 下页签切换、MVC 行选中与追加、RichEdit 输入、按钮计数、滑块拖动、复选/单选切换、关闭按钮退出与 HUD 数值均实测正常。控件注册表由业务层决定——`mini.cpp` 构造 `SApplication` 时传入框架提供的 `SObjectMiniRegister`（只注册 32 类基础控件，可再派生扩展），内核 `SObjectDefaultRegister::RegisterWindows` 不再按 mini 裁剪。被裁功能逐项清单、保留能力表、组件按需链接口径与界面编写注意点见 `doc/SOUI-MINI裁剪说明.md`。

## Windows 构建

### 使用 Visual Studio

```bash
mkdir build && cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

### 使用 MinGW

```bash
mkdir build && cd build
cmake .. -G "MinGW Makefiles"
make -j8
```

### 使用 Ninja (更快的构建)

```bash
mkdir build && cd build
cmake .. -G "Ninja" -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

## Linux/macOS 构建

```bash
# Linux
git submodule update --init
mkdir build && cd build
cmake .. && make -j8

# macOS
git submodule update --init
mkdir build && cd build
cmake .. -G Ninja && cmake --build .
```

## 交叉编译

### Linux ARM 32位交叉编译

```bash
# 安装交叉编译工具链
sudo apt install gcc-arm-linux-gnueabihf

# 创建工具链文件 arm-toolchain.cmake
cat > arm-toolchain.cmake << EOF
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER arm-linux-gnueabihf-gcc)
set(CMAKE_CXX_COMPILER arm-linux-gnueabihf-g++)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
EOF

# 配置和构建
mkdir build-arm && cd build-arm
cmake .. -DCMAKE_TOOLCHAIN_FILE=../arm-toolchain.cmake
make -j8
```

## 使用 CMake GUI (Windows)

1. 运行 CMake GUI
2. 设置源码目录为 SOUI4 根目录
3. 设置构建目录 (例如 build)
4. 点击 Configure，选择生成器 (如 Visual Studio 16 2019)
5. 根据需要调整选项
6. 点击 Generate 生成项目文件
7. 点击 Open Project 打开项目

## 构建输出

构建完成后，输出文件位于构建目录的 `bin/`（如 `build/bin/`）：

- **Windows**：可执行文件与 DLL 位于 `bin/`；C API 共享构建同时产出导入库 `soui4_c.lib`，静态构建产出静态归档 `soui4_c.lib`；完整安装布局为 `bin/<CONFIG>` / `lib/<CONFIG>`
- **Linux/macOS**：可执行文件、共享库与静态库位于构建目录的对应输出目录；静态 C API 归档名为 `libsoui4_c.a`
- **安装**（`cmake --install build --config Release`）：运行时文件到 `bin/<CONFIG>`，库文件到 `lib/<CONFIG>`

## 常见问题

### 1. VS2008 及以上版本兼容性

WebSocket 模块支持 VS2008 或更高版本。

### 2. MSYS 环境问题

在 MSYS 环境下，CMake 会错误地检测系统为 Linux，项目会自动覆盖系统识别为 Windows。

### 3. swinx 子模块

swinx 子模块必须正确初始化，否则 Linux/macOS 构建会失败。使用以下命令确保初始化：

```bash
git submodule update --init --recursive
```

## 部署

### Windows 部署

- 将生成的二进制文件和资源文件（fonts、themes、scripts）打包发布
- 注意 CRT 运行时依赖（静态/动态链接配置）

### Linux/macOS 部署

- 链接 swinx 库以提供 Windows API 兼容层
- 确保必要的运行时库已安装

## 调试配置

SOUI4 支持标准的 C++ 调试工具：

- **Windows**: Visual Studio 调试器或 CDB
- **Linux**: GDB
- **macOS**: LLDB

在构建时使用 Debug 配置以包含调试信息：

```bash
cmake -DCMAKE_BUILD_TYPE=Debug ..
```