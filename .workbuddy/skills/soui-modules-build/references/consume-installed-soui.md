# 消费已安装的 SOUI：find_package、ABI 对齐与部署

## 事实来源

- `wizard/CmakeApp/CMakeLists.txt`（官方新工程模板）
- `__cmake/soui4-config.cmake.in`（生成的 package config、`soui::all`）
- `__cmake/soui4.pc.in` / 根 `CMakeLists.txt:363-376`（pkg-config）
- `config/build.cfg.in`、`__cmake/internal_utils.cmake`（ABI 字段来源）
- `demos/demo/CMakeLists.txt:63-94`（macOS bundle 与 DLL 复制）

## 最小外部工程 CMake

```cmake
cmake_minimum_required(VERSION 3.16)
project(my_soui_app)

# Windows：沿用 SOUI4_INSTALL_32 / SOUI4_INSTALL_64 环境变量；
# 其他平台交给 find_package 的标准搜索路径，或显式 -DSOUI_INSTALL_DIR=...
if(CMAKE_SYSTEM_NAME MATCHES "Windows")
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    file(TO_CMAKE_PATH "$ENV{SOUI4_INSTALL_32}" SOUI_INSTALL_DIR)
  else()
    file(TO_CMAKE_PATH "$ENV{SOUI4_INSTALL_64}" SOUI_INSTALL_DIR)
  endif()
endif()

find_package(soui4 REQUIRED)
if(NOT SOUI_INSTALL_DIR)
  set(SOUI_INSTALL_DIR "${SOUI_PREFIX}")
endif()

include_directories(${SOUI_INCLUDE_DIRS})
link_directories(${SOUI_LIBRARY_DIRS})

# Windows 下读安装目录里的 build.cfg，保证编译开关与库一致
include(${SOUI_PREFIX}/__cmake/internal_utils.cmake)
include(${SOUI_PREFIX}/__cmake/global.cmake)
readSettingFile(${SOUI_ROOT}/include/config/build.cfg UNICODE "1" SOUI_USE_UNICODE)
readSettingFile(${SOUI_ROOT}/include/config/build.cfg WCHAR "1" SOUI_WCHAR_AS_DEFAULT)
readSettingFile(${SOUI_ROOT}/include/config/build.cfg MT "0" SOUI_SHARED_CRT)
readSettingFile(${SOUI_ROOT}/include/config/build.cfg SUPPORT_XP "1" SOUI_XP_TOOLSET)
config_compiler_and_linker()

add_soui_exe(my_app WIN32 main.cpp)
target_link_libraries(my_app soui::all)
```

`wizard/CmakeApp/CMakeLists.txt` 里 `readSettingFile` + `config_compiler_and_linker()` 只在 Windows 分支调用；但 `build.cfg` 本身在非 Windows 构建也会生成并安装，值得在 ABI 排查时读一下。

## build.cfg 里的字段

`config/build.cfg.in` 由 `internal_utils.cmake` 的 `BUILD_CONF_*` 生成：

| 字段 | 来源选项 | 影响 |
| --- | --- | --- |
| `UNICODE` | `SOUI_USE_UNICODE` | `UNICODE/_UNICODE` 与 `_MBCS`，影响 `TCHAR` / 字符串转换 |
| `WCHAR` | `SOUI_WCHAR_AS_DEFAULT` | MSVC `/Zc:wchar_t-`，影响 ABI |
| `MT` | `SOUI_SHARED_CRT` | `/MT` 还是 `/MD`，跨 DLL 边界传 CRT 对象必须一致 |
| `SUPPORT_XP` | `SOUI_XP_TOOLSET` | `_USING_V110_SDK71_` |
| `SOUI_ENABLE_CORE_LIB` | 同名选项 | 内核是 DLL 还是静态 |
| `SOUI_ENABLE_COM_LIB` | 同名选项 | 组件是 DLL 还是静态 |

`readSettingFile` 在 `global.cmake:34-57`，注意它对 `MT` 键会**取反**（cfg 里 MT=1 表示静态 CRT，读出来赋给 `SOUI_SHARED_CRT` 时变成 0）。不要自己手写反向逻辑。

## soui::all 是什么

`soui4-config.cmake.in:90-127` 为每个 `SOUI_PUBLIC_LIBS` 成员创建 `soui::<name>` 导入目标（已存在同名 target 则建 ALIAS），再构造 `soui::all` INTERFACE 目标：

- Unix：`target_link_libraries(soui::all INTERFACE "LINKER:--start-group" ${targets} "LINKER:--end-group")`，解决静态全链接时 `soui4` ↔ `swinx` 的循环依赖；DLL 形态下这层包裹无害。
- Windows：按构建时确定的有序列表链接。

`SOUI_LIBRARIES` 变量是扁平列表，适合不用 imported target 的老工程；新工程优先 `soui::all`。

`pkg-config` 产物 `soui4.pc` 由 `SOUI_PC_LIBS` 生成，供非 CMake 构建使用；库目录取当前 `CMAKE_BUILD_TYPE`，多配置生成器按 `Release` 写。

## 部署

- **Windows DLL 形态**：所有 `soui4` / `utilities4` / `render-*` / `imgdecoder-*` / `translator` / `log4z` / `taskloop` 等 DLL 放到 exe 同目录。`wizard/CmakeApp` 用 POST_BUILD 把 `${SOUI_ROOT}/bin/$<CONFIG>` 整个目录拷到目标输出目录。
- **Linux**：`SO` 放 exe 同目录；根 CMake 设置了 `INSTALL_RPATH $ORIGIN`，`soui::all` 的导入目标也能找到。
- **macOS / iOS**：动态库放进 `.app/Contents/Frameworks`（iOS 是 `.app/Frameworks`），用 `copy_frameworks_to_bundle()` 或 `copy_targets_to_bundle()`；`add_soui_exe()` 已设置 `@executable_path/../Frameworks` 等 rpath。
- **静态形态**：没有 DLL 拷贝步骤，但要确认 `COM_DEP_LIBS` / `SWINX_DEP_LIBS` 都在 `soui::all` 里；否则直到运行期才会暴露为缺符号。

## 常见的"找到包但跑不起来"

1. `find_package(soui4)` 找到了 32 位安装而工程是 64 位（或反之）：Windows 下按指针宽度选 `SOUI4_INSTALL_32` / `SOUI4_INSTALL_64`。
2. 编译选项与 `build.cfg` 不一致：`TCHAR` 宽度、CRT 模式、wchar_t 是否内置类型 mismatch，典型现象是字符串乱码或跨模块 new/delete 崩。
3. 只链了 `soui4` 没链组件：静态形态下 `SComMgr2::Create*` 报告找不到工厂；DLL 形态下报加载模块失败。
4. macOS 只拷了主 DLL 没拷组件 dylib：`CreateRender_Skia` 静默返回 `FALSE`，`DoConfig` 返回失败。
5. 资源没有随安装拷贝：`wizard/CmakeApp` 同时复制 `${SOUI_ROOT}/resources/*` 到 `data`，`uires` 到 `data/uires`；少一个都会导致 `DoConfig` 加载资源失败。
