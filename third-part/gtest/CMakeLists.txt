
# Defines pre_project_set_up_hermetic_build() and set_up_hermetic_build().
include(cmake/hermetic_build.cmake OPTIONAL)

if (COMMAND pre_project_set_up_hermetic_build)
  pre_project_set_up_hermetic_build()
endif()

########################################################################
#
# Project-wide settings

# Name of the project.
#
# CMake files in this project can refer to the root source directory
# as ${gtest_SOURCE_DIR} and to the root binary directory as
# ${gtest_BINARY_DIR}.
# Language "C" is required for find_package(Threads).
project(gtest CXX C)

if (COMMAND set_up_hermetic_build)
  set_up_hermetic_build()
endif()

add_definitions(-D_HAS_TR1_NAMESPACE)

# Where Google Test's .h files can be found.
include_directories(
  ${gtest_SOURCE_DIR}/include
  ${gtest_SOURCE_DIR})
  
########################################################################
add_library(gtest STATIC src/gtest-all.cc src/gtest_main.cc)
if(MSVC AND MSVC_VERSION GREATER_EQUAL 1900)
    # VS2015+ 的 <tuple> 在 _HAS_TR1_NAMESPACE 下把 std::tr1::tuple 实现为
    # std::tuple 的别名，gtest 自带的 tr1 tuple 特化（gtest-tuple.h）会与
    # std::tuple_size/tuple_element 冲突（C2888/C3855/C2039）。禁用 tr1 tuple：
    # fun_test 不使用 TEST_P/TYPED_TEST，不受影响。
    target_compile_definitions(gtest PUBLIC GTEST_HAS_TR1_TUPLE=0)
endif()

set_target_properties (gtest PROPERTIES
    FOLDER third-part
)

# 把公有头装进预编译包，供引用 soui4 的工程直接集成 gtest。
# include/gtest/ 下是 gtest.h 及 internal/；装到 third-part/gtest/gtest 后，
# 消费方 -I<prefix>/third-part/gtest 即可 #include <gtest/gtest.h>。
# *.pump 是生成器模板，src/gtest-internal-inl.h 只在编译 gtest 自身时需要，均不导出。
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/gtest/"
    DESTINATION third-part/gtest/gtest
    FILES_MATCHING PATTERN "*.h"
)

install(TARGETS gtest
    RUNTIME DESTINATION bin/$<CONFIG>
    LIBRARY DESTINATION lib/$<CONFIG>
    ARCHIVE DESTINATION lib/$<CONFIG>
)
