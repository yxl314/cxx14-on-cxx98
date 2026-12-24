// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 类型属性负向：bitset<N> 非聚合类型（用户声明构造函数），不得以
// 聚合花括号多元素初始化；GCC 6.4 bitset 同样有用户声明构造函数，聚合
// 初始化不成立（[dcl.init.aggr]）。若未来误删构造函数退化为聚合，本用例
// 将不再失败、NEG-EXPECT 不命中。
#include <cxx14/bitset/bitset.hpp>

// NEG-STD: c++14
// NEG-EXPECT: no matching|too many initializers|excess elements|could not convert|cannot convert|conversion

int main()
{
	cxx14::bitset<8> b = {1UL, 2UL}; // NEG-LINE: bitset 非聚合且无二参构造
	(void)b;
	return 0;
}
