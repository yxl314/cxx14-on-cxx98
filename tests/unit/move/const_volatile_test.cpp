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
using move_test_support::copy_only;
using move_test_support::movable;

struct member_holder
{
	int member;
};

enum const_enum { const_enum_one = 1, const_enum_two = 2 };

}

TEST(ConstVolatileMove, TrivialConstObjectMoveCopies)
{
	const int constant_int = 7;
	int copied_int = cxx14::move(constant_int);
	EXPECT_EQ(7, copied_int);
	EXPECT_EQ(7, constant_int);

	const long constant_long = 8L;
	long copied_long = cxx14::move(constant_long);
	EXPECT_EQ(8L, copied_long);

	const const_enum constant_enum = const_enum_two;
	const_enum copied_enum = cxx14::move(constant_enum);
	EXPECT_EQ(const_enum_two, copied_enum);

	int pointee = 9;
	int* const constant_pointer = &pointee;
	int* copied_pointer = cxx14::move(constant_pointer);
	EXPECT_TRUE(copied_pointer == &pointee);

	const int member_holder::* const constant_member_pointer = &member_holder::member;
	const int member_holder::* copied_member_pointer =
		cxx14::move(constant_member_pointer);
	EXPECT_TRUE(copied_member_pointer == &member_holder::member);
}

TEST(ConstVolatileMove, ConstClassObjectDegradesToConstReference)
{
	movable::reset();
	{
		const movable source(3);
		const movable& reference = cxx14::move(source);
		EXPECT_TRUE(&reference == &source);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);

		movable copy(cxx14::move(source));
		EXPECT_EQ(3, copy.value);
		EXPECT_EQ(3, source.value);
		EXPECT_EQ(1, movable::count().copy_ctor);
		EXPECT_EQ(0, movable::count().tag_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(ConstVolatileMove, VolatileObjectDegradesToVolatileReference)
{
	volatile int volatile_int = 5;
	volatile int& volatile_reference = cxx14::move(volatile_int);
	EXPECT_TRUE(&volatile_reference == &volatile_int);
	volatile_reference = 6;
	const int observed = volatile_int;
	EXPECT_EQ(6, observed);

	movable::reset();
	{
		volatile movable source(7);
		volatile movable& reference = cxx14::move(source);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		const int value = reference.value;
		EXPECT_EQ(7, value);
	}
}

TEST(ConstVolatileMove, ConstVolatileObjectKeepsCv)
{
	const volatile int source = 8;
	const volatile int& reference = cxx14::move(source);
	EXPECT_TRUE(&reference == &source);
	const int observed = source;
	EXPECT_EQ(8, observed);

	movable::reset();
	{
		const volatile movable class_source(9);
		const volatile movable& class_reference = cxx14::move(class_source);
		const int value = class_reference.value;
		EXPECT_EQ(9, value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
	}
}

TEST(ConstVolatileMove, ConstVolatileArrayBindingForms)
{
	const int constant_array[2] = { 1, 2 };
	const int (&constant_reference)[2] = cxx14::move(constant_array);
	EXPECT_TRUE(&constant_reference[0] == &constant_array[0]);
	EXPECT_EQ(2, constant_reference[1]);

	volatile int volatile_array[2] = { 3, 4 };
	volatile int (&volatile_reference)[2] = cxx14::move(volatile_array);
	volatile_reference[0] = 30;
	const int observed = volatile_array[0];
	EXPECT_EQ(30, observed);

	const volatile int const_volatile_array[2] = { 5, 6 };
	const volatile int (&const_volatile_reference)[2] =
		cxx14::move(const_volatile_array);
	EXPECT_TRUE(&const_volatile_reference[1] == &const_volatile_array[1]);
	EXPECT_EQ(6, const_volatile_reference[1]);
}

TEST(ConstVolatileMove, MoveIfNoexceptConstObjectUsesCopyFallback)
{
	EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<const movable>::nothrow_move));
	EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<const copy_only>::nothrow_move));

	movable::reset();
	{
		const movable source(11);
		const movable& reference = cxx14::move_if_noexcept(source);
		EXPECT_TRUE(&reference == &source);

		movable copy(cxx14::move_if_noexcept(source));
		EXPECT_EQ(11, copy.value);
		EXPECT_EQ(11, source.value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(1, movable::count().copy_ctor);
	}
	EXPECT_EQ(0, movable::count().live);

	const int constant_int = 12;
	int copied_int = cxx14::move_if_noexcept(constant_int);
	EXPECT_EQ(12, copied_int);
}

