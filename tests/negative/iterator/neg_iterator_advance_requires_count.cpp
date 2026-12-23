// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向测试（C 类默认实参边界；1.1.9 声明与链接，C++14 档）：
 * [iterator.operations] 与 GCC 6.4 bits/stl_iterator_base_funcs.h 仅 next/prev
 * 带默认实参 `__n = 1`；advance(it, n) 的 n 必须显式给出（无默认实参，否则
 * 与标准声明不一致）。本用例锁定“不擅自为 advance 增加默认实参”的边界：
 * 若误加默认实参，单参调用会编译通过（COMPILED → FAIL）。 */
// NEG-STD: c++14
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: no matching function|too few arguments|candidate expects|requires [0-9]+ argument|not enough arguments

int main()
{
	int __a[4] = {1, 2, 3, 4};
	int* __p = __a;
	cxx14::advance(__p); // NEG-LINE: advance 的 n 无默认实参，单参调用必须失败
	return 0;
}
