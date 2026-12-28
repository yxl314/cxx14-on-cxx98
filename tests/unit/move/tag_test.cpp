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
using move_test_support::counters;
using move_test_support::movable;

struct null_handle
{
	int value;
	null_handle* operator&() { return 0; }
};

struct proxy_handle
{
	int value;

	static proxy_handle* decoy()
	{
		static proxy_handle buffer;
		static proxy_handle* address = 0;
		if (address == 0)
		{
			address = reinterpret_cast<proxy_handle*>(
				&reinterpret_cast<char&>(buffer));
		}
		return address;
	}

	proxy_handle* operator&() { return decoy(); }
};

struct const_only_handle
{
	int value;
	const const_only_handle* operator&() const { return 0; }
};

}

TEST(MoveTag, ConstructGetAndWriteThrough)
{
	int value = 7;
	cxx14::tag<int> marked(value);
	EXPECT_EQ(7, marked.get());
	marked.get() = 11;
	EXPECT_EQ(11, value);

	const cxx14::tag<int>& read_only_view = marked;
	read_only_view.get() = 13;
	EXPECT_EQ(13, value);
}

TEST(MoveTag, MarkingDoesNotOwnOrTransfer)
{
	movable::reset();
	{
		movable source(3);
		cxx14::tag<movable> marked = cxx14::move(source);
		EXPECT_EQ(3, marked.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(1, movable::count().live);
		marked.get().value = 5;
		EXPECT_EQ(5, source.value);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveTag, AddressOfBypassesNullReturningOperatorAddress)
{
	null_handle handle;
	handle.value = 1;
	cxx14::move(handle).get().value = 2;
	EXPECT_EQ(2, handle.value);
}

TEST(MoveTag, AddressOfBypassesProxyReturningOperatorAddress)
{
	proxy_handle handle;
	handle.value = 1;
	proxy_handle* decoy = &handle;
	decoy->value = 100;

	cxx14::move(handle).get().value = 2;

	EXPECT_EQ(2, handle.value);
	EXPECT_EQ(100, decoy->value);
}

TEST(MoveTag, AddressOfBypassesConstOnlyOperatorAddress)
{
	const_only_handle handle;
	handle.value = 4;
	cxx14::move(handle).get().value = 6;
	EXPECT_EQ(6, handle.value);
}

TEST(MoveTag, AddressOfBypassIsObservableThroughWritingTarget)
{
	int first = 1;
	int second = 2;
	cxx14::tag<int> first_tag(first);
	cxx14::tag<int> second_tag(second);
	first_tag.get() = second_tag.get();
	EXPECT_EQ(2, first);
	EXPECT_EQ(2, second);
}

TEST(MoveTag, ReferenceTagNormalization)
{
	int value = 1;
	cxx14::tag<int&> int_tag(value);
	EXPECT_EQ(1, int_tag.get());
	int_tag.get() = 2;
	EXPECT_EQ(2, value);

	const int const_value = 3;
	cxx14::tag<const int&> const_int_tag(const_value);
	EXPECT_EQ(3, const_int_tag.get());

	movable resource(4);
	cxx14::tag<movable&> resource_tag(resource);
	resource_tag.get().value = 5;
	EXPECT_EQ(5, resource.value);
	EXPECT_EQ(0, movable::count().tag_ctor);
}

TEST(MoveTag, IsTagAndIsRvalueTraits)
{
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<const cxx14::tag<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<volatile cxx14::tag<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<cxx14::rvalue<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<const cxx14::rvalue<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<void> >::value);

	EXPECT_FALSE(cxx14::is_tag<int>::value);
	EXPECT_FALSE(cxx14::is_tag<movable>::value);
	EXPECT_FALSE(cxx14::is_tag<cxx14::tag<int>&>::value);
	EXPECT_FALSE(cxx14::is_tag<const cxx14::rvalue<int>&>::value);

	EXPECT_TRUE(cxx14::is_rvalue<cxx14::rvalue<int> >::value);
	EXPECT_TRUE(cxx14::is_rvalue<const cxx14::rvalue<int> >::value);

	EXPECT_FALSE(cxx14::is_rvalue<cxx14::tag<int> >::value);
	EXPECT_FALSE(cxx14::is_rvalue<int>::value);
	EXPECT_FALSE(cxx14::is_rvalue<cxx14::rvalue<int>&>::value);
}

TEST(MoveTag, ExplicitTagConstructionIsPureBorrow)
{
	movable::reset();
	{
		movable source(7);
		const cxx14::tag<movable> borrowed(source);
		EXPECT_EQ(7, borrowed.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(1, movable::count().live);

		cxx14::tag<movable> from_move = cxx14::move(source);
		EXPECT_EQ(7, from_move.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveTag, BorrowLifetimeConfinedToFullExpression)
{
	movable::reset();
	{
		movable source(2);
		movable target(cxx14::move(source));
		EXPECT_EQ(2, target.value);
		EXPECT_EQ(2, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));

	{
		movable source(3);
		cxx14::rvalue<movable> carrier = cxx14::move(source);
		EXPECT_FALSE(carrier.empty());
		movable target(cxx14::move(carrier));
		EXPECT_EQ(3, target.value);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveTag, MovedFromSourceStaysDestructibleAndAssignable)
{
	movable::reset();
	{
		movable source(5);
		movable target(cxx14::move(source));
		EXPECT_EQ(5, target.value);

		source = movable(6);
		EXPECT_EQ(6, source.value);
		EXPECT_EQ(2, movable::count().live);

		movable second_target(cxx14::move(source));
		EXPECT_EQ(6, second_target.value);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}
