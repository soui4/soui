add_definitions(-D_CRT_SECURE_NO_WARNINGS)

add_executable(capi-demo WIN32 main.c)
target_include_directories(capi-demo PRIVATE
    ${PROJECT_SOURCE_DIR}/SOUI/include
    ${PROJECT_SOURCE_DIR}/utilities/include
    ${PROJECT_BINARY_DIR}/config
)
target_link_libraries(capi-demo PRIVATE soui4_c)
add_dependencies(capi-demo
    soui4_c
    soui-sys-resource
    render-gdi
    imgdecoder-stb
    resprovider-zip
)
if(NOT WIN32)
    target_link_libraries(capi-demo PRIVATE swinx dl)
endif()
add_custom_command(TARGET capi-demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/uires
        $<TARGET_FILE_DIR:capi-demo>/uires
)
set_target_properties(capi-demo PROPERTIES FOLDER demos)
