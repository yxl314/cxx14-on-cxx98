// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* D 类（C++11 废弃）：copy_exception 由 make_exception_ptr 取代，cxx14 不提供。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::exception_ptr p = cxx14::copy_exception(1);  // NEG-LINE
	return p ? 1 : 0;
}
// NEG-EXPECT: is not a member of|has not been declared|no member named
