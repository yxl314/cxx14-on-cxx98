// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* D 类（docs/cxx14差分-02-STL.md §7）：random_shuffle 在 C++14 弃用、C++17 移除，本库**不提供**。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

int main()
{
	int a[5] = {1, 2, 3, 4, 5};
	cxx14::random_shuffle(a, a + 5); // NEG-LINE: random_shuffle 显式不提供
	return 0;
}
