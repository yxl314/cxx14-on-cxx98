if(CMAKE_VERSION VERSION_LESS "3.12")
  cmake_minimum_required(VERSION 2.8.12)
else()
  cmake_minimum_required(VERSION 3.5...3.10)
endif()

# src/CMakeLists.txt —— 库实现模块（header-only 主体之外的唯一实现 TU：libs.cpp）
#
# 旧入口兼容：`cmake ../src`（CMake 2.8 时代写法）仍然可用——src 独立配置时
# 自举仓库根目录，等价于 `cmake ..`；用 CXX14_ROOT_BOOTSTRAPPED 防止
# 「根 → src → 根」递归。
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND NOT CXX14_ROOT_BOOTSTRAPPED)
  set(CXX14_ROOT_BOOTSTRAPPED ON)
  # 旧入口的 src 独立配置默认构建测试（与旧顶层口径一致）。置 BUILD_TESTING
  # 而不是 CXX14_BUILD_TESTS：顶层入口会把它当作「显式覆盖」而打印兼容提示。
  set(BUILD_TESTING ON)
  # 旧入口的 ctest 在 build 根目录执行：生成根 CTestTestfile.cmake（子目录
  # 由 add_subdirectory 汇总）。
  enable_testing()
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/.." "${CMAKE_BINARY_DIR}/cxx14-root")
  return()
endif()

# 库本体：header-only 主体 + 唯一实现 TU（版本标识与 placeholders::_1.._29 外部定义）。
#
# 构建只要求支持 C++98 的编译器，不使用 -nostdinc++，也不依赖第三方头文件树。
# 本目标提供统一的 include 路径/线程/原子依赖，模块接口目标与测试都从它继承；
# 使用 cxx14::placeholders 的下游需要链接本库目标（标准要求占位符外部链接）。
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
# 告警/编码口径：cl.exe 把 -Wextra/-pedantic 当无效选项直接编译失败，MSVC 单独
# 走 /W4，其他编译器保持 -Wall -Wextra -pedantic（只差告警等级，不隐藏也不放行
# 任何编译/运行失败）。
# MSVC 必须显式 /utf-8：头文件注释是 UTF-8，cl 默认按本地代码页（936）解码会把
# 多字节字符拆坏（极端情况产生行尾续行符吞掉下一行代码，表现为假语法错误）；
# /utf-8 只改源/执行字符集，不改变任何诊断放行。run_one.bat 同样显式传 /utf-8。
if(MSVC)
  cxx14_target_compile_options(cxx14_smart_ptr /W4)
else()
  cxx14_target_compile_options(cxx14_smart_ptr -Wall -Wextra -pedantic)
endif()
# 消费者口径（MSVC）：/utf-8 必须以 INTERFACE 编译选项传播给下游 TU（公开头是
# 多字节 UTF-8 注释，消费者不加 /utf-8 会按本地代码页 936 解码并可能产生
# C4819/假语法错误）；用生成器表达式限定仅 MSVC 生效，非 MSVC 构建不引入额外
# 旗标。/EHsc、/std:c++14 属调用方工程责任，不强行传播。
# CMake < 3.1 不生成 INTERFACE 导入目标（CXX14_OLD_CMAKE），跳过。
if(NOT CXX14_OLD_CMAKE)
  target_compile_options(cxx14_smart_ptr INTERFACE
    "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
endif()
cxx14_link_threads(cxx14_smart_ptr)

# install/export：install(TARGETS) 必须在**目标定义目录**执行——CMake < 3.13
# 只认识本目录定义的目标。库目标在 src/ 安装、17 个模块接口目标在各自
# include/cxx14/<module>/ 安装（见 cmake/cxx14_module.cmake），install(EXPORT)/
# 包配置与最终导出仍在顶层（cxx14Targets 由所有目录共同填充）。
# CMake 2.8.12 没有 INTERFACE 导入目标，install/export 整体跳过（构建/测试
# 口径不变，老环境用 add_subdirectory(<repo>) 集成）。
if(CXX14_ENABLE_INSTALL AND NOT CXX14_OLD_CMAKE)
  install(TARGETS cxx14_smart_ptr EXPORT cxx14Targets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif()

# clang ≤18 的 atomic<T>::is_lock_free() 需要 libatomic：
# clang ≤18 对 __atomic_is_lock_free 生成 libatomic 库调用（LLVM 19+ 才把常量
# 尺寸/对齐情形内联），g++/clang22 恰好内联掩盖了缺 -latomic，导致调用
# is_lock_free 的 TU 在 clang ≤18 上链接失败。
# 处理（零猜版本号）：先用**裸链接探针**判定工具链是否自足（绝不为 g++ 追加
# libatomic）；失败才 check_library_exists(atomic)，找到则 PUBLIC 挂到
# cxx14_smart_ptr（测试/下游 target 自动继承）；找不到给显式 warning。
if(NOT MSVC)
  include(CheckCXXSourceCompiles)
  include(CheckLibraryExists)
  # 编译器切换后必须重测（缓存变量不跨工具链复用）。
  unset(CXX14_ATOMIC_LOCK_FREE_LINKS CACHE)
  unset(CXX14_ATOMIC_LOCK_FREE_LINKS_WITH_LIBATOMIC CACHE)
  unset(CXX14_HAVE_LIBATOMIC CACHE)
  set(CMAKE_REQUIRED_INCLUDES "${CXX14_INCLUDE_DIR}")
  # 必须继承构建旗标（-m32 等）：否则 32 位构建下探针按 64 位内联通过，
  # 漏掉 libatomic 依赖（clang22 -m32 实测 __atomic_compare_exchange 未定义）。
  # 但**必须剥离严格告警旗标**（-Werror/-pedantic-errors/…）：探针源码里的
  # long long/5LL 在严格档下被判失败，会让“工具链本就自足”误报成链接不自足，
  # 进而无谓追加 libatomic 或打印 AUD-001 WARNING（矩阵 D-2/R27）。
  set(_cxx14_saved_probe_flags "${CMAKE_CXX_FLAGS}")
  cxx14_probe_safe_flags(_cxx14_probe_flags "${CMAKE_CXX_FLAGS}")
  set(CMAKE_CXX_FLAGS "${_cxx14_probe_flags}")
  set(CMAKE_REQUIRED_FLAGS "-std=c++98")
  # 老 glibc（<2.34）上 pthread 符号不在 libc，探针需与库目标同口径。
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
    # 与 R26 的 libatomic 探测同口径：check_library_exists 只查隐式库路径，
    # clang -m32 等驱动看不到 gcc 的 32 位 libatomic 目录 → 会误判“未找到”并
    # 打印 AUD-001 WARNING。这里退回裸名 -latomic 做真实链接探测，能链上就
    # 视为“按证据需要 libatomic”，不再当链接不自足（矩阵 D-2/R27）。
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
