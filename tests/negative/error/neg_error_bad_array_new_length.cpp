// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：`bad_array_new_length` 是 C++11 `<new>` 类型；C++98 无，沿用 D 类政策不提供。替代：`bad_alloc`/`length_error`。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

#include <cxx14/error/error.hpp>

int main()
{
	cxx14::bad_array_new_length error; // NEG-LINE
	return error.what() == 0 ? 0 : 1;
}
// NEG-EXPECT: is not a member of|has not been declared|no member named|no type named

