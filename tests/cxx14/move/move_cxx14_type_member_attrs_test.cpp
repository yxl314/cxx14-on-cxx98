// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace move_attrs_test {

struct assign_from_int
{
	int value;
	assign_from_int() : value(0) { }
	assign_from_int& operator=(int next) { value = next; return *this; }
};

struct attributed_base
{
	int value;
	attributed_base(int v = 0) : value(v) { }
	attributed_base(const attributed_base& other) : value(other.value) { }
	attributed_base& operator=(const attributed_base& other)
	{ value = other.value; return *this; }
};

struct attributed_derived : attributed_base
{
	int extra;
	attributed_derived(int v = 0) : attributed_base(v), extra(v + 1) { }
};

struct elem
{
	int value;
	elem() : value(0) { }
	elem(int v) : value(v) { }
	elem(const elem& other) : value(other.value) { }
	elem& operator=(const elem& other) { value = other.value; return *this; }
};

struct copy_only_target
{
	int value;
	copy_only_target() : value(0) { }
	copy_only_target(const copy_only_target& other) : value(other.value) { }
	copy_only_target& operator=(const copy_only_target& other)
	{ value = other.value; return *this; }
};

struct tracked
{
	static int live;
	static int tag_ctor_count;
	static int copy_assign_count;
	static int tag_assign_count;

	int value;

	tracked(int v = 0) : value(v) { ++live; }
	tracked(const tracked& other) : value(other.value) { ++live; }
	tracked(const cxx14::tag<tracked>& marker);
	tracked& operator=(const tracked& other);
	tracked& operator=(const cxx14::tag<tracked>& marker);
	~tracked() { --live; }

	static void reset()
	{
		live = 0;
		tag_ctor_count = 0;
		copy_assign_count = 0;
		tag_assign_count = 0;
	}
	static void reset_counts()
	{
		tag_ctor_count = 0;
		copy_assign_count = 0;
		tag_assign_count = 0;
	}
};

int tracked::live = 0;
int tracked::tag_ctor_count = 0;
int tracked::copy_assign_count = 0;
int tracked::tag_assign_count = 0;

tracked::tracked(const cxx14::tag<tracked>& marker)
	: value(marker.get().value)
{
	marker.get().value = 0;
	++tag_ctor_count;
	++live;
}

tracked& tracked::operator=(const tracked& other)
{
	value = other.value;
	++copy_assign_count;
	return *this;
}

tracked& tracked::operator=(const cxx14::tag<tracked>& marker)
{
	value = marker.get().value;
	marker.get().value = 0;
	++tag_assign_count;
	return *this;
}

}

