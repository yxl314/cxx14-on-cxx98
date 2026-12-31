if(CMAKE_VERSION VERSION_LESS "3.12")
  cmake_minimum_required(VERSION 2.8.12)
else()
  cmake_minimum_required(VERSION 3.5...3.10)
endif()
project(cxx14_on_cxx98 C CXX)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cxx14_cmake_compat.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cxx14_module.cmake")
include(GNUInstallDirs)

function(cxx14_set_test_labels name labels)
  if(CMAKE_VERSION VERSION_LESS "2.8.12")
    return()
  endif()
  set_tests_properties(${name} PROPERTIES LABELS "${labels}")
endfunction()

function(cxx14_probe_safe_flags outvar)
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

set(CXX14_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
set(CXX14_INCLUDE_DIR "${CXX14_REPO_ROOT}/include")
set(CXX14_SRC_DIR "${CXX14_REPO_ROOT}/src")
set(CXX14_TESTS_DIR "${CXX14_REPO_ROOT}/tests")
set(CXX14_GATES_DIR "${CXX14_REPO_ROOT}/gates")
set(CXX14_THIRD_PARTY_DIR "${CXX14_REPO_ROOT}/third_party")

set(CXX14_PUBLIC_MODULES
    algorithm atomic bitset chrono concurrency container error functional
    iterator memory move smart_ptr tuple typeindex type_traits utility variadic)
set(CXX14_UMBRELLA_MODULE cxx14)

file(STRINGS "${CXX14_INCLUDE_DIR}/cxx14/version.hpp"
     _CXX14_VERSION_LINES
     REGEX "^#define CXX14_VERSION_(MAJOR|MINOR|PATCH|STRING) ")
set(CXX14_VERSION_MAJOR "")
set(CXX14_VERSION_MINOR "")
set(CXX14_VERSION_PATCH "")
foreach(_cxx14_line ${_CXX14_VERSION_LINES})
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
if("${CXX14_VERSION_MAJOR}" STREQUAL ""
   OR "${CXX14_VERSION_MINOR}" STREQUAL ""
   OR "${CXX14_VERSION_PATCH}" STREQUAL "")
  message(FATAL_ERROR
    "无法从 include/cxx14/version.hpp 抽取 CXX14_VERSION_MAJOR/MINOR/PATCH")
endif()
set(CXX14_VERSION
    "${CXX14_VERSION_MAJOR}.${CXX14_VERSION_MINOR}.${CXX14_VERSION_PATCH}")
message(STATUS "cxx14 版本（源码事实源 include/cxx14/version.hpp）：${CXX14_VERSION}")

option(CXX14_ENABLE_INSTALL
       "生成 install/export 规则（下游 find_package(cxx14)）" ON)

option(CXX14_ENABLE_API_GUARD
       "Enable api_guard CTest case (requires clang-query; missing tool fails)" OFF)

option(CXX14_ENABLE_INFRA_TESTS
       "Register non-public/infra CTest gates (composite/cross/negative/gcc/guards)" OFF)

option(CXX14_ENABLE_CONFORMANCE
       "Register std/cxx14 conformance CTest (requires a C++14 std oracle)" ON)

option(CXX14_ENABLE_COVERAGE
       "Build tests with --coverage and register the coverage gate" OFF)

if(NOT CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  if(NOT DEFINED BUILD_TESTING AND NOT DEFINED CXX14_BUILD_TESTS)
    set(BUILD_TESTING OFF CACHE BOOL "Build the testing tree." FORCE)
  endif()
endif()
include(CTest)
if(NOT "${CXX14_BUILD_TESTS}" STREQUAL "")
  set(BUILD_TESTING "${CXX14_BUILD_TESTS}")
  message(STATUS
    "CXX14_BUILD_TESTS 兼容选项：显式设置 ${CXX14_BUILD_TESTS}，覆盖 BUILD_TESTING")
endif()
set(CXX14_BUILD_TESTS "${BUILD_TESTING}")

if(MSVC)
  # 2.0.0 v25（w11 一手：D9025 正在重写"/W3"(用"/W4") @libs.cpp，cl×4
  # 全档复现）：CMake MSVC 的 CMAKE_CXX_FLAGS 缺省 INIT 含 /W3，与库目标
  # cxx14 的 target 级 /W4（src/CMakeLists.txt）同命令行相撞。老账本
  # 全串注入形态下面本来就统一 /W4（v11 warn=0 成果的隐含前提）；runtests
  # 旗标单一来源（覆盖式 FLAGS_RELEASE，不动 INIT）把该缺省残留显形化。
  # 归一=缺省串 /W3→/W4（与库自身告警等级一致，只严不松、单级无碰撞）。
  string(REPLACE "/W3" "/W4" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
  if(NOT MSVC_VERSION LESS 1900)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /utf-8 /EHsc /std:c++14")
  else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /EHsc")
  endif()
endif()

if(CXX14_ENABLE_COVERAGE)
  if(MSVC OR CXX14_OLD_CMAKE)
    message(WARNING "CXX14_ENABLE_COVERAGE 仅支持非 MSVC 的现代 CMake 环境，已忽略")
    set(CXX14_ENABLE_COVERAGE OFF)
  else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -g --coverage")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g --coverage")
    set(CMAKE_CXX_FLAGS_RELEASE "-O0 -DNDEBUG --coverage")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O0 -g -DNDEBUG --coverage")
    set(CMAKE_CXX_FLAGS_MINSIZEREL "-O0 -DNDEBUG --coverage")
  endif()
endif()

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

set(CXX14_ATOMIC_LIBRARY "")
if(NOT MSVC
   AND NOT (CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
            AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 4.7))
  include(CheckCXXSourceCompiles)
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

set(CXX14_STD_ATOMIC_LIBRARY "")
if(NOT MSVC)
  include(CheckCXXSourceCompiles)
  set(_cxx14_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
  set(CMAKE_REQUIRED_QUIET TRUE)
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
  unset(CXX14_HAS_CXX14_MODE CACHE)
endif()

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
if(NOT DEFINED CXX14_PRAGMA_SELF_ASSIGN_SUPPORTED)
  set(CXX14_PRAGMA_SELF_ASSIGN_SUPPORTED 1)
endif()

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
