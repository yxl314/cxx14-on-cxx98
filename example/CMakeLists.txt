if(CMAKE_VERSION VERSION_LESS "3.12")
  cmake_minimum_required(VERSION 2.8.12)
else()
  cmake_minimum_required(VERSION 3.5...3.10)
endif()
project(cxx14_examples C CXX)

# ===========================================================================
# cxx14_on_cxx98 官方使用示例 —— 独立示例工程
#
# 组织：main.cpp 只做框架（分节标题 + 顺序调用），5 个域各一个 .cpp：
#   stl.cpp         ① STL（容器/迭代器/算法/支撑层）
#   smart_ptr.cpp   ② 智能指针（unique_ptr/shared_ptr/weak_ptr/<memory>）
#   concurrency.cpp ③ 并发套件（thread/mutex/cv/future/atomic/shared_timed_mutex）
#   chrono.cpp      ④ 时间（<chrono>/<ratio> + 时间相关 <system_error>）
#   type_traits.cpp ⑤ 类型萃取（A 类等价 + B 类有边界构造/trivial/nothrow 族）
#
# 用法（不需要改根工程，独立构建；兼容 CMake 2.8.12 起的老 C++98 环境）：
#   cd example
#   mkdir -p build-example && cd build-example
#   cmake ..
#   cmake --build . -j
#   ./cxx14_example
#
# 库只提供一个静态 target `cxx14::smart_ptr`（= cxx14_smart_ptr 的别名；
# 库本体是纯头文件 + 一个版本标识 TU，头文件按模块组织，链接该 target 即可
# 获得全部公开头目录与 pthread 依赖）。示例只包含伞头 <cxx14/cxx14.hpp>。
# ===========================================================================

# 把库本体作为子目录引入（源码树仍是唯一实现来源，示例不复制任何库代码）。
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../src"
                 "${CMAKE_CURRENT_BINARY_DIR}/cxx14")

include("${CMAKE_CURRENT_SOURCE_DIR}/../cmake/cxx14_cmake_compat.cmake")
find_package(Threads REQUIRED)
cxx14_enable_legacy_thread_flags()

add_executable(cxx14_example
  main.cpp
  stl.cpp
  smart_ptr.cpp
  concurrency.cpp
  chrono.cpp
  type_traits.cpp)
cxx14_set_cxx_standard(cxx14_example 98)

# 示例代码必须零告警编译：沿用库的公开告警口径（-Wall -Wextra -pedantic）。
cxx14_target_compile_options(cxx14_example -Wall -Wextra -pedantic)
cxx14_link_threads(cxx14_example)
target_link_libraries(cxx14_example PRIVATE cxx14_smart_ptr)
