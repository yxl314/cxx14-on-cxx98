// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// concurrency_cxx14_link_odr_test 的跨 TU 辅助 TU（链接进同目标，不单独注册）。
// 1.1.9 task-219 2-TU 链接/ODR 测试：在辅助 TU 内启动并 join 一个 cxx14::thread，
// 返回线程体捕获的 thread::id；并于本 TU 调用 thread::hardware_concurrency()。
// 主测试 TU 同时在自身 TU 启动线程并比较；两 TU 共同例化 inline 的
// thread::_M_start_thread 与 detail::concurrency::execute_native_thread_routine
// （1.1.9 由 static 内部链接改 inline 弱符号），验证跨 TU 链接无重复/缺失符号
// 且可观察行为一致。只经公开聚合头 <cxx14/concurrency/concurrency.hpp>。
#include <cxx14/concurrency/concurrency.hpp>

namespace cxx14_test_concurrency_link
{

cxx14::thread::id
thread_id_from_other_tu()
{
  cxx14::thread::id captured;
  cxx14::thread t([&captured]() { captured = cxx14::this_thread::get_id(); });
  t.join();
  return captured;
}

unsigned int
hardware_concurrency_from_other_tu()
{
  return cxx14::thread::hardware_concurrency();
}

} // namespace cxx14_test_concurrency_link
