cmake_minimum_required(VERSION 3.16)
project(cxx14_smart_ptr LANGUAGES CXX)

# cxx14::smart_ptr —— 纯 C++98 实现的 C++14 智能指针。
#
# 组成：
#   include/cxx14/{type_traits,move,variadic}.hpp  纯 C++98 基础模块（不用编译器内建 trait）
#   include/cxx14/atomic/atomic.hpp                       原子与锁模块（GCC/Clang 内建 + 锁退化）
#   include/cxx14/{unique_ptr,shared_ptr*}.hpp     由 GCC 6.4 libstdc++ 源码逐条改造而来
#
# 构建只要求支持 C++98 的编译器，不使用 -nostdinc++，也不依赖第三方头文件树。
set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(cxx14_smart_ptr STATIC src/libs.cpp)
add_library(cxx14::smart_ptr ALIAS cxx14_smart_ptr)

target_include_directories(cxx14_smart_ptr PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_options(cxx14_smart_ptr PUBLIC -Wall -Wextra -pedantic)
target_link_libraries(cxx14_smart_ptr PUBLIC Threads::Threads)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  enable_testing()

  foreach(t
      type_traits_test
      move_test
      variadic_test
      atomic_test
      unique_ptr_test
      shared_ptr_test
      diamond_resource_test
      move_optim_test
      move_align_test
      move_exception_test
      smoke)
    add_executable(${t} tests/${t}.cpp)
    target_link_libraries(${t} PRIVATE cxx14::smart_ptr)
    add_test(NAME ${t} COMMAND ${t})
  endforeach()

  # GCC 6.4 原生测试集：作为独立的 ctest 用例（FAIL-LIB>0 时有意失败）
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py")
    add_test(NAME gcc_tests
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py
                     --profile cxx98 --jobs 4)
    set_tests_properties(gcc_tests PROPERTIES TIMEOUT 1800)
  endif()

  # 公开面布局守卫：两级公开面（伞头 → 模块聚合头 → 细头/detail）机器校验
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layout.py")
    add_test(NAME layout_guard
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layout.py
                     --repo ${CMAKE_CURRENT_SOURCE_DIR})
    set_tests_properties(layout_guard PROPERTIES TIMEOUT 120)
  endif()

  # 负向测试：规格是「必须编译失败」，每个用例自带 NEG-EXPECT 诊断正则。
  # 与 gcc_tests 一样是独立 gate：用例编译通过（约束失效）或失败原因不符都判失败。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_negative_tests.py")
    add_test(NAME negative_tests
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/run_negative_tests.py
                     --repo ${CMAKE_CURRENT_SOURCE_DIR}
                     --cxx ${CMAKE_CXX_COMPILER} --jobs 4)
    set_tests_properties(negative_tests PROPERTIES TIMEOUT 600)
  endif()
endif()

# ---------------------------------------------------------------------------
# GCC 6.4 自带智能指针测试集运行器（可选入口）
#
# 运行器自己生成"适配副本"、调用编译器并链接 testsuite/util 辅助实现，
# 不依赖 CMake 的编译参数，因此也可以脱离 CMake 直接运行（便于切换 profile）：
#   python3 src/tools/run_gcc_tests.py --profile cxx98 --list
# ---------------------------------------------------------------------------
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py")
  add_custom_target(gcc_tests
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py --profile cxx98
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    USES_TERMINAL
    COMMENT "运行 GCC 6.4 智能指针测试集（profile=cxx98）")

endif()
