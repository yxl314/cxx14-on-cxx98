// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类：packaged_task::make_ready_at_thread_exit 不提供。 */
#include <cxx14/concurrency/concurrency.hpp>

int f() { return 1; }

int main()
{
  cxx14::packaged_task<int()> t(&f);
  t.make_ready_at_thread_exit(); // NEG-LINE
  return 0;
}
// NEG-EXPECT: no member|not a member|has no member|no matching function
