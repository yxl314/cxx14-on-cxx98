// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// C++14 [ratio.arithmetic] 20.4/3：ratio_add 的最终分母必须可由 intmax_t 表示
// （1/max + 1/(max-1) 的精确分母 max*(max-1) 不可表示 → ill-formed）。
#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::intmax_t k_max = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
const cxx14::intmax_t k_near = k_max - 1;
}

// NEG-EXPECT: incomplete type|invalid use of incomplete|implicit instantiation of undefined template
int main()
{
	typedef cxx14::ratio_add<cxx14::ratio<1, k_max>,
				 cxx14::ratio<1, k_near> > bad_t; // NEG-LINE
	bad_t b;
	(void)b;
	return 0;
}
