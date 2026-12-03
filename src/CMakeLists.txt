if(CMAKE_VERSION VERSION_LESS "3.12")
  cmake_minimum_required(VERSION 2.8.12)
else()
  cmake_minimum_required(VERSION 3.5...3.10)
endif()
project(cxx14_smart_ptr C CXX)

# ---------------------------------------------------------------------------
# CMake 2.8.12/C++98 兼容：CMake 3.12 才有 FindPython3；2.8/3.5 用
# FindPythonInterp 兜底，CMake 4 又删除了 FindPythonInterp，因此按版本分支。
# 对外统一保留 Python3_Interpreter_FOUND / Python3_EXECUTABLE 变量。
# ---------------------------------------------------------------------------
if(CMAKE_VERSION VERSION_LESS "3.12")
  find_package(PythonInterp 3 QUIET)
  if(PythonInterp_FOUND)
    set(Python3_Interpreter_FOUND TRUE)
    set(Python3_EXECUTABLE "${PYTHON_EXECUTABLE}")
  else()
    find_program(Python3_EXECUTABLE NAMES python3)
    if(Python3_EXECUTABLE)
      set(Python3_Interpreter_FOUND TRUE)
    else()
      set(Python3_Interpreter_FOUND FALSE)
    endif()
  endif()
else()
  find_package(Python3 COMPONENTS Interpreter QUIET)
endif()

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
include("${CMAKE_CURRENT_SOURCE_DIR}/../cmake/cxx14_cmake_compat.cmake")
find_package(Threads REQUIRED)

# 调用层守卫 api_guard（Clang AST/clang-query）默认 OFF：需要现代 clang-query，
# 老编译器/无 LLVM 环境不应被阻塞；CI 单独 job 用
#   mkdir build && cd build && cmake .. -DCXX14_ENABLE_API_GUARD=ON
# 显式开启（开启后仍允许 clang-query 缺失时由脚本明确 SKIP，见 tools/api_guard.py）。
option(CXX14_ENABLE_API_GUARD
       "Enable api_guard CTest cases (requires clang-query)" OFF)

# 测试范围（task-27）：CTest 默认只注册 18 个公开模块口径内的测试
# （unit/integration 的模块目录 + 伞头映射目录 unit/cxx14）。composite/cross
# 对抗探针、numeric/smoke、negative/gcc 与布局/分层/平台/依赖等脚本门禁属于
# infra 单列组：默认不注册，显式 -DCXX14_ENABLE_INFRA_TESTS=ON 后注册并全部
# 打 LABELS=cxx14_infra，不计入公开模块测试矩阵。
option(CXX14_ENABLE_INFRA_TESTS
       "Register non-public/infra CTest gates (composite/cross/negative/gcc/guards)" OFF)

add_library(cxx14_smart_ptr STATIC src/libs.cpp)
if(NOT CXX14_OLD_CMAKE)
  add_library(cxx14::smart_ptr ALIAS cxx14_smart_ptr)
endif()
cxx14_set_cxx_standard(cxx14_smart_ptr 98)

