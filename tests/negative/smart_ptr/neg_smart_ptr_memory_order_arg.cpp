// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_smart_ptr_memory_order_arg.cpp —— shared_ptr 原子自由函数不接受 order 实参
//
// 规格来源：docs/cxx14差分-04-并发套件.md §1.7 / §3、docs/cxx14模拟-03-智能指针.md §3
//   （C 类判定：shared_ptr 原子接口的弱序形态不提供）。
// 单序政策删除了 `memory_order` 类型与全部 `*_explicit` 函数；shared_ptr 的
// 原子自由函数只有默认（恒 seq_cst）形态：atomic_load(const shared_ptr<T>*)。
// 传第二个 order 实参必须编译失败——即使调用方自带一个「看起来像 order」的
// 本地枚举值，也不存在可匹配的重载。
//
// 与 neg_atomic_memory_order_arg.cpp（atomic<T> 成员面）对偶。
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
