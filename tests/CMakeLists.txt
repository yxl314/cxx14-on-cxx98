# tests/CMakeLists.txt —— 唯一测试描述文件（单元 / 集成 / 回归 / 负向 + C++14 标准模式 + 门禁）
#
# 目录约定（GLOB 自动注册，新增测试不需要改本文件）：
#   tests/unit/<module>/<topic>_test.cpp   单元测试（gtest，-std=c++98）
#   tests/integration/<topic>_test.cpp     集成测试（gtest，-std=c++98）
#   tests/regression/<module>/hunt_r*_<bugid>_test.cpp
#                                          回归测试（gtest，-std=c++98；防已修复缺陷回退）
#   tests/cxx14/<module>/*_test.cpp        C++14 标准模式测试（gtest，仅 type_traits 的
#                                          标准版本分支；源文件级 -std=c++14）
#   tests/negative/<module>/*.cpp          「必须编译失败」负向用例（独立目录，脚本驱动）
#
# 测试代码纪律（机器校验 tools/test_purity.py）：
#   * 只用公开接口（伞头/模块聚合头），禁止 detail/ 与细头；
#   * 无平台/编译器/语言标准分支（无 #if 探测、无系统 API、无 #pragma 编译器抑制）；
#   * 纯 C++98；gtest_main 提供入口；无运行时跳过；无恒真断言。
#     tests/cxx14/ 是唯一例外：以 C++14 标准模式编译（源文件级 -std=c++14），
#     但其源码仍遵守同一纪律（标准档自检由 CMake 注入宏，不写探测宏/预处理分支）。
#   测试来源是 docs/test-contract 的 A/B 契约行，不是实现细节。
#
# 依赖变量（顶层 CMakeLists.txt 定义）：
#   CXX14_REPO_ROOT / CXX14_INCLUDE_DIR / CXX14_TESTS_DIR / CXX14_TOOLS_DIR
#   CXX14_THIRD_PARTY_DIR / CXX14_PUBLIC_MODULES / CXX14_ENABLE_INFRA_TESTS /
#   CXX14_ENABLE_COVERAGE / Python3_EXECUTABLE / CXX14_PY_GUARDS_OK
#
# 门禁脚本统一用 --repo ${CXX14_REPO_ROOT}。

enable_testing()

# ---------------------------------------------------------------------------
# CXX14_SANITIZER_SAFE（默认 OFF）：sanitizer 构建时排除与 ASan/TSan C++ runtime
# 冲突的测试 TU —— 这些 TU 替换了全局 operator new/delete（分配失败/计数注入），
# 与 asan_new_delete.o / libclang_rt.{a,t}san_cxx 的强符号重复，链接期必失败
# （矩阵 B-16）。只在**目标注册层**排除（不编译、不进 CTest），不改测试源码；
# 普通（非 sanitizer）构建保持默认 OFF，170 项不变（169 单元+集成 + 1 回归 smoke）。
#   cmake -S . -B build-asan -DCXX14_SANITIZER_SAFE=ON \
#         -DCMAKE_CXX_FLAGS="-fsanitize=address ..."
# ---------------------------------------------------------------------------
option(CXX14_SANITIZER_SAFE
       "sanitizer 构建：排除与 ASan/TSan runtime 符号冲突的全局 new/delete 替换 TU"
       OFF)
set(CXX14_SANITIZER_SAFE_EXCLUDES
    "unit/algorithm/exception_fallback_test.cpp"
    "unit/move/rvalue_test.cpp"
    "unit/smart_ptr/shared_ptr_test.cpp")

# ---------------------------------------------------------------------------
# GoogleTest 1.8.1（third_party/googletest，最后一个支持 C++98 的版本）
#   cxx14_gtest       gtest-all.cc
#   cxx14_gtest_main  gtest_main.cc（提供 main；测试 TU 只写 TEST()）
# 第三方头按 SYSTEM 引入；不额外加告警旗标（避免按编译器分支）。
# ---------------------------------------------------------------------------
set(CXX14_GTEST_DIR "${CXX14_THIRD_PARTY_DIR}/googletest")
if(NOT EXISTS "${CXX14_GTEST_DIR}/src/gtest-all.cc")
  message(FATAL_ERROR "缺少 C++98 版 GoogleTest：${CXX14_GTEST_DIR}")
endif()

add_library(cxx14_gtest STATIC "${CXX14_GTEST_DIR}/src/gtest-all.cc")
cxx14_set_cxx_standard(cxx14_gtest 98)
target_include_directories(cxx14_gtest SYSTEM PUBLIC
  "${CXX14_GTEST_DIR}/include" "${CXX14_GTEST_DIR}")
cxx14_link_threads(cxx14_gtest)

add_library(cxx14_gtest_main STATIC "${CXX14_GTEST_DIR}/src/gtest_main.cc")
cxx14_set_cxx_standard(cxx14_gtest_main 98)
target_link_libraries(cxx14_gtest_main PUBLIC cxx14_gtest)

# 32 位目标 8 字节 __atomic_* 可能需要 libatomic（顶层探测结果；正常平台为空）。
if(CXX14_ATOMIC_LIBRARY)
  link_libraries(${CXX14_ATOMIC_LIBRARY})
endif()

# ---------------------------------------------------------------------------
# 时序敏感用例清单（标签 cxx14_timing）与「追加标签」助手。
#
# 判定口径（按实测 sleep/clock/时间窗口断言，不是按目录）：用例内部依赖真实线程
# 调度/睡眠/CPU 时钟来判断时序 —— 极值等待握手（time_point::max()/
# nanoseconds::max() 的 wait/try_lock 后由另一线程唤醒）、1ms 级 sleep、CPU
# 忙等窗口检测。这些用例在 ctest -j3 的机器负载下调度延迟被放大，验证口径为：
#   * 默认并行：ctest -j3 -LE cxx14_timing（其余 222 项，仍覆盖全部功能面）；
#   * 时序用例：ctest -j1 -L cxx14_timing（4 项，串行 + 单线程机器时序）。
# 标签只影响调度口径，不改断言、不改全量计数（默认 226 = 222 + 4；INFRA 237 同理）。
# 新增时序敏感 TU 时在此登记相对 tests/ 的文件路径（清单外的并行验证不得回归）。
set(CXX14_TIMING_SENSITIVE_TESTS
    "unit/concurrency/thread_test.cpp"
    "integration/chrono_thread_test.cpp"
    "regression/concurrency/hunt_r2_d_01_test.cpp"
    "regression/concurrency/hunt_r2_d_02_test.cpp")

