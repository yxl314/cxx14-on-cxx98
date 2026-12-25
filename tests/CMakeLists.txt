enable_testing()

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

if(CXX14_ATOMIC_LIBRARY)
  link_libraries(${CXX14_ATOMIC_LIBRARY})
endif()

set(CXX14_TIMING_SENSITIVE_TESTS
    "unit/concurrency/thread_test.cpp"
    "integration/chrono_thread_test.cpp"
    "regression/concurrency/hunt_r2_d_01_test.cpp"
    "regression/concurrency/hunt_r2_d_02_test.cpp")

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

function(cxx14_add_test_exe src)
  set(_cxx14_std14 FALSE)
  if("${ARGN}" STREQUAL "STD14")
    set(_cxx14_std14 TRUE)
  endif()
  file(RELATIVE_PATH rel "${CXX14_TESTS_DIR}" "${src}")
  string(REGEX REPLACE "/+" "/" rel "${rel}")
  string(REGEX REPLACE "/" "_" name "${rel}")
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  set(target "cxx14_test_${name}")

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
    cxx14_force_source_cxx14("${src}" ${_extra})
  else()
    cxx14_set_cxx_standard(${target} 98)
  endif()
  target_include_directories(${target} PRIVATE "${CXX14_TESTS_DIR}")
  target_link_libraries(${target} PRIVATE cxx14_smart_ptr cxx14_gtest_main)
  cxx14_link_threads(${target})
  cxx14_add_test_target(${target} ${target})
  set_tests_properties(${target} PROPERTIES TIMEOUT 300)

  string(REGEX MATCH "^regression/([^/]+)/" _regression_match "${rel}")
  if(_regression_match)
    set(_regression_module "${CMAKE_MATCH_1}")
  else()
    set(_regression_module "")
  endif()
  string(REGEX MATCH "^unit/([^/]+)/" _unit_match "${rel}")
  if(_unit_match)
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

  list(FIND CXX14_TIMING_SENSITIVE_TESTS "${rel}" _cxx14_timing_idx)
  if(NOT _cxx14_timing_idx EQUAL -1)
    cxx14_append_test_label(${target} cxx14_timing)
  endif()
endfunction()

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

file(GLOB_RECURSE CXX14_REGRESSION_SOURCES
     "${CXX14_TESTS_DIR}/regression/*/*_test.cpp")
list(SORT CXX14_REGRESSION_SOURCES)
foreach(src ${CXX14_REGRESSION_SOURCES})
  cxx14_add_test_exe("${src}")
endforeach()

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
set(CXX14_STD14_TESTS_ENABLED ${CXX14_STD14_ENABLED} CACHE INTERNAL
    "tests/cxx14/ 的 C++14 标准模式测试是否已注册（fake_green_guard 对账用）")

if(CXX14_ENABLE_CONFORMANCE AND CXX14_STD14_ENABLED)
  add_subdirectory(conformance)
endif()

list(LENGTH CXX14_UNIT_SOURCES _unit_n)
list(LENGTH CXX14_INTEGRATION_SOURCES _integ_n)
list(LENGTH CXX14_REGRESSION_SOURCES _regr_n)
list(LENGTH CXX14_STD14_SOURCES _std14_n)
message(STATUS "cxx14 tests：单元 ${_unit_n} 个 TU，集成 ${_integ_n} 个 TU，"
               "回归 ${_regr_n} 个 TU，C++14 标准模式 ${_std14_n} 个 TU")

if(CXX14_ENABLE_COVERAGE AND Python3_Interpreter_FOUND
   AND EXISTS "${CXX14_GATES_DIR}/coverage/coverage_report.py")
  cxx14_add_test_command(coverage_gate
    ${Python3_EXECUTABLE} "${CXX14_GATES_DIR}/coverage/coverage_report.py"
    --repo "${CXX14_REPO_ROOT}" --build-dir "${CMAKE_BINARY_DIR}" --gate)
  set_tests_properties(coverage_gate PROPERTIES TIMEOUT 900)
  cxx14_set_test_labels(coverage_gate "cxx14_coverage")
endif()

cxx14_python_gate_env(CXX14_PY_GATE_ENV)

