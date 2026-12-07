#
#
add_definitions(-D_CRT_SECURE_NO_WARNINGS)

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/include)

file(GLOB_RECURSE headers
	include/*.h
    )

file(GLOB_RECURSE sources
	src/*.cpp
    )

source_group("Header Files" FILES ${headers})
source_group("Source Files" FILES ${sources})

add_library(detours STATIC ${sources} ${headers})
set(OPTION_LIBS ${OPTION_LIBS} detours CACHE INTERNAL "option_lib")

set_target_properties (detours PROPERTIES
    FOLDER third-part
)

install(TARGETS detours
    RUNTIME DESTINATION bin/$<CONFIG>
    LIBRARY DESTINATION lib/$<CONFIG>
    ARCHIVE DESTINATION lib/$<CONFIG>
)
