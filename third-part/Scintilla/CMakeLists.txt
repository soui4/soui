#
# 1394020320@qq.com
#

if(NOT CMAKE_SYSTEM_NAME MATCHES Windows)
add_compile_options(-Wno-deprecated-declarations)
endif()

file(GLOB_RECURSE CURRENT_HEADERS  *.h *.hpp)
file(GLOB_RECURSE CURRENT_SRCS *.cxx)
file(GLOB_RECURSE CURRENT_RC *.rc *.rc2)

source_group("Header Files" FILES ${CURRENT_HEADERS})
source_group("Source Files" FILES ${CURRENT_SRCS})
source_group("Resource Files" FILES ${CURRENT_RC})

add_definitions(-DSCI_LEXER -DSTATIC_BUILD -D_CRT_SECURE_NO_WARNINGS)

add_library(Scintilla STATIC ${CURRENT_HEADERS} ${CURRENT_SRCS} ${CURRENT_RC})

# 头路径挂在 target 上而不是 include_directories：BUILD_INTERFACE 给树内消费方
# （src/、lexlib/ 是编译期需要的），INSTALL_INTERFACE 给装出去之后的消费方——
# 只导出 include/（见文末 install(DIRECTORY)），lexlib/src 属实现细节。
target_include_directories(Scintilla PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/lexlib>
    $<INSTALL_INTERFACE:third-part/scintilla>
)

if (CMAKE_SYSTEM_NAME MATCHES Windows)
    target_link_libraries(Scintilla PUBLIC imm32)
    # 内置 SurfaceFactory 由 SCINTILLA_SURFACE_FACTORY_D2D 宏是否定义决定：
    # 定义=Direct2D/DirectWrite，未定义=GDI
    # 上层未注册宿主工厂时，Platform_Initialise 按该宏创建内置后端。
    option(SCINTILLA_SURFACE_FACTORY_D2D "Use Direct2D as the built-in Scintilla SurfaceFactory" OFF)
    if (SCINTILLA_SURFACE_FACTORY_D2D)
        target_compile_definitions(Scintilla PUBLIC SCINTILLA_SURFACE_FACTORY_D2D)
    endif()
endif()

if (NOT CMAKE_SYSTEM_NAME MATCHES Windows)
    target_compile_options(Scintilla PRIVATE -fPIC)
   add_dependencies(Scintilla swinx)
endif()

if (EMSCRIPTEN)
    # wasm 不打开 -fexceptions（整套 EH 只能全模块开，见 ScintillaNoExcept.h）；
    # 用 -fno-exceptions 关掉异常机制，再由这个头把 try/catch/throw 语法降级。
    target_compile_options(Scintilla PRIVATE
        -fno-exceptions
        -include ${CMAKE_CURRENT_SOURCE_DIR}/ScintillaNoExcept.h)
endif()
set(OPTION_LIBS ${OPTION_LIBS} Scintilla CACHE INTERNAL "option_lib")
set_target_properties (Scintilla PROPERTIES
    FOLDER third-part
)

# 头文件供外部工程引用：include/ 是 Scintilla 的公有头目录（Scintilla.h / SciLexer.h /
# ILexer.h / ScintillaHeadless.h 等），lexlib、src 属实现细节，不导出。
# 外部工程加 -I<prefix>/third-part/scintilla 后直接 #include <Scintilla.h>。
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/"
    DESTINATION third-part/scintilla
    FILES_MATCHING PATTERN "*.h"
)

install(TARGETS Scintilla
    RUNTIME DESTINATION bin/$<CONFIG>
    LIBRARY DESTINATION lib/$<CONFIG>
    ARCHIVE DESTINATION lib/$<CONFIG>
)

# Standalone Win32 window host that exercises the built-in GDI and D2D
# SurfaceFactory backends under Visual Leak Detector. It is a separate
# executable (not part of the Scintilla static library) and is only built when
# MSVC and VLD are available.
if (MSVC)
    option(SCINTILLA_SURFACE_TEST_USE_VLD "Enable Visual Leak Detector in ScintillaSurfaceLeakTest" OFF)
    find_path(SCINTILLA_VLD_INCLUDE_DIR vld.h
        PATHS "$ENV{VLD_DIR}/include"
              "C:/Program Files (x86)/Visual Leak Detector/include"
        NO_DEFAULT_PATH)
    add_executable(ScintillaSurfaceLeakTest test/SurfaceLeakTest.cpp)
    target_link_libraries(ScintillaSurfaceLeakTest PRIVATE Scintilla comctl32)
    set_target_properties(ScintillaSurfaceLeakTest PROPERTIES FOLDER third-part)
    if (SCINTILLA_SURFACE_TEST_USE_VLD AND SCINTILLA_VLD_INCLUDE_DIR)
        target_compile_definitions(ScintillaSurfaceLeakTest PRIVATE SCINTILLA_SURFACE_TEST_USE_VLD)
        target_include_directories(ScintillaSurfaceLeakTest PRIVATE ${SCINTILLA_VLD_INCLUDE_DIR})
        configure_file(test/vld.ini.in "${CMAKE_CURRENT_BINARY_DIR}/vld.ini" COPYONLY)
        add_custom_command(TARGET ScintillaSurfaceLeakTest POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_BINARY_DIR}/vld.ini"
                "$<TARGET_FILE_DIR:ScintillaSurfaceLeakTest>/vld.ini")
    endif()
endif()
