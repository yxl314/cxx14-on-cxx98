// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：`bad_array_new_length` 是 C++11 `<new>` 类型；C++98 无，沿用 D 类政策不提供。替代：`bad_alloc`/`length_error`。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* D 类（政策不提供）：bad_array_new_length 是 C++11 新增的 <new> 类型；C++98
 * 可实现但本库按 1.0.3 分类（F3 裁决）作为 D 政策项不提供——error 模块只
 * using 宿主 C++98 的 <new> 公开面（bad_alloc / nothrow_t / nothrow /
 * new_handler / set_new_handler）。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::bad_array_new_length error;  // NEG-LINE
	return error.what() == 0 ? 0 : 1;
}
// NEG-EXPECT: is not a member of|has not been declared|no member named|no type named
