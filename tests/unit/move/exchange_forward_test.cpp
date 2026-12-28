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
using move_test_support::tag_ctor_copy_assign;

struct move_only
{
	int value;

	explicit move_only(int v = 0) : value(v) { }
	move_only(const cxx14::tag<move_only>& other) : value(other.get().value)
	{
		other.get().value = 0;
	}
	move_only& operator=(const cxx14::tag<move_only>& other)
	{
		value = other.get().value;
		other.get().value = 0;
		return *this;
	}

private:
	move_only(const move_only&);
	move_only& operator=(const move_only&);
};

struct throwing_assign
{
	int value;

	explicit throwing_assign(int v = 0) : value(v) { }
	throwing_assign(const cxx14::tag<throwing_assign>& other)
		: value(other.get().value)
	{
		other.get().value = 0;
	}
	throwing_assign(const throwing_assign& other) : value(other.value) { }
	throwing_assign& operator=(const cxx14::tag<throwing_assign>&)
	{
		throw 41;
	}
	throwing_assign& operator=(const throwing_assign&)
	{
		throw 42;
	}
	~throwing_assign() { }
};

cxx14::rvalue<movable> make_movable(int value)
{
	movable local(value);
	return cxx14::rvalue<movable>(local);
}

}

TEST(MoveExchangeForward, CopyEntryReturnsOldValueAndAssignsNew)
{
	int value = 1;
	const int old_value = cxx14::exchange(value, 2);
	EXPECT_EQ(1, old_value);
	EXPECT_EQ(2, value);
}

TEST(MoveExchangeForward, CopyEntryUsesCopyForCopyOnlyType)
{
	copy_only::reset();
	{
		copy_only object(1);
		copy_only replacement(2);

		copy_only old_value = cxx14::exchange(object, replacement);
		EXPECT_EQ(1, old_value.value);
		EXPECT_EQ(2, object.value);
		EXPECT_EQ(2, replacement.value);
		EXPECT_TRUE(copy_only::count().copy_ctor >= 1);
		EXPECT_EQ(1, copy_only::count().copy_assign);
	}
	EXPECT_EQ(0, copy_only::count().live);
	EXPECT_TRUE(all_constructions_destroyed(copy_only::count()));
}

