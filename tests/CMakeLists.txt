# tests/CMakeLists.txt —— 唯一测试描述文件（单元 / 集成 / 回归 / 负向 + 门禁）
#
# 目录约定（GLOB 自动注册，新增测试不需要改本文件）：
#   tests/unit/<module>/<topic>_test.cpp   单元测试（gtest，-std=c++98）
#   tests/integration/<topic>_test.cpp     集成测试（gtest，-std=c++98）
#   tests/regression/<module>/hunt_r*_<bugid>_test.cpp
#                                          回归测试（gtest，-std=c++98；防已修复缺陷回退）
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
# 注册一个 gtest 测试 TU。
#   目标名 = cxx14_test_ + <相对 tests/ 的路径，'/' -> '_'，去掉 .cpp
#   例：unit/container/vector_test.cpp -> cxx14_test_unit_container_vector_test
# ---------------------------------------------------------------------------
function(cxx14_add_test_exe src)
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
  cxx14_set_cxx_standard(${target} 98)
  # MSVC /W4 /WX：C++98 动态异常规范（`operator new(...) throw(std::bad_alloc)`）
  # 在 /std:c++14 下被忽略 → C4290，/WX 升级为 C2220。该规格是 C++98 标准语义，
  # 3 个测试辅助 TU（*_test_allocation.cpp）必须保留（GCC/Clang 严格档零告警），
  # MSVC 不实现该 C++98 特性；按「编译器配置层 B 类平台边界」仅在测试目标上
  # 定点关闭 C4290，测试源码保持单一口径、不加平台分支（记录见 tests/README.md）。
  if(MSVC)
    cxx14_target_compile_options(${target} /wd4290)
  endif()
  # 测试共享辅助头（tests/support/**）以 "support/xxx.hpp" 形式包含
  target_include_directories(${target} PRIVATE "${CXX14_TESTS_DIR}")
  target_link_libraries(${target} PRIVATE cxx14_smart_ptr cxx14_gtest_main)
  cxx14_link_threads(${target})
  cxx14_add_test_target(${target} ${target})
  set_tests_properties(${target} PROPERTIES TIMEOUT 300)

  # 标签分类：回归用例目录（tests/regression/<module>/）先于单元/集成判定；
  # 回归与单元同属公开面（cxx14_public），另加 cxx14_regression 与模块标签。
  string(REGEX MATCH "^regression/([^/]+)/" _regression_match "${rel}")
  if(_regression_match)
    set(_regression_module "${CMAKE_MATCH_1}")
  else()
    set(_regression_module "")
  endif()
  string(REGEX MATCH "^unit/([^/]+)/" _unit_match "${rel}")
  if(_regression_match)
    cxx14_set_test_labels(${target}
      "cxx14_public;cxx14_regression;cxx14_module_${_regression_module}")
  elseif(_unit_match)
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

list(LENGTH CXX14_UNIT_SOURCES _unit_n)
list(LENGTH CXX14_INTEGRATION_SOURCES _integ_n)
list(LENGTH CXX14_REGRESSION_SOURCES _regr_n)
message(STATUS "cxx14 tests：单元 ${_unit_n} 个 TU，集成 ${_integ_n} 个 TU，"
               "回归 ${_regr_n} 个 TU")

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
      --cxx ${CMAKE_CXX_COMPILER} --jobs 3 --gate)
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

endif() # CXX14_ENABLE_INFRA_TESTS
