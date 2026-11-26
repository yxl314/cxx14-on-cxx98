cmake_minimum_required(VERSION 3.16)
project(cxx14_smart_ptr LANGUAGES CXX)

# cxx14::smart_ptr —— 纯 C++98 实现的 C++14 智能指针。
#
# 组成：
#   include/cxx14/{type_traits,move,variadic}.hpp  纯 C++98 基础模块（不用编译器内建 trait）
#   include/cxx14/atomic.hpp                       原子与锁模块（GCC/Clang 内建 + 锁退化）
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
      smoke)
    add_executable(${t} tests/${t}.cpp)
    target_link_libraries(${t} PRIVATE cxx14::smart_ptr)
    add_test(NAME ${t} COMMAND ${t})
  endforeach()

  # GCC 6.4 原生测试集运行器（若已接入）
  find_program(PYTHON3 python3)
  if(PYTHON3 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py")
    add_test(NAME gcc_tests
             COMMAND ${PYTHON3} "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py" --profile cxx98)
  endif()
endif()
