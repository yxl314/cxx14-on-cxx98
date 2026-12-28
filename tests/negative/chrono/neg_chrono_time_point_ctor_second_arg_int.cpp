// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>

int main()
{
	typedef cxx14::chrono::time_point<cxx14::chrono::system_clock,
	                                  cxx14::chrono::seconds> tp_seconds;
	typedef cxx14::chrono::time_point<cxx14::chrono::system_clock,
	                                  cxx14::chrono::milliseconds> tp_milliseconds;
	tp_milliseconds tp(tp_seconds(cxx14::chrono::seconds(1)), 0);
	(void)tp;
	return 0;
}
