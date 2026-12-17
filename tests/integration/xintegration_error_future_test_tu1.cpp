// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（第二部分）辅助 TU：error + future 链路的跨 TU 实现。
//
// 主测试 TU 通过 "integration/xintegration_error_future_test_shared.hpp" 访问
// 本 TU 的符号：exception_ptr 在一个 TU 捕获/构造、在另一个 TU 判定身份并重抛，
// 覆盖 docs/test-contract/error.md #4/#11/#12/#13 的跨 TU 证据面。
// 本文件不注册 CTest 用例（CMake 按 <stem>_*.cpp 自动链接进主测试目标）。

#include "integration/xintegration_error_future_test_shared.hpp"

namespace xintegration_error_future_support
{

cxx14::exception_ptr capture_cross_tu_exception(int code)
{
  try
    {
      throw cross_tu_error(code);
    }
  catch (...)
    {
      return cxx14::current_exception();
    }
}

cxx14::exception_ptr make_cross_tu_exception_ptr(int code)
{
  return cxx14::make_exception_ptr(cross_tu_error(code));
}

} // namespace xintegration_error_future_support
