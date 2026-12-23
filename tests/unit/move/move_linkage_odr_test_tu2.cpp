// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 模块 1.1.9 声明与链接（2-TU ODR）单元测试：辅助翻译单元（C++98）。
//
// 与 move_linkage_odr_test.cpp 由 tests/CMakeLists.txt 的 `<stem>_test_*.cpp`
// 自动链接为同一可执行文件（不改 CMake）。只包含公开聚合头
// <cxx14/move/move.hpp> 与共享声明头；不引用 detail/、不写平台/编译器/标准宏。
//
// 本 TU 负责：从另一翻译单元取 inline 函数 / 模板实例化 / 函数局部静态计数器的
// 地址，并对 link_base ← link_derived 的 tag 转换、rvalue 载体窃取、swap/exchange
// 做实际调用；主翻译单元验证与自身取址一致、子对象同址、状态共享。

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
	// 直接初始化：tag<Base>(tag<Derived>) 经单参转换构造，不写第二实参。
	return cxx14::tag<link_base>(cxx14::tag<link_derived>(d));
}

cxx14::tag<link_base> tu2_tag_convert_copy_init(link_derived& d)
{
	// 复制初始化：非 explicit 转换构造，合法单参路径。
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

} // namespace move_linkage_test
