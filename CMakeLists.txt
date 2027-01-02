cmake_minimum_required(VERSION 3.16)
project(SOUI4)

# Register the project's repeatable unit, integration and core E2E checks.
# Test targets are added by their own CMakeLists.txt files below.
enable_testing()

file(STRINGS  SOUI/include/soui-version.h ver_h_contents REGEX "^#define SOUI_VER[0-9]+ [0-9]+$")

foreach(line IN LISTS ver_h_contents) 
    string(REGEX MATCH "SOUI_VER([0-9]+) ([0-9]+)" match "${line}")
    if(match)
        set(SOUI_VER${CMAKE_MATCH_1} ${CMAKE_MATCH_2})
    endif()
endforeach()

message(STATUS "SOUI_VER: ${SOUI_VER1}.${SOUI_VER2}.${SOUI_VER3}.${SOUI_VER4}")
message(STATUS "install prefix=${CMAKE_INSTALL_PREFIX}")
# 支持的构建配置由 __cmake/global.cmake 统一声明（Debug / Release / RelWithDebInfo）。
# 这里不要再 set(CMAKE_CONFIGURATION_TYPES ...)：普通变量会遮蔽 global.cmake 写入的缓存值，
# 多配置生成器（Visual Studio / Xcode）生成的工程里就只剩 Debug/Release，选不到 RelWithDebInfo。
if(NOT CMAKE_BUILD_TYPE)
set(CMAKE_BUILD_TYPE "Release")
endif()
message(STATUS "build type is ${CMAKE_BUILD_TYPE}")
set (CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${PROJECT_SOURCE_DIR}/__cmake/")
include(__cmake/internal_utils.cmake)

set(BUILD_FOR_ARM OFF)
detectArmTarget(BUILD_FOR_ARM)
message(STATUS "BUILD_FOR_ARM: ${BUILD_FOR_ARM}")

if (CMAKE_SYSTEM_NAME STREQUAL "MSYS")
    message(STATUS "Overriding incorrect Linux detection for MSYS")
    set(CMAKE_SYSTEM_NAME Windows CACHE STRING "Target system" FORCE)
endif()
if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND MINGW)
    message(STATUS "Overriding incorrect Linux detection for MINGW")
    set(CMAKE_SYSTEM_NAME Windows CACHE STRING "Target system" FORCE)
endif()
if (CMAKE_SYSTEM_NAME MATCHES "OHOS|OpenHarmony|HarmonyOS")
    set(IS_OHOS ON)
else()
    set(IS_OHOS OFF)
endif()
message(STATUS "IS_OHOS: ${IS_OHOS}")

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
if (CMAKE_SYSTEM_NAME MATCHES Windows)
IF (CMAKE_CL_64)
  set (CMAKE_INSTALL_PREFIX ${PROJECT_SOURCE_DIR}/output_64 CACHE PATH "default install prefix" FORCE)
ELSE (CMAKE_CL_64)
  set (CMAKE_INSTALL_PREFIX ${PROJECT_SOURCE_DIR}/output_32 CACHE PATH "default install prefix" FORCE)
ENDIF (CMAKE_CL_64)
else()
set (CMAKE_INSTALL_PREFIX "/usr/local/soui5" CACHE PATH "default install prefix" FORCE)
endif()
endif()

if (CMAKE_SYSTEM_NAME MATCHES Windows)
  option(SOUI_USE_UNICODE "Use Unicode" ON)
else()
  option(SOUI_USE_UNICODE "Use Unicode" OFF)
endif()
if (NOT MSVC AND CMAKE_BUILD_TYPE STREQUAL "Debug")
  add_definitions(-D_DEBUG)
endif()
# When other libraries are using a shared version of runtime libraries,
# Google Test also has to use one.
option(SOUI_SHARED_CRT "Use shared crt runtime library." ON)

# When other libraries are using a shared version of runtime libraries,
# Google Test also has to use one.
option(SOUI_WCHAR_AS_DEFAULT "Use wchar_t as internal type" ON)
#
#
option(SOUI_MINI "Build minimal SOUI2-like feature set for small fully-static binaries" OFF)
#
#
option(SOUI_ENABLE_CORE_LIB "Enable compile 'core' as static lib" OFF)
#
#
option(SOUI_ENABLE_COM_LIB "Enable compile 'components' as static lib" OFF)

