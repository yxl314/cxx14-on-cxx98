// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向（A 类访问控制，1.1.7 复核）：construct 1~8 元特化的左值族 SFINAE
// 判定器 `_M_lvalue_ok` 为 private 实现细节（1.1.3 访问控制修复：公开面只
// 保留 paramN/lparamN 与 apply/in_place 两族重载）；外部直接引用必须编译
// 失败，避免用户代码锁定实现细节。与 C++14 档成对锁定双档不回退。
// 不引用 CXX14_DETAIL_* / cxx14::detail:: 内部名。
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
	return neg_variadic_private_construct::_M_lvalue_ok<int>::value ? 0 : 1; // NEG-LINE: 私有判定器不可外部访问
}
