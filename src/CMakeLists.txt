cmake_minimum_required(VERSION 3.16)
project(cxx14_smart_ptr LANGUAGES CXX)

# cxx14::smart_ptr —— 纯 C++98 实现的 C++14 智能指针。
#
# 组成（模块化两级公开面，见 include/cxx14/cxx14.hpp）：
#   include/cxx14/type_traits/type_traits.hpp   类型萃取（B 类优先编译器内建、无内建回退近似）
#   include/cxx14/move/move.hpp                 移动语义（tag / rvalue / move）
#   include/cxx14/variadic/{typelist,variadic}.hpp  可变参数模拟
#   include/cxx14/atomic/atomic.hpp             原子与锁模块（GCC/Clang 内建 + 锁退化）
#   include/cxx14/smart_ptr/{unique_ptr,shared_ptr*}.hpp  由 GCC 6.4 libstdc++ 源码逐条改造而来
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

# ---------------------------------------------------------------------------
# GoogleTest 1.8.1 —— 最后一个支持 C++98 的版本（src/third_party/googletest）
#
# 以源码形式编译为两个静态库：
#   cxx14_gtest      gtest-all.cc
#   cxx14_gtest_main gtest_main.cc（提供 main，测试 TU 只写 TEST()）
# 第三方头按 SYSTEM 引入，避免 -Wall/-Wextra/-pedantic 噪声；gtest 自身用 -w
# 编译（1.8.1 在 C++98 下仍有 anonymous variadic macro 扩展警告）。
# ---------------------------------------------------------------------------
set(CXX14_GTEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest")
if(NOT EXISTS "${CXX14_GTEST_DIR}/src/gtest-all.cc")
  message(FATAL_ERROR "缺少 C++98 版 GoogleTest：${CXX14_GTEST_DIR}")
endif()

add_library(cxx14_gtest STATIC "${CXX14_GTEST_DIR}/src/gtest-all.cc")
set_target_properties(cxx14_gtest PROPERTIES
  CXX_STANDARD 98 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_include_directories(cxx14_gtest SYSTEM PUBLIC
  "${CXX14_GTEST_DIR}/include" "${CXX14_GTEST_DIR}")
target_link_libraries(cxx14_gtest PUBLIC Threads::Threads)
if(MSVC)
  target_compile_options(cxx14_gtest PRIVATE /w)
else()
  target_compile_options(cxx14_gtest PRIVATE -w)
endif()

add_library(cxx14_gtest_main STATIC "${CXX14_GTEST_DIR}/src/gtest_main.cc")
set_target_properties(cxx14_gtest_main PROPERTIES
  CXX_STANDARD 98 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_link_libraries(cxx14_gtest_main PUBLIC cxx14_gtest)

# 把 tests/unit|integration 下的 *_test.cpp 注册为独立 CTest 用例。
function(cxx14_add_gtest_test src)
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}/tests" "${src}")
  string(REGEX REPLACE "/" "_" name "${rel}")
  string(REGEX REPLACE "\.cpp$" "" name "${name}")
  set(target "cxx14_test_${name}")
  add_executable(${target} "${src}")
  target_link_libraries(${target} PRIVATE cxx14::smart_ptr cxx14_gtest_main)
  # C++14 差分用例是开发机用的 C++14 对照，单独用 C++14 编译；
  # 其余 unit/integration 用例保持全库 C++98 口径。
  if(rel MATCHES "_cxx14_diff")
    set_target_properties(${target} PROPERTIES CXX_STANDARD 14)
  endif()
  add_test(NAME ${target} COMMAND ${target})
  set_tests_properties(${target} PROPERTIES TIMEOUT 300)
endfunction()

# Apple clang 走 libc++/libc++abi：exception_ptr 的 __cxa_* 入口在
# libc++abi 中，clang++ 默认不会替用户拉这个库；这里由 CMake 统一链接，
# 避免用户手工编译时只看到“undefined ___cxa_rethrow_primary_exception”。
if(APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  find_library(CXX14_CXXABI_LIBRARY c++abi)
  if(NOT CXX14_CXXABI_LIBRARY)
    message(FATAL_ERROR "macOS/libc++ 构建需要 libc++abi（未找到 c++abi）")
  endif()
  target_link_libraries(cxx14_smart_ptr PUBLIC ${CXX14_CXXABI_LIBRARY})
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR OR CXX14_BUILD_TESTS)
  enable_testing()

  # 新版布局：tests/unit/**/*_test.cpp、tests/integration/**/*_test.cpp。
  # 旧的 tests/ 根目录扁平用例在迁移期间继续支持，迁移完成后删除。
  file(GLOB_RECURSE CXX14_UNIT_TEST_SOURCES CONFIGURE_DEPENDS
       "${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/*_test.cpp")
  file(GLOB_RECURSE CXX14_INTEGRATION_TEST_SOURCES CONFIGURE_DEPENDS
       "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/*_test.cpp")
  list(SORT CXX14_UNIT_TEST_SOURCES)
  list(SORT CXX14_INTEGRATION_TEST_SOURCES)
  foreach(src ${CXX14_UNIT_TEST_SOURCES} ${CXX14_INTEGRATION_TEST_SOURCES})
    cxx14_add_gtest_test("${src}")
  endforeach()

  # 旧布局兼容（迁移完成后移除）：tests/ 根目录下的 *.cpp。
  file(GLOB CXX14_TEST_SOURCES CONFIGURE_DEPENDS
       "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
  list(SORT CXX14_TEST_SOURCES)
  foreach(src ${CXX14_TEST_SOURCES})
    get_filename_component(t "${src}" NAME_WE)
    add_executable(${t} "${src}")
    target_link_libraries(${t} PRIVATE cxx14::smart_ptr)
    if(WIN32)
      # Windows（MSYS2 UCRT64 + winpthreads）已知边界：并发模块的**运行时**用例
      # 仍有 winpthreads 与 POSIX 线程实现差异导致的现象（待专项排查，见
      # docs/cxx14兼容说明.md §8）；本平台只保证**编译通过**，
      # 不注册运行用例。el6（CentOS 6.10，glibc pthread）为并发运行时权威验证端。
      if(t MATCHES "^(concurrency_gthread_test|mutex_test|condition_variable_test|thread_test|future_test)$")
        message(STATUS "WIN32: 跳过并发运行时用例 ${t}（已知边界，仅编译）")
        continue()
      endif()
    endif()
    add_test(NAME ${t} COMMAND ${t})
    # 防挂死：所有自测统一给宽松超时。避免测试用“墙钟上界”兼职做
    # hang guard（那会把机器调度延迟误判成库缺陷）。
    set_tests_properties(${t} PROPERTIES TIMEOUT 300)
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

  # 模块级公开面烟测：17 个模块聚合头「单独 include 即可用」+ 代表性 API 运行。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/probe/probe_modules.py")
    add_test(NAME module_guard
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/probe/probe_modules.py
                     --repo ${CMAKE_CURRENT_SOURCE_DIR}
                     --cxx ${CMAKE_CXX_COMPILER} --jobs 4)
    set_tests_properties(module_guard PROPERTIES TIMEOUT 300)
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

  # 平台差异边界守卫（方案 §门禁 platform_guard）：detail/platform/ 之外不得出现
  # 原始平台宏、平台系统头、裸 __attribute__/__declspec、内联汇编，业务头也不得
  # 用 CXX14_PLATFORM_*/CXX14_HAS_* 做能力分支；select/ 与 platform.hpp 同样
  # 只允许消费归一化宏/ID。存量业务头例外逐条登记在 tools/platform_guard.py 的
  # BASELINE_EXCEPTIONS（文件前缀 + 规则 + 原因 + P6b 清零批次，只减不增）。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/platform_guard.py")
    add_test(NAME platform_guard
             COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/platform_guard.py"
                     --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
    set_tests_properties(platform_guard PROPERTIES TIMEOUT 120)

    # 合成违规自检：证明 scanner 对业务头/select 违规判 FAIL，同时不误伤
    # detect.hpp 的原始宏与 compiler/os/arch/abi 后端的系统头/属性/asm。
    add_test(NAME platform_guard_selftest
             COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/platform_guard.py"
                     --selftest --gate)
    set_tests_properties(platform_guard_selftest PROPERTIES TIMEOUT 120)
  endif()
endif()
    # 标准库依赖门禁：仅依赖 C++98 标准库 + 编译器内建（静态扫描 + nm 链接级
    # + 与宿主 libstdc++ 内部头双向共存编译）。
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/probe_std_deps.py")
      add_test(NAME std_deps_guard
               COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/probe_std_deps.py"
                       --repo "${CMAKE_CURRENT_SOURCE_DIR}" --cxx "${CMAKE_CXX_COMPILER}"
                       --link-check --hostile --gate)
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
