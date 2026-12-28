// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: no matching function|no match for|expected expression
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。

int main()
{
	int a = 1, b = 2, c = 3;
	int v = cxx14::min({a, b, c}); // NEG-LINE: 花括号实参清单（initializer_list 重载）未提供
	(void)cxx14::max({a, b, c});
	(void)cxx14::minmax({a, b, c});
	return v;
}

