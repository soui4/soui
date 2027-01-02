# =============================================================================
# demos/mini-demo -- SOUI_MINI 模式的基础全静态体积验证程序
#
# 用法（MSVC x64，单文件 /MT）：
#   cmake -S . -B build-mini -G "Visual Studio 17 2022" -A x64 -DSOUI_MINI=ON
#   cmake --build build-mini --config Release --target mini-demo
#   检查 build-mini/bin/Release/mini-demo.exe 体积（预期 <= 1.5 MB）
# =============================================================================

include_directories(${PROJECT_SOURCE_DIR}/components
                    ${PROJECT_SOURCE_DIR}/utilities/include
                    ${PROJECT_SOURCE_DIR}/SOUI/include
                    ${PROJECT_BINARY_DIR}/config
                    ${CMAKE_CURRENT_SOURCE_DIR})

add_soui_exe(mini-demo mini.cpp mini.rc)
# 把 mini.rc 编译进目标（Windows 交由资源编译器；Linux 由 windres 生成
# COFF 资源对象并由 swinx 解析，供 SetAppResPeHandle 使用）。
target_compile_resources(mini-demo ${CMAKE_CURRENT_SOURCE_DIR}/mini.rc
    INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/soui-sys-resource)

# macOS 上资源不依赖可执行文件内嵌，改为拷贝到 .app bundle 根目录下的 mini-res；
# Linux 无 windres 时也回退到 exe 同目录的 mini-res。
if(APPLE)
    add_macos_res_folder(mini-demo ${CMAKE_CURRENT_SOURCE_DIR}/uires mini-res)
    if(NOT SOUI_MINI)
        # 非 SOUI_MINI 的默认动态库构建里 mini-demo 仍链接共享版 SOUI/组件库；
        # 与其它 demo 一样把它们拷进 .app/Contents/Frameworks，否则启动时
        # dyld 按 @rpath 找不到 libws/libsoui4 等动态库会直接终止进程。
        set(MINI_DEMO_DEP_TARGETS
            ${CORE_LIBS} ${COM_LIBS} ${OPTION_LIBS}
            ${SOUI_UTILITIES} ${SOUI_SWINX}
            ${COM_DEP_LIBS} ${SWINX_DEP_LIBS})
        copy_targets_to_bundle(mini-demo "${MINI_DEMO_DEP_TARGETS}")
    endif()
elseif(NOT CMAKE_SYSTEM_NAME MATCHES Windows)
    add_app_res_folder(mini-demo ${CMAKE_CURRENT_SOURCE_DIR}/uires mini-res)
endif()
target_link_libraries(mini-demo
    ${CORE_LIBS} ${COM_LIBS} ${OPTION_LIBS}
    ${SOUI_UTILITIES} ${SOUI_SWINX}
    ${COM_DEP_LIBS} ${SWINX_DEP_LIBS})

if(WIN32)
    target_link_libraries(mini-demo gdi32 user32 msimg32 gdiplus imm32 Usp10 shlwapi version winmm)
    if(MSVC)
        soui_embed_dpi_manifest(mini-demo)
    elseif(MINGW)
        target_link_libraries(mini-demo -municode)
    endif()
else()
    target_link_libraries(mini-demo dl pthread)
endif()

set_target_properties(mini-demo PROPERTIES FOLDER demos)
