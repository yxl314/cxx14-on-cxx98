# tests/CMakeLists.txt —— 唯一测试描述文件（单元 / 集成 / 回归 / 负向 + C++14 标准模式 + 门禁）
#
# 铁面测试规则（docs/铁面测试规范.md；机器校验 tools/test_purity.py）：
#   * 本文件只保留：GLOB 测试源、测试目标、标签/时序登记、语言模式注册与门禁注册；
#   * 不写编译器/平台条件、测试专用编译旗标、宏注入或能力分档；必要编译器基线
#     与 C++14 语言能力探测集中在构建层 helper（cmake/cxx14_cmake_compat.cmake）；
#   * 测试源只 include 公开聚合头/标准头/gtest/本地 helper；禁止条件编译分支
#     （include guard 除外）、平台/编译器/标准探测宏、测试侧宏与断言弱化；
#   * 非 tests/cxx14/ 的测试断言不得用 std 作 oracle（仅数据/异常类型白名单）；
#     tests/cxx14/ 是 C++14 标准模式对拍目录，允许直接 std 对拍写法。
#
# 目录约定（GLOB 自动注册，新增测试不需要改本文件）：
#   tests/unit/<module>/<topic>_test.cpp   单元测试（gtest；同名 <stem>_*.cpp 为辅助 TU）
#   tests/integration/<topic>_test.cpp     集成测试（gtest）
#   tests/regression/<module>/hunt_r*_<bugid>_test.cpp
#                                          回归测试（gtest；防已修复缺陷回退）
#   tests/cxx14/<module>/*_test.cpp        C++14 标准模式对拍（仅按语言能力门注册；
#                                          源文件级 -std=c++14 走构建层 helper）
#   tests/negative/<module>/*.cpp          「必须编译失败」负向用例（脚本驱动）
#
# 依赖变量（顶层 CMakeLists.txt 定义）：
#   CXX14_REPO_ROOT / CXX14_INCLUDE_DIR / CXX14_TESTS_DIR / CXX14_TOOLS_DIR
#   CXX14_THIRD_PARTY_DIR / CXX14_PUBLIC_MODULES / CXX14_ENABLE_INFRA_TESTS /
#   CXX14_ENABLE_COVERAGE / Python3_EXECUTABLE / CXX14_PY_GUARDS_OK
#
# 门禁脚本统一用 --repo ${CXX14_REPO_ROOT}。

enable_testing()

# ---------------------------------------------------------------------------
# GoogleTest 1.8.1（third_party/googletest，最后一个支持 C++98 的版本）
#   cxx14_gtest       gtest-all.cc
#   cxx14_gtest_main  gtest_main.cc（提供 main；测试 TU 只写 TEST()）
# 第三方头按 SYSTEM 引入；不额外加告警旗标。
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
#   * 默认并行：ctest -j3 -LE cxx14_timing（其余用例，仍覆盖全部功能面）；
#   * 时序用例：ctest -j1 -L cxx14_timing（串行 + 单线程机器时序）。
# 标签只影响调度口径，不改断言、不改全量计数。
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
# 可选第 2 参 STD14：C++14 标准模式测试（tests/cxx14/**）——源文件级 -std=c++14
# 由构建层 helper 覆盖全局标准旗标。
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
  # 的目标名（单 `_`）不一致 → 反假绿门禁误报。先规范化连续分隔符，保证新老
  # CMake 推导出同一目标名。
  string(REGEX REPLACE "/+" "/" rel "${rel}")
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
    # C++14 标准模式：源文件级标准旗标由构建层 helper 施加。
    cxx14_force_source_cxx14("${src}" ${_extra})
  else()
    cxx14_set_cxx_standard(${target} 98)
  endif()
  # 测试共享辅助头（tests/support/**）与本地 helper 以相对 tests/ 路径包含。
  target_include_directories(${target} PRIVATE "${CXX14_TESTS_DIR}")
  target_link_libraries(${target} PRIVATE cxx14_smart_ptr cxx14_gtest_main)
  cxx14_link_threads(${target})
  cxx14_add_test_target(${target} ${target})
  set_tests_properties(${target} PROPERTIES TIMEOUT 300)

  # 标签分类：回归用例目录（tests/regression/<module>/）先于单元/集成判定；
  # 回归与单元同属公开面（cxx14_public），另加 cxx14_regression 与模块标签；
  # C++14 标准模式测试（tests/cxx14/<module>/）标签
  # cxx14_public;cxx14_std14;cxx14_module_<module>。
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

  # 时序敏感清单命中则追加 cxx14_timing（保留上面既有标签）。
  list(FIND CXX14_TIMING_SENSITIVE_TESTS "${rel}" _cxx14_timing_idx)
  if(NOT _cxx14_timing_idx EQUAL -1)
    cxx14_append_test_label(${target} cxx14_timing)
  endif()
endfunction()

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
# C++14 标准模式测试（tests/cxx14/<module>/*_test.cpp）。
#
# 库主体是纯 C++98 实现（unit/integration/regression/negative 都在 C++98 单一
# 口径验证）；tests/cxx14/ 只做 C++14 标准模式对拍（允许 std:: 对照与直接
# noexcept()/trait 断言），同样禁止条件编译分支、平台/编译器/标准探测宏与
# 测试侧宏注入。注册只按 C++14 语法能力门（构建层 helper 真编译探测）决定。
#
# 开关 CXX14_ENABLE_CXX14_TESTS（cache STRING，默认 AUTO）：
#   AUTO = 构建层探测 C++14 语法能力，支持才注册；
#   ON   = 强制注册（探测失败直接 FATAL_ERROR，不生成必红构建）；
#   OFF  = 不注册（模拟无 C++14 模式环境；构建与 ctest 保持基线数量）。
# 注册结果写入内部 cache 变量 CXX14_STD14_TESTS_ENABLED，供 fake_green_guard
# 做条件对账（见 tests/cxx14/README.md）。
# ---------------------------------------------------------------------------
set(CXX14_ENABLE_CXX14_TESTS "AUTO" CACHE STRING
    "C++14 标准模式测试（tests/cxx14/）：AUTO=按语言能力自动注册；ON=强制注册；OFF=不注册")
