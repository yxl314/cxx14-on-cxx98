// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* A 类约束（1.0.8 B 收口升级）：future 不可拷贝赋值
 * （C++14 标准 = delete；C++98 private 未定义声明封印，同为编译期拒绝）。
 * 转移语义请用 tag 赋值：f = cxx14::move(g)。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::future<int> f;
  cxx14::future<int> g;
  f = g; // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