# 追加测试标签（cxx14_set_test_labels 是覆盖语义，这里读旧值再拼接）。
# CMake < 2.8.12 没有 LABELS（与 cxx14_set_test_labels 同口径，不设置）。
function(cxx14_append_test_label name label)
  if(CMAKE_VERSION VERSION_LESS "2.8.12")
    return()
  endif()
  get_test_property(${name} LABELS _cxx14_labels)
  if(NOT _cxx14_labels OR "${_cxx14_labels}" STREQUAL "NOTFOUND")
    set(_cxx14_labels "")
  endif()
  set_tests_properties(${name} PROPERTIES LABELS "${_cxx14_labels};${label}")
endfunction()

# ---------------------------------------------------------------------------
# 注册一个 gtest 测试 TU。
#   目标名 = cxx14_test_ + <相对 tests/ 的路径，'/' -> '_'，去掉 .cpp
#   例：unit/container/vector_test.cpp -> cxx14_test_unit_container_vector_test
# 可选第 2 参 STD14：C++14 标准模式测试（tests/cxx14/**，仅 type_traits 的
# 标准版本分支）——源文件级 -std=c++14 覆盖全局 -std=c++98，并注入标准档自检宏。
# ---------------------------------------------------------------------------
function(cxx14_add_test_exe src)
  # 可选第 2 参：STD14 = C++14 标准模式测试
  set(_cxx14_std14 FALSE)
  if("${ARGN}" STREQUAL "STD14")
    set(_cxx14_std14 TRUE)
  endif()
  file(RELATIVE_PATH rel "${CXX14_TESTS_DIR}" "${src}")
  # CMake 2.8 的 GLOB_RECURSE 对 `unit/*/*_test.cpp` 这类两级通配返回的路径会
  # 在目录后多一个 `/`（`unit/algorithm//binary_search_test.cpp`），直接替换
  # 会得到 `...algorithm__binary_search_test`，与 fake_green_guard 从源路径推导
  # 的目标名（单 `_`）不一致 → 反假绿门禁误报 152+152（矩阵 C-2/R29）。
  # 先规范化连续分隔符，保证新老 CMake 推导出同一目标名。
  string(REGEX REPLACE "/+" "/" rel "${rel}")
  if(CXX14_SANITIZER_SAFE)
    list(FIND CXX14_SANITIZER_SAFE_EXCLUDES "${rel}" _cxx14_sanitizer_excluded)
    if(NOT _cxx14_sanitizer_excluded EQUAL -1)
      message(STATUS "CXX14_SANITIZER_SAFE=ON：排除 sanitizer runtime 冲突 TU ${rel}")
      return()
    endif()
  endif()
  string(REGEX REPLACE "/" "_" name "${rel}")
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  set(target "cxx14_test_${name}")

  # 同名辅助 TU（<stem>_*.cpp，不匹配 *_test.cpp）链接进该测试目标，用于跨 TU 契约
  get_filename_component(_dir "${src}" DIRECTORY)
  get_filename_component(_stem "${src}" NAME_WE)
  file(GLOB _helpers "${_dir}/${_stem}_*.cpp")
  set(_extra "")
  foreach(_h ${_helpers})
    if(NOT _h MATCHES "_test\\.cpp$")
      list(APPEND _extra "${_h}")
    endif()
  endforeach()

  add_executable(${target} "${src}" ${_extra})
  if(_cxx14_std14)
    # C++14 标准模式：源文件级旗标排在全局/目标旗标之后，覆盖 -std=c++98。
    cxx14_force_source_cxx14("${src}" ${_extra})
    # 标准档自检宏（见 tests/cxx14/README.md）：标准版本事实源按编译器注入，
    # GCC/Clang 取 __cplusplus；旧 MSVC 的 __cplusplus 恒 199711L，取 _MSVC_LANG。
    if(MSVC)
      cxx14_target_compile_options(${target}
        "-DCXX14_TEST_STD_LEVEL=_MSVC_LANG")
    else()
      cxx14_target_compile_options(${target}
        "-DCXX14_TEST_STD_LEVEL=__cplusplus")
    endif()
    # A3/A4 精确路径能力探针结果（configure 期 include 公开头实测，见下方
    # 「精确性能力探针」段）：测试源码据此做常量表达式分档，不写 #if 分支、
    # 不硬编码编译器名/版本。
    cxx14_target_compile_options(${target}
      "-DCXX14_TEST_TT_A3_EXACT=${CXX14_STD14_A3_EXACT}"
      "-DCXX14_TEST_TT_A4_MOVE_EXACT=${CXX14_STD14_A4_MOVE_EXACT}"
      "-DCXX14_TEST_TT_A4_NOTHROW_EXACT=${CXX14_STD14_A4_NOTHROW_EXACT}")
  else()
    cxx14_set_cxx_standard(${target} 98)
  endif()
  # 类类型 trait 精确性档位（configure 期真编译探针结果，见下方「类类型 trait
  # 精确性能力探针」段）：1=现代精确档；0=旧编译器近似档。测试源码只通过
  # tests/support/cxx14_trait_exact.hpp 的宏消费该常量，不写 #if 平台分支。
  cxx14_target_compile_options(${target}
    "-DCXX14_TEST_TT_TRAIT_EXACT=${CXX14_TEST_TT_TRAIT_EXACT}")
  # MSVC /W4 /WX：C++98 动态异常规范（`operator new(...) throw(std::bad_alloc)`）
  # 在 /std:c++14 下被忽略 → C4290，/WX 升级为 C2220。该规格是 C++98 标准语义，
  # 3 个测试辅助 TU（*_test_allocation.cpp）必须保留（GCC/Clang 严格档零告警），
  # MSVC 不实现该 C++98 特性；按「编译器配置层 B 类平台边界」仅在测试目标上
  # 定点关闭 C4290，测试源码保持单一口径、不加平台分支（记录见 tests/README.md）。
  if(MSVC)
    cxx14_target_compile_options(${target} /wd4290)
  endif()
  # GCC 4.4/4.5 在 -O2 下把 std::list 节点指针强转与本库算法内联后误判为
  # strict-aliasing 违规（1.1.4 新增 unit/algorithm/const_cv_test.cpp 的
  # HostStdConstIteratorInterop 用例，GCC 4.4.7 实测编译失败；GCC 4.9+/
  # Clang/MSVC 不复现）。仅旧 GNU 的测试目标关闭该优化，不改库源码与其它告警，
  # 与 MSVC /wd4290、Clang -Wno-c++11-long-long 同级的编译器配置层 B 类边界。
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND
     CMAKE_CXX_COMPILER_VERSION VERSION_LESS 4.6)
    cxx14_target_compile_options(${target} -fno-strict-aliasing)
  endif()
  # Clang（含 win11 `--target=x86_64-w64-windows-gnu` 的 LLP64 目标）：
  # C99 定宽 64 位宏（SIZE_MAX / UINTPTR_MAX / INTPTR_* / PTRDIFF_* 等）在
  # C++98 严格档下必然展开出 `long long` 记号（LLP64 上 int64_t/uintptr_t/
  # size_t 就是 long long），clang 以 -Wc++11-long-long 报「C++11 扩展」，
  # -Werror 升级为错误；Linux LP64 / macOS（arm64、LP64）上是 long，故仅
  # LLP64 触发。这里只对「刻意验证 C99 64 位宏值/类型语义」的 cxx14 测试
  # 目标定点关闭该告警（测试目标级、窄范围；与 MSVC /wd4290 同级的编译器
  # 配置层 B 类先例），不引入库代码平台分支，也不放宽其它告警
  # （记录见 tests/README.md「LLP64 严格档的测试侧边界」）。
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND
     rel MATCHES "^(unit/cxx14/cstdint|unit/cxx14/umbrella_export|regression/cxx14/hunt_ex_b13)")
    cxx14_target_compile_options(${target} -Wno-c++11-long-long)
  endif()
  # Clang 16+（含 AppleClang 17、Clang 18/21/23）对「用户提供拷贝赋值 + 隐式
  # 拷贝构造」报 -Wdeprecated-copy-with-user-provided-copy。库头在 C++98 档以
  # 私有 operator= 近似 C++11 =delete（bind 的 _Bind 等，1.1.3 登记的特殊成员
  # 近似），属跨编译器档位的既有 B 类形态；仅对测试目标定点关闭该告警（与
  # MSVC /wd4290、Clang -Wno-c++11-long-long 同级的编译器配置层 B 类边界），
  # 不放宽其它告警、不改库/测试源码；旧 Clang 3.4/3.8 不追加。
  # 记录见 tests/README.md「Clang 16+ -Wdeprecated-copy-with-user-provided-copy」。
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND
     NOT CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)
    cxx14_target_compile_options(${target}
      -Wno-deprecated-copy-with-user-provided-copy)
  endif()
  # 测试共享辅助头（tests/support/**）以 "support/xxx.hpp" 形式包含
  target_include_directories(${target} PRIVATE "${CXX14_TESTS_DIR}")
  target_link_libraries(${target} PRIVATE cxx14_smart_ptr cxx14_gtest_main)
  cxx14_link_threads(${target})
  cxx14_add_test_target(${target} ${target})
  set_tests_properties(${target} PROPERTIES TIMEOUT 300)

  # 标签分类：回归用例目录（tests/regression/<module>/）先于单元/集成判定；
  # 回归与单元同属公开面（cxx14_public），另加 cxx14_regression 与模块标签；
  # C++14 标准模式测试（tests/cxx14/<module>/）标签
  # cxx14_public;cxx14_std14;cxx14_module_<module>（cxx14_public 让覆盖率构建
  # 收进这些 TU，使 type_traits 标准版本分支的实现进入覆盖率统计）。
  string(REGEX MATCH "^regression/([^/]+)/" _regression_match "${rel}")
  if(_regression_match)
    set(_regression_module "${CMAKE_MATCH_1}")
  else()
    set(_regression_module "")
  endif()
  string(REGEX MATCH "^unit/([^/]+)/" _unit_match "${rel}")
  if(_unit_match)
    # 必须先把捕获组落到独立变量：随后的 std14 正则 MATCH 会覆盖 CMAKE_MATCH_1，
    # 导致 unit 目标的模块标签变成空 `cxx14_module_`（cxx14_module_* 过滤失效）。
    set(_unit_module "${CMAKE_MATCH_1}")
  else()
    set(_unit_module "")
  endif()
  string(REGEX MATCH "^cxx14/([^/]+)/" _std14_match "${rel}")
  if(_std14_match)
    set(_std14_module "${CMAKE_MATCH_1}")
  else()
    set(_std14_module "")
  endif()
  if(_regression_match)
    cxx14_set_test_labels(${target}
      "cxx14_public;cxx14_regression;cxx14_module_${_regression_module}")
  elseif(_unit_match)
    cxx14_set_test_labels(${target} "cxx14_public;cxx14_module_${_unit_module}")
    set(CXX14_UNIT_COUNT "${CXX14_UNIT_COUNT}" PARENT_SCOPE)
  elseif(_std14_match)
    cxx14_set_test_labels(${target}
      "cxx14_public;cxx14_std14;cxx14_module_${_std14_module}")
  else()
    cxx14_set_test_labels(${target} "cxx14_integration")
  endif()

  # 时序敏感清单命中则追加 cxx14_timing（保留上面既有标签）：这些用例依赖真实
  # 线程调度/睡眠/CPU 时钟，默认并行 ctest -j3 下应单独串行验证，见 tests/README.md
  # 「时序敏感用例与验证口径」与下方清单注释。
  list(FIND CXX14_TIMING_SENSITIVE_TESTS "${rel}" _cxx14_timing_idx)
  if(NOT _cxx14_timing_idx EQUAL -1)
    cxx14_append_test_label(${target} cxx14_timing)
  endif()
