include_directories(${PROJECT_SOURCE_DIR}/third-part/jsoncpp/include)
include_directories(${PROJECT_SOURCE_DIR}/components)
include_directories(${PROJECT_SOURCE_DIR}/utilities/include)
include_directories(${PROJECT_SOURCE_DIR}/SOUI/include)
include_directories(${PROJECT_SOURCE_DIR}/soui-sys-resource)
include_directories(${PROJECT_SOURCE_DIR}/controls.extend)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

file(GLOB_RECURSE CURRENT_HEADERS  *.h *.hpp)
file(GLOB_RECURSE CURRENT_SRCS  *.cpp)
file(GLOB_RECURSE CURRENT_SOUIS  uires/*.*)
file(GLOB_RECURSE CURRENT_RC *.rc *.rc2)

source_group("Header Files" FILES ${CURRENT_HEADERS})
source_group("Source Files" FILES ${CURRENT_SRCS})
source_group("SoUI Resource" FILES ${CURRENT_SOUIS})
source_group("Resource Files" FILES ${CURRENT_RC})


add_executable(wallpaper WIN32 ${CURRENT_HEADERS} ${CURRENT_SRCS} ${CURRENT_SOUIS} ${CURRENT_RC})

add_dependencies(SoTool soui4 ${COM_LIBS})
target_link_directories(SoTool PRIVATE ${SOUI_ROOT}/lib)
target_link_libraries(wallpaper soui4 jsoncpp ExtendCtrls)

if(CMAKE_SYSTEM_NAME MATCHES "Windows")
    add_dependencies(wallpaper soui-sys-resource)
    soui_embed_dpi_manifest(wallpaper)
    if(NOT MSVC)
        # MinGW/windres 没有链接器开关，由 .rc 以 RT_MANIFEST 嵌入同一份清单。
        set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/SouiWallPaper.rc"
            PROPERTIES COMPILE_DEFINITIONS "SOUI_EMBED_MANIFEST")
    endif()
elseif(CMAKE_SYSTEM_NAME MATCHES "Darwin")
    # 非 bundle 可执行文件也嵌入 Info.plist，声明 Retina 绘制能力与图标文件名。
    set_target_properties(wallpaper PROPERTIES
        LINK_FLAGS "-Wl,-sectcreate,__TEXT,__info_plist,${CMAKE_CURRENT_SOURCE_DIR}/Info.plist")
    # CFBundleIconFile 按 bundle 根目录查找，图标随可执行文件放到同一目录，
    # 打包为 .app 时再把 logo.icns 放进 Contents/Resources 即可。
    add_custom_command(TARGET wallpaper POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/logo.icns"
            "$<TARGET_FILE_DIR:wallpaper>/logo.icns")
endif()
if(SOUI_ENABLE_COM_LIB)
    target_link_libraries(wallpaper ${COM_LIBS} ${COM_DEP_LIBS})
endif()
target_precompile_headers(wallpaper PRIVATE "stdafx.h")


set_target_properties (wallpaper PROPERTIES
    FOLDER demos
)
