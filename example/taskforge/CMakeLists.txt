# =============================================================================
# taskforge —— cxx14_on_cxx98 的业务集成示例（纯 C++98 库 + 可自选消费方标准）
#
# 两种集成方式（本文件用 CMAKE_SOURCE_DIR/CMAKE_CURRENT_SOURCE_DIR 守卫区分）：
#
#   1) 顶层接入（推荐，随库一起构建）：
#        cmake -S . -B build -DCXX14_BUILD_EXAMPLES=ON
#        cmake --build build -j2 && ctest --test-dir build -L cxx14_examples
#      本目录是 add_subdirectory 子工程（父工程已 cmake_minimum_required/
#      project）：TASKFORGE_USE_CXX14_LIB 默认 ON，taskforge 直接链接父工程的
#      cxx14_smart_ptr 目标（示例消费本库，不重复编译 src/libs.cpp），示例测试
#      打标签 cxx14_examples，与主测试集分离。
#
#   2) 独立构建（示例工程自带 project()）：
#        cmake -S example/taskforge -B build
#        cmake --build build -j2 && ctest --test-dir build --output-on-failure
#      TASKFORGE_USE_CXX14_LIB 默认 OFF（C++14 + std 别名，行为基线）；
#      传 -DTASKFORGE_USE_CXX14_LIB=ON 走 cxx14_on_cxx98：
#        cmake -S example/taskforge -B build-cxx14 \
#          -DTASKFORGE_USE_CXX14_LIB=ON \
#          -DTASKFORGE_CXX14_ROOT=/path/to/cxx14-on-cxx98
#
# 语言标准与库集成解耦：库头是纯 C++98 代码，消费方可用 C++98/11/14/17/20
# 编译器包含（语义仍 C++98）。TASKFORGE_CXX_STANDARD 显式覆盖消费方标准
# （lib 模式默认 98；std 别名模式默认 14、要求 C++14+）。第 4 组合示例：
#   cmake -S example/taskforge -B build-lib-cxx14 \
#     -DTASKFORGE_USE_CXX14_LIB=ON -DTASKFORGE_CXX_STANDARD=14
#
# 保持 CMake 2.8.12 兼容（老 CentOS6 环境）：只用 option/if/路径探测级别语法。
# =============================================================================

# 独立构建才声明本工程；子目录模式下不得重复 cmake_minimum_required/project
# （父工程已声明，重复声明会改写 policy/工程名，属于「非惯例的子工程自立」）。
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(TASKFORGE_STANDALONE TRUE)
  cmake_minimum_required(VERSION 2.8.12...3.5)
  project(taskforge C CXX)
else()
  set(TASKFORGE_STANDALONE FALSE)
endif()

# 两种集成方式默认值（option() 不覆盖用户显式 -D 传入的 cache 值）：
#   * 独立构建默认 std 别名（C++14），保持示例原本的行为基线；
#   * 子目录模式默认消费 cxx14_on_cxx98（C++98）——示例的意义就是展示本库。
if(TASKFORGE_STANDALONE)
  option(TASKFORGE_USE_CXX14_LIB "Use cxx14_on_cxx98 instead of std aliases" OFF)
else()
  option(TASKFORGE_USE_CXX14_LIB "Use cxx14_on_cxx98 instead of std aliases" ON)
endif()

# 库根默认 = 本工程所在仓库根（example/taskforge → 上两级）。独立构建与子目录
# 模式都成立；若把本工程拷到仓库外独立使用，用 -DTASKFORGE_CXX14_ROOT 覆盖。
set(TASKFORGE_CXX14_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.."
    CACHE PATH "Path to cxx14_on_cxx98 checkout (repo root)")

# 语言标准与「std 别名 / cxx14 库」解耦（R4 T10）：
#   * cxx14 库头是纯 C++98 代码，消费方可用 C++98/11/14/17/20 编译器包含
#     （语义仍为 C++98）；
#   * 默认：cxx14 库模式 98（交付标准）、std 别名模式 14（std 基线，示例自身
#     使用 std::shared_timed_mutex）；用 -DTASKFORGE_CXX_STANDARD=<值> 覆盖；
#   * std 别名模式要求 C++14+（示例自身语义，不是库的限制）。
set(TASKFORGE_CXX_STANDARD "" CACHE STRING
    "C++ standard used to compile taskforge (98/11/14/17/20; default: 98 for cxx14 lib, 14 for std aliases)")
