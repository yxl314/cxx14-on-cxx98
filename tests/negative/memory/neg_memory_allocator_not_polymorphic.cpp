// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束（C++14 [expr.dynamic.cast]/2）：dynamic_cast<void*> 要求源类型为
// 多态类型（至少一个虚函数）。memory 公开类型（allocator 等）没有虚函数，
// 动态转换必须被拒绝；本用例防止未来误给公开 memory 类型加虚函数/虚析构。
// 与 1.1.7 memory 报告「公开面无虚函数、无 override 覆盖点」对拍。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// 1.1.11 N1 依据：allocator 非多态（无虚函数），[expr.dynamic.cast]/6 要求源类型多态；std C++14 std::allocator<int> 对拍 p14 rc=1；契约 #14。
// NEG-STD: c++14
// NEG-EXPECT: not polymorphic
#include <cxx14/memory/memory.hpp>

int main()
{
  cxx14::allocator<int> __a;
  void* __p = dynamic_cast<void*>(&__a); // NEG-LINE: allocator 非多态，dynamic_cast 必须被拒绝
  (void)__p;
  return 0;
}
