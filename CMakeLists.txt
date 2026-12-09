# =============================================================================
# cxx14_on_cxx98 —— 顶层 CMake 入口（标准化模块化布局）
#
# 布局（标准模块化：目录即模块，模块目录自带 CMakeLists.txt）：
#   include/cxx14/<module>/   17 个公开模块（每目录一个 CMakeLists.txt →
#                             接口目标 cxx14::<module>）+ detail/ 内部实现层
#   src/                      库实现（header-only 主体之外的唯一 TU：libs.cpp）
#   tests/                    全部测试与门禁（唯一 tests/CMakeLists.txt）
#   example/                  可选示例工程（-DCXX14_BUILD_EXAMPLES=ON 时参与构建）
#   third_party/              vendored 资产（googletest 1.8.1 / GCC 6.4 基线）
#   tools/                    门禁 / 探针 / 矩阵脚本（全 Python，无编译依赖）
#
# 入口（三种写法等价，均可用）：
#   cmake -S . -B build && cmake --build build && ctest --test-dir build
#   mkdir build && cd build && cmake ..          # 老 CMake（2.8.12）写法
#   mkdir build && cd build && cmake ../src      # 旧入口：src 独立配置时自举根目录
#
# 老 CMake 兼容：CMake 最低 2.8.12（CentOS6 / Ubuntu14 自带版本）；2.8.12 没有
# INTERFACE 库/生成器表达式导入目标，模块接口目标与 install/export 自动跳过并
# 打印原因（构建/测试口径不变）。
# =============================================================================
if(CMAKE_VERSION VERSION_LESS "3.12")
  cmake_minimum_required(VERSION 2.8.12)
else()
  cmake_minimum_required(VERSION 3.5...3.10)
endif()
project(cxx14_on_cxx98 C CXX)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cxx14_cmake_compat.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cxx14_module.cmake")
include(GNUInstallDirs)

