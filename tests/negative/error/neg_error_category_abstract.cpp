// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 [except.ctor]/[syserr.errcat] 纯虚 `name`/`message`，抽象类不可实例化；GCC 6.4/宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* A 类约束：error_category 是抽象类（name/message 纯虚），不可实例化。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_category category;  // NEG-LINE
	return category.name() == 0 ? 1 : 0;
}
// NEG-EXPECT: abstract type|cannot declare variable|is an abstract class
