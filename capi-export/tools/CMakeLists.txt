# SOUI C ABI re-export library (soui4_c)
#
# Public headers: ../../SOUI/include/interface/capi/*-capi.h (declarations are
# merged directly into the existing capi headers, keeping their original macros).
# Hand-written support files and generator live under ./ and
# ../../SOUI/include/interface/capi/.
# Generated wrapper .cpp files are emitted into the build tree at configure
# time (never committed to the source tree).
#
# SOUI_BUILD_C_API_STATIC=ON builds a static archive instead of a shared
# library.  In that mode the target publishes SOUI_CAPI_STATIC so Windows
# consumers do not mark the API dllimport.  For a fully standalone archive
# also configure SOUI_ENABLE_CORE_LIB=ON (and usually SOUI_ENABLE_COM_LIB=ON).

set(SOUI_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../SOUI/include")
set(SOUI_CAPI_DIR "${SOUI_INCLUDE_DIR}/interface/capi")

find_package(Python3 COMPONENTS Interpreter QUIET)
if(NOT Python3_Interpreter_FOUND)
    message(FATAL_ERROR "soui4_c requires Python 3 to generate the C API wrappers")
endif()

set(CAPI_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${CAPI_GENERATED_DIR}")
file(GLOB_RECURSE CAPI_INTERFACE_HEADERS CONFIGURE_DEPENDS
    "${SOUI_INCLUDE_DIR}/interface/*-i.h"
    "${PROJECT_SOURCE_DIR}/utilities/include/interface/*.h")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/generate_capi.py")
execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/generate_capi.py"
            --impl-dir "${CAPI_GENERATED_DIR}" --no-headers
    RESULT_VARIABLE _capi_gen_rc
)
if(NOT _capi_gen_rc EQUAL 0)
    message(FATAL_ERROR "generate_capi.py failed with code ${_capi_gen_rc}")
endif()
file(GLOB CAPI_GEN_SOURCES CONFIGURE_DEPENDS "${CAPI_GENERATED_DIR}/*.cpp")

file(GLOB CAPI_PUBLIC_HEADERS CONFIGURE_DEPENDS
    "${SOUI_CAPI_DIR}/*-capi.h")

set(CAPI_SOURCES
    ${CAPI_PUBLIC_HEADERS}
    ${SOUI_CAPI_DIR}/soui_capi_prelude.h
    ${SOUI_CAPI_DIR}/soui_capi_support.h
    ${SOUI_CAPI_DIR}/soui_capi_support.cpp
    ${SOUI_CAPI_DIR}/soui_capi_global.cpp
    ${CAPI_GEN_SOURCES}
)

if(SOUI_BUILD_C_API_STATIC)
    add_library(soui4_c STATIC ${CAPI_SOURCES})
    target_compile_definitions(soui4_c PUBLIC SOUI_CAPI_STATIC)
else()
    add_library(soui4_c SHARED ${CAPI_SOURCES})
    target_compile_definitions(soui4_c PRIVATE SOUI_CAPI_EXPORTS)
endif()

target_include_directories(soui4_c
    PUBLIC
        ${SOUI_INCLUDE_DIR}
    PRIVATE
        ${SOUI_CAPI_DIR}
)
target_link_libraries(soui4_c PRIVATE soui4 utilities4)
add_dependencies(soui4_c soui4 utilities4)
if(UNIX)
    # soui_capi_global.cpp uses dlopen/dlsym for soui_component_load.
    target_link_libraries(soui4_c PRIVATE ${CMAKE_DL_LIBS})
endif()
if(SOUI_BUILD_C_API_STATIC)
    set_target_properties(soui4_c PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

# Portable pure-C self-test (used by static-build CI on Linux/macOS and locally).
# EXCLUDE_FROM_ALL keeps existing "build everything" flows unchanged; CI builds
# it explicitly with --target soui_capi_selftest.
add_executable(soui_capi_selftest EXCLUDE_FROM_ALL
    selftest/soui_capi_selftest.c
)
target_link_libraries(soui_capi_selftest PRIVATE soui4_c)
target_include_directories(soui_capi_selftest PRIVATE
    ${SOUI_INCLUDE_DIR}
    ${PROJECT_SOURCE_DIR}/utilities/include
    ${PROJECT_BINARY_DIR}/config
)
set_target_properties(soui_capi_selftest PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER capi
)
if(UNIX)
    target_link_libraries(soui_capi_selftest PRIVATE ${CMAKE_DL_LIBS})
endif()
if(CMAKE_SYSTEM_NAME MATCHES Linux)
    # Static archives are not guaranteed to be compiled with -fPIC; avoid PIE
    # link failures on toolchains whose default executable is PIE.
    target_link_options(soui_capi_selftest PRIVATE -no-pie)
endif()

if(MSVC)
    # Keep all generated wrappers warning-clean on newer MSVC levels.
    target_compile_options(soui4_c PRIVATE /wd4090 /wd4244 /wd4267)
endif()

if(NOT SOUI_BUILD_C_API_STATIC AND NOT CMAKE_SYSTEM_NAME MATCHES Windows)
    set_target_properties(soui4_c PROPERTIES
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
endif()

set_target_properties(soui4_c PROPERTIES
    FOLDER capi
)

install(TARGETS soui4_c
    RUNTIME DESTINATION bin/$<CONFIG>
    LIBRARY DESTINATION lib/$<CONFIG>
    ARCHIVE DESTINATION lib/$<CONFIG>
)
