# 
# SOUI cmake配置文件
#

include_directories(${PROJECT_SOURCE_DIR}/config)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(include)

set(RCS_MAIN soui-sys-resource.rc)
set(SRC_MAIN null.cpp)

source_group("Source Files" FILES ${SRC_MAIN})
source_group("Resource Files" FILES ${RCS_MAIN})

add_library(soui-sys-resource-dark SHARED  ${SRC_MAIN} ${RCS_MAIN})
target_compile_resources(soui-sys-resource-dark ${RCS_MAIN})
if(MSVC)
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    set_target_properties(soui-sys-resource-dark PROPERTIES LINK_FLAGS "/NOENTRY") 
else()
    set_target_properties(soui-sys-resource-dark PROPERTIES PREFIX "")     
endif()

install(TARGETS soui-sys-resource-dark
    RUNTIME DESTINATION bin/$<CONFIG>
    LIBRARY DESTINATION lib/$<CONFIG>
    ARCHIVE DESTINATION lib/$<CONFIG>
)
