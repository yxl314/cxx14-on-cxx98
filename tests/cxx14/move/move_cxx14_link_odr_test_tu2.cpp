// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "unit/move/move_linkage_shared.hpp"

namespace move_linkage_test
{

count_fn tu2_count_addr()
{
	return &movable::count;
}

counters& tu2_count_ref()
{
	return movable::count();
}

int tu2_live_count()
{
	return movable::count().live;
}

tag_get_fn tu2_tag_get_addr()
{
	return &cxx14::tag<movable>::get;
}

move_fn tu2_move_addr()
{
	return &cxx14::move<movable>;
}

move_if_noexcept_fn tu2_move_if_noexcept_addr()
{
	return &cxx14::move_if_noexcept<movable>;
}

fwd_fn tu2_forward_addr()
{
	return &cxx14::forward<movable>;
}

make_rvalue_fn tu2_make_rvalue_addr()
{
	return &cxx14::make_rvalue<movable>;
}

make_rvalue_copy_fn tu2_make_rvalue_copy_addr()
{
	return &cxx14::make_rvalue_copy<movable>;
}

swap_fn tu2_swap_addr()
{
	return &cxx14::swap<movable>;
}

exchange_fn tu2_exchange_addr()
{
	return &cxx14::exchange<movable>;
}

exchange_tag_fn tu2_exchange_tag_addr()
{
	return &cxx14::exchange<movable>;
}

bool tu2_trait_movable_nothrow()
{
	return cxx14::move_traits<movable>::nothrow_move != 0;
}

bool tu2_trait_copyonly_nothrow()
{
	return cxx14::move_traits<move_test_support::copy_only>::nothrow_move != 0;
}

cxx14::tag<link_base> tu2_tag_convert(link_derived& d)
{
	return cxx14::tag<link_base>(cxx14::tag<link_derived>(d));
}

cxx14::tag<link_base> tu2_tag_convert_copy_init(link_derived& d)
{
	cxx14::tag<link_base> t = cxx14::tag<link_derived>(d);
	return t;
}

cxx14::tag<link_derived> tu2_move_derived(link_derived& d)
{
	return cxx14::move(d);
}

cxx14::rvalue<movable> tu2_carrier_steal(movable& src)
{
	return cxx14::rvalue<movable>(src);
}

void tu2_swap_movable(movable& a, movable& b)
{
	cxx14::swap(a, b);
}

movable tu2_exchange_movable(movable& obj, const movable& new_value)
{
	return cxx14::exchange(obj, new_value);
}

cxx14::rvalue<movable> tu2_exchange_tag_movable(
	movable& obj, const cxx14::tag<movable>& new_value)
{
	return cxx14::exchange(obj, new_value);
}

}
