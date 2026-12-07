#INCLUDE_DIRECTORIES (${CMAKE_CURRENT_SOURCE_DIR})

#-----------------------------------------------------------------------------
# Define jsoncpp Library
#-----------------------------------------------------------------------------

add_definitions(-D_CRT_SECURE_NO_WARNINGS)

if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /wd4996")
else()
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-deprecated-declarations")
endif()

set (JSONCPP_HEADERS
	include/json/allocator.h
	include/json/assertions.h
	include/json/autolink.h
	include/json/config.h
	include/json/features.h
	include/json/forwards.h
	include/json/json.h
	include/json/reader.h
	include/json/value.h
	include/json/version.h
	include/json/writer.h
	src/lib_json/json_tool.h
	src/lib_json/json_valueiterator.inl
)

SET (JSONCPP_SRCS
	src/lib_json/json_reader.cpp
	src/lib_json/json_value.cpp
	src/lib_json/json_writer.cpp
)

source_group("Header Files" FILES ${JSONCPP_HEADERS})
source_group("Source Files" FILES ${JSONCPP_SRCS})

ADD_LIBRARY (jsoncpp STATIC ${JSONCPP_SRCS} ${JSONCPP_HEADERS})

# 树内消费方按 #include <json/json.h> 引用，装出去之后同样保留 json/ 这一层。
target_include_directories(jsoncpp PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:third-part/jsoncpp>
)
set(OPTION_LIBS ${OPTION_LIBS} jsoncpp CACHE INTERNAL "option_lib")
set_target_properties (jsoncpp PROPERTIES
    FOLDER third-part
)

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/json/"
    DESTINATION third-part/jsoncpp/json
    FILES_MATCHING PATTERN "*.h"
)

install(TARGETS jsoncpp
    RUNTIME DESTINATION bin/$<CONFIG>
    LIBRARY DESTINATION lib/$<CONFIG>
    ARCHIVE DESTINATION lib/$<CONFIG>
)
