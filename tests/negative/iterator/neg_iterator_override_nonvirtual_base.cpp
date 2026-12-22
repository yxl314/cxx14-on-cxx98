// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（1.1.7 属性族 / A 类约束，C++14 [class.virtual]）：
// 迭代器公开适配器均为非多态值类型（无虚函数；与 GCC 6.4 bits/stl_iterator.h
// 一致），reverse_iterator::base() 不是虚函数；派生类不能用 override 标记它。
// 若迭代器以后新增虚函数，本用例会编译通过（COMPILED → FAIL），从而锁定
// 「公开迭代器适配器无虚函数面」这一属性；与正向
// tests/cxx14/iterator/iterator_cxx14_virtual_final_test.cpp 成对。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: marked .override.|does not override|did not override|but does not override
#include <cxx14/iterator/iterator.hpp>

struct neg_iterator_override_nonvirtual : cxx14::reverse_iterator<int*>
{
  int* base() const override { return 0; } // NEG-LINE: base() 非虚函数，不得标 override
};

int main()
{
  neg_iterator_override_nonvirtual probe;
  return probe.base() == 0 ? 0 : 1;
}
