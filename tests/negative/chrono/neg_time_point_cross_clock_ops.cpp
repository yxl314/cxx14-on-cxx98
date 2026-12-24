// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// C++14 [time.point.arithmetic] 20.11.6.3：不同 clock 的 time_point 之间
// 没有算术/比较运算符（减/比较只允许同一 Clock）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: no match for|no operator|no viable|invalid operands to binary expression
int main()
{
	cxx14::chrono::system_clock::time_point a;
	cxx14::chrono::steady_clock::time_point b; // NEG-LINE
	return (int)(a - b).count();
}
