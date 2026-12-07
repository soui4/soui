#INCLUDE_DIRECTORIES (${CMAKE_CURRENT_SOURCE_DIR})

#-----------------------------------------------------------------------------
# Define zlib Library
#-----------------------------------------------------------------------------

add_definitions(-D_CRT_SECURE_NO_WARNINGS)

set (ZLIB_HEADERS
	crc32.h
	deflate.h
	inffast.h
	inffixed.h
	inflate.h
	inftrees.h
	trees.h
	zconf.h
	zconf.in.h
	zlib.h
	zutil.h
)

SET (ZLIB_SRCS
    adler32.c
    compress.c
    crc32.c
    deflate.c
    gzio.c
    infback.c
    inffast.c
    inflate.c
    inftrees.c
    trees.c
    uncompr.c
    zutil.c
)

source_group("Header Files" FILES ${ZLIB_HEADERS})
source_group("Source Files" FILES ${ZLIB_SRCS})

ADD_LIBRARY (zlib STATIC ${ZLIB_SRCS} ${ZLIB_HEADERS})

# 头路径挂在 target 上：树内消费方用源码目录，装出去之后是 <prefix>/third-part/zlib。
target_include_directories(zlib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}>
    $<INSTALL_INTERFACE:third-part/zlib>
)
set_target_properties (zlib PROPERTIES
    FOLDER third-part
)
if (NOT CMAKE_SYSTEM_NAME MATCHES Windows)
target_compile_options(zlib PRIVATE -fPIC)
endif()

# 只导出公有头：zlib.h 自己 #include "zconf.h"，其余（crc32.h / deflate.h /
# zutil.h / zconf.in.h ...）属实现细节。消费方 -I<prefix>/third-part/zlib 后
# 直接 #include <zlib.h>。
install( FILES "${CMAKE_CURRENT_LIST_DIR}/zlib.h" "${CMAKE_CURRENT_LIST_DIR}/zconf.h"
    DESTINATION third-part/zlib
)

install(TARGETS zlib
    RUNTIME DESTINATION bin/$<CONFIG>
    LIBRARY DESTINATION lib/$<CONFIG>
    ARCHIVE DESTINATION lib/$<CONFIG>
)
