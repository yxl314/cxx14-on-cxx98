# =============================================================================
# cxx14_on_cxx98 —— 顶层 CMake 入口（供 cxx_tools / cxx-audit 等按“项目根”构建）
#
# 真正的工程描述在 src/CMakeLists.txt；本文件只是把 src/ 作为子工程引入，
# 并打开 src/CMakeLists.txt 里的测试/门禁开关（CXX14_BUILD_TESTS），使
# `cmake -S . -B build` + `ctest` 与 `cmake -S src -B build` 等价。
# =============================================================================
cmake_minimum_required(VERSION 3.16)
project(cxx14_on_cxx98 LANGUAGES CXX)

set(CXX14_BUILD_TESTS ON CACHE BOOL "构建自测/门禁（顶层入口用）" FORCE)
add_subdirectory(src)