#
#
option(SOUI_XP_TOOLSET "" ON)
#
#
option(SOUI_ENABLE_SPECTRE "Enable Spectre Mitigation" OFF)
#
#
option(SOUI_BUILD_DEMOS "Build builtin demos" ON)
option(SOUI_BUILD_C_API "Build the C ABI re-export library (soui4_c)" ON)
option(SOUI_BUILD_C_API_STATIC "Build the C ABI re-export library as a static archive" OFF)

option(SOUI_BUILD_GAMES "Build soui games" ON)

if(CMAKE_SYSTEM_NAME MATCHES "iOS")
set(SOUI_BUILD_TOOLS OFF)
add_definitions(-D__IOS__) #//add __IOS__ for ios build.
else()
option(SOUI_BUILD_TOOLS "Build soui tools" ON)
endif()
#
#
if(SOUI_MINI)
    # mini 模式下组件默认关闭但保持可选项：用户可用 -DSOUI_BUILD_HTTPCLIENT=ON
    # 或在 cmake-gui 勾选启用；静态库按需抽取，未使用的组件不会进入 exe。
    option(SOUI_BUILD_HTTPCLIENT "Build HTTP client component" OFF)
else()
    option(SOUI_BUILD_HTTPCLIENT "Build HTTP client component" ON)
endif()

#
#
option(SOUI_ENABLE_SVG "Enable SVG support" ON)

# MSVC 下把链接期 PDB 一并装到 bin/<CONFIG>：RelWithDebInfo 的意义就是「带调试信息的
# 发行版」，只装 DLL 不装 PDB 等于装出来的东西没法调试。非 MSVC 链接器不支持
# $<TARGET_PDB_FILE>（MinGW 上求值会直接报 configure/generate 错误），所以只在 MSVC 生效。
option(SOUI_INSTALL_PDB "Install MSVC PDB files next to installed binaries" ON)

message(STATUS "MSVC_VERSION: ${MSVC_VERSION}")
if(MSVC AND MSVC_VERSION EQUAL 1700)
    # VS2012(v110)std::tuple: 模板参数太多问题
    add_definitions(-D_VARIADIC_MAX=10)
endif()
if(EXISTS "${PROJECT_SOURCE_DIR}/third-part/libwebsockets/CMakeLists.txt")
if(SOUI_MINI)
option(SOUI_BUILD_WS "Build Websocket module" OFF)
else()
option(SOUI_BUILD_WS "Build Websocket module" ON)
endif()
else()
set(SOUI_BUILD_WS OFF)
endif()

if(IS_OHOS)
set(SOUI_BUILD_RICHEDIT ON CACHE BOOL "using richedit from source code" FORCE)
set(SOUI_ENABLE_ACC OFF)
else(IS_OHOS)
if (CMAKE_SYSTEM_NAME MATCHES Windows)
option(SOUI_BUILD_RICHEDIT "using richedit from source code" OFF)
option(SOUI_ENABLE_SPY "Enable Swnd Spy" OFF)
if (MSVC)
    add_compile_options(/MP)
endif()
else()
set(SOUI_BUILD_RICHEDIT ON)
set(SOUI_ENABLE_SPY OFF)
endif()
option(SOUI_ENABLE_ACC "Enable MSAA/IAccessible (provided by swinx)" OFF)
endif(IS_OHOS)

# 调试热键：宿主窗口按 F5 从布局资源重建窗口树（见 SHostWnd::ReloadLayout）。
# 热键和 ReloadLayout 都实现在 SOUI 库内部，所以必须由库的构建开关打开——
# 客户端工程自己 #define SOUI_ENABLE_RELOAD 不会改变已编译的库。
option(SOUI_ENABLE_RELOAD "Enable the F5 host layout reload hot-key" OFF)
if(SOUI_ENABLE_RELOAD AND NOT SOUI_WASM_MINIMAL)
    add_definitions(-DSOUI_ENABLE_RELOAD=1)
endif()