if(CXX14_ENABLE_INFRA_TESTS)

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/test_cross_platform/run_negative_tests.py")
    cxx14_add_test_command(negative_tests ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/test_cross_platform/run_negative_tests.py" --repo "${CXX14_REPO_ROOT}"
      --cxx ${CMAKE_CXX_COMPILER} --jobs 3 --gate)
    set_tests_properties(negative_tests PROPERTIES TIMEOUT 900
                         ENVIRONMENT "${CXX14_PY_GATE_ENV}")
    cxx14_set_test_labels(negative_tests "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/header_invocation/check_layout.py")
    cxx14_add_test_command(layout_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/header_invocation/check_layout.py" --repo "${CXX14_REPO_ROOT}")
    cxx14_set_test_labels(layout_guard "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/header_invocation/check_test_includes.py")
    cxx14_add_test_command(test_include_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/header_invocation/check_test_includes.py" --repo "${CXX14_REPO_ROOT}")
    cxx14_set_test_labels(test_include_guard "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/test_cross_platform/test_purity.py")
    cxx14_add_test_command(test_purity_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/test_cross_platform/test_purity.py" --repo "${CXX14_REPO_ROOT}" --gate)
    cxx14_set_test_labels(test_purity_guard "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/test_cross_platform/check_contract_refs.py")
    cxx14_add_test_command(contract_refs ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/test_cross_platform/check_contract_refs.py" --repo "${CXX14_REPO_ROOT}")
    set_tests_properties(contract_refs PROPERTIES TIMEOUT 600)
    cxx14_set_test_labels(contract_refs "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/anti_fake_green/fake_green_guard.py")
    cxx14_add_test_command(fake_green_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/anti_fake_green/fake_green_guard.py" --repo "${CXX14_REPO_ROOT}"
      --build-dir "${CMAKE_BINARY_DIR}" --cxx ${CMAKE_CXX_COMPILER} --gate)
    set_tests_properties(fake_green_guard PROPERTIES TIMEOUT 1800)
    cxx14_set_test_labels(fake_green_guard "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/source_cross_platform/platform_guard.py")
    cxx14_add_test_command(platform_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/source_cross_platform/platform_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
    cxx14_set_test_labels(platform_guard "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/header_invocation/layer_guard.py")
    cxx14_add_test_command(layer_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/header_invocation/layer_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
    cxx14_set_test_labels(layer_guard "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/source_cross_platform/probe_std_deps.py")
    cxx14_add_test_command(std_deps_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/source_cross_platform/probe_std_deps.py" --repo "${CXX14_REPO_ROOT}"
      --cxx ${CMAKE_CXX_COMPILER} --link-check --hostile --gate)
    set_tests_properties(std_deps_guard PROPERTIES TIMEOUT 3600
                         ENVIRONMENT "${CXX14_PY_GATE_ENV}")
    cxx14_set_test_labels(std_deps_guard "cxx14_infra")
  endif()

  if(NOT CXX14_OLD_CMAKE AND CXX14_PY_GUARDS_OK
     AND EXISTS "${CXX14_GATES_DIR}/license_and_legal/install_export_guard.py")
    cxx14_add_test_command(install_export_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/license_and_legal/install_export_guard.py" --repo "${CXX14_REPO_ROOT}"
      --build-dir "${CMAKE_BINARY_DIR}" --cxx ${CMAKE_CXX_COMPILER} --gate)
    set_tests_properties(install_export_guard PROPERTIES TIMEOUT 900)
    cxx14_set_test_labels(install_export_guard "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/common/tools_audit.py")
    set(_cxx14_tools_audit_args --repo "${CXX14_REPO_ROOT}" --gate)
    if(CMAKE_VERSION VERSION_LESS "3.9")
      list(APPEND _cxx14_tools_audit_args --cpd-missing-ok)
    endif()
    cxx14_add_test_command(tools_audit_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/common/tools_audit.py" ${_cxx14_tools_audit_args})
    set_tests_properties(tools_audit_guard PROPERTIES TIMEOUT 600)
    if(NOT CMAKE_VERSION VERSION_LESS "3.9")
      set_tests_properties(tools_audit_guard PROPERTIES SKIP_RETURN_CODE 77)
    endif()
    cxx14_set_test_labels(tools_audit_guard "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/common/tools_audit.py")
    set(_cxx14_tools_tests_audit_args --repo "${CXX14_REPO_ROOT}"
      --profile tests --gate)
    if(CMAKE_VERSION VERSION_LESS "3.9")
      list(APPEND _cxx14_tools_tests_audit_args --cpd-missing-ok)
    endif()
    cxx14_add_test_command(tools_tests_audit_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/common/tools_audit.py" ${_cxx14_tools_tests_audit_args})
    set_tests_properties(tools_tests_audit_guard PROPERTIES TIMEOUT 600)
    if(NOT CMAKE_VERSION VERSION_LESS "3.9")
      set_tests_properties(tools_tests_audit_guard PROPERTIES SKIP_RETURN_CODE 77)
    endif()
    cxx14_set_test_labels(tools_tests_audit_guard "cxx14_infra")
  endif()

  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/header_invocation/api_inventory_gate.py")
    cxx14_add_test_command(api_inventory_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/header_invocation/api_inventory_gate.py" --repo "${CXX14_REPO_ROOT}"
      --out-dir "${CMAKE_BINARY_DIR}/api-inventory")
    set_tests_properties(api_inventory_guard PROPERTIES TIMEOUT 1800
                         ENVIRONMENT "${CXX14_PY_GATE_ENV}")
    if(NOT CMAKE_VERSION VERSION_LESS "3.9")
      set_tests_properties(api_inventory_guard PROPERTIES SKIP_RETURN_CODE 77)
    endif()
    cxx14_set_test_labels(api_inventory_guard "cxx14_infra")
  endif()

endif()

if(CXX14_ENABLE_API_GUARD)
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_GATES_DIR}/header_invocation/api_guard.py")
    cxx14_add_test_command(api_guard ${Python3_EXECUTABLE}
      "${CXX14_GATES_DIR}/header_invocation/api_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
    set_tests_properties(api_guard PROPERTIES TIMEOUT 1200
                         ENVIRONMENT "${CXX14_PY_GATE_ENV}")
    cxx14_set_test_labels(api_guard "cxx14_infra")
  else()
    message(STATUS "cxx14 api_guard：开启但未注册（需要 Python >= 3.11 且 "
                   "gates/header_invocation/api_guard.py 存在）")
  endif()
endif()
