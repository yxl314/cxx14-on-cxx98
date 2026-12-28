// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_MOVE_MOVE_LINKAGE_SHARED_HPP
#define CXX14_TESTS_UNIT_MOVE_MOVE_LINKAGE_SHARED_HPP 1

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace move_linkage_test
{

typedef move_test_support::movable movable;
typedef move_test_support::counters counters;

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

struct link_other
{
	int w;

	explicit link_other(int x = 0) : w(x) { }
};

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

cxx14::tag<link_base> tu2_tag_convert(link_derived& d);
cxx14::tag<link_base> tu2_tag_convert_copy_init(link_derived& d);
cxx14::tag<link_derived> tu2_move_derived(link_derived& d);
cxx14::rvalue<movable> tu2_carrier_steal(movable& src);
void tu2_swap_movable(movable& a, movable& b);
movable tu2_exchange_movable(movable& obj, const movable& new_value);
cxx14::rvalue<movable> tu2_exchange_tag_movable(
	movable& obj, const cxx14::tag<movable>& new_value);

}

#endif
