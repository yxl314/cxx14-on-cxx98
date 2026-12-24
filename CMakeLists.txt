# cxx14_on_cxx98 —— 顶层 CMake 入口（标准化模块化布局：目录即模块）
#
#   include/cxx14/<module>/  17 个公开模块（模块目录自带 CMakeLists.txt → 接口目标）
#   src/                     库实现（header-only 主体之外的唯一 TU：libs.cpp；版本标识 + placeholders 外部定义）
#   tests/                   全部测试与门禁（唯一 tests/CMakeLists.txt）
#   third_party/             vendored 资产（googletest 1.8.1 / GCC 6.4 基线）
#
# 入口：cmake -S . -B build && cmake --build build && ctest（老 CMake 2.8.12 用
# `mkdir build && cd build && cmake ..`；旧入口 `cmake ../src` 仍可用）。
# 老 CMake 兼容：2.8.12 没有 INTERFACE 库/导入目标，模块接口目标与 install/export
# 自动跳过（构建/测试口径不变）。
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
# CMake 2.8 兼容补丁（放在顶层 CMakeLists，不动共享兼容层）：
#   * cxx14_set_test_labels：compat 层按“2.8 没有 LABELS”实现（旧版本不设置），
#     但实测 CMake 2.8.12.2 的 ctest 已支持 LABELS/`ctest -L`；这里覆盖为
#     新老 CMake 统一打标签（矩阵 C-7/R34）。
#   * cxx14_probe_safe_flags：try_compile 能力探测的旗标净化（剔除
#     -Werror/-pedantic-errors 等严格档），避免探测源码的 long long/5LL 被
#     判失败而误报环境缺能力（矩阵 D-1/D-2，R26/R27）。
# 函数定义在顶层、add_subdirectory 之前，src/ 与 tests/ 子目录同样可见。
# ---------------------------------------------------------------------------
function(cxx14_set_test_labels name labels)
  if(CMAKE_VERSION VERSION_LESS "2.8.12")
    return()
  endif()
  set_tests_properties(${name} PROPERTIES LABELS "${labels}")
endfunction()

function(cxx14_probe_safe_flags outvar)
  # ARGN 通常是单个空格分隔的旗标串（CMAKE_CXX_FLAGS 的形态）：按空格拆成
  # 列表、逐项过滤、再拼回空格分隔字符串。不用 separate_arguments：其
  # NATIVE_COMMAND 形态在 CMake 2.8.12 上不存在（centos6 实测 unknown
  # argument），而旗标串里没有需要保留的引号/转义，空格拆分后原样拼回即可。
  string(REPLACE " " ";" _cxx14_flags "${ARGN}")
  set(_cxx14_safe "")
  foreach(_cxx14_flag ${_cxx14_flags})
    set(_cxx14_drop FALSE)
    if(_cxx14_flag MATCHES "^-Werror(=.*)?$")
      set(_cxx14_drop TRUE)
    elseif(_cxx14_flag STREQUAL "-pedantic-errors")
      set(_cxx14_drop TRUE)
    elseif(_cxx14_flag STREQUAL "-pedantic")
      set(_cxx14_drop TRUE)
    elseif(_cxx14_flag STREQUAL "-Wlong-long")
      set(_cxx14_drop TRUE)
    elseif(_cxx14_flag STREQUAL "-Wc++11-long-long")
      set(_cxx14_drop TRUE)
    endif()
    if(NOT _cxx14_drop)
      list(APPEND _cxx14_safe "${_cxx14_flag}")
    endif()
  endforeach()
  string(REPLACE ";" " " _cxx14_safe_str "${_cxx14_safe}")
  set(${outvar} "${_cxx14_safe_str}" PARENT_SCOPE)
endfunction()