if("${TASKFORGE_CXX_STANDARD}" STREQUAL "")
  if(TASKFORGE_USE_CXX14_LIB)
    set(TASKFORGE_CXX_STANDARD 98)
  else()
    set(TASKFORGE_CXX_STANDARD 14)
  endif()
endif()
set(_TASKFORGE_SUPPORTED_CXX_STANDARDS 98 11 14 17 20)
list(FIND _TASKFORGE_SUPPORTED_CXX_STANDARDS "${TASKFORGE_CXX_STANDARD}" _taskforge_std_index)
if(_taskforge_std_index EQUAL -1)
  message(FATAL_ERROR
    "TASKFORGE_CXX_STANDARD=${TASKFORGE_CXX_STANDARD} 不支持；允许 98/11/14/17/20")
endif()
if(NOT TASKFORGE_USE_CXX14_LIB AND _taskforge_std_index LESS 2)
  message(FATAL_ERROR
    "std 别名模式需要 C++14+（示例自身使用 std::shared_timed_mutex）；"
    "纯 C++98 请用 -DTASKFORGE_USE_CXX14_LIB=ON（此时默认 TASKFORGE_CXX_STANDARD=98）")
endif()

if(CMAKE_VERSION VERSION_LESS 3.1)
  # CMake 2.8.12 没有 CXX_STANDARD 属性：直接传编译器标准旗标。
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++${TASKFORGE_CXX_STANDARD}")
else()
  set(CMAKE_CXX_STANDARD ${TASKFORGE_CXX_STANDARD})
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()

