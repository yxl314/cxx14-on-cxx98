// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>

struct SparseIter
{
	typedef int value_type;
	typedef long difference_type;
};

int main()
{
	typedef cxx14::iterator_traits<SparseIter>::pointer P;
	P p = 0;
	(void)p;
	return 0;
}
