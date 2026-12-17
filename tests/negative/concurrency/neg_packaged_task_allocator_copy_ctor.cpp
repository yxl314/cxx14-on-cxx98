// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* A 类约束：packaged_task 的 allocator-extended 拷贝构造在标准中是 `= delete`
 * （LWG 2095）；C++98 以 private 未定义声明封印 —— 必须编译期拒绝。 */
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/memory/memory.hpp>

int f() { return 0; }

int main()
{
  cxx14::packaged_task<int()> task(&f);
  cxx14::allocator<int> alloc;
  cxx14::packaged_task<int()> copy(cxx14::allocator_arg, alloc, task); // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted|no matching|no type
