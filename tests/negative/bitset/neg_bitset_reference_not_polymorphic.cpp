// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.7 属性审查负向证据（C++14）：bitset 位代理 reference 非多态。
// [expr.dynamic.cast] 要求 dynamic_cast 源类型为多态类型；reference 仅持有
// 位指针与位位置，无虚函数/虚基类。若未来误加虚函数使转换合法，本用例将
// 不再失败、NEG-EXPECT 不命中。
#include <cxx14/bitset/bitset.hpp>

// NEG-STD: c++14
// NEG-EXPECT: not polymorphic

int main()
{
	cxx14::bitset<8> b;
	cxx14::bitset<8>::reference r = b[0];
	(void)dynamic_cast<void *>(&r); // NEG-LINE
	return 0;
}