endfunction()

# ---------------------------------------------------------------------------
# 类类型 trait 精确性能力探针（configure 期真编译，CMake 2.8.12 兼容）
#
# 背景：C++98 档在缺少 __is_constructible/__is_assignable 等内建、且访问控制
# 违规不走 SFINAE 的旧编译器（GCC 4.4–4.9、Clang 3.x）上，类类型的构造/赋值/
# 默认构造/布局等 trait 只能走近似路径（契约 B 类边界，见
# tests/README.md「类类型 trait 能力探针与旧编译器精确性边界」）。
#
# 用当前编译器真实编译一组「已知真值」的类类型 trait 断言（字段可见性、
# 默认构造、显式/多参构造、标准布局、私有复制/赋值/转换）；全部成立才注入
# CXX14_TEST_TT_TRAIT_EXACT=1，否则为 0（只影响测试侧断言口径，不改库语义）。
#   * 1：现代精确档，CXX14_EXPECT_TRAIT_TRUE/FALSE 与普通 EXPECT 等价；
#   * 0：旧近似档，类类型精确值断言按 B 类边界跳过（不硬编码近似值），近似
#        行为由 tests/regression/ 的 C++98 回归用例锁定。
# 不写编译器名/版本号分支；探测失败不阻止构建/ctest。
# ---------------------------------------------------------------------------
set(_cxx14_trait_exact_saved_includes "${CMAKE_REQUIRED_INCLUDES}")
set(_cxx14_trait_exact_saved_flags "${CMAKE_REQUIRED_FLAGS}")
set(_cxx14_trait_exact_saved_quiet "${CMAKE_REQUIRED_QUIET}")
include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_INCLUDES "${CXX14_INCLUDE_DIR}")
set(CMAKE_REQUIRED_QUIET TRUE)
if(NOT MSVC)
  # 与单元测试主体同一语言口径：C++98（GCC4.4 不接受 -std=c++11）。
  set(CMAKE_REQUIRED_FLAGS "-std=c++98")