string(TOUPPER "${CXX14_ENABLE_CXX14_TESTS}" _cxx14_std14_mode)
if(NOT _cxx14_std14_mode MATCHES "^(AUTO|ON|OFF)$")
  message(FATAL_ERROR
    "CXX14_ENABLE_CXX14_TESTS 只接受 AUTO/ON/OFF：${CXX14_ENABLE_CXX14_TESTS}")
endif()

set(CXX14_LANG14_SUPPORTED FALSE)
if(NOT _cxx14_std14_mode STREQUAL "OFF")
  cxx14_detect_cxx14_language(CXX14_LANG14_SUPPORTED)
endif()

set(CXX14_STD14_ENABLED FALSE)
if(_cxx14_std14_mode STREQUAL "ON")
  if(NOT CXX14_LANG14_SUPPORTED)
    message(FATAL_ERROR
      "CXX14_ENABLE_CXX14_TESTS=ON，但当前编译器不支持 C++14 标准模式"
      "（语言能力探测失败；无 C++14 模式的环境请用 AUTO 或 OFF）")
  endif()
  set(CXX14_STD14_ENABLED TRUE)
elseif(_cxx14_std14_mode STREQUAL "AUTO")
  if(CXX14_LANG14_SUPPORTED)
    set(CXX14_STD14_ENABLED TRUE)
  endif()
endif()
if(CXX14_STD14_ENABLED)
  file(GLOB_RECURSE CXX14_STD14_SOURCES
       "${CXX14_TESTS_DIR}/cxx14/*/*_test.cpp")
  list(SORT CXX14_STD14_SOURCES)
  foreach(src ${CXX14_STD14_SOURCES})
    cxx14_add_test_exe("${src}" STD14)
  endforeach()
  list(LENGTH CXX14_STD14_SOURCES _std14_n)
  message(STATUS
    "cxx14 标准模式测试：注册 ${_std14_n} 个 TU（源文件级 C++14 模式；"
    "默认构建按语言能力自动启用）")
else()
  if(_cxx14_std14_mode STREQUAL "OFF")
    message(STATUS "cxx14 标准模式测试：CXX14_ENABLE_CXX14_TESTS=OFF，不注册 tests/cxx14/")
  else()
    message(STATUS
      "cxx14 标准模式测试：当前编译器不支持 C++14 标准模式（语言能力探测），"
      "不注册 tests/cxx14/（构建与 ctest 保持基线）")
  endif()
  set(CXX14_STD14_SOURCES "")
endif()
# fake_green_guard 条件对账依据：是否注册了 tests/cxx14/（INTERNAL 不入用户 cache）。
set(CXX14_STD14_TESTS_ENABLED ${CXX14_STD14_ENABLED} CACHE INTERNAL
    "tests/cxx14/ 的 C++14 标准模式测试是否已注册（fake_green_guard 对账用）")

# std ↔ cxx14 对照测试：同一 case 源分别用 C++14 std oracle 与 C++98+cxx14 目标
# 编译/运行；只在 C++14 语言能力可用的现代环境注册（无 C++14 的 centos6 不注册，
# 由 docs/验证/1.1.12-three-machine.md 记录 SKIP 口径）。
if(CXX14_ENABLE_CONFORMANCE AND CXX14_STD14_ENABLED)
  add_subdirectory(conformance)
endif()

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

# 门禁测试子进程的 UTF-8 环境（仓库路径含中文 / CTest 默认 LC_CTYPE=C 时，
# Python 3 文件系统编码退化为 ascii 会在临时 TU 路径上抛 UnicodeEncodeError）。
# 真实 locale 探测在构建层 helper 中完成。
cxx14_python_gate_env(CXX14_PY_GATE_ENV)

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

  # 测试纯净度守卫（铁面测试规则的黑盒实现）
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/test_purity.py")
    cxx14_add_test_command(test_purity_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/test_purity.py" --repo "${CXX14_REPO_ROOT}" --gate)
    cxx14_set_test_labels(test_purity_guard "cxx14_infra")
  endif()

  # 契约驱动守卫：A/B 契约行 ↔ 测试标记/用例对账（含 tests/cxx14 标记）
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/check_contract_refs.py")
    cxx14_add_test_command(contract_refs ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/check_contract_refs.py" --repo "${CXX14_REPO_ROOT}")
    set_tests_properties(contract_refs PROPERTIES TIMEOUT 600)
    cxx14_set_test_labels(contract_refs "cxx14_infra")
  endif()

  # 反假绿守卫：CTest 登记 ↔ 测试源对账（源全归属；无测试侧注入变量）
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/fake_green_guard.py")
    cxx14_add_test_command(fake_green_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/fake_green_guard.py" --repo "${CXX14_REPO_ROOT}"
      --build-dir "${CMAKE_BINARY_DIR}" --cxx ${CMAKE_CXX_COMPILER} --gate)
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
