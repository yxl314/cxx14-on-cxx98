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

# 调用层守卫 api_guard（Clang AST/clang-query）默认 OFF：需要现代 clang-query，
# 老编译器/无 LLVM 环境不应被阻塞；CI 单独 job 用
#   cmake -S . -B build -DCXX14_ENABLE_API_GUARD=ON
# 显式开启（开启后仍允许 clang-query 缺失时由脚本明确 SKIP，见 tools/api_guard.py）。
option(CXX14_ENABLE_API_GUARD
       "Enable api_guard CTest cases (requires clang-query)" OFF)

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
  if(WIN32 AND rel MATCHES "^unit/concurrency/(concurrency_gthread|mutex|condition_variable|thread|future)_test\\.cpp$")
    # Windows/winpthreads 已知边界：并发运行时用例只编译，不注册 CTest。
    message(STATUS "WIN32: 跳过并发运行时用例 ${rel}（已知边界，仅编译）")
    return()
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

  # -------------------------------------------------------------------------
  # 跨模块 adversarial 探针（tests/integration/composite/cross，原 tests/cross/）
  #
  # 这些文件不是普通单元测试，不能改写成 gtest TEST()：语义在多 TU 链接、
  # 「必须编译成功 / 必须编译失败」的编译门禁、宏作用域证据上。这里按原语义
  # 分别注册：可执行 + 运行型 CTest、编译门禁型 CTest（失败用例断言诊断正则，
  # 避免「因其它原因失败」被当成通过）。同一批源码仍被
  # tools/probe/probe_odr.py 直接编译使用（可脱离 CMake 复跑）。
  # 统一 TIMEOUT=300：防 CTest 在异常编译器/挂死场景无限等待。
  # -------------------------------------------------------------------------
  set(CXX14_CROSS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/composite/cross")
  set(CXX14_CROSS_TIMEOUT 300)
  set(CXX14_CROSS_INCLUDE "${CMAKE_CURRENT_SOURCE_DIR}/include")

  # 编译型门禁只需要编译器 + 公共头，不链接库（-fsyntax-only / /c）。
  if(MSVC)
    set(CXX14_CROSS_COMPILE_ONLY_FLAGS
        /nologo /EHsc /I "${CXX14_CROSS_INCLUDE}" /c)
  else()
    set(CXX14_CROSS_COMPILE_ONLY_FLAGS
        -std=c++98 -Wall -Wextra -pedantic -I "${CXX14_CROSS_INCLUDE}" -fsyntax-only)
  endif()

  # 可执行 + 运行型 CTest：断言进程退出码 0（odr/probe 的 main 自带断言）。
  function(cxx14_cross_add_run_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE cxx14::smart_ptr)
    if(NOT MSVC)
      # 与原探针命令口径一致：显式 -pthread（编译 + 链接两段）。
      # 注意 glibc>=2.34 上 Threads::Threads 只查 libc、不再带 -pthread，
      # 而 probe_odr.py 的手工编译命令是 `... -pthread`，这里保持同口径。
      target_compile_options(${name} PRIVATE -pthread)
      target_link_options(${name} PRIVATE -pthread)
    endif()
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT ${CXX14_CROSS_TIMEOUT})
  endfunction()

  # 编译成功门禁：源文件必须编译通过（退出码 0）。
  function(cxx14_cross_add_compile_ok_test name src)
    add_test(NAME ${name}
             COMMAND ${CMAKE_CXX_COMPILER} ${CXX14_CROSS_COMPILE_ONLY_FLAGS} "${src}")
    set_tests_properties(${name} PROPERTIES TIMEOUT ${CXX14_CROSS_TIMEOUT})
  endfunction()

  # 编译失败门禁：必须失败，且输出命中 expected_regex（只认预期诊断）。
  function(cxx14_cross_add_compile_fail_test name src expected_regex)
    add_test(NAME ${name}
             COMMAND ${CMAKE_CXX_COMPILER} ${CXX14_CROSS_COMPILE_ONLY_FLAGS} "${src}")
    set_tests_properties(${name} PROPERTIES
      PASS_REGULAR_EXPRESSION "${expected_regex}"
      TIMEOUT ${CXX14_CROSS_TIMEOUT})
  endfunction()

  # 1) ODR 多 TU：4 TU 全链接（main + tu1/2/3）与最小 2 TU（main_min + tu1）。
  #    -pthread 在 helper 里显式加（编译 + 链接）；Threads::Threads 由
  #    cxx14_smart_ptr 的 PUBLIC 依赖另行带入。
  cxx14_cross_add_run_test(cxx14_cross_odr_4tu
    "${CXX14_CROSS_DIR}/odr_main.cpp"
    "${CXX14_CROSS_DIR}/odr_tu1.cpp"
    "${CXX14_CROSS_DIR}/odr_tu2.cpp"
    "${CXX14_CROSS_DIR}/odr_tu3.cpp")
  cxx14_cross_add_run_test(cxx14_cross_odr_2tu
    "${CXX14_CROSS_DIR}/odr_main_min.cpp"
    "${CXX14_CROSS_DIR}/odr_tu1.cpp")

  # 1b) exception_ptr「唯一公开类型 / 跨 TU ODR」：2 TU 不同 include 顺序 +
  #     main，链接后断言 sizeof/内联函数地址/成员函数指针/static 局部变量一致、
  #     exception_ptr 可跨 TU 传递/拷贝/重抛（P17 收口 MSVC 重复公开类后锁住）。
  cxx14_cross_add_run_test(cxx14_cross_odr_exception_ptr
    "${CXX14_CROSS_DIR}/odr_exception_ptr_main.cpp"
    "${CXX14_CROSS_DIR}/odr_exception_ptr_tu1.cpp"
    "${CXX14_CROSS_DIR}/odr_exception_ptr_tu2.cpp")

  # 2) 宏作用域证据：伞头包含后 ext_shim 临时宏不得泄漏。
  cxx14_cross_add_run_test(cxx14_cross_probe_macro_scope
    "${CXX14_CROSS_DIR}/probe_macro_scope.cpp")

  # 3) 编译成功门禁：证据文件只要求「可编译」，运行退出码不是断言
  #    （probe_false_skip_dr1401 的 main 对空指针关系比较必然得 false，原样返回 1）。
  cxx14_cross_add_compile_ok_test(cxx14_cross_compile_probe_false_skip_dr1401
    "${CXX14_CROSS_DIR}/probe_false_skip_dr1401.cpp")
  cxx14_cross_add_compile_ok_test(cxx14_cross_compile_repro_new_delete_elision
    "${CXX14_CROSS_DIR}/repro_new_delete_elision.cpp")

  # 4) 编译失败门禁：repro_void_neg 必须被编译期拒绝（void* 裸指针构造
  #    shared_ptr<void>）；repro_ext_shim_first 由 configure_file 生成后必须命中
  #    ext_shim 未成对使用的显式 #error。
  cxx14_cross_add_compile_fail_test(cxx14_cross_compile_fail_repro_void_neg
    "${CXX14_CROSS_DIR}/repro_void_neg.cpp"
    "static_assertion|sp_raw_nonvoid|incomplete type|is_void")

  set(CXX14_CROSS_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/cross-generated")
  file(MAKE_DIRECTORY "${CXX14_CROSS_GENERATED_DIR}")
  configure_file("${CXX14_CROSS_DIR}/repro_ext_shim_first.cpp.in"
                 "${CXX14_CROSS_GENERATED_DIR}/repro_ext_shim_first.cpp" @ONLY)
  cxx14_cross_add_compile_fail_test(cxx14_cross_compile_fail_repro_ext_shim_first
    "${CXX14_CROSS_GENERATED_DIR}/repro_ext_shim_first.cpp" "ext_shim")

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

  # 测试包含粒度守卫：测试只能 include 伞头或模块聚合头，禁止细头/detail。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_test_includes.py")
    add_test(NAME test_include_guard
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_test_includes.py
                     --repo ${CMAKE_CURRENT_SOURCE_DIR})
    set_tests_properties(test_include_guard PROPERTIES TIMEOUT 120)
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

  # include 层叠方向守卫（方案 §门禁 layer_guard）：公共模块头不得直接 include
  # 平台内部实现（os/abi/select），平台 facade/select 不得反包含具体后端；
  # 规则在 config/layer_rules.json，存量基线登记在 config/layer_allowlist.json
  # （只减不增）。纯 Python、无编译依赖，默认常驻。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/layer_guard.py")
    add_test(NAME layer_guard
             COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/layer_guard.py"
                     --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
    set_tests_properties(layer_guard PROPERTIES TIMEOUT 120)

    # 合成 include 树自检：公共头 include abi 必 FAIL、include platform.hpp PASS、
    # 薄转发层放行、注释/字符串里的 include 不误报。
    add_test(NAME layer_guard_selftest
             COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/layer_guard.py"
                     --selftest --gate)
    set_tests_properties(layer_guard_selftest PROPERTIES TIMEOUT 120)
  endif()

  # 底层 API 调用层守卫（方案 §门禁 api_guard）：Clang AST/clang-query。
  # 默认 OFF（CXX14_ENABLE_API_GUARD=ON 显式开启；需要 clang-query）；
  # 缺 clang-query 时脚本明确 SKIP（不静默通过），CI 严格模式可加 --require-tool。
  if(CXX14_ENABLE_API_GUARD)
    find_program(CXX14_CLANG_QUERY NAMES clang-query clang-query-22 clang-query-21)
    set(CXX14_API_GUARD_TOOL_ARGS --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
    if(CXX14_CLANG_QUERY)
      list(APPEND CXX14_API_GUARD_TOOL_ARGS --clang-query "${CXX14_CLANG_QUERY}")
    endif()
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/api_guard.py")
      add_test(NAME api_guard
               COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/api_guard.py"
                       ${CXX14_API_GUARD_TOOL_ARGS})
      set_tests_properties(api_guard PROPERTIES TIMEOUT 300)
      add_test(NAME api_guard_selftest
               COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/api_guard.py"
                       --selftest)
      set_tests_properties(api_guard_selftest PROPERTIES TIMEOUT 300)
    endif()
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
