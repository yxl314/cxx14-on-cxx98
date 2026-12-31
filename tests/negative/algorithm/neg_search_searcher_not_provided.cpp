// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

