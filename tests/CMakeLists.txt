# tests/CMakeLists.txt —— 唯一测试描述文件（单元 / 集成 / 负向 + 门禁）
#
# 目录约定（GLOB 自动注册，新增测试不需要改本文件）：
#   tests/unit/<module>/<topic>_test.cpp   单元测试（gtest，-std=c++98）
#   tests/integration/<topic>_test.cpp     集成测试（gtest，-std=c++98）
#   tests/negative/<module>/*.cpp          「必须编译失败」负向用例（独立目录，脚本驱动）
#
# 测试代码纪律（机器校验 tools/test_purity.py）：
#   * 只用公开接口（伞头/模块聚合头），禁止 detail/ 与细头；
#   * 无平台/编译器/语言标准分支（无 #if 探测、无系统 API、无 #pragma 编译器抑制）；
#   * 纯 C++98；gtest_main 提供入口；无运行时跳过；无恒真断言。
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
# 注册一个 gtest 测试 TU。
#   目标名 = cxx14_test_ + <相对 tests/ 的路径，'/' -> '_'，去掉 .cpp
#   例：unit/container/vector_test.cpp -> cxx14_test_unit_container_vector_test
# ---------------------------------------------------------------------------
function(cxx14_add_test_exe src)
  file(RELATIVE_PATH rel "${CXX14_TESTS_DIR}" "${src}")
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
  cxx14_set_cxx_standard(${target} 98)
  # 测试共享辅助头（tests/support/**）以 "support/xxx.hpp" 形式包含
  target_include_directories(${target} PRIVATE "${CXX14_TESTS_DIR}")
  target_link_libraries(${target} PRIVATE cxx14_smart_ptr cxx14_gtest_main)
  cxx14_link_threads(${target})
  cxx14_add_test_target(${target} ${target})
  set_tests_properties(${target} PROPERTIES TIMEOUT 300)

  string(REGEX MATCH "^unit/([^/]+)/" _unit_match "${rel}")
  if(_unit_match)
    cxx14_set_test_labels(${target} "cxx14_public;cxx14_module_${CMAKE_MATCH_1}")
    set(CXX14_UNIT_COUNT "${CXX14_UNIT_COUNT}" PARENT_SCOPE)
  else()
    cxx14_set_test_labels(${target} "cxx14_integration")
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

list(LENGTH CXX14_UNIT_SOURCES _unit_n)
list(LENGTH CXX14_INTEGRATION_SOURCES _integ_n)
message(STATUS "cxx14 tests：单元 ${_unit_n} 个 TU，集成 ${_integ_n} 个 TU")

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
# infra 门禁组（-DCXX14_ENABLE_INFRA_TESTS=ON）：负向用例 + 脚本门禁
# ---------------------------------------------------------------------------
if(CXX14_ENABLE_INFRA_TESTS)

  # 负向用例（tests/negative/**）：必须编译失败 + NEG-EXPECT/NEG-LINE 规格
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/run_negative_tests.py")
    cxx14_add_test_command(negative_tests ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/run_negative_tests.py" --repo "${CXX14_REPO_ROOT}"
      --cxx ${CMAKE_CXX_COMPILER} --jobs 4 --gate)
    set_tests_properties(negative_tests PROPERTIES TIMEOUT 900)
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
    set_tests_properties(std_deps_guard PROPERTIES TIMEOUT 3600)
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

  # tools/ 自身质量审计（CPD 重复代码 + PMD-lite 静态检查）
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/tools_audit.py")
    cxx14_add_test_command(tools_audit_guard ${Python3_EXECUTABLE}
      "${CXX14_TOOLS_DIR}/tools_audit.py" --repo "${CXX14_REPO_ROOT}" --gate)
    set_tests_properties(tools_audit_guard PROPERTIES TIMEOUT 600)
    cxx14_set_test_labels(tools_audit_guard "cxx14_infra")
  endif()

endif() # CXX14_ENABLE_INFRA_TESTS
