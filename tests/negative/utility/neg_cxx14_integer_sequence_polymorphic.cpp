// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 负向用例（C++14 [expr.dynamic.cast]/6）：dynamic_cast 的源类型必须是多态类型。
// 1.1.7 正向 TU utility_cxx14_virtual_final_test.cpp 断言 integer_sequence 非多态；
// 本用例锁定该编译期边界（序列编码载体不含任何虚函数）。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: not polymorphic
#include <cxx14/utility/utility.hpp>

void case_integer_sequence_polymorphic()
{
	typedef cxx14::make_integer_sequence<int, 3>::type encoding;
	cxx14::integer_sequence<int, encoding> value;
	(void)dynamic_cast<void*>(&value); // NEG-LINE
}