# Lightweight self-implemented plain-text <edit> (replaces the RichEdit-backed SRichEdit).
# Default OFF keeps the RichEdit-backed <edit>. When ON, SEdit becomes the self-contained
# lightweight implementation (SEditLite.cpp) and SRichEdit.cpp compiles as an empty TU;
# SOUI_BUILD_RICHEDIT is forced OFF so the (large) RichEdit engine is not linked.
# Useful for resource-constrained targets (e.g. FreeRTOS) that do not need rich-text editing.
# The public SEdit class/header is identical in both modes, so dependent code is unaffected.
if(SOUI_MINI AND CMAKE_SYSTEM_NAME MATCHES Windows)
    # Windows 上直接使用系统 RichEdit（SEdit 走 SRichEdit，运行时加载 Msftedit.dll），
    # 不编译 SEditLite.cpp，体积更小。
    set(SOUI_EDIT_LITE OFF CACHE BOOL "Windows mini uses the system RichEdit-backed SEdit" FORCE)
elseif(SOUI_MINI)
    set(SOUI_EDIT_LITE ON CACHE BOOL "mini mode uses the lightweight SEdit on non-Windows platforms" FORCE)
else()
    option(SOUI_EDIT_LITE "Use lightweight self-implemented SEdit for <edit> instead of RichEdit-backed SRichEdit" OFF)
endif()
if(SOUI_EDIT_LITE)
    set(SOUI_BUILD_RICHEDIT OFF CACHE BOOL "richedit disabled when using lite edit" FORCE)
    if(NOT SOUI_WASM_MINIMAL)
        add_definitions(-DSOUI_EDIT_LITE)
    endif()
endif()

# ---------------------------------------------------------------------------
# SOUI_MINI: 能力减法模式（对标 SOUI2 的基础功能），用于单文件全静态发布。
#
# 打开后统一收敛为：静态内核 + 静态组件 + 静态 CRT（MSVC /MT），
# 关闭 SOUI4 新增的扩展内核模块、扩展控件、C API、工具与游戏。
# 组件（components/）各开关默认只开基础三件（STB 解码 / GDI 渲染 / ZIP 资源），
# 其余开关保持可选：可在 cmake-gui 勾选或 -DSOUI_BUILD_xxx=ON 启用；
# 组件均以静态库按需链接，未被引用的组件不会增大最终 exe。
# 由 demos/mini-demo 验证全静态体积。其他构建形态不受影响。
# ---------------------------------------------------------------------------
if(SOUI_MINI)
    message(STATUS "SOUI_MINI: ON (minimal SOUI2-like feature set, full static)")

    set(SOUI_ENABLE_CORE_LIB ON CACHE BOOL "core as static lib in mini mode" FORCE)
    set(SOUI_ENABLE_COM_LIB ON CACHE BOOL "components as static libs in mini mode" FORCE)
    set(SOUI_SHARED_CRT OFF CACHE BOOL "static CRT in mini mode" FORCE)
    set(SOUI_BUILD_RICHEDIT OFF CACHE BOOL "no richedit source build in mini mode (system RichEdit is loaded at runtime)" FORCE)
    set(SOUI_ENABLE_SVG ON CACHE BOOL "SVG support in mini mode (header-only nanosvg, drawn via GDI+ vector path)" FORCE)
    set(SOUI_ENABLE_ACC OFF CACHE BOOL "no MSAA in mini mode" FORCE)
    set(SOUI_ENABLE_SPY OFF CACHE BOOL "no spy in mini mode" FORCE)
    set(SOUI_ENABLE_RELOAD OFF CACHE BOOL "no reload hotkey in mini mode" FORCE)
    set(SOUI_BUILD_C_API OFF CACHE BOOL "no C API in mini mode" FORCE)
    set(SOUI_BUILD_TOOLS OFF CACHE BOOL "no tools in mini mode" FORCE)
    set(SOUI_BUILD_GAMES OFF CACHE BOOL "no games in mini mode" FORCE)

    # 基础组件默认 ON，其余组件默认 OFF 但不再强制覆盖：用户可通过缓存变量选择。
    foreach(_mini_on IMGDECODER_STB RENDER_GDI RES_ZIP)
        if(NOT DEFINED SOUI_BUILD_${_mini_on})
            option(SOUI_BUILD_${_mini_on} "Build SOUI component ${_mini_on} (mini default ON)" ON)
        endif()
    endforeach()
    unset(_mini_on)
    foreach(_mini_opt IMGDECODER_WIC IMGDECODER_GDIP RENDER_D2D RENDER_SKIA
                      LOG4Z TASKLOOP RES_IPC RES_7ZIP SCRIPT_LUA TRANSLATOR NETWORK)
        if(NOT DEFINED SOUI_BUILD_${_mini_opt})
            option(SOUI_BUILD_${_mini_opt} "Build SOUI component ${_mini_opt} (mini default OFF, enable on demand)" OFF)
        endif()
    endforeach()
    unset(_mini_opt)

    if(MSVC)
        # /O1 优先体积（Release 默认 /O2）；/Gy: 函数级 COMDAT，使 /OPT:REF 能
        # 剔除未引用函数；/LTCG + /OPT:ICF 合并等价函数。
        foreach(_mini_flag CMAKE_C_FLAGS_RELEASE CMAKE_CXX_FLAGS_RELEASE)
            string(REGEX REPLACE "/O2" "/O1" ${_mini_flag} "${${_mini_flag}}")
            string(REGEX REPLACE "/Ob2" "/Ob1" ${_mini_flag} "${${_mini_flag}}")
        endforeach()
        unset(_mini_flag)
        add_compile_options(/Gy /GL /GR-)
        add_link_options(/INCREMENTAL:NO /OPT:REF /OPT:ICF /LTCG)
    elseif(NOT CMAKE_SYSTEM_NAME MATCHES "Darwin|iOS")
        add_compile_options(-Os -ffunction-sections -fdata-sections)
        add_link_options(-Wl,--gc-sections -s)
    endif()
