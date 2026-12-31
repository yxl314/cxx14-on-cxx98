// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：C++17 及以后 `<chrono>` 扩展（`floor`/`ceil`/`round`/`weekday` 等）C++14 不要求，C++98 不可表达；D 类不提供。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: is not a member|has not been declared|no member named|not declared
int main()
{
// NEG-LINE: C++17 chrono::floor 不存在
	cxx14::chrono::seconds s = cxx14::chrono::floor<cxx14::chrono::seconds>(
	    cxx14::chrono::milliseconds(1500));
	(void)s;
	return 0;
}