# ---------------------------------------------------------------------------
# 路径事实源：所有子目录（src/ include/ tests/）只消费这些变量，不各自拼路径。
# ---------------------------------------------------------------------------
set(CXX14_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
set(CXX14_INCLUDE_DIR "${CXX14_REPO_ROOT}/include")
set(CXX14_SRC_DIR "${CXX14_REPO_ROOT}/src")
set(CXX14_TESTS_DIR "${CXX14_REPO_ROOT}/tests")
set(CXX14_TOOLS_DIR "${CXX14_REPO_ROOT}/tools")
set(CXX14_THIRD_PARTY_DIR "${CXX14_REPO_ROOT}/third_party")

# 17 个公开模块（与 include/cxx14/<module>/ 一一对应；tests/unit/<module>/ 同名
# 映射），后果由 include/ 的模块聚合、tests/ 的 GLOB 注册、install/export 共用。
set(CXX14_PUBLIC_MODULES
    algorithm atomic bitset chrono concurrency container error functional
    iterator memory move smart_ptr tuple typeindex type_traits utility variadic)
# 伞头 cxx14.hpp 的测试映射目录（tests/unit/cxx14/）。
set(CXX14_UMBRELLA_MODULE cxx14)

# ---------------------------------------------------------------------------
# 版本号单一事实源：版本三元组只写在 include/cxx14/version.hpp（编译期宏），
# CMake 在这里抽取，用于生成 cxx14-config-version.cmake / 安装包版本 ——
# 两处口径永不漂移。
# ---------------------------------------------------------------------------
file(STRINGS "${CXX14_INCLUDE_DIR}/cxx14/version.hpp"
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
message(STATUS "cxx14 版本（源码事实源 include/cxx14/version.hpp）：${CXX14_VERSION}")

# install/export 包开关（默认 ON：可交付库形态；老 CMake 自动跳过并打印原因）。
option(CXX14_ENABLE_INSTALL
       "生成 install/export 规则（下游 find_package(cxx14)）" ON)

# 示例工程开关（默认 OFF）：example/ 是「消费方集成示例」，不属于库本体测试集。
# 打开后 add_subdirectory(example) 把 taskforge 示例纳入同一构建/CTest（其测试
# 单独打标签 cxx14_examples，见 example/taskforge/CMakeLists.txt）。默认 OFF 保证
# 默认 ctest 口径不变（330 项 = public 319 + integration 11；INFRA ON 时 375 项，
# 示例 ON 再 +5 项 = 380）。CMake 2.8.12 可用（option + if 级别语法）。
option(CXX14_BUILD_EXAMPLES
       "构建 example/ 下的示例工程（随主构建一起构建，测试标签 cxx14_examples）" OFF)

# 调用层守卫 api_guard（Clang AST/clang-query）默认 OFF：需要现代 clang-query，
# 老编译器/无 LLVM 环境不应被阻塞；CI 单独 job 用
#   mkdir build && cd build && cmake .. -DCXX14_ENABLE_API_GUARD=ON
# 显式开启（开启后仍允许 clang-query 缺失时由脚本明确 SKIP，见 tools/api_guard.py）。
option(CXX14_ENABLE_API_GUARD
       "Enable api_guard CTest cases (requires clang-query)" OFF)

# 测试范围（task-27）：CTest 默认只注册公开模块口径内的测试（unit/integration
# 的模块目录 + 伞头映射目录 unit/cxx14）。composite/cross 对抗探针、
# negative/gcc 与布局/分层/平台/依赖等脚本门禁属于 infra 单列组：默认不注册，
# 显式 -DCXX14_ENABLE_INFRA_TESTS=ON 后注册并全部打 LABELS=cxx14_infra。
option(CXX14_ENABLE_INFRA_TESTS
       "Register non-public/infra CTest gates (composite/cross/negative/gcc/guards)" OFF)

# Phase 0 测试重写（task-45）：
#   CXX14_ENABLE_COVERAGE=ON
#       测试目标用 --coverage -O0 -g 构建，并注册 ctest -L cxx14_coverage 门禁
#       （tools/coverage_report.py --gate；先跑 ctest -L cxx14_public 产 .gcda）。
#   CXX14_REQUIRE_MODULE_TESTS=ON
#       严格模式：test_scope_matrix.py 要求 18 个公开模块各 >=1 个 *_test.cpp。
option(CXX14_ENABLE_COVERAGE
       "Build tests with --coverage and register the coverage gate" OFF)
option(CXX14_REQUIRE_MODULE_TESTS
       "Require >=1 public *_test.cpp per module in test_scope_matrix gate" OFF)

# ---------------------------------------------------------------------------
# 测试开关：CMake/CTest 惯例 —— include(CTest) 定义 BUILD_TESTING（默认 ON）
# 并在开启时调用 enable_testing()。
#
#   * 顶层（cmake -S . -B build）：BUILD_TESTING 默认 ON，注册全部测试/门禁；
#   * 子工程（add_subdirectory(<repo>)）：默认 OFF，不向父工程注册任何测试
#     （父工程显式 -DBUILD_TESTING=ON 或 -DCXX14_BUILD_TESTS=ON 时按惯例
#     打开）；CTest 的 option() 不会覆盖已存在的 cache 值，因此在 include
#     之前先把 cache 落成 OFF；
#   * CXX14_BUILD_TESTS 是历史选项，保留兼容：显式设置（命令行 -D）时覆盖
#     BUILD_TESTING 并打印 STATUS 提示；未设置时跟随 BUILD_TESTING。
#     注意 CMake 的 -D 会进 cache，改动口径请用 -UCXX14_BUILD_TESTS 复位。
# src/CMakeLists.txt 独立配置（旧入口 cmake ../src）时由它自举根目录并置
# BUILD_TESTING=ON（与旧顶层口径一致）。
# ---------------------------------------------------------------------------
if(NOT CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  if(NOT DEFINED BUILD_TESTING AND NOT DEFINED CXX14_BUILD_TESTS)
    set(BUILD_TESTING OFF CACHE BOOL "Build the testing tree." FORCE)
  endif()
endif()
include(CTest)
if(NOT "${CXX14_BUILD_TESTS}" STREQUAL "")
  # 显式给出 CXX14_BUILD_TESTS：覆盖 BUILD_TESTING（兼容旧选项）。
  set(BUILD_TESTING "${CXX14_BUILD_TESTS}")
  message(STATUS
    "CXX14_BUILD_TESTS 兼容选项：显式设置 ${CXX14_BUILD_TESTS}，覆盖 BUILD_TESTING")
endif()
# 下游（tests/ 与门禁脚本）统一读 CXX14_BUILD_TESTS；不写 cache，避免默认值
# 反过来压过用户显式 -DBUILD_TESTING=OFF（见上面的 -U 说明）。
set(CXX14_BUILD_TESTS "${BUILD_TESTING}")

# ---------------------------------------------------------------------------
# P0-2（task-121）：MSVC 测试体系统一编译口径
#
# 旧配置只给库目标加 /W4 /utf-8，测试 TU、oracle 参考侧、vendored gtest 都没有
# 这些旗标 → win11 MSVC 全量构建在第一个测试 TU 即失败：
#   * UTF-8 头（注释里是多字节字符）按本地代码页 936 解码 → C4819×20；
#   * 未开启 C++ 异常展开（无 _CPPUNWIND）→ concurrency/future.hpp 触发
#     “无可用异常 ABI” #error 与 C4530。
# 纯 C++98 口径下保留 /std:c++14 的理由已更新（语言分支已删，不再存在
# “CXX_STANDARD 98 在 cl 上不产生标准旗标 → msvc_atomic 走错分支”的旧问题）：
#   * **MSVC 没有 C++98 模式**：cl 的最低可用标准档是 /std:c++14，库头是纯
#     C++98 代码，在 cl 的 C++14 模式下按 C++98 语义编译；
#   * oracle 参考侧以 C++14 编译 std:: 对照装置，依赖该全局旗标（MSVC 无
#     /std:c++11，/std:c++14 即其第一个含 C++11 语义的档位）。
# 统一加在 CMAKE_CXX_FLAGS（对库/测试/oracle 参考侧/第三方 gtest 与 try_compile
# 全部生效），与已验收的 tools/msvc/run_one.bat（`/utf-8 /EHsc /std:c++14`）
# 口径一致；只影响 MSVC。
# ---------------------------------------------------------------------------
if(MSVC)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /utf-8 /EHsc /std:c++14")
endif()

if(CXX14_ENABLE_COVERAGE)
  if(MSVC OR CXX14_OLD_CMAKE)
    message(WARNING "CXX14_ENABLE_COVERAGE 仅支持非 MSVC 的现代 CMake 环境，已忽略")
    set(CXX14_ENABLE_COVERAGE OFF)
  else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -g --coverage")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    # 构建类型旗标（-O2/-O3）在编译行上排在 CMAKE_CXX_FLAGS 之后，会把 -O0
    # 覆盖掉——覆盖率构建一旦带优化，内联会让 cleanup landing-pad 分支膨胀、
    # 行/分支归属偏移（container 序列半区实测：Release 下 branch 62.7%，改纯
    # -O0 后 91.0%）。这里把所有构建类型的优化旗标压平为 -O0。
    set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g --coverage")
    set(CMAKE_CXX_FLAGS_RELEASE "-O0 -DNDEBUG --coverage")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O0 -g -DNDEBUG --coverage")
    set(CMAKE_CXX_FLAGS_MINSIZEREL "-O0 -DNDEBUG --coverage")
  endif()
endif()

# CMake 2.8.12/C++98 兼容：CMake 3.12 才有 FindPython3；2.8/3.5 用
# FindPythonInterp 兜底，CMake 4 又删除了 FindPythonInterp，因此按版本分支。
# 对外统一保留 Python3_Interpreter_FOUND / Python3_EXECUTABLE 变量。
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

find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# 32 位目标（i386 / 无 486 RMW）的 8 字节原子：libatomic 探测（task-55 L-14）
#
# x86_64 与 i686+（有 cmpxchg8b）的 8 字节 __atomic_compare_exchange_n 可内联；
# 但 i386（clang -m32 默认 target）会调用 libatomic 的 __atomic_compare_exchange，
# 链接时缺 -latomic 即失败（实测 clang22 -m32：atomic_arithmetic_test 的
# undefined reference to `__atomic_compare_exchange`）。
#
# 这里用真实的「编译+链接」探测（check_cxx_source_compiles 走 try_compile，
# 继承当前目录 CMAKE_CXX_FLAGS，含 -m32/-march 等架构旗标），不按编译器名或
# 架构名硬编码：能内联 → 不链接任何额外库；不能内联 → 找 libatomic 并给测试
# 目标链接它。库本体 header-only，消费者用 8 字节原子时同样要 -latomic
# （README「32 位 / i386 目标」与 docs/source-distribution.md 已写明）。
# gcc < 4.7 无 __atomic_* 内建（走 __sync_* 回退），跳过该探测避免误报。
set(CXX14_ATOMIC_LIBRARY "")
if(NOT MSVC
   AND NOT (CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
            AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 4.7))
  include(CheckCXXSourceCompiles)
  # 探测必须用「与测试 TB 相同的调用形态」：局部 cxx14::atomic<long long> 的
  # ++/CAS/fetch_add。裸 static long long 的 __atomic_compare_exchange_n 在
  # clang -m32 上可内联（cmpxchg8b），但本地栈上 8 字节对象的通用 CAS 会降级
  # libatomic（实测只有后者报 undefined reference）。
  set(_cxx14_atomic_probe "
#include <cxx14/atomic/atomic.hpp>
int main() {
  cxx14::atomic<long long> a(1);
  long long expected = 0;
  ++a;
  a.compare_exchange_strong(expected, 5LL);
  a.fetch_add(1);
  return (int)a.load();
}
")
  set(CMAKE_REQUIRED_QUIET TRUE)
  set(CMAKE_REQUIRED_INCLUDES "${CXX14_INCLUDE_DIR}")
  check_cxx_source_compiles("${_cxx14_atomic_probe}" CXX14_ATOMIC_LINKABLE)
  unset(CMAKE_REQUIRED_INCLUDES)
  if(NOT CXX14_ATOMIC_LINKABLE)
    find_library(CXX14_LIBATOMIC NAMES atomic)
    if(CXX14_LIBATOMIC)
      set(_cxx14_atomic_lib "${CXX14_LIBATOMIC}")
    else()
      # find_library 在 clang -m32 下可能看不到 gcc 的 32 位库目录（隐式库路径
      # 由编译器驱动决定）；退回裸名 "atomic" 让链接器按 -latomic 解析，是否
      # 真的可用仍由下面的 try_compile 链接探测裁决（探测才是事实源）。
      set(_cxx14_atomic_lib "atomic")
    endif()
    if(_cxx14_atomic_lib)
      set(CMAKE_REQUIRED_INCLUDES "${CXX14_INCLUDE_DIR}")
      set(CMAKE_REQUIRED_LIBRARIES "${_cxx14_atomic_lib}")
      check_cxx_source_compiles("${_cxx14_atomic_probe}" CXX14_ATOMIC_LINKABLE_WITH_LIBATOMIC)
      unset(CMAKE_REQUIRED_LIBRARIES)
      unset(CMAKE_REQUIRED_INCLUDES)
      if(CXX14_ATOMIC_LINKABLE_WITH_LIBATOMIC)
        set(CXX14_ATOMIC_LIBRARY "${_cxx14_atomic_lib}")
        message(STATUS
          "8 字节 __atomic_* 不可内联（32 位目标）：测试目标链接 libatomic（${_cxx14_atomic_lib}）；"
          "消费者使用 8 字节原子运算时同样需 -latomic（见 README）")
      endif()
    endif()
    if(NOT CXX14_ATOMIC_LIBRARY)
      message(STATUS
        "WARN: 8 字节 __atomic_* 不可内联且未找到 libatomic；使用 8 字节原子运算的测试将链接失败"
        "（安装 libatomic，或改用 -march=i686+ / 64 位目标）")
    endif()
  endif()
endif()

# ---------------------------------------------------------------------------
# C++14 std::atomic 参考侧：libatomic 链接探测（task-50，扩展 L-14）
#
# 双标准 oracle 的 **std 参考侧**（tests/unit/<模块>/oracle/<name>_stdref.cpp）
# 用 `-std=c++14` 编译 `std::atomic`。部分编译器（实测 ubuntu16 clang 3.8）没有
# `__atomic_is_lock_free` 内建，libstdc++ 的 <atomic> 头把它当外部函数引用 →
# 链接期需要 libatomic（gcc 4.4~15 的 64/32 位均能内联，无需额外链接）。
#
# 探测按“与 oracle 参考侧相同的调用形态”（is_lock_free + fetch_add +
# compare_exchange）做**编译+链接**，不按编译器名/版本硬编码：
#   * 能内联 → 不加任何库（避免 gcc 64/32 多余链接）；
#   * 不能内联 → find_library(atomic) 存在时记录，仅给 **oracle/std 参考侧
#     测试目标** 链接（见 tests/CMakeLists.txt 的 `if(_oracle_lib)` 分支）。
# 老编译器（gcc4.4 等）无 C++14 模式 → 先探测 C++14 可用性，不可用则跳过；
# MSVC 无 libatomic 概念，跳过。
set(CXX14_STD_ATOMIC_LIBRARY "")
if(NOT MSVC)
  include(CheckCXXSourceCompiles)
  set(_cxx14_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
  set(CMAKE_REQUIRED_QUIET TRUE)
  set(CMAKE_REQUIRED_FLAGS "-std=c++14")
  check_cxx_source_compiles("int main() { return 0; }" CXX14_HAS_CXX14_MODE)
  if(CXX14_HAS_CXX14_MODE)
    set(_cxx14_std_atomic_probe "
#include <atomic>
int main() {
  std::atomic<int> a(0);
  int expected = 0;
  a.fetch_add(1);
  a.compare_exchange_strong(expected, 2);
  return a.is_lock_free() ? 0 : 1;
}
")
    check_cxx_source_compiles("${_cxx14_std_atomic_probe}"
                              CXX14_STD_ATOMIC_LINKABLE)
    if(NOT CXX14_STD_ATOMIC_LINKABLE)
      find_library(CXX14_STD_LIBATOMIC NAMES atomic)
      set(_cxx14_std_atomic_lib "${CXX14_STD_LIBATOMIC}")
      if(NOT _cxx14_std_atomic_lib)
        # 与 L-14 同口径：find_library 可能看不到编译器驱动的隐式路径
        # （如 clang -m32 的 gcc 32 位库目录）；退回裸名，由链接探测裁决。
        set(_cxx14_std_atomic_lib "atomic")
      endif()
      set(CMAKE_REQUIRED_LIBRARIES "${_cxx14_std_atomic_lib}")
      check_cxx_source_compiles("${_cxx14_std_atomic_probe}"
                                CXX14_STD_ATOMIC_LINKABLE_WITH_LIBATOMIC)
      unset(CMAKE_REQUIRED_LIBRARIES)
      if(CXX14_STD_ATOMIC_LINKABLE_WITH_LIBATOMIC)
        set(CXX14_STD_ATOMIC_LIBRARY "${_cxx14_std_atomic_lib}")
        message(STATUS
          "C++14 std::atomic 参考侧不可内联：oracle 参考侧测试目标链接 libatomic（${_cxx14_std_atomic_lib}）")
      else()
        message(STATUS
          "WARN: C++14 std::atomic 参考侧不可内联且未找到 libatomic；含 std::atomic 的 oracle 用例将链接失败")
      endif()
    endif()
  endif()
  set(CMAKE_REQUIRED_FLAGS "${_cxx14_saved_required_flags}")
endif()

# ---------------------------------------------------------------------------
# 测试源 `#pragma clang diagnostic ignored "-Wself-assign-overloaded"` 的
# 编译器能力探测（task-50）
#
# v8.1 warning 矩阵的若干测试 TU 用 `__has_warning("-Wself-assign-overloaded")`
# 门控该 pragma。但老 clang（实测 ubuntu16 clang 3.8）对未知 warning 组的
# `__has_warning` **误报为真**，随后 pragma 触发 `-Wunknown-pragmas`（每配置
# 12–13 条，污染「0 warning」口径）。这里做**真实 capability 探测**（带
# -Werror -Wunknown-pragmas 编译含该 pragma 的 TU）：支持 → 保持原样；
# 不支持 → 仅给测试 TU 加 `-Wno-unknown-pragmas`（库头不受影响，不放宽真实
# 代码告警；生产 clang≥13/gcc 行为不变）。
if(NOT MSVC)
  include(CheckCXXSourceCompiles)
  set(_cxx14_saved_required_flags2 "${CMAKE_REQUIRED_FLAGS}")
  set(CMAKE_REQUIRED_QUIET TRUE)
  set(CMAKE_REQUIRED_FLAGS "-Werror -Wunknown-pragmas")
  check_cxx_source_compiles("
#pragma clang diagnostic ignored \"-Wself-assign-overloaded\"
int main() { return 0; }
" CXX14_PRAGMA_SELF_ASSIGN_SUPPORTED)
  set(CMAKE_REQUIRED_FLAGS "${_cxx14_saved_required_flags2}")
endif()
# MSVC/未探测环境：按“支持”处理，不做任何额外抑制（不改变既有行为）。
if(NOT DEFINED CXX14_PRAGMA_SELF_ASSIGN_SUPPORTED)
  set(CXX14_PRAGMA_SELF_ASSIGN_SUPPORTED 1)
endif()

# ---------------------------------------------------------------------------
# 子目录（顺序即依赖）：
#   src/      真实库目标 cxx14_smart_ptr（模块接口目标依赖它，必须先行）
#   include/  17 个公开模块 + detail 内部层（每个模块目录自带 CMakeLists.txt）
#   tests/    全部测试与门禁（唯一测试描述；仅 BUILD_TESTING 时进入）
#   example/  可选示例工程（仅 CXX14_BUILD_EXAMPLES=ON 时进入；消费本库目标）
#   cmake/    install/export 包（在模块目标与库目标都定义后展开）
#
# install(TARGETS) 不在这里展开：CMake < 3.13 只允许在目标定义目录安装目标，
# 因此库目标由 src/CMakeLists.txt 安装、模块接口目标由各模块目录的
# cxx14_add_header_module() 安装；本文件只保留 install(EXPORT)/包配置。
# ---------------------------------------------------------------------------
add_subdirectory(src)
add_subdirectory(include)

if(BUILD_TESTING)
  # enable_testing() 已由 include(CTest) 完成（BUILD_TESTING=ON 时）。
  add_subdirectory(tests)
endif()

if(CXX14_BUILD_EXAMPLES)
  # 示例聚合层（example/CMakeLists.txt）：每个示例一个子目录。示例以
  # add_subdirectory 方式消费 cxx14_smart_ptr 目标（见各示例 CMakeLists 的
  # 构建入口守卫：独立 project() / 顶层子目录；消费方标准由 TASKFORGE_CXX_STANDARD
  # 与库集成方式解耦），测试标签 cxx14_examples，与主测试集分离。
  add_subdirectory(example)
endif()

if(CXX14_ENABLE_INSTALL)
  include("${CXX14_REPO_ROOT}/cmake/cxx14_install.cmake")
endif()

list(LENGTH CXX14_PUBLIC_MODULES _cxx14_module_count)
message(STATUS
  "cxx14 布局：include/cxx14/<module>/ × ${_cxx14_module_count}（模块目录自带 CMakeLists.txt）"
  " + src/ + tests/（唯一 tests/CMakeLists.txt）")
unset(_cxx14_module_count)
