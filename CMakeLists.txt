# =============================================================================
# cxx14_on_cxx98 —— 顶层 CMake 入口（供 cxx_tools / cxx-audit 等按“项目根”构建）
#
# 真正的工程描述在 src/CMakeLists.txt；本文件只是把 src/ 作为子工程引入，
# 并打开 src/CMakeLists.txt 里的测试/门禁开关（CXX14_BUILD_TESTS），使
# `mkdir build && cd build && cmake ..` + `ctest` 与 `cmake ../src` 等价。
# 兼容 CMake 2.8.12（CentOS 6 / Ubuntu 14 老 C++98 环境）；`cmake -S/-B`
# 需要 3.13+，不作为最低要求。
# =============================================================================
if(CMAKE_VERSION VERSION_LESS "3.12")
  cmake_minimum_required(VERSION 2.8.12)
else()
  cmake_minimum_required(VERSION 3.5...3.10)
endif()
project(cxx14_on_cxx98 C CXX)

set(CXX14_BUILD_TESTS ON CACHE BOOL "构建自测/门禁（顶层入口用）" FORCE)
# 顶层也要 enable_testing()：ctest 在构建根目录运行时需要根的 CTestTestfile.cmake
# 才能发现 src/ 子目录里的测试（cxx-audit 的 asan-test/ubsan-test 在构建根跑 ctest）。
enable_testing()
add_subdirectory(src)
