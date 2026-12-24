// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++98 无变参模板，`common_type` 特化上限 8 元；9 元拒绝是 C++98 载体边界（C 类）。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// C 类不提供（docs/test-contract/chrono.md #54）：C++98 无变参模板，
// common_type 特化上限 8 元；9 元必须被拒绝（而不是静默取前 8 个）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: wrong number of template arguments|no matching|too many template arguments
int main()
{
	typedef cxx14::common_type<
	    cxx14::chrono::seconds, cxx14::chrono::milliseconds,
	    cxx14::chrono::microseconds, cxx14::chrono::nanoseconds,
	    // NEG-LINE（诊断行随编译器不同，取 ±3 公共窗口）
	    cxx14::chrono::minutes, cxx14::chrono::hours,
	    cxx14::chrono::seconds, cxx14::chrono::milliseconds,
	    cxx14::chrono::microseconds> bad_t;
	bad_t b;
	(void)b;
	return 0;
}
