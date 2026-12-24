// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* A 类约束违反：sort 要求随机访问迭代器；前向迭代器（std::list）必须被拒绝，
 * 而不是静默编译通过。 */
/* N1 依据（1.1.11）：C++14 [alg.sort] 要求 RandomAccessIterator；GCC 6.4 bits/stl_algo.h:4697 形参 _RandomAccessIterator；宿主 std::sort(std::list) 对拍同失败（operator- 无匹配）。 */
#include <cxx14/algorithm/algorithm.hpp>
#include <list>

// NEG-EXPECT: no matching function|no match for .operator-|invalid operands

int main()
{
	std::list<int> l(3, 1);
	cxx14::sort(l.begin(), l.end()); // NEG-LINE: sort 要求随机访问迭代器
	return 0;
}
