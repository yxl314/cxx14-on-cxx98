// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（六）：1.1.9 声明/链接/ODR —— 跨 TU 共享声明。
//
// 由主 TU（umbrella_linkage_test.cpp）与异常后端 TU
// （umbrella_linkage_test_error_tu.cpp）共同包含。平台层专用 TU
// （umbrella_linkage_test_platform_only.cpp）不包含本头：它只含
// version.hpp + algorithm 聚合头，不引入 error/exception 及其 ABI 分发链，
// 以验证平台层专用翻译单元可与异常后端翻译单元混合链接。
//
// 共享声明覆盖三块：
//   * 版本函数：cxx14::smart_ptr_module_version() 的地址在各 TU 间唯一；
//   * 占位符：cxx14::placeholders::_1/_29 的地址在各 TU 间唯一；
//   * 异常对象：error TU 构造/捕获异常对象，主 TU 拷贝/比较/重抛。
//
// 本头只含公开聚合头 <cxx14/error/error.hpp>；不引用 detail/ 与内部宏
// （测试侧 R14），不写平台/编译器/标准宏。

#ifndef CXX14_TEST_UNIT_CXX14_SUPPORT_UMBRELLA_LINKAGE_HPP
#define CXX14_TEST_UNIT_CXX14_SUPPORT_UMBRELLA_LINKAGE_HPP 1

#include <cxx14/error/error.hpp>

namespace cxx14_test_umbrella_linkage
{

typedef const char *(*version_fn_type)(void);

// 平台层专用 TU（只含 version.hpp + algorithm 聚合头）导出。
version_fn_type platform_only_version_function();
const char *platform_only_version_string();
int platform_only_reverse_first();

// 异常后端 TU（含 version.hpp + error + functional）导出。
version_fn_type error_tu_version_function();
const void *error_tu_placeholder_1_addr();
const void *error_tu_placeholder_29_addr();
::cxx14::exception_ptr error_tu_make_exception_ptr(int __code);
::cxx14::exception_ptr error_tu_current_capture(int __code);
int error_tu_rethrow_code(const ::cxx14::exception_ptr &__ptr);

} // namespace cxx14_test_umbrella_linkage

#endif // CXX14_TEST_UNIT_CXX14_SUPPORT_UMBRELLA_LINKAGE_HPP