endif()


include(__cmake/global.cmake)
include(__cmake/windres.cmake)
message(STATUS "ENABLE_RESOURCES_BUILD: ${ENABLE_RESOURCES_BUILD}")
config_compiler_and_linker()


if (CMAKE_SYSTEM_NAME MATCHES Windows)
	if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
	    add_link_options(/SAFESEH:NO)
	endif()
  if(MSVC_VERSION LESS 1600)
      include_directories(${PROJECT_SOURCE_DIR}/third-part/stdint)
  endif()
  add_definitions(-DWCHAR_SIZE=2)
else()
        if(NOT EXISTS "${PROJECT_SOURCE_DIR}/swinx/CMakeLists.txt")
                message(WARNING "swinx submodule not found. Attempting to initialize it...")
                find_package(Git QUIET)
                if(GIT_FOUND AND EXISTS "${PROJECT_SOURCE_DIR}/.git")
                        message(STATUS "Initializing and updating sinx submodule...")
                        execute_process(COMMAND ${GIT_EXECUTABLE} submodule update --init -- swinx
                                WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
                                RESULT_VARIABLE GIT_SUBMOD_RESULT)
                        if(NOT GIT_SUBMOD_RESULT EQUAL "0")
                                message(FATAL_ERROR "git submodule update failed with ${GIT_SUBMOD_RESULT}, please checkout submodules manually")
                        endif()
                else()
                        message(WARNING "Git not found or not a git repository. Please manually initialize the libwebsockets submodule")
                endif()
        endif()
        
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/swinx/CMakeLists.txt")
                add_subdirectory(swinx)
        else()
                message(FATAL_ERROR "swinx submodule not available, please checkout submodules manually")
        endif()

  if(CMAKE_SYSTEM_NAME MATCHES Darwin)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0")
        add_compile_options(-Wno-deprecated-declarations)
        add_compile_options(-Wno-expansion-to-defined)
        add_compile_options(-Wno-inconsistent-missing-override)
        add_compile_options(-Wno-parentheses)
        add_compile_options(-Wno-unused-value)
        add_compile_options(-Wno-switch)
        add_compile_options(-Wno-unsequenced)
        add_compile_options(-Wno-undefined-var-template)
        add_compile_options(-Wno-c++11-extensions)
        set(CMAKE_CXX_STANDARD 11)
  else()
        set(CMAKE_SKIP_BUILD_RPATH FALSE)
        set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
        set(CMAKE_INSTALL_RPATH $ORIGIN)
  endif()

  add_definitions(-DWCHAR_SIZE=4)
  include_directories(${PROJECT_SOURCE_DIR}/swinx/include)
