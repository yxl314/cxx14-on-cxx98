if(CMAKE_VERSION VERSION_LESS "3.12")
  cmake_minimum_required(VERSION 2.8.12)
else()
  cmake_minimum_required(VERSION 3.5...3.10)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND NOT CXX14_ROOT_BOOTSTRAPPED)
  set(CXX14_ROOT_BOOTSTRAPPED ON)
  set(BUILD_TESTING ON)
  enable_testing()
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/.." "${CMAKE_BINARY_DIR}/cxx14-root")
  return()
endif()

add_library(cxx14_smart_ptr STATIC "${CMAKE_CURRENT_SOURCE_DIR}/libs.cpp")
if(NOT CXX14_OLD_CMAKE)
  add_library(cxx14::smart_ptr ALIAS cxx14_smart_ptr)
  add_library(cxx14::cxx14 ALIAS cxx14_smart_ptr)
endif()
cxx14_set_cxx_standard(cxx14_smart_ptr 98)
set_target_properties(cxx14_smart_ptr PROPERTIES EXPORT_NAME cxx14)

target_include_directories(cxx14_smart_ptr PUBLIC
  $<BUILD_INTERFACE:${CXX14_INCLUDE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
if(MSVC)
  cxx14_target_compile_options(cxx14_smart_ptr /W4)
else()
  cxx14_target_compile_options(cxx14_smart_ptr -Wall -Wextra -pedantic)
endif()
if(NOT CXX14_OLD_CMAKE)
  target_compile_options(cxx14_smart_ptr INTERFACE
    "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
endif()
cxx14_link_threads(cxx14_smart_ptr)

if(CXX14_ENABLE_INSTALL AND NOT CXX14_OLD_CMAKE)
  install(TARGETS cxx14_smart_ptr EXPORT cxx14Targets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif()

if(NOT MSVC)
  include(CheckCXXSourceCompiles)
  include(CheckLibraryExists)
  unset(CXX14_ATOMIC_LOCK_FREE_LINKS CACHE)
  unset(CXX14_ATOMIC_LOCK_FREE_LINKS_WITH_LIBATOMIC CACHE)
  unset(CXX14_HAVE_LIBATOMIC CACHE)
  set(CMAKE_REQUIRED_INCLUDES "${CXX14_INCLUDE_DIR}")
  set(_cxx14_saved_probe_flags "${CMAKE_CXX_FLAGS}")
  cxx14_probe_safe_flags(_cxx14_probe_flags "${CMAKE_CXX_FLAGS}")
  set(CMAKE_CXX_FLAGS "${_cxx14_probe_flags}")
  set(CMAKE_REQUIRED_FLAGS "-std=c++98")
  set(CMAKE_REQUIRED_LIBRARIES "${CMAKE_THREAD_LIBS_INIT}")
  set(_cxx14_lock_free_probe "
#include <cxx14/atomic/atomic.hpp>
int main() {
  cxx14::atomic<int> __a(0);
  // 8 字节原子在 32 位目标上可能降级为 libatomic 调用（__atomic_compare_exchange
  // / __sync_val_compare_and_swap 等）；探针必须覆盖 CAS/fetch_add/自增，
  // 否则 is_lock_free 内联会掩盖链接依赖（clang22 -m32 实测）。
  cxx14::atomic<long long> __ll(0);
  long long __e = 0;
  __ll.compare_exchange_strong(__e, 1);
  __ll.fetch_add(1);
  ++__ll;
  return __a.is_lock_free() ? 0 : 1;
}")
  check_cxx_source_compiles("${_cxx14_lock_free_probe}"
    CXX14_ATOMIC_LOCK_FREE_LINKS)
  if(NOT CXX14_ATOMIC_LOCK_FREE_LINKS)
    set(CMAKE_REQUIRED_LIBRARIES "${CMAKE_THREAD_LIBS_INIT};atomic")
    check_cxx_source_compiles("${_cxx14_lock_free_probe}"
      CXX14_ATOMIC_LOCK_FREE_LINKS_WITH_LIBATOMIC)
  endif()
  unset(CMAKE_REQUIRED_INCLUDES)
  unset(CMAKE_REQUIRED_FLAGS)
  unset(CMAKE_REQUIRED_LIBRARIES)
  set(CMAKE_CXX_FLAGS "${_cxx14_saved_probe_flags}")
  unset(_cxx14_saved_probe_flags)
  unset(_cxx14_probe_flags)
  if(NOT CXX14_ATOMIC_LOCK_FREE_LINKS)
    check_library_exists(atomic __atomic_is_lock_free "" CXX14_HAVE_LIBATOMIC)
    if(CXX14_HAVE_LIBATOMIC OR CXX14_ATOMIC_LOCK_FREE_LINKS_WITH_LIBATOMIC)
      target_link_libraries(cxx14_smart_ptr PUBLIC atomic)
      message(STATUS "AUD-001: is_lock_free 需要 libatomic（clang≤18 库调用 / 32 位目标），已为 cxx14_smart_ptr 追加 PUBLIC 链接")
    else()
      message(WARNING "AUD-001: atomic<T>::is_lock_free() 链接不自足且未找到 libatomic（clang≤18 需要，g++/clang22 不需要）")
    endif()
  else()
    message(STATUS "AUD-001: 原子内建自足（is_lock_free 已内联，无需 libatomic）")
  endif()
  unset(_cxx14_lock_free_probe)
endif()

if(APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  find_library(CXX14_CXXABI_LIBRARY c++abi)
  if(NOT CXX14_CXXABI_LIBRARY)
    message(FATAL_ERROR "macOS/libc++ 构建需要 libc++abi（未找到 c++abi）")
  endif()
  target_link_libraries(cxx14_smart_ptr PUBLIC ${CXX14_CXXABI_LIBRARY})
endif()
