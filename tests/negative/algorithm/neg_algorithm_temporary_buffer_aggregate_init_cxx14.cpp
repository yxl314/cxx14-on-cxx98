// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++14 档（A 类类型属性，1.1.10 复核）：内部类 cxx14::_Temporary_buffer 有
// 用户提供的 (first,last) 构造函数且三个数据成员为 protected（GCC 6.4 同形），
// 因此**不是聚合**、也不能默认构造；空花括号 `= {}` 在聚合语义下会值初始化，
// 在本类上必须因无默认构造/非聚合而编译失败。
// 若未来误删用户构造函数或把 protected 成员改 public 使其退化为聚合，本用例会
// 静默编译通过而失败，从而锁定「非聚合 + 无默认构造」边界。
// NEG-STD: c++14
// NEG-EXPECT: could not convert|no matching constructor|cannot initialize|no matching function
#include <cxx14/algorithm/algorithm.hpp>

int main()
{
	cxx14::_Temporary_buffer<int*, int> buf = {}; // NEG-LINE: 非聚合、无默认构造，空花括号不得值初始化
	return buf.size() == 2 ? 0 : 1;
}
