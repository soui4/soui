add_definitions(-D_CRT_SECURE_NO_WARNINGS)

include_directories(${PROJECT_SOURCE_DIR}/components)
include_directories(${PROJECT_SOURCE_DIR}/utilities/include)
include_directories(${PROJECT_SOURCE_DIR}/SOUI/include)
include_directories(${PROJECT_SOURCE_DIR}/soui-sys-resource)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/app)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/model)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/viewmodel)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/ui)

# Single implementation: sources under src/, resources under uires/.
file(GLOB_RECURSE WXDEMO_SRCS src/*.cpp)
file(GLOB_RECURSE WXDEMO_HEADERS src/*.h)
list(APPEND WXDEMO_HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/stdafx.h)
file(GLOB_RECURSE WXDEMO_RES uires/*.xml uires/*.idx uires/*.svg)

source_group("Source Files" FILES ${WXDEMO_SRCS})
source_group("Header Files" FILES ${WXDEMO_HEADERS})
source_group("SoUI Resource" FILES ${WXDEMO_RES})

# macOS 走参考 demo 的 .app bundle 配置：Info.plist 声明高分屏支持，
# 用 logo.icns 作应用图标，uires 与系统资源都装进 bundle，运行时无需源码目录。
set(MACOSX_BUNDLE_HIGH_RESOLUTION_CAPABLE "true")
set(MACOSX_DEPLOYMENT_TARGET         "12.0")
set(MACOSX_BUNDLE_GUI_IDENTIFIER     "com.soui.wxDemo")
set(MACOSX_BUNDLE_BUNDLE_NAME        "wxDemo")
set(MACOSX_BUNDLE_INFO_STRING        "wxDemo - SOUI4 WeChat-style UI demo")
set(MACOSX_BUNDLE_BUNDLE_VERSION     "1.0")
set(MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0")
set(MACOSX_BUNDLE_LONG_VERSION_STRING  "1.0.0")
set(MACOSX_BUNDLE_COPYRIGHT          "Copyright (c) 2026 soui4")

add_soui_exe(wxDemo ${WXDEMO_HEADERS} ${WXDEMO_SRCS} ${WXDEMO_RES})

add_dependencies(wxDemo soui4 ${COM_LIBS})
target_link_libraries(wxDemo soui4)
if (CMAKE_SYSTEM_NAME MATCHES Windows)
    add_dependencies(wxDemo soui-sys-resource)
    # 与 uieditor/demo 一致：PerMonitorV2 清单必须在进程启动前生效，
    # SDpiHandler 才能在 WM_INITDIALOG 按真实 DPI 缩放窗口。
    if(MSVC AND MSVC_VERSION GREATER_EQUAL 1900)
        set(DPI_AWARE_MANIFEST "${PROJECT_SOURCE_DIR}/__cmake/dpi_aware.manifest")
        set_target_properties(wxDemo PROPERTIES
            LINK_FLAGS "/MANIFEST:EMBED /MANIFESTINPUT:${DPI_AWARE_MANIFEST}")
    endif()
else()
    target_link_libraries(wxDemo dl)
endif()
if(SOUI_ENABLE_COM_LIB)
    target_link_libraries(wxDemo ${COM_LIBS} ${COM_DEP_LIBS})
endif()
if(APPLE)
    set(WXDEMO_TARGET_LIST
        swinx
        soui4
        msftedit
        utilities4
        imgdecoder-stb
        resprovider-zip
        resprovider-7zip
        log4z
        translator
        render-skia
    )
    copy_targets_to_bundle(wxDemo "${WXDEMO_TARGET_LIST}")
    # WxApp 在 __APPLE__ 下用 GetAppleBundlePath 定位这两个目录。
    add_macos_res_folder(wxDemo ${CMAKE_CURRENT_SOURCE_DIR}/uires uires)
    add_macos_res_folder(wxDemo ${PROJECT_SOURCE_DIR}/soui-sys-resource soui-sys-resource)
    # POST_BUILD 拷贝只在重新链接时执行，只改 XML/SVG 不会触发。补一个每次构建
    # 都跑的同步目标，让 bundle 里的 uires 始终跟源码目录一致。这里用
    # CMAKE_RUNTIME_OUTPUT_DIRECTORY 拼 bundle 路径，不能用 $<TARGET_BUNDLE_DIR:wxDemo>
    # （那会让本目标反过来依赖 wxDemo，形成依赖环）。
    add_custom_target(wxDemo_uires ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/uires
                ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/wxDemo.app/uires
        COMMENT "Syncing uires to wxDemo bundle")
    add_dependencies(wxDemo wxDemo_uires)
    set_macos_icon(wxDemo ${CMAKE_CURRENT_SOURCE_DIR}/logo.icns ${PROJECT_SOURCE_DIR}/__cmake/plist.in)
endif()
target_precompile_headers(wxDemo PRIVATE "stdafx.h")
set_target_properties(wxDemo PROPERTIES FOLDER demos)
