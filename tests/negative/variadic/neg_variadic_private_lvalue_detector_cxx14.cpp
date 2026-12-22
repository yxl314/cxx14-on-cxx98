// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++14 档（A 类访问控制，1.1.7 复核）：C++14 模式（转发引用/移动语义可用）
// 不改变 `_M_lvalue_ok` 的 private 访问控制边界；用户只能经公开面
// paramN/lparamN 与 apply/in_place 两族使用 construct。与 C++98 档成对。
// 不引用 CXX14_DETAIL_* / cxx14::detail:: 内部名。
// NEG-STD: c++14
// NEG-EXPECT: is private|private member|within this context|cannot access
#include <cxx14/variadic/variadic.hpp>

struct neg_variadic_private_target
{
	explicit neg_variadic_private_target(int) {}
};

typedef cxx14::variadic::construct<
	neg_variadic_private_target,
	cxx14::typelist<int, cxx14::null_type> > neg_variadic_private_construct;

int main()
{
	return neg_variadic_private_construct::_M_lvalue_ok<int>::value ? 0 : 1; // NEG-LINE: C++14 档私有判定器仍不可外部访问
}
