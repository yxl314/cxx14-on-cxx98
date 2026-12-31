// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_MOVE_SUPPORT_MOVE_TYPES_HPP
#define CXX14_TESTS_UNIT_MOVE_SUPPORT_MOVE_TYPES_HPP 1

#include <cxx14/move/move.hpp>

namespace move_test_support
{

struct counters
{
	int default_ctor;
	int copy_ctor;
	int tag_ctor;
	int copy_assign;
	int tag_assign;
	int dtor;
	int live;
};

inline counters zero_counters()
{
	counters c = { 0, 0, 0, 0, 0, 0, 0 };
	return c;
}

struct movable
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit movable(int v = 0) : value(v)
	{
		++count().default_ctor;
		++count().live;
	}
	movable(const movable& other) : value(other.value)
	{
		++count().copy_ctor;
		++count().live;
	}
	movable(const cxx14::tag<movable>& other) : value(other.get().value)
	{
		++count().tag_ctor;
		other.get().value = 0;
		++count().live;
	}
	movable& operator=(const movable& other)
	{
		++count().copy_assign;
		value = other.value;
		return *this;
	}
	movable& operator=(const cxx14::tag<movable>& other)
	{
		++count().tag_assign;
		value = other.get().value;
		other.get().value = 0;
		return *this;
	}
	~movable()
	{
		--count().live;
		++count().dtor;
	}
};

struct copy_only
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit copy_only(int v = 0) : value(v)
	{
		++count().default_ctor;
		++count().live;
	}
	copy_only(const copy_only& other) : value(other.value)
	{
		++count().copy_ctor;
		++count().live;
	}
	copy_only& operator=(const copy_only& other)
	{
		++count().copy_assign;
		value = other.value;
		return *this;
	}
	~copy_only()
	{
		--count().live;
		++count().dtor;
	}
};

struct tag_ctor_copy_assign
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit tag_ctor_copy_assign(int v = 0) : value(v)
	{
		++count().default_ctor;
		++count().live;
	}
	explicit tag_ctor_copy_assign(const cxx14::tag<tag_ctor_copy_assign>& other)
		: value(other.get().value)
	{
		++count().tag_ctor;
		other.get().value = 0;
		++count().live;
	}
	tag_ctor_copy_assign& operator=(const tag_ctor_copy_assign& other)
	{
		++count().copy_assign;
		value = other.value;
		return *this;
	}
	~tag_ctor_copy_assign()
	{
		--count().live;
		++count().dtor;
	}
};

struct hijack_address
{
	int value;

	explicit hijack_address(int v = 0) : value(v) { }
	hijack_address(const cxx14::tag<hijack_address>& other)
		: value(other.get().value)
	{
		other.get().value = 0;
	}
	hijack_address& operator=(const cxx14::tag<hijack_address>& other)
	{
		value = other.get().value;
		other.get().value = 0;
		return *this;
	}
	hijack_address* operator&() { return 0; }
	const hijack_address* operator&() const { return 0; }
};

inline bool all_constructions_destroyed(const counters& c)
{
	return c.default_ctor + c.copy_ctor + c.tag_ctor == c.dtor;
}

}

#endif