# 路径事实源：所有子目录（src/ include/ tests/）只消费这些变量，不各自拼路径。
set(CXX14_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
set(CXX14_INCLUDE_DIR "${CXX14_REPO_ROOT}/include")
set(CXX14_SRC_DIR "${CXX14_REPO_ROOT}/src")
set(CXX14_TESTS_DIR "${CXX14_REPO_ROOT}/tests")
set(CXX14_TOOLS_DIR "${CXX14_REPO_ROOT}/tools")
set(CXX14_THIRD_PARTY_DIR "${CXX14_REPO_ROOT}/third_party")

# 17 个公开模块（与 include/cxx14/<module>/ 一一对应，tests/unit/<module>/ 同名
# 映射；include 聚合、tests GLOB、install/export 共用这份清单）。
set(CXX14_PUBLIC_MODULES
    algorithm atomic bitset chrono concurrency container error functional
    iterator memory move smart_ptr tuple typeindex type_traits utility variadic)
set(CXX14_UMBRELLA_MODULE cxx14)

# 版本号单一事实源：三元组只写在 include/cxx14/version.hpp，CMake 从这里抽取生成
# 包版本（避免版本漂移）。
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

# 调用层守卫 api_guard（Clang AST，需 clang-query）默认 OFF：无 clang-query 的环境
# 不阻塞；显式 `-DCXX14_ENABLE_API_GUARD=ON` 会注册为 INFRA 测试。注意开启即视为
# 环境要求：缺 clang-query、查询超时、matcher/probe 解析失败均 FAIL（exit 1/2），
# 不静默 SKIP；因此只有确认装有 clang-query 的环境才应开启。
option(CXX14_ENABLE_API_GUARD
       "Enable api_guard CTest case (requires clang-query; missing tool fails)" OFF)

# 测试范围：CTest 默认只注册公开模块口径（unit/integration + 伞头目录）；
# composite/cross 探针、负向用例、GCC 复现与脚本门禁属 infra 组，显式
# -DCXX14_ENABLE_INFRA_TESTS=ON 才注册并打 LABELS=cxx14_infra。
option(CXX14_ENABLE_INFRA_TESTS
       "Register non-public/infra CTest gates (composite/cross/negative/gcc/guards)" OFF)

# std ↔ cxx14 对照测试（tests/conformance/）：仅在现代 C++14 oracle 环境注册；
# 无 C++14 模式的环境（如 centos6）由 CXX14_STD14_ENABLED 自动跳过。
option(CXX14_ENABLE_CONFORMANCE
       "Register std/cxx14 conformance CTest (requires a C++14 std oracle)" ON)

# 覆盖率门禁 CXX14_ENABLE_COVERAGE=ON：测试目标 --coverage -O0 构建并注册
# ctest -L cxx14_coverage（tools/coverage_report.py --gate）。
option(CXX14_ENABLE_COVERAGE
       "Build tests with --coverage and register the coverage gate" OFF)

# 测试开关：CTest 惯例，include(CTest) 定义 BUILD_TESTING（顶层默认 ON）。
#   * 子工程（add_subdirectory）默认 OFF：CTest 的 option() 不覆盖已存在的 cache
#     值，因此在 include 之前先把 cache 落成 OFF；
#   * CXX14_BUILD_TESTS 为历史选项：显式 -D 时覆盖 BUILD_TESTING，未设置时跟随。
# src/CMakeLists.txt 独立配置（旧入口 cmake ../src）时自行置 BUILD_TESTING=ON。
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
# 下游（tests/ 与门禁脚本）统一读 CXX14_BUILD_TESTS；不写 cache，避免默认值压过
# 用户显式 -DBUILD_TESTING=OFF。
set(CXX14_BUILD_TESTS "${BUILD_TESTING}")

# MSVC 编译口径：cl 没有 C++98 模式，最低可用标准档是 /std:c++14（库头按 C++98
# 语义编译），oracle 参考侧也依赖该档位。
#   * /utf-8 必需：公开头注释含多字节 UTF-8，cl 按本地代码页（936）解码会拆坏
#     注释（C4819 / 假语法错误）；
#   * /EHsc 必需：并发/异常设施需要异常展开（_CPPUNWIND），否则触发 #error。
# 统一加在 CMAKE_CXX_FLAGS（库/测试/oracle 参考侧/gtest/try_compile 全部生效）。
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
# 覆盖率构建必须纯 -O0：构建类型旗标（-O2/-O3）排在 CMAKE_CXX_FLAGS 之后会覆盖
# -O0，内联会让 landing-pad 分支膨胀、行/分支归属偏移。这里把所有构建类型的优化
# 旗标压平为 -O0。
    set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g --coverage")
    set(CMAKE_CXX_FLAGS_RELEASE "-O0 -DNDEBUG --coverage")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O0 -g -DNDEBUG --coverage")
    set(CMAKE_CXX_FLAGS_MINSIZEREL "-O0 -DNDEBUG --coverage")
  endif()
endif()

# CMake 3.12 才有 FindPython3；更老的用 FindPythonInterp 兜底，而 CMake 4 又删除
# 了 FindPythonInterp，因此按版本分支；对外统一 Python3_Interpreter_FOUND /
# Python3_EXECUTABLE。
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

# 脚本门禁开关：tools/ 下的 Python 门禁**强制要求 Python >= 3.11**。
#
# 政策（与多机验收口径一致）：门禁只在现代机器上运行；老旧机器（老 Python /
# 老编译器）只要求 ctest 通过，不注册门禁用例、不做兼容垫片。缺解释器或版本
# 不足时不注册任何门禁（明确 STATUS 说明，不静默注册成空用例）。
if(Python3_Interpreter_FOUND AND Python3_EXECUTABLE)
  execute_process(COMMAND ${Python3_EXECUTABLE} -c
                    "import sys;sys.stdout.write('%d.%d' % sys.version_info[:2])"
                  OUTPUT_VARIABLE CXX14_PY_VERSION ERROR_QUIET)
  if(CXX14_PY_VERSION VERSION_LESS 3.11)
    set(CXX14_PY_GUARDS_OK FALSE)
    message(STATUS "cxx14 脚本门禁：FALSE（Python ${CXX14_PY_VERSION} < 3.11；"
                   "门禁要求 Python >= 3.11，老机器只跑 ctest）")
  else()
    set(CXX14_PY_GUARDS_OK TRUE)
    message(STATUS "cxx14 脚本门禁：TRUE（Python ${CXX14_PY_VERSION} >= 3.11）")
  endif()
else()
  set(CXX14_PY_GUARDS_OK FALSE)
  message(STATUS "cxx14 脚本门禁：FALSE（未找到 Python3；门禁要求 Python >= 3.11）")
endif()

find_package(Threads REQUIRED)

# 32 位目标（i386，无 486 RMW）的 8 字节原子：libatomic 探测。
# x86_64/i686+ 的 8 字节 __atomic_compare_exchange_n 可内联；i386（clang -m32
# 默认 target）会降级调用 libatomic 的 __atomic_compare_exchange，缺 -latomic 即
# 链接失败。这里做真实「编译+链接」探测（check_cxx_source_compiles 走 try_compile，
# 继承 -m32/-march 等架构旗标），不按编译器名/架构名硬编码：能内联则不链接额外库；
# 不能内联则找 libatomic 给测试目标链接。库本体 header-only，消费者用 8 字节原子时
# 同样需 -latomic（见 README）。
# gcc < 4.7 无 __atomic_* 内建（走 __sync_* 回退），跳过探测。
set(CXX14_ATOMIC_LIBRARY "")
if(NOT MSVC
   AND NOT (CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
            AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 4.7))
  include(CheckCXXSourceCompiles)
# 探测必须用与测试相同的调用形态（局部 cxx14::atomic<long long> 的 ++/CAS/
# fetch_add）：裸 static 变量的 CAS 在 clang -m32 上可内联，栈上 8 字节对象的
# 通用 CAS 才会降级 libatomic。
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
# 探测只回答「该目标/工具链能否内联 8 字节 __atomic_*」这一能力问题：必须先
# 剥离构建旗标里的严格告警选项（-Werror / -pedantic-errors / -Wlong-long …）。
# 否则探测源码里的 long long / 5LL 在严格档下被判失败，误报“不可内联且未找到
# libatomic”（矩阵 D-1/R26；实测 ubuntu16/ubuntu26/macOS/win11 各配置）。
# -m32/-march 等影响代码生成的旗标保留（32 位目标才是真实降级场景）。
  set(_cxx14_saved_probe_flags "${CMAKE_CXX_FLAGS}")
  cxx14_probe_safe_flags(_cxx14_probe_flags "${CMAKE_CXX_FLAGS}")
  set(CMAKE_CXX_FLAGS "${_cxx14_probe_flags}")
  set(CMAKE_REQUIRED_QUIET TRUE)
  set(CMAKE_REQUIRED_INCLUDES "${CXX14_INCLUDE_DIR}")
  check_cxx_source_compiles("${_cxx14_atomic_probe}" CXX14_ATOMIC_LINKABLE)
  unset(CMAKE_REQUIRED_INCLUDES)
  if(NOT CXX14_ATOMIC_LINKABLE)
    find_library(CXX14_LIBATOMIC NAMES atomic)
    if(CXX14_LIBATOMIC)
      set(_cxx14_atomic_lib "${CXX14_LIBATOMIC}")
    else()
# find_library 在 clang -m32 下可能看不到 gcc 的 32 位库目录（隐式库路径由编译器
# 驱动决定）；退回裸名 "atomic" 由链接器按 -latomic 解析，是否可用仍由 try_compile
# 链接探测裁决。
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
  set(CMAKE_CXX_FLAGS "${_cxx14_saved_probe_flags}")
  unset(_cxx14_saved_probe_flags)
  unset(_cxx14_probe_flags)
endif()

# C++14 std::atomic 参考侧：libatomic 链接探测。
# 双标准 oracle 的 std 参考侧（tests/unit/<模块>/oracle/*_stdref.cpp）以 -std=c++14
# 编译 std::atomic；缺 __atomic_is_lock_free 内建的编译器会让 libstdc++ <atomic> 走
# 外部函数引用 → 链接期需要 libatomic。
# 探测按 oracle 参考侧相同调用形态做编译+链接，能内联则不加库；不能内联则仅给
# oracle/std 参考侧目标链接（见 tests/CMakeLists.txt）。无 C++14 模式的编译器先探测
# C++14 可用性，不可用跳过；MSVC 无 libatomic 概念，跳过。
set(CXX14_STD_ATOMIC_LIBRARY "")
if(NOT MSVC)
  include(CheckCXXSourceCompiles)
  set(_cxx14_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
  set(CMAKE_REQUIRED_QUIET TRUE)
# 与 8 字节原子探测同口径：探测源码只回答能力问题，不继承严格告警旗标。
  set(_cxx14_saved_probe_flags2 "${CMAKE_CXX_FLAGS}")
  cxx14_probe_safe_flags(_cxx14_probe_flags2 "${CMAKE_CXX_FLAGS}")
  set(CMAKE_CXX_FLAGS "${_cxx14_probe_flags2}")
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
# 与 L-14 同口径：find_library 可能看不到编译器驱动的隐式路径；退回裸名，由链接
# 探测裁决。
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
  set(CMAKE_CXX_FLAGS "${_cxx14_saved_probe_flags2}")
  unset(_cxx14_saved_probe_flags2)
  unset(_cxx14_probe_flags2)
  # 能力探测结果只用于本次配置；不把 CXX14_HAS_* 留在 CMakeCache 中
  # （fake_green_guard 禁止测试侧能力/分档变量进入构建 cache）。
  unset(CXX14_HAS_CXX14_MODE CACHE)
endif()

# 测试 TU 的 `#pragma clang diagnostic ignored "-Wself-assign-overloaded"` 能力探测：
# 老 clang 对未知 warning 组的 __has_warning 会误报为真，随后 pragma 触发
# -Wunknown-pragmas 污染「0 warning」。这里带 -Werror -Wunknown-pragmas 真实编译探测：
# 支持 → 原样；不支持 → 仅测试 TU 加 -Wno-unknown-pragmas（库头不受影响）。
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

# 子目录（顺序即依赖）：src/（库目标，模块接口目标依赖它）→ include/（17 模块 +
# detail 层，各自 CMakeLists.txt）→ tests/（仅 BUILD_TESTING）→ cmake/（install/export 包）。
# install(TARGETS) 不在这里展开：CMake < 3.13 只允许在目标定义目录安装目标。
add_subdirectory(src)
add_subdirectory(include)

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

if(CXX14_ENABLE_INSTALL)
  include("${CXX14_REPO_ROOT}/cmake/cxx14_install.cmake")
endif()

list(LENGTH CXX14_PUBLIC_MODULES _cxx14_module_count)
message(STATUS
  "cxx14 布局：include/cxx14/<module>/ × ${_cxx14_module_count}（模块目录自带 CMakeLists.txt）"
  " + src/ + tests/（唯一 tests/CMakeLists.txt）")
unset(_cxx14_module_count)
