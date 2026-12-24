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

### 1. VS2013 及以下版本兼容性

VS2013 及以下版本不支持 WebSocket 模块，如果需要使用该功能，请升级到 VS2015 或更高版本。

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