target_include_directories(cxx14_smart_ptr PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
# 告警/编码口径：
#   * cl.exe 会把 -Wextra/-pedantic 当无效选项直接编译失败，MSVC 单独走 /W4；
#     其他编译器保持 -Wall -Wextra -pedantic。这里只差告警等级，不隐藏也不
#     放行任何编译/运行失败。
#   * MSVC 必须显式 /utf-8：头文件注释是 UTF-8，而 cl 默认按本地代码页（936）
#     解码，会把注释里的多字节字符拆坏（极端情况产生行尾续行符吞掉下一行代码，
#     表现为 pthread.h/traits 的假语法错误）。/utf-8 只改源/执行字符集，不改变
#     任何诊断放行。run_one.bat 同样显式传 /utf-8。
if(MSVC)
  cxx14_target_compile_options(cxx14_smart_ptr /W4 /utf-8)
else()
  cxx14_target_compile_options(cxx14_smart_ptr -Wall -Wextra -pedantic)
endif()
cxx14_link_threads(cxx14_smart_ptr)

# ---------------------------------------------------------------------------
# AUD-001：clang ≤18 的 atomic<T>::is_lock_free() 需要 libatomic
#
# clang ≤18 对 __atomic_is_lock_free 生成 libatomic 库调用（LLVM 19+ 才把常量
# 尺寸/对齐情形内联）；g++/clang22 恰好内联，掩盖了缺 -latomic，导致任何调用
# atomic<T>::is_lock_free() / atomic_is_lock_free 的 TU 在 clang ≤18 上链接
# 失败（ubuntu16 clang3.8、centos6 clang3.4 实机）。
#
# 处理口径（零猜版本号）：
#   * 先用**裸链接探针**判定当前工具链是否自足（g++/clang22 内联 → 探针通过，
#     绝不为 g++ 追加 libatomic 依赖）；
#   * 探针失败才 check_library_exists(atomic) 探测 libatomic，找到则作为
#     PUBLIC 链接项挂在 cxx14_smart_ptr 上（测试/下游 target 自动继承）；
#   * 找不到 libatomic 时给显式 warning（不静默放行、也不改变原有失败面）。
# ---------------------------------------------------------------------------
if(NOT MSVC)
  include(CheckCXXSourceCompiles)
  include(CheckLibraryExists)
  # 编译器切换后必须重测（缓存变量不跨工具链复用）。
  unset(CXX14_ATOMIC_LOCK_FREE_LINKS CACHE)
  unset(CXX14_HAVE_LIBATOMIC CACHE)
  set(CMAKE_REQUIRED_INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/include")
  set(CMAKE_REQUIRED_FLAGS "-std=c++98")
  # 老 glibc（<2.34）上 pthread 符号不在 libc，探针需与库目标同口径。
  set(CMAKE_REQUIRED_LIBRARIES "${CMAKE_THREAD_LIBS_INIT}")
  check_cxx_source_compiles("
#include <cxx14/atomic/atomic.hpp>
int main() { cxx14::atomic<int> __a(0); return __a.is_lock_free() ? 0 : 1; }"
    CXX14_ATOMIC_LOCK_FREE_LINKS)
  unset(CMAKE_REQUIRED_INCLUDES)
  unset(CMAKE_REQUIRED_FLAGS)
  unset(CMAKE_REQUIRED_LIBRARIES)
  if(NOT CXX14_ATOMIC_LOCK_FREE_LINKS)
    check_library_exists(atomic __atomic_is_lock_free "" CXX14_HAVE_LIBATOMIC)
    if(CXX14_HAVE_LIBATOMIC)
      target_link_libraries(cxx14_smart_ptr PUBLIC atomic)
      message(STATUS "AUD-001: is_lock_free 需要 libatomic（clang≤18 库调用），已为 cxx14_smart_ptr 追加 PUBLIC 链接")
    else()
      message(WARNING "AUD-001: atomic<T>::is_lock_free() 链接不自足且未找到 libatomic（clang≤18 需要，g++/clang22 不需要）")
    endif()
  else()
    message(STATUS "AUD-001: 原子内建自足（is_lock_free 已内联，无需 libatomic）")
  endif()
endif()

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
cxx14_set_cxx_standard(cxx14_gtest 98)
target_include_directories(cxx14_gtest SYSTEM PUBLIC
  "${CXX14_GTEST_DIR}/include" "${CXX14_GTEST_DIR}")
cxx14_link_threads(cxx14_gtest)
if(MSVC)
  cxx14_target_compile_options(cxx14_gtest /w)
else()
  cxx14_target_compile_options(cxx14_gtest -w)
endif()

add_library(cxx14_gtest_main STATIC "${CXX14_GTEST_DIR}/src/gtest_main.cc")
cxx14_set_cxx_standard(cxx14_gtest_main 98)
target_link_libraries(cxx14_gtest_main PUBLIC cxx14_gtest)

# ---------------------------------------------------------------------------
# 测试专用 POSIX 兼容层（仅 MSVC）：src/tests/msvc/{pthread.h,sys/time.h}
#
# 库本体在 MSVC 上走自身 Win32 concurrency backend（detail/platform/os/win32/），
# 不经过该兼容层；兼容层只给“测试源码自己用 pthread / sys-time 起线程做握手”
# 的用例提供最小 cl.exe 可编译实现（11 个受影响用例，逐项语义边界见
# src/tests/msvc/README.md「掩盖的平台差异」表）。
#
# 处理规则（零跳过、零白名单）：
#   * 只有 MSVC 且测试源码确实 `#include <pthread.h>/<sys/time.h>/<unistd.h>`
#     时，才把 tests/msvc 加进该测试 TU 的 include 路径；非 MSVC 走真实系统头；
#   * 这些用例显式标 `win32-emulation`（LABELS=cxx14_win32_emulation），在
#     MSVC 上不再带 `cxx14_public`：其 PASS 只代表“在 Win32 模拟层上的行为”，
#     不得计入 POSIX/公开矩阵通过；测试照常注册、照常真实执行，不跳过；
#   * 分类按源码 include 自动推导（不是放行名单）：新用例只要 include 这些头
#     就自动进入 emulation 单列；漏标会表现为该用例编译失败（MSVC 无系统头），
#     不会被静默放过。
# ---------------------------------------------------------------------------
set(CXX14_MSVC_TEST_COMPAT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests/msvc")

function(cxx14_test_uses_win32_emulation src out_var)
  set(${out_var} FALSE PARENT_SCOPE)
  if(NOT MSVC)
    return()
  endif()
  file(STRINGS "${src}" _cxx14_compat_include_lines REGEX
       "#[ \t]*include[ \t]*[<\"](pthread|sys/time|unistd)\\.h[>\"]")
  if(_cxx14_compat_include_lines)
    set(${out_var} TRUE PARENT_SCOPE)
  endif()
endfunction()

# 注册一个 gtest 测试 TU：scope=public（18 公开模块矩阵）/ infra（单列组）。
function(cxx14_add_gtest_test src scope)
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}/tests" "${src}")
  string(REGEX REPLACE "/" "_" name "${rel}")
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  set(target "cxx14_test_${name}")
  # C++14 差分用例是开发机对照，不进 C++98 矩阵；老编译器（CMake 3.6 +
  # GCC 4.4 等）根本不支持 cxx_std_14，不能在老 C++98 环境上硬注册，
  # 否则 configure 直接报 “does not know compile flags for CXX14”。
  if(rel MATCHES "_cxx14_diff")
    if(CXX14_OLD_CMAKE)
      message(STATUS "SKIP C++14 diff（CMake 2.8 老环境不注册）：${target}")
      return()
    endif()
    list(FIND CMAKE_CXX_COMPILE_FEATURES cxx_std_14 _cxx14_feature_idx)
    if(_cxx14_feature_idx EQUAL -1)
      message(STATUS "SKIP C++14 diff（编译器不支持 CXX14）：${target}")
      return()
    endif()
  endif()
  # BUG-TT-012：类型萃取差分测试是"双标准"用例——被测 cxx14 实现必须用
  # C++98 编译、std 参考侧必须用 C++14 编译，再在运行期比对。旧实现把两边
  # 放进同一个 C++14 TU，cxx14 实现跟着 C++14 语义编译，C++98 交付口径下的
  # 缺陷（例如 BUG-TT-003 的 deleted 赋值语义、BUG-TT-005 的旧内建差异）
  # 永远抓不到 = 假通过。
  #
  # 具体拆法：
  #   type_traits_cxx14_diff_std_ref.cpp  → 独立 STATIC 库，C++14 编译；
  #   本 TU + type_traits_cxx14_diff_impl.cpp → gtest 可执行，C++98 编译，
  #   链接上面的 std 参考库。
  # 仅 type_traits 模块的差分测试做双标准拆分（BUG-TT-012）；其它模块的
  # `_cxx14_diff` 用例保持原口径（整个 TU 用 C++14 编译），避免越权改动。
  if(rel MATCHES "type_traits/type_traits_cxx14_diff_test")
    set(_diff_std_ref_target "cxx14_test_${name}_std_ref")
    add_library(${_diff_std_ref_target} STATIC
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/type_traits/type_traits_cxx14_diff_std_ref.cpp")
    cxx14_set_cxx_standard(${_diff_std_ref_target} 14)
    target_include_directories(${_diff_std_ref_target} PRIVATE
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/type_traits")
    if(MSVC)
      cxx14_target_compile_options(${_diff_std_ref_target} /W4 /utf-8)
    else()
      cxx14_target_compile_options(${_diff_std_ref_target} -Wall -Wextra -pedantic)
    endif()
    set(_diff_extra_sources
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/type_traits/type_traits_cxx14_diff_impl.cpp")
    set(_diff_extra_libs ${_diff_std_ref_target})
  else()
    set(_diff_extra_sources "")
    set(_diff_extra_libs "")
  endif()

  add_executable(${target} "${src}" ${_diff_extra_sources})
  cxx14_set_cxx_standard(${target} 98)
  target_link_libraries(${target} PRIVATE cxx14_smart_ptr cxx14_gtest_main ${_diff_extra_libs})
  cxx14_link_threads(${target})
  if(_diff_extra_sources)
    target_include_directories(${target} PRIVATE
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/type_traits")
  endif()
  # 其它模块的 C++14 差分用例（非 type_traits）：保持历史口径，整体 C++14。
  if(rel MATCHES "_cxx14_diff"
     AND NOT rel MATCHES "type_traits/type_traits_cxx14_diff_test")
    cxx14_set_cxx_standard(${target} 14)
  endif()
  # MSVC 上真正使用测试专用 POSIX 兼容层的用例：单独加该 include 路径并打
  # win32-emulation 单列标记（详见上面的说明块）。测试仍然 add_test 真实执行。
  cxx14_test_uses_win32_emulation("${src}" _win32_emulation)
  if(_win32_emulation)
    target_include_directories(${target} PRIVATE "${CXX14_MSVC_TEST_COMPAT_DIR}")
    message(STATUS "WIN32 win32-emulation: ${target}（测试专用 POSIX 兼容层，结果不计入公开矩阵）")
  endif()
  cxx14_add_test_target(${target} ${target})
  # 测试范围标签（task-27）：
  #   cxx14_public                     公开模块矩阵（ctest -L cxx14_public）
  #   cxx14_module_<模块>              目录映射到的 18 公开模块之一
  #   cxx14_infra                      非公开模块/infra 门禁（需显式开启）
  #   cxx14_win32_emulation            仅 MSVC：使用测试专用 POSIX 兼容层的用例，
  #                                    PASS 不得计为 POSIX/公开矩阵通过
  string(REGEX MATCH "^(unit|integration)/([^/]+)/" _scope_match "${rel}")
  if(_scope_match)
    set(_module "${CMAKE_MATCH_2}")
  else()
    set(_module "infra")
  endif()
  set_tests_properties(${target} PROPERTIES TIMEOUT 300)
  if(scope STREQUAL "public")
    if(_win32_emulation)
      cxx14_set_test_labels(${target} "cxx14_win32_emulation;cxx14_module_${_module}")
    else()
      cxx14_set_test_labels(${target} "cxx14_public;cxx14_module_${_module}")
    endif()
  else()
    if(_win32_emulation)
      cxx14_set_test_labels(${target} "cxx14_infra;cxx14_win32_emulation")
    else()
      cxx14_set_test_labels(${target} "cxx14_infra")
    endif()
  endif()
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

  # -------------------------------------------------------------------------
  # 公开模块测试（task-27）：CTest 默认只注册 18 个公开模块口径内的测试。
  # 目录即映射：tests/unit/<模块>/、tests/integration/<模块>/；
  # 伞头 cxx14.hpp 的映射目录为 tests/unit/cxx14/。
  # 全部公开目标带 LABELS=cxx14_public（+ cxx14_module_<模块>）；detail/模块
  # detail 测试不再注册（包含粒度由 check_test_includes.py 强制）。
  # -------------------------------------------------------------------------
  set(CXX14_PUBLIC_MODULES
      algorithm atomic bitset chrono concurrency container error functional
      iterator memory move smart_ptr tuple typeindex type_traits utility variadic)
  set(CXX14_PUBLIC_TEST_DIRS ${CXX14_PUBLIC_MODULES} cxx14)
  set(CXX14_PUBLIC_TEST_SOURCES "")
  foreach(mod ${CXX14_PUBLIC_TEST_DIRS})
    file(GLOB _unit "${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/${mod}/*_test.cpp")
    file(GLOB _integ "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/${mod}/*_test.cpp")
    list(APPEND CXX14_PUBLIC_TEST_SOURCES ${_unit} ${_integ})
  endforeach()
  list(SORT CXX14_PUBLIC_TEST_SOURCES)
  foreach(src ${CXX14_PUBLIC_TEST_SOURCES})
    cxx14_add_gtest_test("${src}" public)
  endforeach()
  list(LENGTH CXX14_PUBLIC_TEST_SOURCES CXX14_PUBLIC_TEST_COUNT)
  message(STATUS "公开模块 CTest 测试：${CXX14_PUBLIC_TEST_COUNT} 个（LABELS=cxx14_public）")
  if(MSVC)
    # 公开模块里使用测试专用 POSIX 兼容层的用例单列计数：它们已在注册时去掉
    # cxx14_public、改标 cxx14_win32_emulation，PASS 不计入 POSIX/公开矩阵。
    set(CXX14_WIN32_EMULATION_PUBLIC_COUNT 0)
    foreach(src ${CXX14_PUBLIC_TEST_SOURCES})
      cxx14_test_uses_win32_emulation("${src}" _is_win32_emulation)
      if(_is_win32_emulation)
        math(EXPR CXX14_WIN32_EMULATION_PUBLIC_COUNT
             "${CXX14_WIN32_EMULATION_PUBLIC_COUNT} + 1")
      endif()
    endforeach()
    math(EXPR CXX14_NATIVE_PUBLIC_COUNT
         "${CXX14_PUBLIC_TEST_COUNT} - ${CXX14_WIN32_EMULATION_PUBLIC_COUNT}")
    message(STATUS "WIN32 公开模块矩阵分列：原生 Win32 后端 ${CXX14_NATIVE_PUBLIC_COUNT} 个（LABELS=cxx14_public）；win32-emulation ${CXX14_WIN32_EMULATION_PUBLIC_COUNT} 个（LABELS=cxx14_win32_emulation，不计入公开矩阵）")
    unset(CXX14_WIN32_EMULATION_PUBLIC_COUNT)
    unset(CXX14_NATIVE_PUBLIC_COUNT)
  endif()

  # -------------------------------------------------------------------------
  # infra 单列组（task-27，默认 OFF）：不属于 18 公开模块矩阵的测试与门禁。
  # 打开后全部 LABELS=cxx14_infra，不计入公开模块测试数：
  #   numeric/smoke、integration/composite、composite/cross 对抗探针、
  #   gcc_tests/negative_tests、布局/分层/平台/依赖/测试范围等脚本门禁。
  # -------------------------------------------------------------------------
  if(CXX14_ENABLE_INFRA_TESTS)
    # 非 18 模块的单元测试（numeric / gtest 框架 smoke）
    set(_infra_sources "")
    foreach(mod numeric smoke)
      file(GLOB _u "${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/${mod}/*_test.cpp")
      list(APPEND _infra_sources ${_u})
    endforeach()
    # 跨模块集成（composite/*_test.cpp，不映射到单一公开模块）
    file(GLOB _c "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/composite/*_test.cpp")
    list(APPEND _infra_sources ${_c})
    list(SORT _infra_sources)
    foreach(src ${_infra_sources})
      cxx14_add_gtest_test("${src}" infra)
    endforeach()
    unset(_infra_sources)
    unset(_u)
    unset(_c)

    # ---- 库差异回归用例（tests/gcc/fail_lib_repros/*.cpp，真实测试） ----
    # 每个 .cpp 是普通 main() 可执行（非 gtest）：作为 infra CTest 真实注册，
    # 任一失败即库缺陷，不配置 SKIP/白名单，也不承认"已知失败"放行口径。
    file(GLOB _repro_sources
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/gcc/fail_lib_repros/*.cpp")
    list(SORT _repro_sources)
    foreach(src ${_repro_sources})
      get_filename_component(_repro_name "${src}" NAME_WE)
      set(_repro_target "cxx14_repro_${_repro_name}")
      add_executable(${_repro_target} "${src}")
      cxx14_set_cxx_standard(${_repro_target} 98)
      target_link_libraries(${_repro_target} PRIVATE cxx14_smart_ptr)
      if(MSVC)
        cxx14_target_compile_options(${_repro_target} /GR-)
      else()
        cxx14_target_compile_options(${_repro_target} -fno-rtti)
      endif()
      cxx14_add_test_target(${_repro_target} ${_repro_target})
      set_tests_properties(${_repro_target} PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(${_repro_target} "cxx14_infra")
    endforeach()
    unset(_repro_sources)
    unset(_repro_name)
    unset(_repro_target)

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
    cxx14_set_cxx_standard(${name} 98)
    target_link_libraries(${name} PRIVATE cxx14_smart_ptr)
    cxx14_link_threads(${name})
    if(NOT MSVC)
      # 与原探针命令口径一致：显式 -pthread（编译 + 链接两段）。
      # 注意 glibc>=2.34 上 Threads::Threads 只查 libc、不再带 -pthread，
      # 而 probe_odr.py 的手工编译命令是 `... -pthread`，这里保持同口径。
      cxx14_target_compile_options(${name} -pthread)
      cxx14_append_link_flags(${name} -pthread)
    endif()
    cxx14_add_test_target(${name} ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT ${CXX14_CROSS_TIMEOUT})
    cxx14_set_test_labels(${name} "cxx14_infra")
  endfunction()

  # 编译成功门禁：源文件必须编译通过（退出码 0）。
  function(cxx14_cross_add_compile_ok_test name src)
    cxx14_add_test_command(${name} ${CMAKE_CXX_COMPILER} ${CXX14_CROSS_COMPILE_ONLY_FLAGS} "${src}")
    set_tests_properties(${name} PROPERTIES TIMEOUT ${CXX14_CROSS_TIMEOUT})
    cxx14_set_test_labels(${name} "cxx14_infra")
  endfunction()

  # 编译失败门禁：必须失败，且输出命中 expected_regex（只认预期诊断）。
  function(cxx14_cross_add_compile_fail_test name src expected_regex)
    cxx14_add_test_command(${name} ${CMAKE_CXX_COMPILER} ${CXX14_CROSS_COMPILE_ONLY_FLAGS} "${src}")
    set_tests_properties(${name} PROPERTIES
      PASS_REGULAR_EXPRESSION "${expected_regex}"
      TIMEOUT ${CXX14_CROSS_TIMEOUT})
    cxx14_set_test_labels(${name} "cxx14_infra")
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
  #    shared_ptr<void>）。原 repro_ext_shim_first（直接 include detail/ext_shim.hpp
  #    的 detail 例外）已按 task-27 删除：detail 测试不再保留，公开头包含顺序由
  #    memory_allocator_odr_forward/reverse_test 覆盖。
  cxx14_cross_add_compile_fail_test(cxx14_cross_compile_fail_repro_void_neg
    "${CXX14_CROSS_DIR}/repro_void_neg.cpp"
    "static_assertion|sp_raw_nonvoid|incomplete type|is_void")

  # 5) 平台词汇头「零告警」门禁（R2/BUG-TT-011a、R3/BUG-TT-011b 回归）：
  #    基线在 GCC 4.4.7 / 5.4 / 11.4 上由 types.hpp 的 __extension__ long long
  #    与三处平台变参宏定义产生 -Wlong-long / -Wvariadic-macros 告警级联
  #    （module_guard 17/17、std_deps_guard 8 FAIL）。这里用 -Werror 把
  #    「零告警」固化成编译失败门禁：任何一条告警都 FAIL。
  #    MSVC 无 -std/-pedantic 口径且其 __alignof/变参宏行为不同，不注册。
  if(NOT MSVC)
    cxx14_add_test_command(platform_warn_error_guard
      ${CMAKE_CXX_COMPILER}
      -std=c++98 -Wall -Wextra -pedantic -Werror
      -I "${CXX14_CROSS_INCLUDE}" -fsyntax-only
      "${CXX14_CROSS_DIR}/platform_warn_error_probe.cpp")
    set_tests_properties(platform_warn_error_guard PROPERTIES TIMEOUT 120)
    cxx14_set_test_labels(platform_warn_error_guard "cxx14_infra")
  endif()

  # GCC 6.4 原生测试集：作为独立的 ctest 用例（FAIL-LIB>0 时有意失败）
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py")
    cxx14_add_test_command(gcc_tests ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py --profile cxx98 --jobs 4)
    set_tests_properties(gcc_tests PROPERTIES TIMEOUT 1800)
  cxx14_set_test_labels(gcc_tests "cxx14_infra")
  endif()

  # 公开面布局守卫：两级公开面（伞头 → 模块聚合头 → 细头/detail）机器校验
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layout.py")
    cxx14_add_test_command(layout_guard ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layout.py --repo ${CMAKE_CURRENT_SOURCE_DIR})
    set_tests_properties(layout_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(layout_guard "cxx14_infra")
  endif()

  # 测试包含粒度守卫：测试只能 include 伞头或模块聚合头，禁止细头/detail。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_test_includes.py")
    cxx14_add_test_command(test_include_guard ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_test_includes.py --repo ${CMAKE_CURRENT_SOURCE_DIR})
    set_tests_properties(test_include_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(test_include_guard "cxx14_infra")
  endif()

  # 模块级公开面烟测：17 个模块聚合头「单独 include 即可用」+ 代表性 API 运行。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/probe/probe_modules.py")
    cxx14_add_test_command(module_guard ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/probe/probe_modules.py --repo ${CMAKE_CURRENT_SOURCE_DIR} --cxx ${CMAKE_CXX_COMPILER} --jobs 4)
    set_tests_properties(module_guard PROPERTIES TIMEOUT 300)
  cxx14_set_test_labels(module_guard "cxx14_infra")
  endif()

  # 测试范围/模块覆盖守卫（task-27）：公开测试源码 → 18 公开模块映射，
  # 每模块必须 ≥1 目标；detail/非公开目录不得混入公开注册。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_scope_matrix.py")
    cxx14_add_test_command(test_scope_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_scope_matrix.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
    set_tests_properties(test_scope_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(test_scope_guard "cxx14_infra")
  endif()

  # 负向测试：规格是「必须编译失败」，每个用例自带 NEG-EXPECT 诊断正则。
  # 与 gcc_tests 一样是独立 gate：用例编译通过（约束失效）或失败原因不符都判失败。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_negative_tests.py")
    cxx14_add_test_command(negative_tests ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/run_negative_tests.py --repo ${CMAKE_CURRENT_SOURCE_DIR} --cxx ${CMAKE_CXX_COMPILER} --jobs 4)
    set_tests_properties(negative_tests PROPERTIES TIMEOUT 600)
  cxx14_set_test_labels(negative_tests "cxx14_infra")
  endif()

  # 平台差异边界守卫（方案 §门禁 platform_guard）：detail/platform/ 之外不得出现
  # 原始平台宏、平台系统头、裸 __attribute__/__declspec、内联汇编，业务头也不得
  # 用 CXX14_PLATFORM_*/CXX14_HAS_* 做能力分支；select/ 与 platform.hpp 同样
  # 只允许消费归一化宏/ID。零白名单/零豁免：任何违规直接 FAIL，必须改到
  # detail/platform/，不存在登记放行通道。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/platform_guard.py")
    cxx14_add_test_command(platform_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/platform_guard.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
    set_tests_properties(platform_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(platform_guard "cxx14_infra")

    # 合成违规自检：证明 scanner 对业务头/select 违规判 FAIL，同时不误伤
    # detect.hpp 的原始宏与 compiler/os/arch/abi 后端的系统头/属性/asm。
    cxx14_add_test_command(platform_guard_selftest ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/platform_guard.py" --selftest --gate)
    set_tests_properties(platform_guard_selftest PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(platform_guard_selftest "cxx14_infra")
  endif()

  # include 层叠方向守卫（方案 §门禁 layer_guard）：公共模块头不得直接 include
  # 平台内部实现（os/abi/select），平台 facade/select 不得反包含具体后端；
  # 规则在 config/layer_rules.json。零白名单/零豁免：任何违规直接 FAIL，
  # 不得登记转发层或接口白名单。纯 Python、无编译依赖，默认常驻。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/layer_guard.py")
    cxx14_add_test_command(layer_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/layer_guard.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
    set_tests_properties(layer_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(layer_guard "cxx14_infra")

    # 合成 include 树自检：公共头 include abi 必 FAIL、include platform.hpp PASS、
    # 薄转发层放行、注释/字符串里的 include 不误报。
    cxx14_add_test_command(layer_guard_selftest ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/layer_guard.py" --selftest --gate)
    set_tests_properties(layer_guard_selftest PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(layer_guard_selftest "cxx14_infra")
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
      cxx14_add_test_command(api_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/api_guard.py" ${CXX14_API_GUARD_TOOL_ARGS})
      set_tests_properties(api_guard PROPERTIES TIMEOUT 300)
  cxx14_set_test_labels(api_guard "cxx14_infra")
      cxx14_add_test_command(api_guard_selftest ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/api_guard.py" --selftest)
      set_tests_properties(api_guard_selftest PROPERTIES TIMEOUT 300)
  cxx14_set_test_labels(api_guard_selftest "cxx14_infra")
    endif()
  endif()

    # 标准库依赖门禁：仅依赖 C++98 标准库 + 编译器内建（静态扫描 + nm 链接级
    # + 与宿主 libstdc++ 内部头双向共存编译）。
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/probe_std_deps.py")
      cxx14_add_test_command(std_deps_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/probe_std_deps.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --cxx "${CMAKE_CXX_COMPILER}" --link-check --hostile --gate)
      set_tests_properties(std_deps_guard PROPERTIES TIMEOUT 300)
  cxx14_set_test_labels(std_deps_guard "cxx14_infra")
    endif()
  endif() # CXX14_ENABLE_INFRA_TESTS

endif() # CMAKE_SOURCE_DIR == src 或 CXX14_BUILD_TESTS


# ---------------------------------------------------------------------------
# GCC 6.4 自带智能指针测试集运行器（可选入口）
#
# 运行器自己生成"适配副本"、调用编译器并链接 testsuite/util 辅助实现，
# 不依赖 CMake 的编译参数，因此也可以脱离 CMake 直接运行（便于切换 profile）：
#   python3 src/tools/run_gcc_tests.py --profile cxx98 --list
# ---------------------------------------------------------------------------
if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py")
  add_custom_target(gcc_tests
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/run_gcc_tests.py --profile cxx98
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "运行 GCC 6.4 智能指针测试集（profile=cxx98）")

endif()
