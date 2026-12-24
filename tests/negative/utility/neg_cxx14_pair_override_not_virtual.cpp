// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 负向用例（C++14 [dcl.fct.def]/3、[class.virtual]/1）：override 说明符只能
// 标记虚函数；cxx14::pair 没有任何虚函数，因此对 pair 成员写 override 必须报错。
// 1.1.7 正向 TU utility_cxx14_virtual_final_test.cpp 用派生 pair 锁 override 语义；
// 本用例锁定 pair 自身未引入任何可覆盖的虚函数（非多态契约的编译期边界）。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: marked .override.|does not override|did not override|override specifier|only virtual member functions can be marked
#include <cxx14/utility/utility.hpp>

struct neg_pair_derived : cxx14::pair<int, long>
{
	// pair 的 swap 是非虚成员函数，不能标 override（[class.virtual]/1）。
	void swap(cxx14::pair<int, long>&) override {} // NEG-LINE
};