TEST(ConstVolatileMove, ForwardConstObjectAsConstReference)
{
	const int constant_int = 13;
	const int& forwarded_int = cxx14::fwd(constant_int);
	const int& explicit_forwarded_int = cxx14::forward(constant_int);
	EXPECT_TRUE(&forwarded_int == &constant_int);
	EXPECT_TRUE(&explicit_forwarded_int == &constant_int);

	movable::reset();
	{
		const movable source(14);
		const movable& forwarded_resource = cxx14::fwd(source);
		const movable& explicit_forwarded_resource = cxx14::forward(source);
		EXPECT_TRUE(&forwarded_resource == &source);
		EXPECT_TRUE(&explicit_forwarded_resource == &source);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(ConstVolatileMove, ConstTagSemanticsAndReferenceNormalization)
{
	int value = 21;
	cxx14::tag<int> marked(value);
	const cxx14::tag<int>& read_only_view = marked;
	read_only_view.get() = 22;
	EXPECT_EQ(22, value);

	const int constant_value = 23;
	cxx14::tag<const int> const_marked(constant_value);
	const cxx14::tag<const int>& const_view = const_marked;
	const int& const_reference = const_view.get();
	EXPECT_TRUE(&const_reference == &constant_value);

	const int referenced_const = 24;
	volatile int referenced_volatile = 25;
	const volatile int referenced_const_volatile = 26;
	cxx14::tag<const int&> const_reference_tag(referenced_const);
	cxx14::tag<volatile int&> volatile_reference_tag(referenced_volatile);
	cxx14::tag<const volatile int&> const_volatile_reference_tag(
		referenced_const_volatile);
	EXPECT_EQ(24, const_reference_tag.get());
	volatile_reference_tag.get() = 250;
	const int observed_volatile = referenced_volatile;
	EXPECT_EQ(250, observed_volatile);
	EXPECT_EQ(26, const_volatile_reference_tag.get());

	cxx14::tag<int> idempotent = cxx14::move(read_only_view);
	EXPECT_EQ(22, idempotent.get());
	EXPECT_EQ(22, value);
}

TEST(ConstVolatileMove, ConstRvalueCarrierSemantics)
{
	movable::reset();
	{
		movable source(31);
		cxx14::rvalue<movable> carrier(cxx14::move(source));
		const cxx14::rvalue<movable>& const_carrier = carrier;
		EXPECT_FALSE(const_carrier.empty());
		EXPECT_EQ(31, const_carrier.get().value);

		cxx14::rvalue<movable> transferred(const_carrier);
		EXPECT_TRUE(carrier.empty());
		EXPECT_FALSE(transferred.empty());

		cxx14::tag<movable> deferred = cxx14::move(transferred);
		EXPECT_EQ(31, deferred.get().value);
		EXPECT_FALSE(transferred.empty());

		movable target(deferred);
		EXPECT_EQ(31, target.value);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(ConstVolatileMove, ExchangeAcceptsConstNewValue)
{
	int value = 41;
	const int const_new_value = 42;
	int previous = cxx14::exchange(value, const_new_value);
	EXPECT_EQ(41, previous);
	EXPECT_EQ(42, value);

	movable::reset();
	{
		movable target(43);
		const movable const_new_resource(44);
		movable previous_resource(cxx14::exchange(target, const_new_resource));
		EXPECT_EQ(43, previous_resource.value);
		EXPECT_EQ(44, target.value);
	}
	EXPECT_EQ(0, movable::count().live);

	movable::reset();
	{
		movable destination(45);
		movable source(46);
		cxx14::tag<movable> new_tag(cxx14::move(source));
		const cxx14::tag<movable>& const_new_tag = new_tag;
		cxx14::rvalue<movable> old_value =
			cxx14::exchange(destination, const_new_tag);
		EXPECT_EQ(45, old_value.get().value);
		EXPECT_EQ(46, destination.value);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(ConstVolatileMove, CvQualifiedCarrierTraits)
{
	EXPECT_TRUE((cxx14::is_tag<const cxx14::tag<int> >::value));
	EXPECT_TRUE((cxx14::is_tag<volatile cxx14::tag<int> >::value));
	EXPECT_TRUE((cxx14::is_tag<const volatile cxx14::tag<int> >::value));
	EXPECT_TRUE((cxx14::is_tag<const cxx14::rvalue<int> >::value));
	EXPECT_TRUE((cxx14::is_rvalue<const cxx14::rvalue<int> >::value));
	EXPECT_TRUE((cxx14::is_rvalue<volatile cxx14::rvalue<int> >::value));
	EXPECT_FALSE((cxx14::is_tag<int>::value));
	EXPECT_FALSE((cxx14::is_tag<cxx14::tag<int>&>::value));
	EXPECT_FALSE((cxx14::is_rvalue<cxx14::rvalue<int>&>::value));
	EXPECT_FALSE((cxx14::is_rvalue<cxx14::tag<int> >::value));
}
