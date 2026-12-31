// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：C++98 档无法表达函数模板默认实参约束（utility:2 / K1 边界），保留 C++98 负向；C++14 档由 `neg_cxx14_pair_default_ctor_no_default_element` 覆盖。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
// NEG-EXPECT: no matching function for call|no matching constructor|no default constructor
#include <cxx14/utility/utility.hpp>

struct no_default_element
{
  explicit no_default_element(int value);
};

void neg_cxx98_pair_default_ctor_no_default_element()
{
  cxx14::pair<no_default_element, int> value; // NEG-LINE: C++98 档 pair() 无条件声明（K1 残留），实例化要求元素可默认构造
  (void)value;
}

