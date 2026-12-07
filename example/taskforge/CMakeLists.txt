cmake_minimum_required(VERSION 2.8.12...3.5)
project(taskforge C CXX)

option(TASKFORGE_USE_CXX14_LIB "Use cxx14_on_cxx98 instead of std aliases" OFF)
# 本仓已把 taskforge 并入主仓库（example/taskforge/），库根 = 仓库根（上两级）；
# 历史上 taskforge 是独立仓库、与 cxx14_on_cxx98 平级，故旧默认值是 "../cxx14_on_cxx98"。
set(TASKFORGE_CXX14_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.."
    CACHE PATH "Path to cxx14_on_cxx98 checkout (repo root)")

if(CMAKE_VERSION VERSION_LESS 3.1)
  if(TASKFORGE_USE_CXX14_LIB)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++98")
  else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++14")
  endif()
else()
  if(TASKFORGE_USE_CXX14_LIB)
    set(CMAKE_CXX_STANDARD 98)
  else()
    set(CMAKE_CXX_STANDARD 14)
  endif()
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

if(TASKFORGE_USE_CXX14_LIB)
  # cxx14_on_cxx98 标准模块化布局：公开头在 <root>/include，实现在 <root>/src/libs.cpp；
  # 同时兼容旧布局 <root>/src/include（重构前），两种都探测，二选一。
  set(TASKFORGE_CXX14_INCLUDE_DIR "")
  set(TASKFORGE_CXX14_LIBS_CPP "")
  if(EXISTS "${TASKFORGE_CXX14_ROOT}/include/cxx14/cxx14.hpp")
    set(TASKFORGE_CXX14_INCLUDE_DIR "${TASKFORGE_CXX14_ROOT}/include")
  elseif(EXISTS "${TASKFORGE_CXX14_ROOT}/include/cxx14/cxx14.hpp")
    set(TASKFORGE_CXX14_INCLUDE_DIR "${TASKFORGE_CXX14_ROOT}/src/include")
  else()
    message(FATAL_ERROR
      "TASKFORGE_USE_CXX14_LIB=ON but cxx14/cxx14.hpp was not found under "
      "${TASKFORGE_CXX14_ROOT}/include or ${TASKFORGE_CXX14_ROOT}/src/include; "
      "set TASKFORGE_CXX14_ROOT.")
  endif()
  if(EXISTS "${TASKFORGE_CXX14_ROOT}/src/libs.cpp")
    set(TASKFORGE_CXX14_LIBS_CPP "${TASKFORGE_CXX14_ROOT}/src/libs.cpp")
  elseif(EXISTS "${TASKFORGE_CXX14_ROOT}/src/libs.cpp")
    set(TASKFORGE_CXX14_LIBS_CPP "${TASKFORGE_CXX14_ROOT}/src/libs.cpp")
  endif()
  include_directories(SYSTEM "${TASKFORGE_CXX14_INCLUDE_DIR}")
  add_definitions(-DTASKFORGE_USE_CXX14_LIB)
  if(TASKFORGE_CXX14_LIBS_CPP)
    list(APPEND TASKFORGE_SOURCES "${TASKFORGE_CXX14_LIBS_CPP}")
  endif()
endif()

add_library(taskforge STATIC ${TASKFORGE_SOURCES})
if(TARGET Threads::Threads)
  target_link_libraries(taskforge PUBLIC Threads::Threads)
else()
  target_link_libraries(taskforge PUBLIC ${CMAKE_THREAD_LIBS_INIT})
endif()

add_executable(taskforge_demo example/risk_pipeline.cpp)
target_link_libraries(taskforge_demo PRIVATE taskforge)

add_executable(taskforge_tests tests/test_main.cpp)
target_link_libraries(taskforge_tests PRIVATE taskforge)

add_executable(taskforge_graph_pipeline_tests tests/test_graph_pipeline.cpp)
target_link_libraries(taskforge_graph_pipeline_tests PRIVATE taskforge)

add_executable(taskforge_lifetime_time_config_tests tests/test_lifetime_time_config.cpp)
target_link_libraries(taskforge_lifetime_time_config_tests PRIVATE taskforge)

add_executable(taskforge_stress_tests tests/test_stress.cpp)
target_link_libraries(taskforge_stress_tests PRIVATE taskforge)

enable_testing()
add_test(NAME taskforge_tests COMMAND taskforge_tests)
add_test(NAME taskforge_graph_pipeline_tests COMMAND taskforge_graph_pipeline_tests)
add_test(NAME taskforge_lifetime_time_config_tests COMMAND taskforge_lifetime_time_config_tests)
add_test(NAME taskforge_stress_tests COMMAND taskforge_stress_tests)
add_test(NAME taskforge_demo COMMAND taskforge_demo)
set_tests_properties(taskforge_demo PROPERTIES
  PASS_REGULAR_EXPRESSION "taskforge demo: orders=200 accepted=138 rejected=62 alerts=1")
set_tests_properties(
  taskforge_tests
  taskforge_graph_pipeline_tests
  taskforge_lifetime_time_config_tests
  taskforge_stress_tests
  taskforge_demo
  PROPERTIES TIMEOUT 60
)
