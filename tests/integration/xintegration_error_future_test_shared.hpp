// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（第二部分）辅助头：error + future 链路的跨 TU 声明。
//
// 用于验证 exception_ptr 捕获/构造/重抛跨 TU 边界仍保持「同一异常对象 +
// 动态类型不变」的公开承诺（docs/test-contract/error.md #4/#11/#12/#13 的
// 跨 TU 证据）。实现放在同 stem 前缀的辅助 TU 中，由 CMake 自动链接进主
// 测试目标，不单独注册 CTest 用例。
//
// 只 include 模块聚合头；纯 C++98；无平台/编译器分支。

#ifndef CXX14_TEST_INTEGRATION_XINTEGRATION_ERROR_FUTURE_TEST_SHARED_HPP
#define CXX14_TEST_INTEGRATION_XINTEGRATION_ERROR_FUTURE_TEST_SHARED_HPP 1

#include <cxx14/error/error.hpp>

namespace xintegration_error_future_support
{

struct cross_tu_error
{
  int code;

  explicit cross_tu_error(int __code) : code(__code) { }
};

// 在辅助 TU 内抛出并捕获，返回持有的异常对象。
cxx14::exception_ptr capture_cross_tu_exception(int code);

// 在辅助 TU 内用 make_exception_ptr 构造异常对象。
cxx14::exception_ptr make_cross_tu_exception_ptr(int code);

} // namespace xintegration_error_future_support

#endif // CXX14_TEST_INTEGRATION_XINTEGRATION_ERROR_FUTURE_TEST_SHARED_HPP
