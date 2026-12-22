// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* D 类（C++11 废弃）：cxx14 不提供 unexpected_handler（docs/cxx14兼容说明.md D 表）。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::unexpected_handler handler = 0;  // NEG-LINE
	return handler == 0 ? 0 : 1;
}
// NEG-EXPECT: is not a member of|has not been declared|no type named
