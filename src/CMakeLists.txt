if(CMAKE_VERSION VERSION_LESS "3.12")
  cmake_minimum_required(VERSION 2.8.12)
else()
  cmake_minimum_required(VERSION 3.5...3.10)
endif()
project(cxx14_smart_ptr C CXX)

# ---------------------------------------------------------------------------
# v8.1 吸收项（参考项目 CXX14「CMake install/export」）：版本号单一事实源。
# 版本三元组只写在 include/cxx14/version.hpp（编译期宏），CMake 在这里抽取，
# 用于生成 cxx14-config-version.cmake / 安装包版本 —— 两处口径永不漂移。
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/cxx14/version.hpp"
     _CXX14_VERSION_LINES
     REGEX "^#define CXX14_VERSION_(MAJOR|MINOR|PATCH|STRING) ")
set(CXX14_VERSION_MAJOR "")
set(CXX14_VERSION_MINOR "")
set(CXX14_VERSION_PATCH "")
foreach(_cxx14_line ${_CXX14_VERSION_LINES})
  # 用独立的 if（不用 elseif 链）：CMake 的 elseif 条件在部分版本上对
  # 变量展开/CMAKE_MATCH_n 的作用域行为不一致，独立 if 在 2.8/3.x/4.x 上
  # 行为一致（实测 elseif 链在 CMake 4.2 下只命中第一支）。
  if(_cxx14_line MATCHES "CXX14_VERSION_MAJOR ([0-9]+)")
    set(CXX14_VERSION_MAJOR "${CMAKE_MATCH_1}")
  endif()
  if(_cxx14_line MATCHES "CXX14_VERSION_MINOR ([0-9]+)")
    set(CXX14_VERSION_MINOR "${CMAKE_MATCH_1}")
  endif()
  if(_cxx14_line MATCHES "CXX14_VERSION_PATCH ([0-9]+)")
    set(CXX14_VERSION_PATCH "${CMAKE_MATCH_1}")
  endif()
endforeach()
# 注意：PATCH 合法值是 0（CMake 的 if() 把 "0" 判假），因此不能用
# `if(NOT var)` 判空，必须按字符串空值比较。
if("${CXX14_VERSION_MAJOR}" STREQUAL ""
   OR "${CXX14_VERSION_MINOR}" STREQUAL ""
   OR "${CXX14_VERSION_PATCH}" STREQUAL "")
  message(FATAL_ERROR
    "无法从 include/cxx14/version.hpp 抽取 CXX14_VERSION_MAJOR/MINOR/PATCH")
endif()
set(CXX14_VERSION
    "${CXX14_VERSION_MAJOR}.${CXX14_VERSION_MINOR}.${CXX14_VERSION_PATCH}")
message(STATUS "cxx14 版本（源码事实源 version.hpp）：${CXX14_VERSION}")

# install/export 包开关（默认 ON：可交付库形态；老 CMake 自动跳过并打印原因）。
option(CXX14_ENABLE_INSTALL
       "生成 install/export 规则（下游 find_package(cxx14)）" ON)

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

# ---------------------------------------------------------------------------
# P0-2（task-121）：MSVC 测试体系统一编译口径
#
# 旧配置只给库目标加 /W4 /utf-8（见下文 cxx14_smart_ptr 处），测试 TU、
# oracle 参考侧、vendored gtest 都没有这些旗标 → win11 MSVC 全量构建在第一个
# 测试 TU 即失败：
#   * UTF-8 头（注释里是多字节字符）按本地代码页 936 解码 → C4819×20；
#   * 未开启 C++ 异常展开（无 _CPPUNWIND）→ concurrency/future.hpp 触发
#     “无可用异常 ABI” #error 与 C4530；
#   * 无显式标准旗标（CMake 的 CXX_STANDARD 98 在 cl 上不产生标准旗标）→
#     detail/platform/compiler/msvc_atomic.hpp 走错分支（C7525/C2061 75 errors）。
# 统一加在 CMAKE_CXX_FLAGS（对库/测试/oracle 参考侧/第三方 gtest 与
# try_compile 全部生效），与已验收的 tools/msvc/run_one.bat
# （`/utf-8 /EHsc /std:c++14`）口径一致；只影响 MSVC。
# ---------------------------------------------------------------------------
if(MSVC)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /utf-8 /EHsc /std:c++14")
endif()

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

# Phase 0 测试重写（task-45）：
#   CXX14_ENABLE_COVERAGE=ON
#       测试目标用 --coverage -O0 -g 构建，并注册 ctest -L cxx14_coverage 门禁
#       （tools/coverage_report.py --gate；先跑 ctest -L cxx14_public 产 .gcda）。
#   CXX14_REQUIRE_MODULE_TESTS=ON
#       严格模式：test_scope_matrix.py 要求 18 个公开模块各 >=1 个 *_test.cpp。
#       Phase 0（空测试集）默认 OFF；模块任务陆续交付后由 CI/验收任务打开。
#       模块任务加测试永远不需要改 CMakeLists（GLOB 自动注册）。
option(CXX14_ENABLE_COVERAGE
       "Build tests with --coverage and register the coverage gate" OFF)
option(CXX14_REQUIRE_MODULE_TESTS
       "Require >=1 public *_test.cpp per module in test_scope_matrix gate" OFF)

