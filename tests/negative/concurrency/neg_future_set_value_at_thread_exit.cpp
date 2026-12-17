// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类：promise::set_value_at_thread_exit 不提供（C++98 无线程退出钩子，
 * 退化为“立即就绪”即语义谎言；docs/cxx14差分-04 §5）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value_at_thread_exit(1); // NEG-LINE
  return f.get() == 1 ? 0 : 1;
}
// NEG-EXPECT: no member|not a member|has no member|no matching function