option(TASKFORGE_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(TASKFORGE_SANITIZE)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address,undefined -fno-omit-frame-pointer")
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address,undefined")
endif()

if(NOT MSVC)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic")
endif()

find_package(Threads REQUIRED)

include_directories("${CMAKE_CURRENT_SOURCE_DIR}/include")

set(TASKFORGE_SOURCES
  src/thread_pool.cpp
  src/scheduler.cpp
  src/metrics.cpp
  src/alert.cpp
  src/task_graph.cpp
  src/time_series.cpp
  src/config_store.cpp
)

# cxx14_on_cxx98 的接入来源：
#   * 子目录模式（父工程定义了 cxx14_smart_ptr）：直接链接该目标，include 路径/
#     线程依赖由目标的 INTERFACE 传播 —— 这才是「示例消费本库」的正确形态，
#     也不重复编译 src/libs.cpp（否则同一符号会进两个静态库）；
#   * 独立模式：从 TASKFORGE_CXX14_ROOT 探测布局（见下）。
set(TASKFORGE_CXX14_LINK_TARGET "")
if(TASKFORGE_USE_CXX14_LIB)
  add_definitions(-DTASKFORGE_USE_CXX14_LIB)
  if(TARGET cxx14_smart_ptr)
    set(TASKFORGE_CXX14_LINK_TARGET cxx14_smart_ptr)
  else()
    # 独立模式布局探测（两种布局二选一）：
    #   现行标准布局：<root>/include/cxx14/cxx14.hpp + <root>/src/libs.cpp
    #   重构前旧布局：<root>/src/include/cxx14/cxx14.hpp + <root>/src/src/libs.cpp
    # 旧布局自 2026 结构迁移（commit a717231）起已不存在，保留该回退是为了
    # 老 checkout 仍能独立构建本示例；修复了旧版本两个 elseif 复制粘贴成同一
    # 路径（回退分支永远不可达）的问题。
    set(TASKFORGE_CXX14_INCLUDE_DIR "")
    set(TASKFORGE_CXX14_LIBS_CPP "")
    if(EXISTS "${TASKFORGE_CXX14_ROOT}/include/cxx14/cxx14.hpp")
      set(TASKFORGE_CXX14_INCLUDE_DIR "${TASKFORGE_CXX14_ROOT}/include")
    elseif(EXISTS "${TASKFORGE_CXX14_ROOT}/src/include/cxx14/cxx14.hpp")
      set(TASKFORGE_CXX14_INCLUDE_DIR "${TASKFORGE_CXX14_ROOT}/src/include")
    endif()
    if("${TASKFORGE_CXX14_INCLUDE_DIR}" STREQUAL "")
      message(FATAL_ERROR
        "TASKFORGE_USE_CXX14_LIB=ON but cxx14/cxx14.hpp was not found under "
        "${TASKFORGE_CXX14_ROOT}/include (current layout) or "
        "${TASKFORGE_CXX14_ROOT}/src/include (pre-refactor layout); "
        "set TASKFORGE_CXX14_ROOT to the cxx14_on_cxx98 repo root.")
    endif()
    if(EXISTS "${TASKFORGE_CXX14_ROOT}/src/libs.cpp")
      set(TASKFORGE_CXX14_LIBS_CPP "${TASKFORGE_CXX14_ROOT}/src/libs.cpp")
    elseif(EXISTS "${TASKFORGE_CXX14_ROOT}/src/src/libs.cpp")
      set(TASKFORGE_CXX14_LIBS_CPP "${TASKFORGE_CXX14_ROOT}/src/src/libs.cpp")
    endif()
    include_directories(SYSTEM "${TASKFORGE_CXX14_INCLUDE_DIR}")
    if(TASKFORGE_CXX14_LIBS_CPP)
      list(APPEND TASKFORGE_SOURCES "${TASKFORGE_CXX14_LIBS_CPP}")
    endif()
  endif()
endif()

add_library(taskforge STATIC ${TASKFORGE_SOURCES})
if(TASKFORGE_CXX14_LINK_TARGET)
  target_link_libraries(taskforge PUBLIC ${TASKFORGE_CXX14_LINK_TARGET})
endif()
if(TARGET Threads::Threads)
  target_link_libraries(taskforge PUBLIC Threads::Threads)
else()
  target_link_libraries(taskforge PUBLIC ${CMAKE_THREAD_LIBS_INIT})
endif()

add_executable(taskforge_demo demo/risk_pipeline.cpp)
target_link_libraries(taskforge_demo PRIVATE taskforge)

add_executable(taskforge_tests tests/test_main.cpp)
target_link_libraries(taskforge_tests PRIVATE taskforge)

add_executable(taskforge_graph_pipeline_tests tests/test_graph_pipeline.cpp)
target_link_libraries(taskforge_graph_pipeline_tests PRIVATE taskforge)

add_executable(taskforge_lifetime_time_config_tests tests/test_lifetime_time_config.cpp)
target_link_libraries(taskforge_lifetime_time_config_tests PRIVATE taskforge)

add_executable(taskforge_stress_tests tests/test_stress.cpp)
target_link_libraries(taskforge_stress_tests PRIVATE taskforge)

# 独立构建需要自己开启 testing；子目录模式下父工程 include(CTest) 已开启
# （BUILD_TESTING=ON 时），重复 enable_testing() 无意义。
if(TASKFORGE_STANDALONE)
  enable_testing()
endif()

add_test(NAME taskforge_tests COMMAND taskforge_tests)
add_test(NAME taskforge_graph_pipeline_tests COMMAND taskforge_graph_pipeline_tests)
add_test(NAME taskforge_lifetime_time_config_tests COMMAND taskforge_lifetime_time_config_tests)
add_test(NAME taskforge_stress_tests COMMAND taskforge_stress_tests)
add_test(NAME taskforge_demo COMMAND taskforge_demo)
set_tests_properties(taskforge_demo PROPERTIES
  PASS_REGULAR_EXPRESSION "taskforge demo: orders=200 accepted=138 rejected=62 alerts=1")

# 示例测试统一标签：与库主测试集（cxx14_public/cxx14_infra）分离，
# `ctest -L cxx14_examples` 只跑示例集成测试。
set_tests_properties(
  taskforge_tests
  taskforge_graph_pipeline_tests
  taskforge_lifetime_time_config_tests
  taskforge_stress_tests
  taskforge_demo
  PROPERTIES
    TIMEOUT 60
    LABELS cxx14_examples
)
