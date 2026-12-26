#
# 1394020320@qq.com
#

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# 设置 NSPrincipalClass：iOS 用 UIApplication，macOS 用 NSApplication
if(CMAKE_SYSTEM_NAME MATCHES iOS)
    set(MACOSX_BUNDLE_PRINCIPAL_CLASS "UIApplication" CACHE STRING "Principal class")
else()
    set(MACOSX_BUNDLE_PRINCIPAL_CLASS "NSApplication" CACHE STRING "Principal class")
endif()

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 多配置生成器（Visual Studio / Xcode / Ninja Multi-Config）暴露的配置列表。
# RelWithDebInfo 必须在这里：各库的 install 规则统一用 bin/$<CONFIG>、lib/$<CONFIG>，
# 只要配置被生成，`cmake --install <build> --config RelWithDebInfo` 就能装出对应产物。
set(CMAKE_CONFIGURATION_TYPES "Debug;Release;RelWithDebInfo" CACHE STRING "possible configurations" FORCE)

if (SOUI_ENABLE_CORE_LIB)
    message("---Building [soui] with LIB_CORE")
else()
    message("---Building [soui] with DLL_CORE")
endif()
if (SOUI_ENABLE_COM_LIB)
    message("---Building [soui components] with LIB_SOUI_COM")
else()
    message("---Building [soui components] with DLL_SOUI_COM")
endif()

macro( readSettingFile CFG_FILE KEY DEFAULT_RESULT STRING_RESULT_OUT)

    unset(STRING_RESULT)
    file(STRINGS "${CFG_FILE}" CONFIGSTRING )

    foreach(LINE ${CONFIGSTRING})
        if("${LINE}" MATCHES "${KEY}=.*")
            string(REPLACE "${KEY}=" "" STRING_RESULT ${LINE})
        endif()
    endforeach()

    if("${STRING_RESULT}" STREQUAL "")
        set(STRING_RESULT ${DEFAULT_RESULT} )
    endif()

    set(${STRING_RESULT_OUT} ${STRING_RESULT})
    if ("${KEY}" STREQUAL "MT")
        if (${STRING_RESULT_OUT} STREQUAL "1")
            set(${STRING_RESULT_OUT} "0")
        else()
            set(${STRING_RESULT_OUT} "1")
        endif()
    endif()
endmacro()

set(CORE_LIBS CACHE INTERNAL "core_lib")
set(COM_LIBS CACHE INTERNAL "com_lib")
set(COM_DEP_LIBS CACHE INTERNAL "com_dep_libs")
set(OPTION_LIBS CACHE INTERNAL "option_lib")
set(SOUI_SWINX CACHE INTERNAL "swinx_lib")
set(SOUI_UTILITIES CACHE INTERNAL "utilities_lib")
set(SWINX_DEP_LIBS CACHE INTERNAL "swinx_dep_libs")

macro(add_soui_exe exe_name)
if (WIN32)
    add_executable(${exe_name} WIN32 ${ARGN})
elseif (UNIX AND NOT APPLE)
    add_executable(${exe_name} ${ARGN})
elseif (APPLE)
    add_executable(${exe_name} MACOSX_BUNDLE ${ARGN})
    if(CMAKE_SYSTEM_NAME MATCHES iOS)
        set(_EXE_RPATH "@executable_path/Frameworks;@loader_path/Frameworks")
    else()
        set(_EXE_RPATH "@executable_path/../Frameworks;@loader_path/../Frameworks")
    endif()
    set_target_properties(${exe_name} PROPERTIES
        INSTALL_RPATH "${_EXE_RPATH}"
        BUILD_WITH_INSTALL_RPATH TRUE
        MACOSX_RPATH TRUE
    )
endif()
endmacro()

