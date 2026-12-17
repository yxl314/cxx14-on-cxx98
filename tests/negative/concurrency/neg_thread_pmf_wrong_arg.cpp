// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* A 类约束：thread 的 INVOKE 参数不匹配仍必须拒绝（PMF 需要对象实参），
 * 不得被“万能可调用”入口吞掉。 */
#include <cxx14/concurrency/concurrency.hpp>

struct C { void add(int) { } };

int main()
{
  C c;
  cxx14::thread t(&C::add, &c); // NEG-LINE: 缺 int 实参
  t.join();
  return 0;
}
// NEG-EXPECT: no match|no matching function|cannot be used as a function|invalid conversion|too few arguments|wrong number of arguments
