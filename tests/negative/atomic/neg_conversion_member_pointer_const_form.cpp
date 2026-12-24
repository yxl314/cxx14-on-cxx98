// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++98 兼容面边界：成员指针 const 形态转换；C++14 合法但纯 C++98 不可表达。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// neg_conversion_member_pointer_const_form.cpp —— 转换运算符成员指针的
// `() const` 形态不可取得（1.1.4 B2 边界）
//
// 本库转换运算符按 C++98“单一转换函数”约束合并为 `operator T() const volatile`
// （1.1.4 P0 修复：双 cv 会使 Clang C++98 的 switch 语境歧义）；因此标准
// C++14 的 `T (atomic<T>::*)() const` 成员指针形态无法从
// `&atomic<int>::operator int` 取得（得到的是 `() const volatile` 形态，
// 后者见 unit/atomic/atomic_exception_spec_test.cpp 的正向用例）。
// 本负向用例锁定 B2 边界；若日后误加回 `operator T() const` 导致双转换运算符，
// 本用例应改变（重新评估 C++98 单一转换函数约束）。
// NEG-EXPECT: cannot convert|cannot initialize|incompatible

#include <cxx14/atomic/atomic.hpp>

int main()
{
	int (cxx14::atomic<int>::*p)() const = &cxx14::atomic<int>::operator int; // NEG-LINE: 仅有 const volatile 形态（B2）
	(void)p;
	return 0;
}