namespace {

using move_attrs_test::assign_from_int;
using move_attrs_test::attributed_base;
using move_attrs_test::attributed_derived;
using move_attrs_test::copy_only_target;
using move_attrs_test::elem;
using move_attrs_test::tracked;

TEST(MoveTypeMemberAttrs, ExchangeReturnsOldValueAndAssignsNew)
{
	assign_from_int target;
	target.value = 9;
	// C++98 面形态：exchange(T&, const T&)；异型入参（A&/int、int&/long、<int,long>）
	// 属库的 C++11 层，1.1.12 在 c++98 下同样不可调用，故改用同型换入值。
	assign_from_int fresh;
	fresh.value = 7;
	assign_from_int old = cxx14::exchange(target, fresh);
	EXPECT_EQ(9, old.value);
	EXPECT_EQ(7, target.value);

	int number = 3;
	int fresh_number = 5;
	int old_number = cxx14::exchange(number, fresh_number);
	EXPECT_EQ(3, old_number);
	EXPECT_EQ(5, number);
	int explicit_target = 4;
	int fresh_explicit = 9;
	int explicit_old = cxx14::exchange<int>(explicit_target, fresh_explicit);
	EXPECT_EQ(4, explicit_old);
	EXPECT_EQ(9, explicit_target);
	int source = 8;
	int alias_old = cxx14::exchange<int>(explicit_target, source);
	EXPECT_EQ(9, alias_old);
	EXPECT_EQ(8, explicit_target);
	EXPECT_EQ(8, source);

	attributed_derived derived(11);
	attributed_base base(2);
	attributed_base derived_view(11);
	attributed_base old_base = cxx14::exchange(base, derived_view);
	EXPECT_EQ(2, old_base.value);
	EXPECT_EQ(11, base.value);
	EXPECT_EQ(11, derived.value);

	int cells[2] = { 1, 2 };
	int* pointer = cells;
	int* null_pointer = 0;
	int* old_pointer = cxx14::exchange(pointer, null_pointer);
	EXPECT_TRUE(old_pointer == cells);
	EXPECT_TRUE(pointer == 0);
	int* other = cells + 1;
	int* old_other = cxx14::exchange(pointer, other);
	EXPECT_TRUE(old_other == 0);
	EXPECT_TRUE(pointer == cells + 1);

	elem item(4);
	elem old_item = cxx14::exchange(item, {});
	EXPECT_EQ(4, old_item.value);
	EXPECT_EQ(0, item.value);
	elem old_rvalue = cxx14::exchange(item, elem(6));
	EXPECT_EQ(0, old_rvalue.value);
	EXPECT_EQ(6, item.value);
}

TEST(MoveTypeMemberAttrs, GenericExchangeSameTypeCopyAndSelfGuard)
{
	tracked::reset();
	{
		tracked first(3);
		tracked second(4);
		tracked old = cxx14::exchange(first, second);
		EXPECT_EQ(3, old.value);
		EXPECT_EQ(4, first.value);
		EXPECT_EQ(4, second.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(1, tracked::copy_assign_count);
		EXPECT_EQ(0, tracked::tag_assign_count);
		EXPECT_EQ(3, tracked::live);
	}
	EXPECT_EQ(0, tracked::live);

	tracked::reset();
	{
		tracked value(5);
		tracked old = cxx14::exchange(value, static_cast<tracked&&>(value));
		EXPECT_EQ(5, old.value);
		EXPECT_EQ(0, value.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(0, tracked::copy_assign_count);
		EXPECT_EQ(0, tracked::tag_assign_count);
	}
	EXPECT_EQ(0, tracked::live);

	tracked::reset();
	{
		tracked first(1);
		tracked second(2);
		const tracked& const_new = second;
		tracked old = cxx14::exchange(first, const_new);
		EXPECT_EQ(1, old.value);
		EXPECT_EQ(2, first.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(1, tracked::copy_assign_count);
	}
	EXPECT_EQ(0, tracked::live);
}

TEST(MoveTypeMemberAttrs, TagEntryStillOwnsTagArguments)
{
	tracked::reset();
	{
		tracked source(6);
		cxx14::rvalue<tracked> old = cxx14::exchange(source, cxx14::move(source));
		EXPECT_EQ(6, old.get().value);
		EXPECT_EQ(0, source.value);
		// 2.0.0 P5（win11 实测）：返回值拷贝的 NRVO 省略次数是实现定义行为
		// （MSVC /O2 省略计 1，/Od 不 NRVO 计 2）；本用例语义锚点是 old 对
		// tag 实参的所有权（上方 value 断言 + 下方 live 归零），计数只核
		// 「至少一次真实构造」，不核精确省略数。
		EXPECT_GE(tracked::tag_ctor_count, 1);
		EXPECT_EQ(0, tracked::copy_assign_count);
		EXPECT_EQ(0, tracked::tag_assign_count);
	}
	EXPECT_EQ(0, tracked::live);
}

TEST(MoveTypeMemberAttrs, CarrierAndTraitRuntimeSurface)
{
	int raw = 7;
	cxx14::rvalue<int> carrier(raw);
	EXPECT_EQ(7, carrier.get());
	EXPECT_TRUE(&carrier.get() != &raw);
	EXPECT_EQ(7, raw);
	cxx14::rvalue<int> moved(carrier);
	EXPECT_EQ(7, moved.get());
	EXPECT_TRUE(carrier.empty());

	EXPECT_EQ(1, static_cast<int>(cxx14::move_traits<tracked>::nothrow_move));
	EXPECT_EQ(0,
		static_cast<int>(cxx14::move_traits<copy_only_target>::nothrow_move));

}

TEST(MoveTypeMemberAttrs, TagVoidPlaceholderTraitFacts)
{
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<void> >::value);
	EXPECT_FALSE(cxx14::is_rvalue<cxx14::tag<void> >::value);
	EXPECT_EQ(1u, sizeof(cxx14::tag<void>));
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value);
}

}
