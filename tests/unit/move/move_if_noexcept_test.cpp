// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/move/support_move_types.hpp"

namespace
{

using move_test_support::copy_only;
using move_test_support::counters;
using move_test_support::movable;
using move_test_support::zero_counters;

struct throwing_move
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit throwing_move(int v = 0) : value(v)
	{
		++count().default_ctor;
		++count().live;
	}
	throwing_move(const cxx14::tag<throwing_move>& other) : value(other.get().value)
	{
		++count().tag_ctor;
		other.get().value = 0;
		++count().live;
	}
	throwing_move& operator=(const cxx14::tag<throwing_move>& other)
	{
		++count().tag_assign;
		value = other.get().value;
		other.get().value = 0;
		return *this;
	}
	throwing_move(const throwing_move& other) : value(other.value)
	{
		++count().copy_ctor;
		++count().live;
	}
	throwing_move& operator=(const throwing_move& other)
	{
		++count().copy_assign;
		value = other.value;
		return *this;
	}
	~throwing_move()
	{
		--count().live;
		++count().dtor;
	}
};

struct custom_protocol
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit custom_protocol(int v = 0) : value(v)
	{
		++count().default_ctor;
		++count().live;
	}
	~custom_protocol()
	{
		--count().live;
		++count().dtor;
	}

private:
	custom_protocol(const custom_protocol&);
	custom_protocol& operator=(const custom_protocol&);
};

struct optimistic_copy
{
	int value;

	explicit optimistic_copy(int v = 0) : value(v) { }
	optimistic_copy(const optimistic_copy& other) : value(other.value) { }
	optimistic_copy& operator=(const optimistic_copy& other)
	{
		value = other.value;
		return *this;
	}
};

}

namespace cxx14
{

template<>
struct move_traits<throwing_move> : move_traits_base<throwing_move>
{
	enum { nothrow_move = 0 };
};

template<>
struct move_traits<custom_protocol>
{
	enum { nothrow_move = 1 };

	static void steal_from(custom_protocol* destination, custom_protocol& source)
	{
		::new (static_cast<void*>(destination)) custom_protocol(source.value);
		source.value = 0;
	}

	static void destroy(custom_protocol* object) { object->~custom_protocol(); }

	static custom_protocol* move_to_heap(custom_protocol& source)
	{
		custom_protocol* heap_object = new custom_protocol(source.value);
		source.value = 0;
		return heap_object;
	}
};

template<>
struct move_traits<optimistic_copy> : move_traits_base<optimistic_copy>
{
	enum { nothrow_move = 1 };
};

}

TEST(MoveIfNoexcept, DefaultStealAndDestroyAndMoveToHeap)
{
	typedef cxx14::aligned_storage<sizeof(movable),
		cxx14::alignment_of<movable>::value>::type movable_storage;

	movable::reset();
	{
		movable source(1);
		movable_storage storage;
		movable* slot = reinterpret_cast<movable*>(&storage);

		cxx14::move_traits<movable>::steal_from(slot, source);
		EXPECT_EQ(1, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(1, slot->value);

		cxx14::move_traits<movable>::destroy(slot);
		EXPECT_EQ(1, movable::count().dtor);

		movable* heap_object = cxx14::move_traits<movable>::move_to_heap(source);
		EXPECT_TRUE(heap_object != 0);
		delete heap_object;
	}
	EXPECT_EQ(0, movable::count().live);

	typedef cxx14::aligned_storage<sizeof(copy_only),
		cxx14::alignment_of<copy_only>::value>::type copy_only_storage;

	copy_only::reset();
	{
		copy_only source(2);
		copy_only_storage storage;
		copy_only* slot = reinterpret_cast<copy_only*>(&storage);

		cxx14::move_traits<copy_only>::steal_from(slot, source);
		EXPECT_EQ(1, copy_only::count().copy_ctor);
		EXPECT_EQ(2, slot->value);

		cxx14::move_traits<copy_only>::destroy(slot);
		copy_only* heap_object = cxx14::move_traits<copy_only>::move_to_heap(source);
		EXPECT_TRUE(heap_object != 0);
		delete heap_object;
	}
	EXPECT_EQ(0, copy_only::count().live);
}

TEST(MoveIfNoexcept, MoveTraitsDefaultsDeriveFromBase)
{
	EXPECT_EQ(1, static_cast<int>(cxx14::move_traits<movable>::nothrow_move));
	EXPECT_EQ(1, static_cast<int>(cxx14::move_traits_base<movable>::nothrow_move));
	EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<copy_only>::nothrow_move));
	EXPECT_EQ(0, static_cast<int>(cxx14::move_traits_base<copy_only>::nothrow_move));
	EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<throwing_move>::nothrow_move));
	EXPECT_EQ(1, static_cast<int>(cxx14::move_traits<custom_protocol>::nothrow_move));
}

TEST(MoveIfNoexcept, CustomProtocolUsedByCarrier)
{
	custom_protocol::reset();
	{
		custom_protocol source(7);
		cxx14::rvalue<custom_protocol> carrier(source);
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(7, carrier.get().value);
		EXPECT_EQ(2, custom_protocol::count().live);

		cxx14::rvalue<custom_protocol> transferred(carrier);
		EXPECT_TRUE(carrier.empty());
		EXPECT_FALSE(transferred.empty());
		EXPECT_EQ(7, transferred.get().value);
		EXPECT_EQ(2, custom_protocol::count().live);

		custom_protocol* heap_object = transferred.release();
		EXPECT_EQ(7, heap_object->value);
		delete heap_object;
	}
	EXPECT_EQ(0, custom_protocol::count().live);
}

TEST(MoveIfNoexcept, NothrowMoveReturnsTagBranch)
{
	movable::reset();
	{
		movable source(2);
		cxx14::tag<movable> marked = cxx14::move_if_noexcept(source);
		EXPECT_EQ(2, marked.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(1, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);
}

TEST(MoveIfNoexcept, CopyFallbackReturnsConstReference)
{
	copy_only::reset();
	{
		copy_only source(3);
		const copy_only& reference = cxx14::move_if_noexcept(source);
		EXPECT_TRUE(&reference == &source);
		EXPECT_EQ(0, copy_only::count().copy_ctor);

		copy_only copy(cxx14::move_if_noexcept(source));
		EXPECT_EQ(1, copy_only::count().copy_ctor);
		EXPECT_EQ(3, copy.value);
		EXPECT_EQ(3, source.value);
	}
	EXPECT_EQ(0, copy_only::count().live);
}

TEST(MoveIfNoexcept, CustomNothrowMoveZeroForcesCopyFallback)
{
	throwing_move::reset();
	{
		throwing_move source(4);
		const throwing_move& reference = cxx14::move_if_noexcept(source);
		EXPECT_TRUE(&reference == &source);
		EXPECT_EQ(0, throwing_move::count().copy_ctor);

		throwing_move copy(cxx14::move_if_noexcept(source));
		EXPECT_EQ(1, throwing_move::count().copy_ctor);
		EXPECT_EQ(4, copy.value);
		EXPECT_EQ(4, source.value);
	}
	EXPECT_EQ(0, throwing_move::count().live);
}

TEST(MoveIfNoexcept, OptimisticFlagWithoutTagEntryIsConsumableByCarrier)
{
	optimistic_copy source(5);
	cxx14::tag<optimistic_copy> marked = cxx14::move_if_noexcept(source);
	EXPECT_EQ(5, marked.get().value);

	cxx14::rvalue<optimistic_copy> carrier = cxx14::move(source);
	EXPECT_FALSE(carrier.empty());
	EXPECT_EQ(5, carrier.get().value);
}