endif()
check_cxx_source_compiles("
#include <cxx14/type_traits/type_traits.hpp>
struct priv_copy { private: priv_copy(const priv_copy&); };
struct priv_assign { private: priv_assign& operator=(const priv_assign&); };
struct conv_priv { private: conv_priv(int); };
struct explicit_int { explicit explicit_int(int); };
struct two_arg { two_arg(int, int); };
struct non_pod { non_pod() {} };
struct std_layout { std_layout() {} int x; };
typedef char exact_1[!cxx14::is_copy_constructible<priv_copy>::value ? 1 : -1];
typedef char exact_2[!cxx14::is_constructible<priv_copy, const priv_copy&>::value ? 1 : -1];
typedef char exact_3[!cxx14::is_copy_assignable<priv_assign>::value ? 1 : -1];
typedef char exact_4[!cxx14::is_convertible<int, conv_priv>::value ? 1 : -1];
typedef char exact_5[cxx14::is_constructible<explicit_int, int>::value ? 1 : -1];
typedef char exact_6[cxx14::is_constructible<two_arg, int, int>::value ? 1 : -1];
typedef char exact_7[cxx14::is_default_constructible<non_pod>::value ? 1 : -1];
typedef char exact_8[cxx14::is_standard_layout<std_layout>::value ? 1 : -1];
int main() { return 0; }
" CXX14_TEST_TT_TRAIT_EXACT_CAP)
set(CMAKE_REQUIRED_INCLUDES "${_cxx14_trait_exact_saved_includes}")
set(CMAKE_REQUIRED_FLAGS "${_cxx14_trait_exact_saved_flags}")
set(CMAKE_REQUIRED_QUIET "${_cxx14_trait_exact_saved_quiet}")
if(CXX14_TEST_TT_TRAIT_EXACT_CAP)
  set(CXX14_TEST_TT_TRAIT_EXACT 1)
else()
  set(CXX14_TEST_TT_TRAIT_EXACT 0)
endif()
message(STATUS "CXX14_TEST_TT_TRAIT_EXACT=${CXX14_TEST_TT_TRAIT_EXACT}（类类型 trait 精确性档位）")

# ---------------------------------------------------------------------------
# 单元测试（17 个公开模块）与集成测试：GLOB 自动注册
# ---------------------------------------------------------------------------
file(GLOB_RECURSE CXX14_UNIT_SOURCES
     "${CXX14_TESTS_DIR}/unit/*/*_test.cpp")
list(SORT CXX14_UNIT_SOURCES)
foreach(src ${CXX14_UNIT_SOURCES})
  cxx14_add_test_exe("${src}")
endforeach()

file(GLOB_RECURSE CXX14_INTEGRATION_SOURCES
     "${CXX14_TESTS_DIR}/integration/*_test.cpp")
list(SORT CXX14_INTEGRATION_SOURCES)
foreach(src ${CXX14_INTEGRATION_SOURCES})
  cxx14_add_test_exe("${src}")
endforeach()

# 回归测试（tests/regression/<module>/hunt_r*_<bugid>_test.cpp）：防已修复缺陷回退。
# 与单元/集成同一注册函数、同一 C++98/gtest 纪律；标签
# cxx14_public;cxx14_regression;cxx14_module_<module>（默认构建计入公开面。
# 新增用例不需要改本文件，重新 cmake 即可）。
file(GLOB_RECURSE CXX14_REGRESSION_SOURCES
     "${CXX14_TESTS_DIR}/regression/*/*_test.cpp")
list(SORT CXX14_REGRESSION_SOURCES)
foreach(src ${CXX14_REGRESSION_SOURCES})
  cxx14_add_test_exe("${src}")
endforeach()

# ---------------------------------------------------------------------------
# C++14 标准模式测试（tests/cxx14/<module>/*_test.cpp）：当前仅 type_traits。
#
# 为什么单独一类：库主体是纯 C++98 实现（unit/integration/regression/negative
# 都在 C++98 单一口径验证）；type_traits 模块额外实现标准版本分支（platform 层
# `#if __cplusplus >= 201103L`，旧 MSVC 配合 `_MSVC_LANG`），只有在 C++14 标准
# 模式下才具备与 std 精确一致的能力，需要在 -std=c++14 下单独验证。
#
# 开关 CXX14_ENABLE_CXX14_TESTS（cache STRING，默认 AUTO）：
#   AUTO = configure 时自动探测；支持 C++14 标准模式才注册；
#   ON   = 强制注册（探测失败直接 FATAL_ERROR，不生成必红构建）；
#   OFF  = 不注册（老编译器矩阵/模拟旧环境；构建与 ctest 保持基线数量）。
# 不支持的旧编译器（CentOS6 g++ 4.4 / clang 3.4 等）在 AUTO 下自动不注册，
# 默认构建与 ctest 全绿。注册结果写入内部 cache 变量 CXX14_STD14_TESTS_ENABLED，
# 供 fake_green_guard 做条件对账（见 tests/cxx14/README.md）。
# ---------------------------------------------------------------------------
set(CXX14_ENABLE_CXX14_TESTS "AUTO" CACHE STRING
    "C++14 标准模式测试（tests/cxx14/）：AUTO=自动探测；ON=强制注册；OFF=不注册")
string(TOUPPER "${CXX14_ENABLE_CXX14_TESTS}" _cxx14_std14_mode)
if(NOT _cxx14_std14_mode MATCHES "^(AUTO|ON|OFF)$")
  message(FATAL_ERROR
    "CXX14_ENABLE_CXX14_TESTS 只接受 AUTO/ON/OFF：${CXX14_ENABLE_CXX14_TESTS}")
endif()

set(CXX14_STD14_PROBE_OK FALSE)
if(NOT _cxx14_std14_mode STREQUAL "OFF")
  # 真编译探测（CMake 2.8.12 兼容：CheckCXXSourceCompiles 基于 try_compile）：
  #   * GCC/Clang：-std=c++14，且要求 __cplusplus >= 201402L（g++ 4.9 的
  #     __cplusplus 仍是 201300L，不以 C++14 标准模式论）；
  #   * MSVC：无 -std 旗标（/std:c++14 由顶层统一给），按同一 C++14 语法探测；
  #     旧 MSVC 的 __cplusplus 恒 199711L，不能作为标准档依据。
  # 探测只回答能力问题：探测失败不影响构建/ctest，只决定是否注册本目录。
  include(CheckCXXSourceCompiles)
  set(_cxx14_std14_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
  set(_cxx14_std14_saved_quiet "${CMAKE_REQUIRED_QUIET}")
  if(NOT MSVC)
    set(CMAKE_REQUIRED_FLAGS "-std=c++14")
  endif()
  set(CMAKE_REQUIRED_QUIET TRUE)
  if(MSVC)
    set(_cxx14_std14_probe "
template <typename T>
constexpr T std14_probe_value = T(3);
int main()
{
    auto identity = [](auto value) { return value; };
    return identity(std14_probe_value<int>) - 3;
}
")
  else()
    set(_cxx14_std14_probe "
#if __cplusplus < 201402L
#error \"C++14 standard mode required\"
#endif
template <typename T>
constexpr T std14_probe_value = T(3);
int main()
{
    auto identity = [](auto value) { return value; };
    return identity(std14_probe_value<int>) - 3;
}
")
  endif()
  check_cxx_source_compiles("${_cxx14_std14_probe}"
                            CXX14_STD14_PROBE_RESULT)
  if(CXX14_STD14_PROBE_RESULT)
    set(CXX14_STD14_PROBE_OK TRUE)
  endif()
  set(CMAKE_REQUIRED_FLAGS "${_cxx14_std14_saved_required_flags}")
  set(CMAKE_REQUIRED_QUIET "${_cxx14_std14_saved_quiet}")
  unset(_cxx14_std14_probe)
endif()

set(CXX14_STD14_ENABLED FALSE)
if(_cxx14_std14_mode STREQUAL "ON")
  if(NOT CXX14_STD14_PROBE_OK)
    message(FATAL_ERROR
      "CXX14_ENABLE_CXX14_TESTS=ON，但当前编译器不支持 C++14 标准模式"
      "（-std=c++14 真编译探测失败；旧编译器请用 AUTO 或 OFF）")
  endif()
  set(CXX14_STD14_ENABLED TRUE)
elseif(_cxx14_std14_mode STREQUAL "AUTO")
  if(CXX14_STD14_PROBE_OK)
    set(CXX14_STD14_ENABLED TRUE)
  endif()
endif()
if(CXX14_STD14_ENABLED)
  # 精确性能力探针（configure 期真编译，CMake 2.8.12 兼容）：直接 include
  # 公开 type_traits 聚合头，检查平台层归一化能力宏是否就位。结果注入为测试
  # 可见宏 CXX14_TEST_TT_A3_EXACT / _A4_MOVE_EXACT / _A4_NOTHROW_EXACT（0/1）：
  #   * A3 is_destructible/is_nothrow_destructible 精确路径 = __is_destructible
  #     内建（Clang/MSVC）或标准模式表达式探针（GCC 4.7+，CXX14_TT_CXX11_EXPR_PROBE）；
  #   * A4 move 构造/赋值精确路径 = __is_constructible + __is_assignable 内建；
  #   * A4 nothrow move 族精确路径 = __is_nothrow_constructible +
  #     __is_nothrow_assignable 内建。
  # 能力缺失的档位（如 GCC 5.4/11 标准模式的 nothrow 族）在测试里降级为
  # 「定义等价断言」（契约 type_traits.md §7 #14 登记的 B 类边界），不判红。
  include(CheckCXXSourceCompiles)
  set(_cxx14_std14_saved_includes "${CMAKE_REQUIRED_INCLUDES}")
  set(_cxx14_std14_saved_flags "${CMAKE_REQUIRED_FLAGS}")
  set(_cxx14_std14_saved_quiet "${CMAKE_REQUIRED_QUIET}")
  set(CMAKE_REQUIRED_INCLUDES "${CXX14_INCLUDE_DIR}")
  set(CMAKE_REQUIRED_QUIET TRUE)
  if(NOT MSVC)
    set(CMAKE_REQUIRED_FLAGS "-std=c++14")
  endif()
  check_cxx_source_compiles("
#include <cxx14/type_traits/type_traits.hpp>
#if !defined(CXX14_TT_DESTRUCTIBLE) && !CXX14_TT_CXX11_EXPR_PROBE
#error A3_exact_destructible_path_unavailable
#endif
int main() { return 0; }
" CXX14_STD14_A3_EXACT_CAP)
  check_cxx_source_compiles("
#include <cxx14/type_traits/type_traits.hpp>
#if !defined(CXX14_TT_CONSTRUCTIBLE) || !defined(CXX14_TT_ASSIGNABLE)
#error A4_exact_move_family_unavailable
#endif
int main() { return 0; }
" CXX14_STD14_A4_MOVE_EXACT_CAP)
  check_cxx_source_compiles("
#include <cxx14/type_traits/type_traits.hpp>
#if !defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE) \
    || !defined(CXX14_TT_NOTHROW_ASSIGNABLE)
#error A4_exact_nothrow_move_family_unavailable
#endif
int main() { return 0; }
" CXX14_STD14_A4_NOTHROW_EXACT_CAP)
  set(CMAKE_REQUIRED_INCLUDES "${_cxx14_std14_saved_includes}")
  set(CMAKE_REQUIRED_FLAGS "${_cxx14_std14_saved_flags}")
  set(CMAKE_REQUIRED_QUIET "${_cxx14_std14_saved_quiet}")
  set(CXX14_STD14_A3_EXACT 0)
  if(CXX14_STD14_A3_EXACT_CAP)
    set(CXX14_STD14_A3_EXACT 1)
  endif()
  set(CXX14_STD14_A4_MOVE_EXACT 0)
  if(CXX14_STD14_A4_MOVE_EXACT_CAP)
    set(CXX14_STD14_A4_MOVE_EXACT 1)
  endif()
  set(CXX14_STD14_A4_NOTHROW_EXACT 0)
  if(CXX14_STD14_A4_NOTHROW_EXACT_CAP)
    set(CXX14_STD14_A4_NOTHROW_EXACT 1)
  endif()
  message(STATUS
    "cxx14 标准模式精确性探针：A3=${CXX14_STD14_A3_EXACT} "
    "A4_move=${CXX14_STD14_A4_MOVE_EXACT} "
    "A4_nothrow=${CXX14_STD14_A4_NOTHROW_EXACT}（0 = 该档按契约边界降级）")

  file(GLOB_RECURSE CXX14_STD14_SOURCES
       "${CXX14_TESTS_DIR}/cxx14/*/*_test.cpp")
  list(SORT CXX14_STD14_SOURCES)
  foreach(src ${CXX14_STD14_SOURCES})
    cxx14_add_test_exe("${src}" STD14)
  endforeach()
  list(LENGTH CXX14_STD14_SOURCES _std14_n)
  message(STATUS
    "cxx14 标准模式测试：注册 ${_std14_n} 个 TU（源文件级 -std=c++14；"
    "默认构建 C++14 支持时自动启用）")
else()
  if(_cxx14_std14_mode STREQUAL "OFF")
    message(STATUS "cxx14 标准模式测试：CXX14_ENABLE_CXX14_TESTS=OFF，不注册 tests/cxx14/")
  else()
    message(STATUS
      "cxx14 标准模式测试：当前编译器不支持 C++14 标准模式（自动探测），"
      "不注册 tests/cxx14/（构建与 ctest 保持基线）")
  endif()
  set(CXX14_STD14_SOURCES "")
endif()
# fake_green_guard 条件对账依据：是否注册了 tests/cxx14/（INTERNAL 不入用户 cache）。
set(CXX14_STD14_TESTS_ENABLED ${CXX14_STD14_ENABLED} CACHE INTERNAL
    "tests/cxx14/ 的 C++14 标准模式测试是否已注册（fake_green_guard 对账用）")

list(LENGTH CXX14_UNIT_SOURCES _unit_n)
list(LENGTH CXX14_INTEGRATION_SOURCES _integ_n)
list(LENGTH CXX14_REGRESSION_SOURCES _regr_n)
list(LENGTH CXX14_STD14_SOURCES _std14_n)
message(STATUS "cxx14 tests：单元 ${_unit_n} 个 TU，集成 ${_integ_n} 个 TU，"
               "回归 ${_regr_n} 个 TU，C++14 标准模式 ${_std14_n} 个 TU")

# ---------------------------------------------------------------------------
# 覆盖率门禁：公开接口 line/branch 100%（例外逐条登记）
#   cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON
#   ctest --test-dir build-cov -L cxx14_public      # 产 .gcda
#   ctest --test-dir build-cov -L cxx14_coverage    # 判定
# 单模块自查：python3 tools/coverage_report.py --build-dir build-cov --module <m> --gate
# ---------------------------------------------------------------------------
if(CXX14_ENABLE_COVERAGE AND Python3_Interpreter_FOUND
   AND EXISTS "${CXX14_TOOLS_DIR}/coverage_report.py")
  cxx14_add_test_command(coverage_gate
    ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/coverage_report.py"
    --repo "${CXX14_REPO_ROOT}" --build-dir "${CMAKE_BINARY_DIR}" --gate)
  set_tests_properties(coverage_gate PROPERTIES TIMEOUT 900)
  cxx14_set_test_labels(coverage_gate "cxx14_coverage")
endif()

# ---------------------------------------------------------------------------
# python 门禁测试的 UTF-8 环境（R2b-INFRA 修复）
#
# 仓库路径含中文（如 ~/桌面/...）而 CTest 默认继承 LC_CTYPE=C 时，Python 3 的
# 文件系统编码退化为 ascii，probe_std_deps.py 写临时 TU / 编译路径会抛
# UnicodeEncodeError（centos7 实测）。为 python 门禁挑选可用 UTF-8 locale 并设置
# PYTHONIOENCODING；仅影响测试进程环境，不影响构建。CMake 2.8 兼容语法。
set(CXX14_PY_GATE_ENV "PYTHONIOENCODING=utf-8")
# 逐个候选 locale 用 python 实测 sys.getfilesystemencoding()，只有真 UTF-8 才采用
# （不能只查 `locale -a`：子串匹配会把 es_EC.utf8 中的 "C.utf8" 误判；centos7
# glibc2.17 无 C.UTF-8/C.utf8，只有 en_US.utf8 是真 UTF-8）。
if(UNIX)
  foreach(_cxx14_loc C.UTF-8 C.utf8 en_US.utf8 en_US.UTF-8)
    execute_process(
      COMMAND sh -c "LC_ALL=${_cxx14_loc} '${Python3_EXECUTABLE}' -c 'import sys;sys.stdout.write(sys.getfilesystemencoding())'"
      OUTPUT_VARIABLE _cxx14_fsenc ERROR_QUIET RESULT_VARIABLE _cxx14_fsenc_rc)
    if(_cxx14_fsenc MATCHES "^[Uu][Tt][Ff]-8$")
      list(APPEND CXX14_PY_GATE_ENV "LC_ALL=${_cxx14_loc}")
      break()
    endif()
  endforeach()
endif()

# ---------------------------------------------------------------------------
# infra 门禁组（-DCXX14_ENABLE_INFRA_TESTS=ON）：负向用例 + 脚本门禁
# ---------------------------------------------------------------------------
if(CXX14_ENABLE_INFRA_TESTS)

  # 负向用例（tests/negative/**）：必须编译失败 + NEG-EXPECT/NEG-LINE 规格。
  # 门禁只在现代机器运行（顶层 CMakeLists 强制 Python >= 3.11）；老机器只跑
  # ctest，不注册门禁、不做诊断措辞兼容垫片。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/run_negative_tests.py")
    cxx14_add_test_command(negative_tests ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/run_negative_tests.py" --repo "${CXX14_REPO_ROOT}"
      --cxx ${CMAKE_CXX_COMPILER} --jobs 3 --gate)
    set_tests_properties(negative_tests PROPERTIES TIMEOUT 900
                         ENVIRONMENT "${CXX14_PY_GATE_ENV}")
    cxx14_set_test_labels(negative_tests "cxx14_infra")
  endif()

  # 公开面布局守卫（伞头 → 模块聚合头 → 细头/detail）
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/check_layout.py")
    cxx14_add_test_command(layout_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/check_layout.py" --repo "${CXX14_REPO_ROOT}")
    cxx14_set_test_labels(layout_guard "cxx14_infra")
  endif()

  # 测试包含粒度守卫（只允许伞头/模块聚合头）
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/check_test_includes.py")
    cxx14_add_test_command(test_include_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/check_test_includes.py" --repo "${CXX14_REPO_ROOT}")
    cxx14_set_test_labels(test_include_guard "cxx14_infra")
  endif()

  # 测试纯净度守卫（本文件顶部纪律的黑盒实现）
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/test_purity.py")
    cxx14_add_test_command(test_purity_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/test_purity.py" --repo "${CXX14_REPO_ROOT}" --gate)
    cxx14_set_test_labels(test_purity_guard "cxx14_infra")
  endif()

  # 契约驱动守卫：A/B 契约行 ↔ 测试标记/用例对账
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/check_contract_refs.py")
    cxx14_add_test_command(contract_refs ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/check_contract_refs.py" --repo "${CXX14_REPO_ROOT}")
    set_tests_properties(contract_refs PROPERTIES TIMEOUT 600)
    cxx14_set_test_labels(contract_refs "cxx14_infra")
  endif()

  # 反假绿守卫：CTest 登记 ↔ 测试源对账
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/fake_green_guard.py")
    set(_cxx14_fake_green_args --repo "${CXX14_REPO_ROOT}"
      --build-dir "${CMAKE_BINARY_DIR}" --cxx ${CMAKE_CXX_COMPILER} --gate)
    if(CXX14_SANITIZER_SAFE)
      foreach(_tu ${CXX14_SANITIZER_SAFE_EXCLUDES})
        list(APPEND _cxx14_fake_green_args --exclude "${_tu}")
      endforeach()
    endif()
    cxx14_add_test_command(fake_green_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/fake_green_guard.py" ${_cxx14_fake_green_args})
    set_tests_properties(fake_green_guard PROPERTIES TIMEOUT 1800)
    cxx14_set_test_labels(fake_green_guard "cxx14_infra")
  endif()

  # 平台层边界守卫
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/platform_guard.py")
    cxx14_add_test_command(platform_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/platform_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
    cxx14_set_test_labels(platform_guard "cxx14_infra")
  endif()

  # include 层叠方向守卫
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/layer_guard.py")
    cxx14_add_test_command(layer_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/layer_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
    cxx14_set_test_labels(layer_guard "cxx14_infra")
  endif()

  # 仅依赖 C++98 标准库（静态扫描 + 链接级 + 宿主共存编译）
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/probe_std_deps.py")
    cxx14_add_test_command(std_deps_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/probe_std_deps.py" --repo "${CXX14_REPO_ROOT}"
      --cxx ${CMAKE_CXX_COMPILER} --link-check --hostile --gate)
    set_tests_properties(std_deps_guard PROPERTIES TIMEOUT 3600
                         ENVIRONMENT "${CXX14_PY_GATE_ENV}")
    cxx14_set_test_labels(std_deps_guard "cxx14_infra")
  endif()

  # install/export 包端到端（下游 find_package 真编译/运行）
  if(NOT CXX14_OLD_CMAKE AND CXX14_PY_GUARDS_OK
     AND EXISTS "${CXX14_TOOLS_DIR}/install_export_guard.py")
    cxx14_add_test_command(install_export_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/install_export_guard.py" --repo "${CXX14_REPO_ROOT}"
      --build-dir "${CMAKE_BINARY_DIR}" --cxx ${CMAKE_CXX_COMPILER} --gate)
    set_tests_properties(install_export_guard PROPERTIES TIMEOUT 900)
    cxx14_set_test_labels(install_export_guard "cxx14_infra")
  endif()

  # tools/ 自身质量审计（CPD 重复代码 + PMD-lite 静态检查）。
  # CPD 外部工具（jscpd / pmd cpd）缺失时工具显式 SKIP（退出 77）而非 FAIL：
  #   * CTest >= 3.9（CMake 3.9+）：SKIP_RETURN_CODE 77 → 记 Skipped；
  #   * 更老的 CTest 没有该属性，退化为 --cpd-missing-ok（SKIP 输出 + 退出 0）；
  # 工具存在时仍按重复块严格判 FAIL。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/tools_audit.py")
    set(_cxx14_tools_audit_args --repo "${CXX14_REPO_ROOT}" --gate)
    if(CMAKE_VERSION VERSION_LESS "3.9")
      list(APPEND _cxx14_tools_audit_args --cpd-missing-ok)
    endif()
    cxx14_add_test_command(tools_audit_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/tools_audit.py" ${_cxx14_tools_audit_args})
    set_tests_properties(tools_audit_guard PROPERTIES TIMEOUT 600)
    if(NOT CMAKE_VERSION VERSION_LESS "3.9")
      set_tests_properties(tools_audit_guard PROPERTIES SKIP_RETURN_CODE 77)
    endif()
    cxx14_set_test_labels(tools_audit_guard "cxx14_infra")
  endif()

  # tools/tests 自身质量审计：测试代码与生产工具同一 PMD/CPD 阈值、无例外。
  # CPD 工具缺失时与 tools_audit 相同按 SKIP(77)/--cpd-missing-ok 处理。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/tools_audit.py")
    set(_cxx14_tools_tests_audit_args --repo "${CXX14_REPO_ROOT}"
      --profile tests --gate)
    if(CMAKE_VERSION VERSION_LESS "3.9")
      list(APPEND _cxx14_tools_tests_audit_args --cpd-missing-ok)
    endif()
    cxx14_add_test_command(tools_tests_audit_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/tools_audit.py" ${_cxx14_tools_tests_audit_args})
    set_tests_properties(tools_tests_audit_guard PROPERTIES TIMEOUT 600)
    if(NOT CMAKE_VERSION VERSION_LESS "3.9")
      set_tests_properties(tools_tests_audit_guard PROPERTIES SKIP_RETURN_CODE 77)
    endif()
    cxx14_set_test_labels(tools_tests_audit_guard "cxx14_infra")
  endif()

  # API 清单完整性门禁（reference C++14 面 ↔ cxx14 伞头公开面）。
  # 依赖 clang++ + libclang Python 绑定；依赖缺失时工具退出 77 → CTest Skipped
  #（可选分析依赖不把矩阵变红）；依赖存在后对未登记顶层 missing 严格 FAIL，
  # 且参考面/目标面为空、清单 JSON 损坏等数据错误同样 FAIL（不再静默 SKIP）。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/api_inventory_gate.py")
    cxx14_add_test_command(api_inventory_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/api_inventory_gate.py" --repo "${CXX14_REPO_ROOT}"
      --out-dir "${CMAKE_BINARY_DIR}/api-inventory")
    set_tests_properties(api_inventory_guard PROPERTIES TIMEOUT 1800
                         ENVIRONMENT "${CXX14_PY_GATE_ENV}")
    if(NOT CMAKE_VERSION VERSION_LESS "3.9")
      set_tests_properties(api_inventory_guard PROPERTIES SKIP_RETURN_CODE 77)
    endif()
    cxx14_set_test_labels(api_inventory_guard "cxx14_infra")
  endif()

endif() # CXX14_ENABLE_INFRA_TESTS

# 调用层守卫 api_guard（可选，显式 -DCXX14_ENABLE_API_GUARD=ON 才注册）。
# 与 api_inventory_guard 不同：clang-query 是显式开启后的硬依赖，缺失时脚本
# 退出 2（FAIL）而不是 SKIP；因此不设置 SKIP_RETURN_CODE，避免“开了门禁但
# 实际没跑”仍显示绿色。
if(CXX14_ENABLE_API_GUARD)
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/api_guard.py")
    cxx14_add_test_command(api_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/api_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
    set_tests_properties(api_guard PROPERTIES TIMEOUT 1200
                         ENVIRONMENT "${CXX14_PY_GATE_ENV}")
    cxx14_set_test_labels(api_guard "cxx14_infra")
  else()
    message(STATUS "cxx14 api_guard：开启但未注册（需要 Python >= 3.11 且 "
                   "tools/api_guard.py 存在）")
  endif()
endif()
