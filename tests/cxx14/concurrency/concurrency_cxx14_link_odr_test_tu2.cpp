// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}
