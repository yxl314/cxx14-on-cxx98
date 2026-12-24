// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 负向用例（C++14 [expr.dynamic.cast]/6）：dynamic_cast 的源类型必须是多态类型。
// 1.1.7 正向 TU utility_cxx14_virtual_final_test.cpp 断言 pair 非多态且可与 final
// 多态元素互操作；本用例证明「元素多态」不会使 pair 自身成为多态类型。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: not polymorphic
#include <cxx14/utility/utility.hpp>

struct neg_final_poly_base
{
	virtual ~neg_final_poly_base() {}
	virtual int id() const { return 1; }
};

struct neg_final_poly_element final : neg_final_poly_base
{
	int id() const override { return 2; }
};

void case_pair_polymorphic_with_final_element()
{
	cxx14::pair<neg_final_poly_element, int> value((neg_final_poly_element()), 1);
	(void)dynamic_cast<void*>(&value); // NEG-LINE
}