endif()
if(NOT MSVC)
  # MinGW Release 默认 -O3、无 strip、无死代码消除，DLL 体积约为 MSVC 的 4 倍；
  # 对齐 MSVC /O2 + /OPT:REF,ICF 的行为：-O2 + 函数级分段 + gc-sections + 链接期 strip。
  set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -O0")
  set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -O0")
  set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O2 -ffunction-sections -fdata-sections")
  set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -O2 -ffunction-sections -fdata-sections")
  # RelWithDebInfo：与 Release 相同的优化级别，但保留调试信息（-g，链接期不做 -s strip），
  # 安装出去的库仍然带符号，能用 gdb/addr2line 定位；分段 + gc-sections 与 Release 一致。
  set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} -O2 -g -ffunction-sections -fdata-sections")
  set(CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS_RELWITHDEBINFO} -O2 -g -ffunction-sections -fdata-sections")
  if(CMAKE_SYSTEM_NAME MATCHES "Darwin|iOS")
        set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} -Wl")
        set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -Wl")
  else()
        set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} -Wl,--gc-sections -s")
        set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -Wl,--gc-sections -s")
        set(CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO} -Wl,--gc-sections")
        set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO} -Wl,--gc-sections")
  endif()
endif()

# 组件开关必须在 config.h 生成之前写进 cache，供 config.h 导出 SOUI_BUILD_* 宏。
include("${CMAKE_CURRENT_LIST_DIR}/__cmake/component-options.cmake")

configure_file("config/config.h.in" "${PROJECT_BINARY_DIR}/config/config.h" @ONLY)
configure_file("config/build.cfg.in" "${PROJECT_BINARY_DIR}/config/build.cfg" @ONLY)
include_directories(${PROJECT_BINARY_DIR}/config)
install(FILES "${PROJECT_BINARY_DIR}/config/config.h" DESTINATION include/config)
install(FILES "${PROJECT_BINARY_DIR}/config/build.cfg" DESTINATION include/config)

# 设置库文件的输出路径
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_definitions(-D_CRT_NONSTDC_NO_WARNINGS -D_SILENCE_TR1_NAMESPACE_DEPRECATION_WARNING)
link_directories(${CMAKE_BINARY_DIR}/bin)

# VS2008 自带 SDK 不含 Direct2D/DirectWrite 导入库。全静态组件构建下
# com-cfg.h 的 #pragma comment(lib,"d2d1"/"dwrite") 会让所有引用 SComMgr
# 的目标都链接它们，因此全局把 render-d2d 自带的 SDK7.1 导入库目录加入搜索路径。
if(MSVC AND MSVC_VERSION LESS 1600)
    if(CMAKE_CL_64)
        link_directories("${CMAKE_CURRENT_SOURCE_DIR}/components/render-d2d/sdk7.1_d2d/lib/x64")
    else()
        link_directories("${CMAKE_CURRENT_SOURCE_DIR}/components/render-d2d/sdk7.1_d2d/lib/x86")
    endif()
endif()

if(NOT CMAKE_SYSTEM_NAME MATCHES Windows)
        set(CMAKE_CXX_STANDARD 11)
endif()

# 组件开关已在 config.h 生成前 include（third-part 与各顶层目标共用同一批 cache 值）。

add_subdirectory(third-part)
add_subdirectory(utilities)
add_subdirectory(components)
add_subdirectory(SOUI)
add_subdirectory(soui-sys-resource)
add_subdirectory(soui-sys-resource2)
add_subdirectory(soui-sys-resource-dark)
add_subdirectory(soui-sys-resource-light)

add_subdirectory(controls.extend)
if(SOUI_BUILD_C_API)
        add_subdirectory(capi-export/tools)
endif()
if(SOUI_BUILD_TOOLS)
        add_subdirectory(tools)
endif()
if(SOUI_BUILD_DEMOS)
        add_subdirectory(demos)
endif(SOUI_BUILD_DEMOS)
if(SOUI_BUILD_GAMES AND TARGET ws)
        add_subdirectory(games) 
endif()
if(NOT CMAKE_SYSTEM_NAME MATCHES Windows)
set(SWINX_LIBS swinx)
set(SWINX_CFLAGS swinx/include)
endif()