# 把 __cmake/dpi_aware.manifest（PerMonitorV2 高 DPI 清单）嵌进 Windows 可执行文件。
# SOUI 不会在运行期调用 SetProcessDpiAwareness，必须在进程启动前就由 PE 清单声明，
# 否则高 DPI 屏上整个窗口被 DWM 当成 96DPI 位图拉伸而发虚。
#   MSVC 2010+（MSVC_VERSION >= 1900）：链接器 /MANIFEST:EMBED + /MANIFESTINPUT
#   VS2008（MSVC 9.0 / 1500）          ：link.exe 没有 /MANIFESTINPUT；改为把清单作为
#                                       源文件交给 VCManifestTool(mt.exe)，由它和链接器
#                                       生成的 CRT 清单合并后再嵌入 PE
#   非 MSVC（MinGW/windres）           ：链接器没有等价开关，由各工程 .rc 用
#                                       #ifdef SOUI_EMBED_MANIFEST 以 RT_MANIFEST 嵌入
# 注意：VS2008 走 mt.exe 合并后，.rc 里就不能再嵌一份 RT_MANIFEST，否则两份清单
# 同时出现在链接行上时 cvtres 报 CVT1100 duplicate resource type:MANIFEST name:1。
function(soui_embed_dpi_manifest target)
    if(NOT WIN32)
        return()
    endif()
    set(_dpi_manifest "${PROJECT_SOURCE_DIR}/__cmake/dpi_aware.manifest")
    if(NOT EXISTS "${_dpi_manifest}")
        message(FATAL_ERROR "soui_embed_dpi_manifest(${target}): missing ${_dpi_manifest}")
    endif()
    if(MSVC)
        # CMake's MSVC link wrapper owns manifest merging and embedding. Pass
        # the manifest as a target source (not /MANIFEST:EMBED + /MANIFESTINPUT)
        # so vs_link_exe feeds it to mt.exe; direct linker flags make link.exe
        # embed inline and leave CMake's mt.exe step without any input
        # (c10100a7 on CMake 4.x).
        target_sources(${target} PRIVATE "${_dpi_manifest}")
    endif()
endfunction()

