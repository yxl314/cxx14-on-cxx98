// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_smart_ptr_memory_order_arg.cpp —— shared_ptr 原子自由函数不接受 order 实参
//
// 规格来源：C++14 [util.smartptr.shared.atomic]：
//   shared_ptr<T> atomic_load(const shared_ptr<T>* p);                    // 单形参
//   shared_ptr<T> atomic_load_explicit(const shared_ptr<T>* p, memory_order mo);
// 带 memory_order 实参的形态只能是 `*_explicit` 函数；两参 `atomic_load(&p, order)`
// 在 C++14 与 GCC 6.4 下均无匹配重载（GCC 6.4 bits/shared_ptr_atomic.h 同）。
// 本库单序政策另删除了 memory_order 类型与 *_explicit 面（C 类，NEG-18），
// 因此即使调用方自带「看起来像 order」的本地枚举也无可匹配重载。
// 1.1.11 判为 N1：两参形态非 C++14 atomic_load 合法调用，纯属错误调用。
// 与 neg_atomic_memory_order_arg.cpp（atomic<T> 成员面）对偶。
// NEG-STD: c++14
// NEG-EXPECT: no matching function|too many arguments

#include <cxx14/smart_ptr/smart_ptr.hpp>

// 本地枚举：模拟「调用方仍想传 order」的旧用法（cxx14 已无 memory_order 类型）
enum legacy_order
{
	legacy_relaxed,
	legacy_seq_cst
};

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	cxx14::shared_ptr<int> q =
		cxx14::atomic_load(&p, legacy_seq_cst); // NEG-LINE: atomic_load() 不接受 order 实参
	(void)q;
	return 0;
}
