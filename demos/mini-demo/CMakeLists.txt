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
