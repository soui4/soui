#
# 1394020320@qq.com
#
add_definitions(
	-D_CRT_SECURE_NO_WARNINGS
	-DSQLITE_ENABLE_COLUMN_METADATA
	-DSQLITE_HAS_CODEC=1
	-DCODEC_TYPE=CODEC_TYPE_AES128
	-DSQLITE_CORE
	-DTHREADSAFE
	-DSQLITE_SECURE_DELETE
	-DSQLITE_SOUNDEX
)

set(SQLITE_SRC
	sqlite3secure.c
)

# sqlite3ext.h：可加载扩展用的公开配套头。
# sqlite3userauth.h：sqlite3secure.c 强制打开 SQLITE_USER_AUTHENTICATION，
# sqlite3_user_authenticate 等接口对链接方可见，头文件要一起装。
set(SQLITE_HEADER
	sqlite3.h
	sqlite3ext.h
	sqlite3userauth.h
)
source_group("Source Files" FILES ${SQLITE_SRC})

add_library(sqlite3 STATIC ${SQLITE_HEADER} ${SQLITE_SRC})

# sqlite3.h 就在本目录根上，装出去落在 third-part/sqlite3。
target_include_directories(sqlite3 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:third-part/sqlite3>
)

set_target_properties (sqlite3 PROPERTIES
    FOLDER third-part
)

install(FILES ${SQLITE_HEADER} DESTINATION third-part/sqlite3)

install(TARGETS sqlite3
    RUNTIME DESTINATION bin/$<CONFIG>
    LIBRARY DESTINATION lib/$<CONFIG>
    ARCHIVE DESTINATION lib/$<CONFIG>
)
