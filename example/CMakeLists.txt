cmake_minimum_required(VERSION 3.16)
project(cxx14_smart_ptr_example LANGUAGES CXX)

# 独立示例工程：把 ../src 作为子目录引入，演示 cxx14:: 智能指针在纯 C++98 下的用法。
#   cmake -S example -B build-example
#   cmake --build build-example -j
#   ./build-example/cxx14_smart_ptr_example
set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../src" "${CMAKE_CURRENT_BINARY_DIR}/cxx14")

add_executable(cxx14_smart_ptr_example main.cpp)
target_link_libraries(cxx14_smart_ptr_example PRIVATE cxx14::smart_ptr)
