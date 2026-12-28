// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace
{

using move_test_support::all_constructions_destroyed;
using move_test_support::movable;

enum test_color { color_red, color_green, color_blue };

struct member_holder
{
	int member;
	int other;
};

union union_value
{
	int integer;
	double real;
};

int identity(int value) { return value; }

}

TEST(MoveEntries, TrivialTypesReturnIndependentCopy)
{
	int number = 5;
	int number_copy = cxx14::move(number);
	EXPECT_EQ(5, number_copy);
	EXPECT_EQ(5, number);
	number_copy = 6;
	EXPECT_EQ(5, number);

	double real = 1.5;
	EXPECT_EQ(1.5, cxx14::move(real));
	EXPECT_EQ(1.5, real);

	int* pointer = &number;
	int* pointer_copy = cxx14::move(pointer);
	EXPECT_TRUE(pointer_copy == pointer);

	test_color color = color_green;
	EXPECT_EQ(color_green, cxx14::move(color));

	int member_holder::* member_pointer = &member_holder::member;
	int member_holder::* member_pointer_copy = cxx14::move(member_pointer);
	EXPECT_TRUE(member_pointer_copy == member_pointer);

	int (*function_pointer)(int) = &identity;
	int (*function_pointer_copy)(int) = cxx14::move(function_pointer);
	EXPECT_TRUE(function_pointer_copy == function_pointer);
	EXPECT_EQ(7, function_pointer_copy(7));
}

TEST(MoveEntries, NonTrivialLvalueReturnsTag)
{
	movable::reset();
	{
		movable source(4);
		cxx14::tag<movable> marked = cxx14::move(source);
		EXPECT_EQ(4, marked.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(1, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveEntries, UnionLvalueReturnsTag)
{
	union_value value;
	value.integer = 7;
	cxx14::tag<union_value> marked = cxx14::move(value);
	EXPECT_EQ(7, marked.get().integer);
	marked.get().integer = 8;
	EXPECT_EQ(8, value.integer);
}

TEST(MoveEntries, TagIsIdempotent)
{
	movable::reset();
	{
		movable source(1);
		cxx14::tag<movable> first = cxx14::move(source);
		cxx14::tag<movable> second = cxx14::move(first);
		EXPECT_EQ(1, second.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(1, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveEntries, RvalueCarrierConvertsToTagDeferringTransfer)
{
	movable::reset();
	{
		movable source(2);
		cxx14::rvalue<movable> carrier = cxx14::move(source);
		const int live_before = static_cast<int>(movable::count().live);

		cxx14::tag<movable> marked = cxx14::move(carrier);
		EXPECT_EQ(2, marked.get().value);
		EXPECT_EQ(live_before, movable::count().live);
		EXPECT_FALSE(carrier.empty());

		movable target(marked);
		EXPECT_EQ(2, target.value);
		EXPECT_FALSE(carrier.empty());
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveEntries, ArraysAreNoOpsInAllCvForms)
{
	int plain[3] = { 1, 2, 3 };
	int (&plain_reference)[3] = cxx14::move(plain);
	EXPECT_TRUE(&plain[0] == &plain_reference[0]);
	EXPECT_EQ(2, plain_reference[1]);
	plain_reference[1] = 20;
	EXPECT_EQ(20, plain[1]);

	const int constant[2] = { 4, 5 };
	const int (&constant_reference)[2] = cxx14::move(constant);
	EXPECT_TRUE(&constant[0] == &constant_reference[0]);
	EXPECT_EQ(5, constant_reference[1]);

	volatile int volatile_array[2] = { 6, 7 };
	volatile int (&volatile_reference)[2] = cxx14::move(volatile_array);
	volatile_reference[0] = 60;
	const int observed_volatile = volatile_array[0];
	EXPECT_EQ(60, observed_volatile);

	const volatile int const_volatile_array[2] = { 8, 9 };
	const volatile int (&const_volatile_reference)[2] =
		cxx14::move(const_volatile_array);
	EXPECT_TRUE(&const_volatile_array[0] == &const_volatile_reference[0]);
	EXPECT_EQ(9, const_volatile_reference[1]);
}

TEST(MoveEntries, ConstLvalueDegradesToConstReference)
{
	movable::reset();
	{
		const movable source(3);
		const movable& reference = cxx14::move(source);
		EXPECT_TRUE(&reference == &source);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(0, movable::count().tag_ctor);

		movable copy(cxx14::move(source));
		EXPECT_EQ(1, movable::count().copy_ctor);
		EXPECT_EQ(3, copy.value);
		EXPECT_EQ(3, source.value);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveEntries, VolatileLvalueDegradesToVolatileReference)
{
	volatile int raw = 4;
	volatile int& raw_reference = cxx14::move(raw);
	raw_reference = 5;
	const int observed_raw = raw;
	EXPECT_EQ(5, observed_raw);
	EXPECT_TRUE(&raw_reference == &raw);

	movable::reset();
	{
		volatile movable source(6);
		volatile movable& reference = cxx14::move(source);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_TRUE(&reference == &source);
	}
}

TEST(MoveEntries, FunctionLvalueIsNoOp)
{
	int (&reference)(int) = cxx14::move(identity);
	EXPECT_TRUE(&reference == &identity);
	EXPECT_EQ(20, reference(20));
}