if(CXX14_ENABLE_COVERAGE)
  if(MSVC OR CXX14_OLD_CMAKE)
    message(WARNING "CXX14_ENABLE_COVERAGE 仅支持非 MSVC 的现代 CMake 环境，已忽略")
    set(CXX14_ENABLE_COVERAGE OFF)
  else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -g --coverage")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    # 构建类型旗标（-O2/-O3）在编译行上排在 CMAKE_CXX_FLAGS 之后，会把 -O0
    # 覆盖掉——覆盖率构建一旦带优化，内联会让 cleanup landing-pad 分支膨胀、
    # 行/分支归属偏移，产生大量假缺口（container 序列半区实测：Release 构建下
    # branch 62.7%，改纯 -O0 后 91.0%）。这里把所有构建类型的优化旗标压平为 -O0。
    set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g --coverage")
    set(CMAKE_CXX_FLAGS_RELEASE "-O0 -DNDEBUG --coverage")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O0 -g -DNDEBUG --coverage")
    set(CMAKE_CXX_FLAGS_MINSIZEREL "-O0 -DNDEBUG --coverage")
  endif()
endif()

# 17 个公开模块（伞头之外的模块聚合头目录）。install/export 用它生成
# cxx14::<module> 接口目标；测试注册用它做 tests/unit/<模块>/ 目录映射。
set(CXX14_PUBLIC_MODULES
    algorithm atomic bitset chrono concurrency container error functional
    iterator memory move smart_ptr tuple typeindex type_traits utility variadic)

add_library(cxx14_smart_ptr STATIC src/libs.cpp)
if(NOT CXX14_OLD_CMAKE)
  add_library(cxx14::smart_ptr ALIAS cxx14_smart_ptr)
  add_library(cxx14::cxx14 ALIAS cxx14_smart_ptr)
endif()
cxx14_set_cxx_standard(cxx14_smart_ptr 98)