TEST(MoveExchangeForward, CopyEntrySelfExchangeSkipsSelfAssign)
{
	movable::reset();
	{
		movable object(3);
		movable returned = cxx14::exchange(object, object);
		EXPECT_EQ(3, returned.value);
		EXPECT_EQ(0, movable::count().copy_assign);
		EXPECT_EQ(0, movable::count().tag_assign);
		EXPECT_EQ(1, movable::count().tag_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveExchangeForward, TagEntryMovesOldIntoCarrier)
{
	movable::reset();
	{
		movable object(5);
		movable replacement(6);

		cxx14::rvalue<movable> old_value =
			cxx14::exchange(object, cxx14::move(replacement));

		EXPECT_FALSE(old_value.empty());
		EXPECT_EQ(5, old_value.get().value);
		EXPECT_EQ(6, object.value);
		EXPECT_EQ(1, movable::count().tag_assign);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveExchangeForward, TagEntryTagAssignMovesSource)
{
	movable::reset();
	{
		movable object(7);
		movable replacement(8);

		cxx14::rvalue<movable> old_value =
			cxx14::exchange(object, cxx14::move(replacement));
		EXPECT_EQ(7, old_value.get().value);
		EXPECT_EQ(8, object.value);
		EXPECT_EQ(1, movable::count().tag_assign);
		EXPECT_EQ(0, movable::count().copy_assign);

		replacement = movable(9);
		EXPECT_EQ(9, replacement.value);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveExchangeForward, TagEntryCopyAssignFallbackKeepsSource)
{
	tag_ctor_copy_assign::reset();
	{
		tag_ctor_copy_assign object(1);
		tag_ctor_copy_assign replacement(2);

		cxx14::rvalue<tag_ctor_copy_assign> old_value =
			cxx14::exchange(object, cxx14::move(replacement));

		EXPECT_EQ(1, old_value.get().value);
		EXPECT_EQ(2, object.value);
		EXPECT_EQ(2, replacement.value);
		EXPECT_EQ(1, tag_ctor_copy_assign::count().copy_assign);
		EXPECT_EQ(0, tag_ctor_copy_assign::count().tag_assign);
	}
	EXPECT_EQ(0, tag_ctor_copy_assign::count().live);
}

TEST(MoveExchangeForward, TagEntryAssignmentThrowPropagates)
{
	throwing_assign object(1);
	throwing_assign replacement(2);
	try
	{
		cxx14::rvalue<throwing_assign> old_value =
			cxx14::exchange(object, cxx14::move(replacement));
		(void)old_value;
		ADD_FAILURE() << "tag 入口的新值赋值异常应传播";
	}
	catch (int error)
	{
		EXPECT_EQ(41, error);
	}
}

TEST(MoveExchangeForward, CopyEntryAssignmentThrowPropagates)
{
	throwing_assign object(3);
	throwing_assign replacement(4);
	try
	{
		throwing_assign old_value = cxx14::exchange(object, replacement);
		(void)old_value;
		ADD_FAILURE() << "拷贝入口的新值赋值异常应传播";
	}
	catch (int error)
	{
		EXPECT_EQ(42, error);
	}
}

TEST(MoveExchangeForward, TagEntrySelfExchangeOnlyExtractsOld)
{
	movable::reset();
	{
		movable object(9);
		cxx14::rvalue<movable> old_value =
			cxx14::exchange(object, cxx14::move(object));

		EXPECT_EQ(9, old_value.get().value);
		EXPECT_EQ(0, movable::count().tag_assign);
		EXPECT_EQ(0, movable::count().copy_assign);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveExchangeForward, TagEntryWithMoveOnlyValueUsesCarrier)
{
	move_only object(4);
	move_only replacement(5);

	cxx14::rvalue<move_only> old_value =
		cxx14::exchange(object, cxx14::move(replacement));
	EXPECT_FALSE(old_value.empty());
	EXPECT_EQ(4, old_value.get().value);
	EXPECT_EQ(5, object.value);
}

TEST(MoveExchangeForward, TagAndRvalueFormsReturnTag)
{
	movable::reset();
	{
		movable source(1);

		cxx14::tag<movable> forwarded_tag =
			cxx14::fwd(cxx14::move(source));
		EXPECT_EQ(1, forwarded_tag.get().value);
		cxx14::tag<movable> explicit_tag =
			cxx14::forward<movable>(cxx14::move(source));
		EXPECT_EQ(1, explicit_tag.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(1, movable::count().live);

		cxx14::rvalue<movable> carrier = cxx14::move(source);
		cxx14::tag<movable> from_carrier = cxx14::fwd(carrier);
		EXPECT_EQ(1, from_carrier.get().value);
		cxx14::tag<movable> explicit_from_carrier =
			cxx14::forward<movable>(carrier);
		EXPECT_EQ(1, explicit_from_carrier.get().value);
		EXPECT_FALSE(carrier.empty());
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveExchangeForward, PlainLvalueForwardsAsConstReference)
{
	movable::reset();
	int value = 3;
	const int& forwarded_int = cxx14::fwd(value);
	EXPECT_TRUE(&forwarded_int == &value);
	const int& explicit_int = cxx14::forward(value);
	EXPECT_TRUE(&explicit_int == &value);

	movable resource(4);
	const movable& forwarded_resource = cxx14::fwd(resource);
	EXPECT_TRUE(&forwarded_resource == &resource);
	EXPECT_EQ(0, movable::count().tag_ctor);
	EXPECT_EQ(0, movable::count().copy_ctor);
	EXPECT_EQ(4, resource.value);
}

TEST(MoveExchangeForward, SingleHopFactoryFromMove)
{
	movable::reset();
	{
		movable first(cxx14::move(make_movable(6)));
		EXPECT_EQ(6, first.value);

		movable second(cxx14::fwd(make_movable(7)));
		EXPECT_EQ(7, second.value);

		movable third(cxx14::forward(make_movable(8)));
		EXPECT_EQ(8, third.value);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}