# ---------------------------------------------------------------------------
# Aggregate the *public* (installed) libraries exposed to consumers.
#
# In the default (shared) build COM_DEP_LIBS / SWINX_DEP_LIBS are empty (those
# variables are only populated when SOUI_ENABLE_CORE_LIB=ON), so they add
# nothing here. When soui4 is built as a set of static libraries
# (SOUI_ENABLE_CORE_LIB=ON), those third-party dependencies are NOT bundled
# into the static archives and MUST be exposed so the consumer can link them.
# Appending them unconditionally is therefore correct for both configurations.
# ---------------------------------------------------------------------------
set(SOUI_PUBLIC_LIBS ${CORE_LIBS} ${COM_LIBS} ${OPTION_LIBS}
    ${SOUI_UTILITIES} ${SOUI_SWINX}
    ${COM_DEP_LIBS} ${SWINX_DEP_LIBS})
list(REMOVE_DUPLICATES SOUI_PUBLIC_LIBS)

set(SOUI_PC_LIBS "")
foreach(_l ${SOUI_PUBLIC_LIBS})
    if(_l)
        list(APPEND SOUI_PC_LIBS "-l${_l}")
    endif()
endforeach()
list(REMOVE_DUPLICATES SOUI_PC_LIBS)
string(REPLACE ";" " " SOUI_PC_LIBS "${SOUI_PC_LIBS}")

# ---------------------------------------------------------------------------
# MSVC: 把会生成链接期 PDB 的目标（DLL / MODULE / EXE）的 PDB 装到 bin/<CONFIG>，
# 与二进制同目录，调试器可直接找到。静态库的 PDB 属于编译期目标文件，不在这里装。
# ---------------------------------------------------------------------------
if(MSVC AND SOUI_INSTALL_PDB)
  foreach(_pdb_tgt ${SOUI_PUBLIC_LIBS})
    if(TARGET ${_pdb_tgt})
      get_target_property(_pdb_type ${_pdb_tgt} TYPE)
      if(_pdb_type MATCHES "^(SHARED_LIBRARY|MODULE_LIBRARY|EXECUTABLE)$")
        install(FILES "$<TARGET_PDB_FILE:${_pdb_tgt}>"
                DESTINATION bin/$<CONFIG> OPTIONAL)
      endif()
    endif()
  endforeach()
  unset(_pdb_tgt)
  unset(_pdb_type)
endif()

# Configure the (single) soui4-config.cmake template — reused for both direct
# include() and find_package(soui4). Installed to __cmake for the legacy
# include(), and to lib/cmake/soui4/ for find_package(soui4).
configure_file("${PROJECT_SOURCE_DIR}/__cmake/soui4-config.cmake.in"
               "${PROJECT_BINARY_DIR}/soui4-config.cmake" @ONLY)
install(FILES "${PROJECT_BINARY_DIR}/soui4-config.cmake"
        DESTINATION __cmake)

# ---------------------------------------------------------------------------
# find_package(soui4) support.
# The generated soui4-config.cmake is installed as the package config for the
# single canonical package name "soui4". A matching <name>-config-version file
# is emitted for version-gated find_package() requests.
# ---------------------------------------------------------------------------
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${PROJECT_BINARY_DIR}/soui4-config-version.cmake"
    VERSION "${SOUI_VER1}.${SOUI_VER2}.${SOUI_VER3}.${SOUI_VER4}"
    COMPATIBILITY SameMajorVersion)

install(FILES "${PROJECT_BINARY_DIR}/soui4-config.cmake"
        RENAME soui4-config.cmake
        DESTINATION lib/cmake/soui4)
install(FILES "${PROJECT_BINARY_DIR}/soui4-config-version.cmake"
        DESTINATION lib/cmake/soui4)

# ---------------------------------------------------------------------------
# pkg-config file (soui4.pc) so soui4 can be consumed without CMake.
# ---------------------------------------------------------------------------
# pkg-config 只能表达一个库目录：单配置生成器取当前构建类型；
# 多配置生成器没有 CMAKE_BUILD_TYPE，按 Release 写（.pc 主要给 Unix 包管理器用）。
if(CMAKE_BUILD_TYPE)
  set(SOUI_PC_LIBDIR "${CMAKE_BUILD_TYPE}")
else()
  set(SOUI_PC_LIBDIR "Release")
endif()
configure_file("${PROJECT_SOURCE_DIR}/__cmake/soui4.pc.in"
               "${PROJECT_BINARY_DIR}/soui4.pc" @ONLY)
install(FILES "${PROJECT_BINARY_DIR}/soui4.pc"
        DESTINATION lib/pkgconfig)
