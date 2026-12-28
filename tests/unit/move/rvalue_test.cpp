// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdlib>
#include <new>

#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/move/support_move_types.hpp"

unsigned long rvalue_test_new_calls();

namespace
{
	struct wide_storage
	{
		long double value;
	};
}

namespace
{

using move_test_support::all_constructions_destroyed;
using move_test_support::copy_only;
using move_test_support::movable;

}

TEST(MoveRvalue, LvalueConstructorSteals)
{
	movable::reset();
	{
		movable source(9);
		cxx14::rvalue<movable> carrier(source);
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(9, carrier.get().value);
		EXPECT_EQ(1, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(2, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveRvalue, TagConstructorTransfers)
{
	movable::reset();
	{
		movable source(4);
		cxx14::rvalue<movable> carrier = cxx14::move(source);
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(4, carrier.get().value);
		EXPECT_EQ(1, movable::count().tag_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveRvalue, CopyConstructorTransfersOwnership)
{
	movable::reset();
	{
		movable source(4);
		cxx14::rvalue<movable> first(source);
		cxx14::rvalue<movable> second(first);
		EXPECT_TRUE(first.empty());
		EXPECT_FALSE(second.empty());
		EXPECT_EQ(4, second.get().value);
		EXPECT_EQ(2, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);

	cxx14::rvalue<movable> empty_carrier(static_cast<movable*>(0));
	cxx14::rvalue<movable> copy_of_empty(empty_carrier);
	EXPECT_TRUE(empty_carrier.empty());
	EXPECT_TRUE(copy_of_empty.empty());
}

TEST(MoveRvalue, CopyAssignmentTransfersAndSelfAssignmentIsNoop)
{
	movable::reset();
	{
		movable first(1);
		movable second(2);
		cxx14::rvalue<movable> first_carrier(first);
		cxx14::rvalue<movable> second_carrier(second);

		first_carrier = second_carrier;
		EXPECT_FALSE(first_carrier.empty());
		EXPECT_TRUE(second_carrier.empty());
		EXPECT_EQ(2, first_carrier.get().value);

		cxx14::rvalue<movable> &self = first_carrier;
		first_carrier = self;
		EXPECT_FALSE(first_carrier.empty());
		EXPECT_EQ(2, first_carrier.get().value);

		cxx14::rvalue<movable> empty_carrier(static_cast<movable*>(0));
		first_carrier = empty_carrier;
		EXPECT_TRUE(first_carrier.empty());
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveRvalue, HeapPointerConstructorStealsAndRecyclesShell)
{
	movable::reset();
	{
		cxx14::rvalue<movable> carrier(new movable(8));
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(8, carrier.get().value);
		EXPECT_EQ(1, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));

	cxx14::rvalue<movable> null_carrier(static_cast<movable*>(0));
	EXPECT_TRUE(null_carrier.empty());
	EXPECT_TRUE(null_carrier.release() == 0);
}

TEST(MoveRvalue, ReleaseMovesBackToHeap)
{
	movable::reset();
	{
		movable source(5);
		cxx14::rvalue<movable> carrier(source);
		movable* heap_object = carrier.release();
		EXPECT_TRUE(carrier.empty());
		EXPECT_TRUE(heap_object != 0);
		EXPECT_EQ(5, heap_object->value);
		delete heap_object;
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveRvalue, MakeRvalueFactories)
{
	movable::reset();
	{
		cxx14::rvalue<movable> from_heap = cxx14::make_rvalue(new movable(1));
		EXPECT_FALSE(from_heap.empty());
		EXPECT_EQ(1, from_heap.get().value);

		cxx14::rvalue<movable> from_null =
			cxx14::make_rvalue(static_cast<movable*>(0));
		EXPECT_TRUE(from_null.empty());

		movable source(2);
		cxx14::rvalue<movable> copied = cxx14::make_rvalue_copy(source);
		EXPECT_FALSE(copied.empty());
		EXPECT_EQ(2, copied.get().value);
		EXPECT_EQ(2, source.value);
		EXPECT_EQ(1, movable::count().copy_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveRvalue, CopyOnlyTypeUsesCopyFallbackProtocol)
{
	copy_only::reset();
	{
		copy_only source(6);
		cxx14::rvalue<copy_only> carrier(source);
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(6, carrier.get().value);
		EXPECT_EQ(1, copy_only::count().copy_ctor);

		copy_only* heap_object = carrier.release();
		EXPECT_TRUE(carrier.empty());
		EXPECT_TRUE(heap_object != 0);
		EXPECT_EQ(6, heap_object->value);
		delete heap_object;
	}
	EXPECT_EQ(0, copy_only::count().live);
	EXPECT_TRUE(all_constructions_destroyed(copy_only::count()));
}

TEST(MoveRvalue, UnconsumedCarrierRecyclesStoredObject)
{
	movable::reset();
	{
		movable source(1);
		{
			cxx14::rvalue<movable> carrier(source);
			EXPECT_EQ(2, movable::count().live);
		}
		EXPECT_EQ(1, movable::count().live);
		EXPECT_EQ(1, movable::count().dtor);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveRvalue, InPlaceStorageIsAlignedAndAllocatesNothing)
{
	wide_storage wide;
	wide.value = 1.5L;

	const unsigned long new_calls_before = rvalue_test_new_calls();
	std::size_t address = 0;
	long double observed = 0.0L;
	{
		cxx14::rvalue<wide_storage> carrier(wide);
		address = reinterpret_cast<std::size_t>(&carrier.get());
		observed = carrier.get().value;
	}
	const unsigned long new_calls_after = rvalue_test_new_calls();

	EXPECT_EQ(0u, address % cxx14::alignment_of<wide_storage>::value);
	EXPECT_EQ(1.5L, observed);
	EXPECT_EQ(new_calls_before, new_calls_after);

	cxx14::rvalue<wide_storage> releaser(wide);
	const wide_storage* in_place = &releaser.get();
	wide_storage* heap_object = releaser.release();
	EXPECT_TRUE(heap_object != 0);
	EXPECT_TRUE(static_cast<const void*>(heap_object)
	            != static_cast<const void*>(in_place));
	EXPECT_EQ(1.5L, heap_object->value);
	delete heap_object;
}
