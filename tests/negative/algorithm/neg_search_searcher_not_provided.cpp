// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（C++17 新增 [alg.search] searcher 重载）：Boyer-Moore 等 searcher 形态属
 * C++17，超出 C++14 目标范围，本库不提供三参 search(searcher) 重载。
 * 说明：initializer_list 重载（min/max/minmax）同属 C 类，但 C++98 语法无法
 * 书写花括号实参，其"不可表达"本身即证明（契约文件登记）。 */
/* N1 依据（1.1.11）：C++17 [alg.search] searcher 重载；GCC 6.4 bits/stl_algo.h 无 searcher 形态；宿主 std C++14 三参 search(searcher) 对拍不提供。 */
#include <cxx14/algorithm/algorithm.hpp>
// NEG-EXPECT: no matching function|no match for

struct Searcher
{
	template <typename It>
	int operator()(It, It) const { return 0; }
};

int main()
{
	int a[5] = {1, 2, 3, 4, 5};
	Searcher s;
	cxx14::search(a, a + 5, s); // NEG-LINE: C++17 searcher 重载不存在
	return 0;
}