target_include_directories(cxx14_smart_ptr PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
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
  # 除测试 TU 本身外，还要沿「本地 #include "x.hpp"」递归扫描它引用的 helper 头：
  # 真实用例把 POSIX 依赖封装在 *.hpp/*.inc 里（例如
  # tests/unit/atomic/oracle/atomic_contention_matrix.hpp 直接 include
  # <pthread.h>），只扫 .cpp 会漏判 → C1083（win11 实测）。
  # 注意：只沿**实际 include 链**走，不能按目录 GLOB —— 同目录的共享 helper 会被
  # 无关 TU 误判成 win32-emulation（win11 实测 public 数从 226 掉到 178）。
  get_filename_component(_cxx14_compat_dir "${src}" DIRECTORY)
  set(_cxx14_compat_oracle "${_cxx14_compat_dir}/oracle")
  set(_cxx14_compat_queue "${src}")
  set(_cxx14_compat_seen "")
  while(_cxx14_compat_queue)
    list(GET _cxx14_compat_queue 0 _cxx14_compat_cur)
    list(REMOVE_AT _cxx14_compat_queue 0)
    list(APPEND _cxx14_compat_seen "${_cxx14_compat_cur}")
    file(STRINGS "${_cxx14_compat_cur}" _cxx14_compat_include_lines REGEX
         "#[ \t]*include[ \t]*[<\"](pthread|sys/time|unistd)\\.h[>\"]")
    if(_cxx14_compat_include_lines)
      set(${out_var} TRUE PARENT_SCOPE)
      return()
    endif()
    file(STRINGS "${_cxx14_compat_cur}" _cxx14_compat_local_incs REGEX
         "#[ \t]*include[ \t]*\"[^\"]+\"")
    foreach(_cxx14_compat_inc ${_cxx14_compat_local_incs})
      string(REGEX REPLACE ".*\"([^\"]+)\".*" "\\1" _cxx14_compat_name
             "${_cxx14_compat_inc}")
      foreach(_cxx14_compat_root "${_cxx14_compat_dir}" "${_cxx14_compat_oracle}")
        if(EXISTS "${_cxx14_compat_root}/${_cxx14_compat_name}")
          list(FIND _cxx14_compat_seen "${_cxx14_compat_root}/${_cxx14_compat_name}"
               _cxx14_compat_seen_idx)
          list(FIND _cxx14_compat_queue "${_cxx14_compat_root}/${_cxx14_compat_name}"
               _cxx14_compat_queue_idx)
          if(_cxx14_compat_seen_idx EQUAL -1 AND _cxx14_compat_queue_idx EQUAL -1)
            list(APPEND _cxx14_compat_queue
                 "${_cxx14_compat_root}/${_cxx14_compat_name}")
          endif()
        endif()
      endforeach()
    endforeach()
  endwhile()
endfunction()

# ---------------------------------------------------------------------------
# P0-1（task-121）：双标准 oracle 参考侧的 C++14 能力探测（R18 修复）
#
# 旧实现用 `list(FIND CMAKE_CXX_COMPILE_FEATURES cxx_std_14 ...)` 判断编译器
# 是否支持 C++14：`cxx_std_14` 元特性是 CMake 3.8 才引入的，CMake 2.8–3.7 的
# CMAKE_CXX_COMPILE_FEATURES 里**没有**它；同时 `cxx14_set_cxx_standard(target
# 14)` 在 CMake 2.8 上直接 FATAL_ERROR。于是 ubuntu16（CMake 3.5 + g++5.4，
# 编译器明明支持 `-std=c++14`）与 centos6（CMake 2.8/3.6 + g++-9）上 35 个
# stdref 参考侧被全部 SKIP，而被测 TU 无条件引用 `*_oracle_std_cases()` →
# 36 个 undefined reference（ubuntu16 public 165/203）。
#
# 修复：改为**编译器能力探测**（真实 try_compile 一段 C++14 代码，不猜 CMake
# 版本）；老 CMake 也用手动标准旗标构建参考侧。只有编译器真的没有 C++14 模式
# （如 centos6 系统 g++4.4.7）才明确 SKIP，且 SKIP 时整测试不注册（避免悬空
# extern 链接失败；此前的“SKIP 参考侧但注册被测 TU”是 bug 根因）。
# ---------------------------------------------------------------------------
include(CheckCXXSourceCompiles)
unset(CXX14_ORACLE_STDREF_SUPPORTED CACHE)
if(MSVC)
  # task-168：MSVC 在 /std:c++14 下 __cplusplus 仍是 199711L（除非 /Zc:__cplusplus）。
  # 共享 oracle 用例头用 `#if __cplusplus >= 201103L` 切换 cxx14/C++98 与 std/C++14
  # 两侧；缺 /Zc:__cplusplus 时参考侧（stdref TU）误走 C++98 分支 → 引用
  # <cxx14/...>（参考侧无 repo include → C1083）或两侧都跑 cxx14 实现（oracle 语义
  # 失效）。/Zc:__cplusplus 让参考侧真正走 C++14 `std::` 分支。
  # 注意：必须是 **CMake 列表**（分号分隔），否则 target_compile_options 会把
  # 整串当一个选项 → flags.make 里写成 "/std:c++14 /Zc:__cplusplus" 单参数，
  # cl 不认、/Zc:__cplusplus 不生效（win11 实测 C1083 依旧）。
  set(_cxx14_oracle_flags /std:c++14 /Zc:__cplusplus)
  # task-167：MSVC 的 cl 默认按本地代码页（936/GBK）解码源文件；oracle 用例表/
  # 资产含中文注释。CMAKE_REQUIRED_FLAGS 不继承 CMAKE_CXX_FLAGS（全局 /utf-8
  # 只在正式目标上），探测命令必须与正式构建同口径显式带 /utf-8，否则 GBK
  # 解码中文产生 C4819/C2143 → 探测误判失败 → oracle 测试被静默 SKIP
  # （win11 v4 实测：public 注册数 219→217，unique_ptr/weak_ptr 两个 oracle 测试消失）。
else()
  set(_cxx14_oracle_flags -std=c++14)
endif()
# 供 CMAKE_REQUIRED_FLAGS / 资产探测 / 日志用的字符串形式（空格分隔）；
# CXX14_ORACLE_STDREF_FLAG 保持列表形式供 target_compile_options 逐项传给 cl。
string(REPLACE ";" " " _cxx14_oracle_flag "${_cxx14_oracle_flags}")
if(MSVC)
  set(_cxx14_oracle_required_flags "${_cxx14_oracle_flag} /utf-8")
else()
  set(_cxx14_oracle_required_flags "${_cxx14_oracle_flag}")
endif()
# 保存/恢复原 CMAKE_REQUIRED_FLAGS（不污染后续 check_* / try_compile 探测）。
set(_cxx14_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
set(CMAKE_REQUIRED_FLAGS "${_cxx14_oracle_required_flags}")
# 泛型 lambda 是 C++14 语言特性：能编过即说明编译器真实进入 C++14 模式
# （也顺带验证标准旗标被接受；g++4.4.7 的 `-std=c++14` 会直接报错）。
check_cxx_source_compiles("
int main()
{
  auto __f = [](auto __x) { return __x; };
  return __f(0);
}" CXX14_ORACLE_STDREF_SUPPORTED)
set(CMAKE_REQUIRED_FLAGS "${_cxx14_saved_required_flags}")
unset(_cxx14_saved_required_flags)
if(CXX14_ORACLE_STDREF_SUPPORTED)
  set(CXX14_ORACLE_STDREF_FLAG "${_cxx14_oracle_flags}")
  message(STATUS "oracle stdref：C++14 参考侧启用（${_cxx14_oracle_flag}，不依赖 CMake 版本）")
else()
  set(CXX14_ORACLE_STDREF_FLAG "")
  message(STATUS "oracle stdref：编译器无可用 C++14 模式，参考侧明确 SKIP（不注册 oracle 用例，见下）")
endif()
set(CXX14_ORACLE_SKIPPED_COUNT 0)
# task-143：POSIX/__sync_* 专属用例在 MSVC 上不注册（MSVC 无 __sync_* 内建，
# 平台后端选择是文档化 #error）。逐条打印 SKIP 行 + 末尾汇总，不静默。
set(CXX14_POSIX_ONLY_SKIPPED_COUNT 0)

# 注册一个 gtest 测试 TU：scope=public（18 公开模块矩阵）/ infra（legacy 语料/门禁）。
#
# Phase 0 测试重写（task-45）约定 —— 模块任务只往目录丢文件，不改 CMakeLists：
#   tests/unit/<模块>/<name>_test.cpp           gtest 用例（-std=c++98 编译）
#   tests/unit/<模块>/oracle/<name>_stdref.cpp  可选 std:: 参考侧：自动生成
#       STATIC 库并用 -std=c++14 编译，再链接进同名测试目标 → 双标准 oracle
#       差分（被测 cxx14 侧 C++98、参考侧 C++14，运行期比对）
#   tests/unit/<模块>/oracle/**                 整目录自动加入被测 TU 的 include
#       路径；允许任意 .hpp/.inc（oracle 子目录是路径白名单，不需要人工清单）
# 命名约定：<name>_test.cpp <-> oracle/<name>_stdref.cpp（<name> 去掉 _test 后缀）。
# 老环境（CMake 2.8 / 编译器不支持 C++14）自动跳过参考侧并打印 SKIP；被测 TU
# 仍按 C++98 注册，保持 C++98 交付口径。
function(cxx14_add_gtest_test src scope)
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}/tests" "${src}")
  string(REGEX REPLACE "/" "_" name "${rel}")
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  set(target "cxx14_test_${name}")

  # ---- POSIX/__sync_* 专属用例（task-143） ----
  # 强制 sync 后端的 TU 在 MSVC 上没有可用的 __sync_* 内建（atomic_backend.hpp 的
  # 文档化 #error），源文件已按平台编译为空 TU；CMake 侧同时明确 SKIP 注册，
  # 避免“空测试”被误计入公开矩阵（MSVC 的 _Interlocked* 后端等价覆盖见
  # atomic_backend_default_test.cpp 的 MsvcInterlockedBackendContract）。
  if(MSVC)
    file(STRINGS "${src}" _cxx14_force_sync_lines REGEX
         "#[ \t]*define[ \t]+CXX14_FORCE_SYNC_BACKEND")
    if(_cxx14_force_sync_lines)
      math(EXPR _posix_skipped "${CXX14_POSIX_ONLY_SKIPPED_COUNT} + 1")
      set(CXX14_POSIX_ONLY_SKIPPED_COUNT "${_posix_skipped}" PARENT_SCOPE)
      message(STATUS "SKIP POSIX 专属用例（MSVC 无 __sync_* 内建）：${target}")
      return()
    endif()
  endif()

  # ---- 双标准 oracle 差分参考侧（Phase 0 通用机制） ----
  get_filename_component(_src_dir "${src}" DIRECTORY)
  get_filename_component(_src_stem "${src}" NAME_WE)
  string(REGEX REPLACE "_test$" "" _oracle_base "${_src_stem}")
  set(_oracle_dir "${_src_dir}/oracle")
  set(_oracle_stdref "")
  if(IS_DIRECTORY "${_oracle_dir}")
    set(_oracle_candidate "${_oracle_dir}/${_oracle_base}_stdref.cpp")
    if(EXISTS "${_oracle_candidate}")
      set(_oracle_stdref "${_oracle_candidate}")
    endif()
  endif()
  set(_oracle_lib "")
  if(_oracle_stdref)
    if(NOT CXX14_ORACLE_STDREF_SUPPORTED)
      # 编译器没有 C++14 模式：参考侧无法构建，而被测 TU 里的
      # `*_oracle_std_cases()` 引用会成为悬空 extern（旧行为的 36 个链接失败）。
      # 按「明确 SKIP」处理：该 oracle 用例整测试不注册，打印可审计 SKIP 行；
      # 只有“该 TU 确实引用 std 用例”时才跳过（没引用则照常注册）。
      file(STRINGS "${src}" _oracle_std_calls REGEX "_std_cases[ \t]*\\(")
      if(_oracle_std_calls)
        math(EXPR _skipped "${CXX14_ORACLE_SKIPPED_COUNT} + 1")
        set(CXX14_ORACLE_SKIPPED_COUNT "${_skipped}" PARENT_SCOPE)
        message(STATUS "SKIP oracle 用例（编译器无 C++14 参考侧）：${target}")
        return()
      endif()
    else()
      # ---- 资产级 C++14 可编译性探测 ----
      # 参考侧用例表可能用到比本机 std 实现更新的库设施（真实例：C++17 的
      # shared_ptr<T[]> 与 allocator_traits::is_always_equal 在 GCC 5.4 的
      # libstdc++ 上不可用；libc++ 的 shared_ptr<T[]> 也仅 C++17 提供）。
      # 这里逐资产真实语法检查：不兼容时明确 SKIP 整个 oracle 用例并打印
      # 诊断首行，避免“一个资产编译失败打断全量 build”（旧行为）。
      set(_oracle_probe_ok TRUE)
      set(_oracle_diag "")
      if(MSVC)
        # 注意：cl 的 /Zs 只是“语法检查”，不在模板实例化阶段做语义检查，
        # 会漏掉 C2440 一类的真实错误（win11 实测）。必须真实编译成 .obj。
        set(_oracle_probe_obj
            "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/oracle_probe_${name}.obj")
        execute_process(
          # task-167：/utf-8 必须与正式构建同口径（资产含中文注释；cl 默认
          # GBK 解码会 C4819/C2143 → 资产探测误判失败 → oracle 测试被 SKIP）。
          # 注意 execute_process 同样不继承 CMAKE_CXX_FLAGS，必须显式给。
          COMMAND ${CMAKE_CXX_COMPILER} /nologo /std:c++14 /Zc:__cplusplus /utf-8 /c
                  /I "${_oracle_dir}"
                  /Fo${_oracle_probe_obj} "${_oracle_stdref}"
          RESULT_VARIABLE _oracle_probe_rc
          OUTPUT_VARIABLE _oracle_probe_out
          ERROR_VARIABLE _oracle_probe_err)
        file(REMOVE "${_oracle_probe_obj}")
      else()
        execute_process(
          COMMAND ${CMAKE_CXX_COMPILER} ${CXX14_ORACLE_STDREF_FLAG} -fsyntax-only
                  -I "${_oracle_dir}"
                  "${_oracle_stdref}"
          RESULT_VARIABLE _oracle_probe_rc
          OUTPUT_VARIABLE _oracle_probe_out
          ERROR_VARIABLE _oracle_probe_err)
      endif()
      if(NOT _oracle_probe_rc EQUAL 0)
        set(_oracle_probe_ok FALSE)
        string(REGEX MATCH "[^\n]*error[^\n]*" _oracle_diag "${_oracle_probe_err}")
        string(SUBSTRING "${_oracle_diag}" 0 200 _oracle_diag)
      endif()
      if(NOT _oracle_probe_ok)
        math(EXPR _skipped "${CXX14_ORACLE_SKIPPED_COUNT} + 1")
        set(CXX14_ORACLE_SKIPPED_COUNT "${_skipped}" PARENT_SCOPE)
        message(STATUS "SKIP oracle 用例（参考侧资产在本机 std 实现上不可编）：${target} :: ${_oracle_diag}")
        return()
      endif()
      set(_oracle_lib "cxx14_oracle_${name}_std")
      add_library(${_oracle_lib} STATIC "${_oracle_stdref}")
      # 标准旗标用上面探测得到的那一个：CMake 2.8 没有 CXX_STANDARD 支持，
      # CMake 3.5 的 cxx_std_14 元特性检测不可用；统一用编译器旗标保证
      # 2.8/3.5/3.22/4.x 行为一致（GNU/Clang `-std=c++14`，MSVC `/std:c++14`）。
      cxx14_target_compile_options(${_oracle_lib} ${CXX14_ORACLE_STDREF_FLAG})
      target_include_directories(${_oracle_lib} PRIVATE "${_oracle_dir}")
      if(MSVC)
        cxx14_target_compile_options(${_oracle_lib} /W4 /utf-8)
      else()
        cxx14_target_compile_options(${_oracle_lib} -Wall -Wextra -pedantic)
      endif()
    endif()
  endif()

  add_executable(${target} "${src}")
  cxx14_set_cxx_standard(${target} 98)
  # 全量 warning 矩阵（v8.1 未来改进清单 #9 / 参考项目吸收）：测试 TU 不再
  # 豁免 -Wall -Wextra -pedantic —— 「全量构建 0 warning」覆盖公开测试、
  # oracle 参考侧、infra 语料，而不是只覆盖库本体。MSVC 口径不变（/W4 只给
  # 库目标；cl 的告警面与本项要求无关）。
  if(NOT MSVC)
    cxx14_target_compile_options(${target} -Wall -Wextra -pedantic)
  endif()
  target_link_libraries(${target} PRIVATE cxx14_smart_ptr cxx14_gtest_main)
  if(_oracle_lib)
    target_link_libraries(${target} PRIVATE ${_oracle_lib})
  endif()
  if(IS_DIRECTORY "${_oracle_dir}")
    target_include_directories(${target} PRIVATE "${_oracle_dir}")
  endif()
  cxx14_link_threads(${target})
  # MSVC 上真正使用测试专用 POSIX 兼容层的用例：单独加该 include 路径并打
  # win32-emulation 单列标记（详见上面的说明块）。测试仍然 add_test 真实执行。
  cxx14_test_uses_win32_emulation("${src}" _win32_emulation)
  if(_win32_emulation)
    target_include_directories(${target} PRIVATE "${CXX14_MSVC_TEST_COMPAT_DIR}")
    message(STATUS "WIN32 win32-emulation: ${target}（测试专用 POSIX 兼容层，结果不计入公开矩阵）")
  endif()
  cxx14_add_test_target(${target} ${target})
  # 测试范围标签（Phase 0）：
  #   cxx14_public          18 公开模块矩阵（ctest -L cxx14_public）
  #   cxx14_module_<模块>   目录映射到的公开模块（伞头目录为 cxx14）
  #   cxx14_infra           非公开模块/infra 门禁（需显式开启）
  #   cxx14_legacy_corpus   旧语料（composite/cross/gcc；Phase 2 重写或外部语料，
  #                         不计入覆盖率分母与契约完成度）
  #   cxx14_win32_emulation 仅 MSVC：测试专用 POSIX 兼容层用例，不计入公开矩阵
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
  elseif(scope STREQUAL "integration")
    # Phase 2 集成测试（复合日常调用线）：独立标签，不计入 18 单模块矩阵。
    cxx14_set_test_labels(${target} "cxx14_integration")
  else()
    set(_infra_labels "cxx14_infra")
    if(rel MATCHES "^integration/(composite|cross)/")
      set(_infra_labels "${_infra_labels};cxx14_legacy_corpus")
    endif()
    if(_win32_emulation)
      set(_infra_labels "${_infra_labels};cxx14_win32_emulation")
    endif()
    cxx14_set_test_labels(${target} "${_infra_labels}")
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
  # 公开模块测试（Phase 0 测试重写，task-45）：GLOB 自动发现，模块任务永远
  # 不需要改 CMakeLists —— 往 tests/unit/<模块>/ 丢 <name>_test.cpp 即可。
  # 目录即映射：tests/unit/<模块>/；伞头 cxx14.hpp 的映射目录为 unit/cxx14/。
  # 全部公开目标带 LABELS=cxx14_public（+ cxx14_module_<模块>）；
  # oracle/ 子目录（双标准 std:: 差分参考侧）按命名约定自动识别并链接。
  # Phase 0 空测试集必须仍然 configure/build 通过：这里只打印计数，不做
  # 「每模块必须有测试」的硬失败；严格模式由
  # tools/test_scope_matrix.py --require-tests（CMake 选项
  # CXX14_REQUIRE_MODULE_TESTS=ON）在模块任务陆续交付后开启。
  # -------------------------------------------------------------------------
  set(CXX14_PUBLIC_TEST_DIRS ${CXX14_PUBLIC_MODULES} cxx14)
  set(CXX14_PUBLIC_TEST_SOURCES "")
  foreach(mod ${CXX14_PUBLIC_TEST_DIRS})
    file(GLOB _unit "${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/${mod}/*_test.cpp")
    list(APPEND CXX14_PUBLIC_TEST_SOURCES ${_unit})
  endforeach()
  list(SORT CXX14_PUBLIC_TEST_SOURCES)
  foreach(src ${CXX14_PUBLIC_TEST_SOURCES})
    cxx14_add_gtest_test("${src}" public)
  endforeach()
  list(LENGTH CXX14_PUBLIC_TEST_SOURCES CXX14_PUBLIC_TEST_COUNT)
  message(STATUS "公开模块 CTest 测试：${CXX14_PUBLIC_TEST_COUNT} 个（LABELS=cxx14_public；GLOB 自动注册，加测试无需改 CMakeLists）")
  if(CXX14_PUBLIC_TEST_COUNT EQUAL 0)
    message(STATUS "Phase 0 空测试集：仅骨架/门禁可用，18 模块任务将按目录约定自动注册测试。")
  endif()
  # -------------------------------------------------------------------------
  # Phase 2 集成测试（task-64）：复合日常调用线（多个模块组合的真实用法）。
  # 目录：tests/integration/phase2/<name>_test.cpp；标签 cxx14_integration。
  # 与 unit/ 一样 GLOB 注册，加测试只需重建（re-run cmake）不需要改本文件。
  # -------------------------------------------------------------------------
  file(GLOB CXX14_INTEGRATION_TEST_SOURCES
       "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/phase2/*_test.cpp")
  list(SORT CXX14_INTEGRATION_TEST_SOURCES)
  foreach(src ${CXX14_INTEGRATION_TEST_SOURCES})
    cxx14_add_gtest_test("${src}" integration)
  endforeach()
  list(LENGTH CXX14_INTEGRATION_TEST_SOURCES CXX14_INTEGRATION_TEST_COUNT)
  message(STATUS "Phase 2 集成测试：${CXX14_INTEGRATION_TEST_COUNT} 个（LABELS=cxx14_integration）")

  # P0-1：无 C++14 参考侧时被明确 SKIP 的 oracle 用例数（不静默：逐条 SKIP 行
  # 在上面注册时打印，这里再给一行汇总，方便 CI 日志核对“public 数为何变小”）。
  if(CXX14_ORACLE_SKIPPED_COUNT GREATER 0)
    message(STATUS "oracle SKIP 汇总：${CXX14_ORACLE_SKIPPED_COUNT} 个 oracle 用例因编译器无 C++14 参考侧未注册（明确 SKIP，不计入公开矩阵）")
  endif()
  if(CXX14_POSIX_ONLY_SKIPPED_COUNT GREATER 0)
    message(STATUS "POSIX 专属用例 SKIP 汇总：${CXX14_POSIX_ONLY_SKIPPED_COUNT} 个 force-sync 后端用例在 MSVC 上不注册（MSVC 用 _Interlocked* 后端，等价覆盖见 default 后端用例）")
  endif()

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
    # 旧语料（Phase 0 保留、Phase 2 重写）：tests/integration/composite/*_test.cpp
    # 不映射到单一公开模块，统一 LABELS=cxx14_infra;cxx14_legacy_corpus；
    # 不计入覆盖率分母与契约完成度。
    file(GLOB _c "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/composite/*_test.cpp")
    list(SORT _c)
    foreach(src ${_c})
      cxx14_add_gtest_test("${src}" infra)
    endforeach()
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
      if(NOT MSVC)
        cxx14_target_compile_options(${_repro_target} -Wall -Wextra -pedantic)
      endif()
      if(MSVC)
        cxx14_target_compile_options(${_repro_target} /GR-)
      else()
        cxx14_target_compile_options(${_repro_target} -fno-rtti)
      endif()
      cxx14_add_test_target(${_repro_target} ${_repro_target})
      set_tests_properties(${_repro_target} PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(${_repro_target} "cxx14_infra;cxx14_legacy_corpus")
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
    if(NOT MSVC)
      cxx14_target_compile_options(${name} -Wall -Wextra -pedantic)
    endif()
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
    cxx14_set_test_labels(${name} "cxx14_infra;cxx14_legacy_corpus")
  endfunction()

  # 编译成功门禁：源文件必须编译通过（退出码 0）。
  function(cxx14_cross_add_compile_ok_test name src)
    cxx14_add_test_command(${name} ${CMAKE_CXX_COMPILER} ${CXX14_CROSS_COMPILE_ONLY_FLAGS} "${src}")
    set_tests_properties(${name} PROPERTIES TIMEOUT ${CXX14_CROSS_TIMEOUT})
    cxx14_set_test_labels(${name} "cxx14_infra;cxx14_legacy_corpus")
  endfunction()

  # 编译失败门禁：必须失败，且输出命中 expected_regex（只认预期诊断）。
  function(cxx14_cross_add_compile_fail_test name src expected_regex)
    cxx14_add_test_command(${name} ${CMAKE_CXX_COMPILER} ${CXX14_CROSS_COMPILE_ONLY_FLAGS} "${src}")
    set_tests_properties(${name} PROPERTIES
      PASS_REGULAR_EXPRESSION "${expected_regex}"
      TIMEOUT ${CXX14_CROSS_TIMEOUT})
    cxx14_set_test_labels(${name} "cxx14_infra;cxx14_legacy_corpus")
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
  cxx14_set_test_labels(gcc_tests "cxx14_infra;cxx14_legacy_corpus")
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

  # 测试纯净度门禁（Phase 0，task-45）：黑盒铁律机器化 —— ①include detail
  # ②恒真断言 ③自带 main ④运行时跳过 ⑤相对路径 include；并校验负向用例的
  # NEG-EXPECT 不得绑定编译器文案（措辞无关的正则）。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_purity.py")
    cxx14_add_test_command(test_purity_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_purity.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
    set_tests_properties(test_purity_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(test_purity_guard "cxx14_infra")
  endif()

  # 契约文档引用门禁（task-128/129）：docs/test-contract/** 不得残留
  # {rows_txt} 等模板占位符；所有 `file_test.cpp:TestName` 测试证据引用必须
  # 能解析到 src/tests 下真实文件与测试名；声明计数（A/B/C/D）必须与 §1
  # 表行数一致（默认 G4 五模块，--all-counts 全量）。防 2026-12-03 期间发现的
  # 「type_traits 123 行契约整表缺失 / chrono 67.6% 引用陈旧」类文档漂移复发。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_contract_refs.py")
    cxx14_add_test_command(contract_refs ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_contract_refs.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}")
    set_tests_properties(contract_refs PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(contract_refs "cxx14_infra")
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
    if(CXX14_REQUIRE_MODULE_TESTS)
      cxx14_add_test_command(test_scope_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_scope_matrix.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate --require-tests)
    else()
      cxx14_add_test_command(test_scope_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_scope_matrix.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
    endif()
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

  # 工作区合规守卫（宪法规则 1）：唯一合法工作区 /home/wpx/桌面/tmp/cxx14/**。
  # 硬规则：git 跟踪路径不得绝对化/越界、符号链接不得逃出仓库、worktree 不得
  # 逃出工作区、src/include|tests|cross 与 CMake 不得出现 /tmp 绝对路径引用。
  # src/tools 的 CLI 默认输出目录（R17 基线项）与 docs/reports 历史 /tmp 引用
  # 记为 WARN（迁移清单见 reports/workspace-guard.md；--strict-docs 可升级 FAIL）。
  # 沙箱副本（仓库根本身位于 /tmp，规则 1 例外条款）worktree 检查降级 WARN。
  if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/workspace_guard.py")
    cxx14_add_test_command(workspace_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/workspace_guard.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
    set_tests_properties(workspace_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(workspace_guard "cxx14_infra")

    # 合成用例自检：证明绝对路径/../越界/源码 /tmp 引用判 FAIL，docs 引用记
    # WARN、干净文件与 mytmp/foo 不误报。
    cxx14_add_test_command(workspace_guard_selftest ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/workspace_guard.py" --selftest --gate)
    set_tests_properties(workspace_guard_selftest PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(workspace_guard_selftest "cxx14_infra")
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

    # ---------------------------------------------------------------------
    # v8.1 吸收项门禁组（参考项目 CXX14 评估 §3 排期吸收）
    #   license_guard        许可合规：分发文件不得丢失 GPLv3 + GCC RLE 声明
    #   fake_green_guard     反假绿：ctest 登记数/测试源数/CTestTestfile 三检查
    #   doc_block_guard      docs/*.md 代码块可编译（含 must-fail/fragment 标记）
    #   install_export_guard install/export 包 + 下游 find_package(cxx14) 消费者真编译/运行
    # 全部零白名单、带 --selftest 合成自检（证明门禁能真实判 FAIL）。
    # ---------------------------------------------------------------------
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/license_guard.py")
      cxx14_add_test_command(license_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/license_guard.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --gate)
      set_tests_properties(license_guard PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(license_guard "cxx14_infra")
      cxx14_add_test_command(license_guard_selftest ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/license_guard.py" --selftest)
      set_tests_properties(license_guard_selftest PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(license_guard_selftest "cxx14_infra")
    endif()

    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/fake_green_guard.py")
      cxx14_add_test_command(fake_green_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/fake_green_guard.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --build-dir "${CMAKE_BINARY_DIR}" --gate)
      set_tests_properties(fake_green_guard PROPERTIES TIMEOUT 300)
      cxx14_set_test_labels(fake_green_guard "cxx14_infra")
      cxx14_add_test_command(fake_green_guard_selftest ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/fake_green_guard.py" --selftest)
      set_tests_properties(fake_green_guard_selftest PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(fake_green_guard_selftest "cxx14_infra")
    endif()

    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/doc_block_guard.py")
      cxx14_add_test_command(doc_block_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/doc_block_guard.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --cxx "${CMAKE_CXX_COMPILER}" --gate)
      set_tests_properties(doc_block_guard PROPERTIES TIMEOUT 300)
      cxx14_set_test_labels(doc_block_guard "cxx14_infra")
      cxx14_add_test_command(doc_block_guard_selftest ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/doc_block_guard.py" --selftest)
      set_tests_properties(doc_block_guard_selftest PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(doc_block_guard_selftest "cxx14_infra")
    endif()

    # install/export 需要 CMake >= 3.1（INTERFACE 导入目标）；老 CMake 明确
    # 不注册该用例（打印 SKIP 原因，不静默当通过）。
    if(NOT CXX14_OLD_CMAKE AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/install_export_guard.py")
      cxx14_add_test_command(install_export_guard ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/install_export_guard.py" --repo "${CMAKE_CURRENT_SOURCE_DIR}" --build-dir "${CMAKE_BINARY_DIR}" --cxx "${CMAKE_CXX_COMPILER}" --gate)
      set_tests_properties(install_export_guard PROPERTIES TIMEOUT 600)
      cxx14_set_test_labels(install_export_guard "cxx14_infra")
      cxx14_add_test_command(install_export_guard_selftest ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/install_export_guard.py" --selftest)
      set_tests_properties(install_export_guard_selftest PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(install_export_guard_selftest "cxx14_infra")
    endif()
  endif() # CXX14_ENABLE_INFRA_TESTS

  # -------------------------------------------------------------------------
  # 覆盖率门禁（Phase 0，task-45）：先跑公开测试产 .gcda，再判 100%。
  #   cmake -S src -B build-cov -DCXX14_ENABLE_COVERAGE=ON && cmake --build build-cov
  #   ctest --test-dir build-cov -L cxx14_public         # 产覆盖率数据
  #   ctest --test-dir build-cov -L cxx14_coverage       # 判定 18 模块 100%
  # 单模块自查（模块任务常用，无需全库）：
  #   python3 src/tools/coverage_report.py --build-dir build-cov --module <m> --gate
  # -------------------------------------------------------------------------
  if(CXX14_ENABLE_COVERAGE AND Python3_Interpreter_FOUND
     AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/coverage_report.py")
    cxx14_add_test_command(coverage_gate
      ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/coverage_report.py"
      --repo "${CMAKE_CURRENT_SOURCE_DIR}" --build-dir "${CMAKE_BINARY_DIR}" --gate)
    set_tests_properties(coverage_gate PROPERTIES TIMEOUT 600)
    cxx14_set_test_labels(coverage_gate "cxx14_coverage;cxx14_infra")
  endif()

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


# ===========================================================================
# v8.1 吸收项（参考项目 CXX14 评估 §3「CMake install/export 包」）
#
# 目标：本仓库从「能编译的测试仓库」变成「可交付库」——
#   * make install 安装头文件树 + 静态库 + 许可文件；
#   * 下游 find_package(cxx14 CONFIG) 得到 cxx14::cxx14（真实库）与
#     cxx14::<module>（17 个模块接口目标，链接同一静态库）；
#   * 许可文件 COPYING3/COPYING.RUNTIME/LICENSE 随包分发（license_guard 校验
#     本安装清单；缺文件直接 configure 失败，不静默产出非法分发包）。
#
# 老 CMake（< 3.1）没有 INTERFACE 库/生成器表达式导入目标：跳过并打印原因，
# 老环境继续用 add_subdirectory(<repo>/src) 集成（不静默产出一个"看似可用"
# 但 import 目标缺失的包）。
# ===========================================================================
if(CXX14_ENABLE_INSTALL)
  if(CXX14_OLD_CMAKE)
    message(STATUS
      "cxx14 install/export：CMake < 3.1 不支持 INTERFACE 导入目标，已跳过"
      "（老环境用 add_subdirectory(<repo>/src) 集成）")
  else()
    include(CMakePackageConfigHelpers)
    set(CXX14_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/cxx14")

    # ---- 模块接口目标（cxx14::<module>） ----
    set(CXX14_INSTALL_MODULE_TARGETS "")
    foreach(_cxx14_mod ${CXX14_PUBLIC_MODULES})
      set(_cxx14_mod_target "cxx14_${_cxx14_mod}_headers")
      add_library(${_cxx14_mod_target} INTERFACE)
      target_include_directories(${_cxx14_mod_target} INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
      target_link_libraries(${_cxx14_mod_target} INTERFACE cxx14_smart_ptr)
      set_target_properties(${_cxx14_mod_target} PROPERTIES
        EXPORT_NAME ${_cxx14_mod})
      list(APPEND CXX14_INSTALL_MODULE_TARGETS ${_cxx14_mod_target})
    endforeach()
    unset(_cxx14_mod_target)

    # ---- 目标导出：真实库目标导出名为 cxx14::cxx14 ----
    set_target_properties(cxx14_smart_ptr PROPERTIES EXPORT_NAME cxx14)
    install(TARGETS cxx14_smart_ptr EXPORT cxx14Targets
      ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    install(TARGETS ${CXX14_INSTALL_MODULE_TARGETS} EXPORT cxx14Targets)

    # ---- 头文件树 ----
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/cxx14"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")

    # ---- 许可文件（缺任一 → configure 失败；license_guard 校验本清单） ----
    set(CXX14_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
    foreach(_cxx14_license COPYING3 COPYING.RUNTIME LICENSE)
      if(NOT EXISTS "${CXX14_REPO_ROOT}/${_cxx14_license}")
        message(FATAL_ERROR
          "缺少许可文件 ${_cxx14_license}：再分发会丢失 GPLv3 + GCC RLE 声明，"
          "拒绝生成安装规则")
      endif()
    endforeach()
    unset(_cxx14_license)
    install(FILES
      "${CXX14_REPO_ROOT}/COPYING3"
      "${CXX14_REPO_ROOT}/COPYING.RUNTIME"
      "${CXX14_REPO_ROOT}/LICENSE"
      DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/cxx14")

    # ---- CMake 包配置（find_package(cxx14)） ----
    install(EXPORT cxx14Targets
      FILE cxx14Targets.cmake
      NAMESPACE cxx14::
      DESTINATION "${CXX14_INSTALL_CMAKEDIR}")
    configure_package_config_file(
      "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/cxx14-config.cmake.in"
      "${CMAKE_CURRENT_BINARY_DIR}/cxx14-config.cmake"
      INSTALL_DESTINATION "${CXX14_INSTALL_CMAKEDIR}")
    write_basic_package_version_file(
      "${CMAKE_CURRENT_BINARY_DIR}/cxx14-config-version.cmake"
      VERSION "${CXX14_VERSION}"
      COMPATIBILITY SameMajorVersion)
    install(FILES
      "${CMAKE_CURRENT_BINARY_DIR}/cxx14-config.cmake"
      "${CMAKE_CURRENT_BINARY_DIR}/cxx14-config-version.cmake"
      DESTINATION "${CXX14_INSTALL_CMAKEDIR}")
    message(STATUS
      "cxx14 install/export：find_package(cxx14 ${CXX14_VERSION}) + "
      "cxx14::cxx14 / cxx14::<module> 已启用（安装前缀 ${CMAKE_INSTALL_PREFIX}）")
  endif()
endif()
