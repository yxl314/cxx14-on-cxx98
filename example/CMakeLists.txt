cmake_minimum_required(VERSION 3.16)
project(cxx14_examples LANGUAGES CXX)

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
# 用法（不需要改根工程，独立构建）：
#   cmake -S example -B build-example
#   cmake --build build-example -j
#   ./build-example/cxx14_example
#
# 库只提供一个静态 target `cxx14::smart_ptr`（= cxx14_smart_ptr 的别名；
# 库本体是纯头文件 + 一个版本标识 TU，头文件按模块组织，链接该 target 即可
# 获得全部公开头目录与 pthread 依赖）。示例只包含伞头 <cxx14/cxx14.hpp>。
# ===========================================================================

set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 把库本体作为子目录引入（源码树仍是唯一实现来源，示例不复制任何库代码）。
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../src"
                 "${CMAKE_CURRENT_BINARY_DIR}/cxx14")

add_executable(cxx14_example
  main.cpp
  stl.cpp
  smart_ptr.cpp
  concurrency.cpp
  chrono.cpp
  type_traits.cpp)

# 示例代码必须零告警编译：沿用库的公开告警口径（-Wall -Wextra -pedantic）。
target_compile_options(cxx14_example PRIVATE -Wall -Wextra -pedantic)
target_link_libraries(cxx14_example PRIVATE cxx14::smart_ptr)
