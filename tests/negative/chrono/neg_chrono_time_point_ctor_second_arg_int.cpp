// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// C++14 [time.point.cons] 20.11.6.1：time_point 转换构造只有 (duration)
// 与 (time_point) 两种形态，不存在第二实参为整数的构造。锁定尾随默认实参
// 载体不泄出 (time_point, int) 形态。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: no matching function|no matching constructor|no viable constructor|cannot convert
int main()
{
	typedef cxx14::chrono::time_point<cxx14::chrono::system_clock,
	                                  cxx14::chrono::seconds> tp_seconds;
	typedef cxx14::chrono::time_point<cxx14::chrono::system_clock,
	                                  cxx14::chrono::milliseconds> tp_milliseconds;
	tp_milliseconds tp(tp_seconds(cxx14::chrono::seconds(1)), 0); // NEG-LINE
	(void)tp;
	return 0;
}
