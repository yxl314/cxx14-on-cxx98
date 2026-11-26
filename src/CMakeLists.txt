cmake_minimum_required(VERSION 3.16)
project(cxx14_smart_ptr LANGUAGES CXX)

# cxx14::smart_ptr —— 基线：从 GCC 6.4 libstdc++ 搬来的智能指针实现，
# 命名空间 std -> cxx14。编译期使用随库分发的 GCC 6.4 头文件树，
# 因此必须 -nostdinc++（宿主 libstdc++ 只提供运行库）。
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(GCC64_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/gcc-6.4/include")
set(GCC64_TARGET "${CMAKE_LIBRARY_ARCHITECTURE}")

if(NOT EXISTS "${GCC64_ROOT}/${GCC64_TARGET}/c++/6/bits/c++config.h")
  message(FATAL_ERROR "缺少随库分发的 libstdc++ 头文件树：${GCC64_ROOT}")
endif()

add_library(cxx14_smart_ptr STATIC src/libs.cpp)
add_library(cxx14::smart_ptr ALIAS cxx14_smart_ptr)

target_include_directories(cxx14_smart_ptr
  PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
  SYSTEM PUBLIC
    "${GCC64_ROOT}/c++/6"
    "${GCC64_ROOT}/${GCC64_TARGET}/c++/6")

target_compile_options(cxx14_smart_ptr PUBLIC -nostdinc++ -Wall -Wextra)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  enable_testing()
  add_executable(cxx14_smart_ptr_smoke tests/smoke.cpp)
  target_link_libraries(cxx14_smart_ptr_smoke PRIVATE cxx14::smart_ptr)
  add_test(NAME smoke COMMAND cxx14_smart_ptr_smoke)
endif()
