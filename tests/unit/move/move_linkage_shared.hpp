// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 模块 1.1.9 声明与链接（2-TU ODR）测试的共享声明与辅助类型。
//
// 只依赖公开聚合头 <cxx14/move/move.hpp> 与单元测试辅助；不含 C++14 专有
// 语法，同时被 C++98 单元 2-TU 测试与 C++14 标准模式 2-TU 测试包含。
// 跨 TU 的实体一律经本头声明的 `tu2_*` 函数在辅助翻译单元取址/取值，
// 主翻译单元比较“同一实体”的地址与共享状态（inline 函数、模板实例化、
// 函数局部静态计数器）。
#ifndef CXX14_TESTS_UNIT_MOVE_MOVE_LINKAGE_SHARED_HPP
#define CXX14_TESTS_UNIT_MOVE_MOVE_LINKAGE_SHARED_HPP 1

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace move_linkage_test
{

typedef move_test_support::movable movable;
typedef move_test_support::counters counters;

// 派生层次：验证 tag<Base> ← tag<Derived> 的转换约束与指向同一子对象。
struct link_base
{
	int value;

	explicit link_base(int v = 0) : value(v) { }
	link_base(const cxx14::tag<link_base>& other) : value(other.get().value)
	{
		other.get().value = 0;
	}
	link_base& operator=(const cxx14::tag<link_base>& other)
	{
		value = other.get().value;
		other.get().value = 0;
		return *this;
	}
	link_base(const link_base& other) : value(other.value) { }
	link_base& operator=(const link_base& other)
	{
		value = other.value;
		return *this;
	}
};

struct link_derived : link_base
{
	int extra;

	explicit link_derived(int v = 0, int e = 0) : link_base(v), extra(e) { }
};

// 与 link_base 无继承关系的类型：tag<Base>(tag<Other>) 必须被 SFINAE 拒绝。
struct link_other
{
	int w;

	explicit link_other(int x = 0) : w(x) { }
};

// 跨 TU 取址用的函数指针 / 成员函数指针类型。
typedef counters& (*count_fn)();
typedef movable& (cxx14::tag<movable>::*tag_get_fn)() const;
typedef cxx14::tag<movable> (*move_fn)(movable&);
typedef cxx14::tag<movable> (*move_if_noexcept_fn)(movable&);
typedef cxx14::tag<movable> (*fwd_fn)(const cxx14::tag<movable>&);
typedef cxx14::rvalue<movable> (*make_rvalue_fn)(movable*);
typedef cxx14::rvalue<movable> (*make_rvalue_copy_fn)(movable&);
typedef void (*swap_fn)(movable&, movable&);
typedef movable (*exchange_fn)(movable&, const movable&);
typedef cxx14::rvalue<movable> (*exchange_tag_fn)(movable&,
                                                  const cxx14::tag<movable>&);

// 辅助 TU 导出：inline 函数 / 模板实例化地址，以及共享计数器状态。
count_fn tu2_count_addr();
counters& tu2_count_ref();
int tu2_live_count();
tag_get_fn tu2_tag_get_addr();
move_fn tu2_move_addr();
move_if_noexcept_fn tu2_move_if_noexcept_addr();
fwd_fn tu2_forward_addr();
make_rvalue_fn tu2_make_rvalue_addr();
make_rvalue_copy_fn tu2_make_rvalue_copy_addr();
swap_fn tu2_swap_addr();
exchange_fn tu2_exchange_addr();
exchange_tag_fn tu2_exchange_tag_addr();
bool tu2_trait_movable_nothrow();
bool tu2_trait_copyonly_nothrow();

// 辅助 TU 侧执行的可观察操作（跨 TU 共享同一实体/单例）。
cxx14::tag<link_base> tu2_tag_convert(link_derived& d);
cxx14::tag<link_base> tu2_tag_convert_copy_init(link_derived& d);
cxx14::tag<link_derived> tu2_move_derived(link_derived& d);
cxx14::rvalue<movable> tu2_carrier_steal(movable& src);
void tu2_swap_movable(movable& a, movable& b);
movable tu2_exchange_movable(movable& obj, const movable& new_value);
cxx14::rvalue<movable> tu2_exchange_tag_movable(
	movable& obj, const cxx14::tag<movable>& new_value);

} // namespace move_linkage_test

#endif // CXX14_TESTS_UNIT_MOVE_MOVE_LINKAGE_SHARED_HPP