# 添加macOS/iOS资源文件夹, app为可执行文件名, res_path为资源路径, res_name为资源名
# 统一安装到 .app/<res_name>/ 下，macOS和iOS使用相同的相对路径
macro(add_macos_res_folder app res_path res_name)
if (APPLE)
# 添加整个文件夹作为资源
file(GLOB_RECURSE DATA_FILES ${res_path}/*)
foreach(file ${DATA_FILES})
    #message(STATUS "add resource ${file}")
    target_sources(${app} PRIVATE ${file})
    file(RELATIVE_PATH relative_file "${res_path}" "${file}")
    get_filename_component(relative_dir ${relative_file} DIRECTORY)
    # 使用 post-build copy 统一安装到 .app/<res_name>/<relative_dir>/，
    # 避免 MACOSX_PACKAGE_LOCATION 在 macOS(Contents/Resources/) 和 iOS(根目录) 的路径差异
    set(_dest_dir "$<TARGET_BUNDLE_DIR:${app}>/${res_name}/${relative_dir}")
    add_custom_command(TARGET ${app} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${_dest_dir}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${file}" "${_dest_dir}/"
        COMMENT "Copying ${file} to ${app} bundle"
    )
endforeach()

endif(APPLE)
endmacro()

macro(add_app_res_files app_name res_files dest_path)
    # 创建目标目录（所有文件共享）
    add_custom_command(TARGET ${app_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${app_name}>/${dest_path}"
        COMMENT "Creating directory ${dest_path} in ${app_name}"
    )

    foreach(res_file ${res_files})
        if(EXISTS "${res_file}")
            get_filename_component(res_id "${res_file}" NAME)
            set(target_file "$<TARGET_FILE_DIR:${app_name}>/${dest_path}/${res_id}")

            # 判断是否为符号链接（仅限 Unix-like 系统）
            if(UNIX AND NOT APPLE AND IS_SYMLINK "${res_file}")
                # 获取链接指向的目标路径
                file(READ_SYMLINK "${res_file}" link_target)
                add_custom_command(TARGET ${app_name} POST_BUILD
                    # 确保目标目录存在（重复创建无害）
                    COMMAND ${CMAKE_COMMAND} -E make_directory
                        "$<TARGET_FILE_DIR:${app_name}>/${dest_path}"
                    COMMAND ${CMAKE_COMMAND} -E create_symlink
                        "${link_target}" "${target_file}"
                    COMMENT "Creating symlink ${res_id} -> ${link_target}"
                )
            else()
                # 普通文件：直接复制
                add_custom_command(TARGET ${app_name} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${res_file}" "${target_file}"
                    COMMENT "Copying ${res_file} to ${app_name}"
                )
            endif()
        else()
            message(WARNING "Resource file not found: ${res_file}")
        endif()
    endforeach()
endmacro()


macro(add_app_res_folder app_name res_path res_name)
    file(GLOB_RECURSE DATA_FILES ${res_path}/*)
    add_custom_command(TARGET ${app_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${app_name}>/${res_name}"
        COMMENT "Creating Frameworks directory in ${app_name}"
    )
    foreach(res_file ${DATA_FILES})
        # 检查文件是否存在（在配置时检查）
        if(EXISTS "${res_file}")
            #message(STATUS "resource file found: ${res_file}")
            get_filename_component(res_id "${res_file}" NAME)
            file(RELATIVE_PATH relative_file "${res_path}" "${res_file}")
            get_filename_component(relative_dir ${relative_file} DIRECTORY)

            add_custom_command(TARGET ${app_name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${res_file}"
                    "$<TARGET_FILE_DIR:${app_name}>/${res_name}/${relative_dir}/${res_id}"
                COMMENT "Copying ${res_file} for ${app_name} "
            )
        else()
            message(WARNING "resource file not found: ${res_file}")
        endif()
    endforeach()
endmacro()


macro(add_app_res_file app_name res_file dest_path)
# 检查文件是否存在（在配置时检查）
    if(EXISTS "${res_file}")
        #message(STATUS "resource file found: ${res_file}")
        get_filename_component(res_id "${res_file}" NAME)

        add_custom_command(TARGET ${app_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${res_file}"
                "$<TARGET_FILE_DIR:${app_name}>/${dest_path}/${res_id}"
            COMMENT "Copying ${res_file} for ${app_name} "
        )
    else()
        message(WARNING "resource file not found: ${res_file}")
    endif()
endmacro()

macro(add_macos_res_file app res_file dest_path)
    if(APPLE)
        message(STATUS "Adding resource file: ${res_file}")
        target_sources(${app} PRIVATE ${res_file})
        # 使用 post-build copy 统一安装到 .app/<dest_path>/，
        # 避免 MACOSX_PACKAGE_LOCATION 在 macOS(Contents/Resources/) 和 iOS(根目录) 的路径差异
        add_custom_command(TARGET ${app} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_BUNDLE_DIR:${app}>/${dest_path}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${res_file}" "$<TARGET_BUNDLE_DIR:${app}>/${dest_path}/"
            COMMENT "Copying ${res_file} to ${app} bundle"
        )
    endif()
endmacro()

macro(set_macos_icon app icon plist_in)
if (APPLE)
message(STATUS "add resource ${icon}")
target_sources(${app} PRIVATE ${icon})
set_source_files_properties(${icon} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
get_filename_component(APP_ICON_FILE ${icon} NAME)
set(MACOSX_BUNDLE_ICON_FILE ${APP_ICON_FILE})


if(NOT DEFINED MACOSX_BUNDLE_BUNDLE_VERSION)
    set(MACOSX_BUNDLE_BUNDLE_VERSION "1")
endif()
if(NOT DEFINED MACOSX_BUNDLE_SHORT_VERSION_STRING)
    set(MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0")
endif()
if(NOT DEFINED MACOSX_BUNDLE_LONG_VERSION_STRING)
    set(MACOSX_BUNDLE_LONG_VERSION_STRING "1.0")
endif()
if(NOT DEFINED MACOSX_BUNDLE_INFO_STRING)
    set(MACOSX_BUNDLE_INFO_STRING "1.0")
endif()
if(NOT DEFINED MACOSX_BUNDLE_COPYRIGHT)
    set(MACOSX_BUNDLE_COPYRIGHT "Copyright (c) soui4. All rights reserved.")
endif()
if(NOT DEFINED MACOSX_BUNDLE_HIGH_RESOLUTION_CAPABLE)
    set(MACOSX_BUNDLE_HIGH_RESOLUTION_CAPABLE "false")
endif()

set_target_properties(
      ${app}
      PROPERTIES
      MACOSX_BUNDLE_INFO_PLIST ${plist_in}
   )

endif(APPLE)
endmacro()

# 宏：复制dylib列表到macOS bundle的Frameworks目录
# 参数：
#   app_name - 应用程序目标名称
#   dylib_list - 要复制的dylib文件路径列表
macro(copy_frameworks_to_bundle app_name framework_list)
if(APPLE)
    if(CMAKE_SYSTEM_NAME MATCHES iOS)
        set(_FW_DIR "$<TARGET_BUNDLE_DIR:${app_name}>/Frameworks")
    else()
        set(_FW_DIR "$<TARGET_BUNDLE_DIR:${app_name}>/Contents/Frameworks")
    endif()
    # 创建Frameworks目录
    add_custom_command(TARGET ${app_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "${_FW_DIR}"
        COMMENT "Creating Frameworks directory in ${app_name} bundle"
    )

    # 复制每个dylib文件
    foreach(dylib_path ${framework_list})
        # 检查文件是否存在（在配置时检查）
        if(EXISTS "${dylib_path}")
            #message(STATUS "Dylib file found: ${dylib_path}")
            get_filename_component(dylib_name "${dylib_path}" NAME)
            add_custom_command(TARGET ${app_name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${dylib_path}"
                    "${_FW_DIR}/"
                COMMENT "Copying ${dylib_name} to ${app_name} bundle"
            )
        else()
            message(WARNING "Dylib file not found: ${dylib_path}")
        endif()
    endforeach()

endif(APPLE)
endmacro()

# 宏：复制资源目录中的所有文件到目标目录，并能检测文件变化
# 参数：
#   app_name - 应用程序目标名称
#   res_path - 资源目录路径
#   dest_path - 目标目录路径
macro(add_app_res_folder_with_deps app_name res_path dest_path)
    file(GLOB_RECURSE RES_FILES ${res_path}/*)
    
    # 创建目标目录
    add_custom_command(TARGET ${app_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${app_name}>/${dest_path}"
        COMMENT "Creating directory ${dest_path}"
    )
    
    # 为每个资源文件创建复制命令
    foreach(res_file ${RES_FILES})
        file(RELATIVE_PATH relative_file "${res_path}" "${res_file}")
        get_filename_component(relative_dir ${relative_file} DIRECTORY)
        
        add_custom_command(TARGET ${app_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${app_name}>/${dest_path}/${relative_dir}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${res_file}"
                "$<TARGET_FILE_DIR:${app_name}>/${dest_path}/${relative_file}"
            COMMENT "Copying ${relative_file}"
        )
    endforeach()
endmacro()

# 添加macOS/iOS资源文件夹，能检测文件变化, app为可执行文件名, res_path为资源路径, res_name为资源名
# 统一安装到 .app/<res_name>/ 下，macOS和iOS使用相同的相对路径
macro(add_macos_res_folder_with_deps app res_path res_name)
if (APPLE)
    # 添加整个文件夹作为资源
    file(GLOB_RECURSE DATA_FILES ${res_path}/*)
    foreach(file ${DATA_FILES})
        #message(STATUS "add resource ${file}")
        target_sources(${app} PRIVATE ${file})
        file(RELATIVE_PATH relative_file "${res_path}" "${file}")
        get_filename_component(relative_dir ${relative_file} DIRECTORY)
        # 使用 post-build copy 统一安装到 .app/<res_name>/<relative_dir>/，
        # 避免 MACOSX_PACKAGE_LOCATION 在 macOS(Contents/Resources/) 和 iOS(根目录) 的路径差异
        set(_dest_dir "$<TARGET_BUNDLE_DIR:${app}>/${res_name}/${relative_dir}")
        add_custom_command(TARGET ${app} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${_dest_dir}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${file}" "${_dest_dir}/"
            COMMENT "Copying ${file} to ${app} bundle"
            DEPENDS ${file}
        )
    endforeach()

endif(APPLE)
endmacro()

# 宏：从目标列表复制dylib到bundle（自动检测目标文件）
# 参数：
#   app_name - 应用程序目标名称
#   target_list - CMake目标名称列表
macro(copy_targets_to_bundle app_name target_list)
if(APPLE)
    if(CMAKE_SYSTEM_NAME MATCHES iOS)
        # iOS 保持 POST_BUILD 方式（$<TARGET_BUNDLE_DIR> 的隐式依赖与 POST_BUILD 语义一致）
        set(_FW_DIR "$<TARGET_BUNDLE_DIR:${app_name}>/Frameworks")
        add_custom_command(TARGET ${app_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${_FW_DIR}"
            COMMENT "Creating Frameworks directory in ${app_name} bundle"
        )
        foreach(target_name ${target_list})
            if(TARGET ${target_name})
                get_target_property(target_type ${target_name} TYPE)
                if(target_type STREQUAL "SHARED_LIBRARY" OR target_type STREQUAL "MODULE_LIBRARY")
                    add_custom_command(TARGET ${app_name} POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "$<TARGET_FILE:${target_name}>"
                            "${_FW_DIR}/"
                        COMMENT "Copying ${target_name} library to ${app_name} bundle"
                    )
                endif()
            endif()
        endforeach()
    else()
        # 组件库为运行时加载，app 重链不依赖它们，不能用 POST_BUILD——库更新后 bundle 会残留旧库。
        # 改为独立 custom target：库变化时自动重拷(copy_if_different 保证内容不变时不动文件)，
        # 并让 app 显式依赖它，保证单独构建 app 目标时 bundle 同步。
        # bundle 目录用配置期路径，避免 $<TARGET_BUNDLE_DIR:app> 给 copy 目标引入对 app 的
        # 隐式依赖（否则 add_dependencies(app copy_x) 会形成依赖环）。
        get_target_property(_rt_out ${app_name} RUNTIME_OUTPUT_DIRECTORY)
        if(NOT _rt_out)
            set(_rt_out "${CMAKE_CURRENT_BINARY_DIR}")
        endif()
        set(_FW_DIR "${_rt_out}/${app_name}.app/Contents/Frameworks")
        foreach(target_name ${target_list})
            if(TARGET ${target_name})
                get_target_property(target_type ${target_name} TYPE)
                message(STATUS "Target name: ${target_name}, type: ${target_type}")
                if(target_type STREQUAL "SHARED_LIBRARY" OR target_type STREQUAL "MODULE_LIBRARY")
                    add_custom_target(copy_${app_name}_${target_name} ALL
                        COMMAND ${CMAKE_COMMAND} -E make_directory "${_FW_DIR}"
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "$<TARGET_FILE:${target_name}>"
                            "${_FW_DIR}/"
                        DEPENDS ${target_name}
                        COMMENT "Copying ${target_name} library to ${app_name} bundle"
                        VERBATIM
                    )
                    add_dependencies(${app_name} copy_${app_name}_${target_name})
                else()
                    message(STATUS "Skipping ${target_name} (not a shared library)")
                endif()
            else()
                message(WARNING "Target not found: ${target_name}")
            endif()
        endforeach()
    endif()
endif(APPLE)
endmacro()