// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

template <typename A, typename B>
struct same_type
{
	enum result { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
	enum result { value = 1 };
};

typedef cxx14::max_align_t MaxAlign;

struct AlignProbe
{
	char head;
	MaxAlign value;
};

struct WithMaxAlign
{
	char head;
	MaxAlign aligned;
	char tail;
};

MaxAlign echo_max_align(MaxAlign value)
{
	return value;
}

}

TEST(CstddefSpecialMembers, SizeTypesAreTrivialValueTypes)
{
	EXPECT_TRUE((same_type<cxx14::size_t, ::size_t>::value));
	EXPECT_TRUE((same_type<cxx14::ptrdiff_t, ::ptrdiff_t>::value));

	EXPECT_TRUE((cxx14::is_integral<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_integral<cxx14::ptrdiff_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::size_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::ptrdiff_t>::value));
	EXPECT_FALSE((cxx14::is_pointer<cxx14::size_t>::value));
	EXPECT_FALSE((cxx14::is_const<cxx14::size_t>::value));
	EXPECT_FALSE((cxx14::is_volatile<cxx14::ptrdiff_t>::value));

	EXPECT_TRUE((cxx14::is_trivial<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_assignable<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_constructible<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_assignable<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_standard_layout<cxx14::ptrdiff_t>::value));

	cxx14::size_t n = 7;
	cxx14::size_t n2(n);
	cxx14::size_t n3 = 0;
	n3 = n2;
	EXPECT_EQ(7u, n3);
	cxx14::ptrdiff_t d = -3;
	cxx14::ptrdiff_t d2(d);
	EXPECT_EQ(-3, d2);
}

TEST(CstddefSpecialMembers, MaxAlignSpecialMembersAreImplicitAndTrivial)
{
	EXPECT_TRUE((cxx14::is_trivial<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_standard_layout<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<MaxAlign>::value));

	EXPECT_TRUE((cxx14::is_trivially_default_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_assignable<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_assignable<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_move_assignable<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_destructible<MaxAlign>::value));

	EXPECT_FALSE((cxx14::is_empty<MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_polymorphic<MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_abstract<MaxAlign>::value));

	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<const MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_copy_assignable<const MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_trivially_copy_assignable<const MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<const MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<const MaxAlign>::value));
}

TEST(CstddefSpecialMembers, MaxAlignIsAggregateWithPublicMembers)
{
	MaxAlign empty_initialized = MaxAlign();
	MaxAlign full_initialized = {0, 0, 0, 0};
	(void)empty_initialized;
	(void)full_initialized;

	MaxAlign value_initialized = MaxAlign();
	MaxAlign default_initialized;
	MaxAlign copied(value_initialized);
	MaxAlign assigned = MaxAlign();
	assigned = copied;
	(void)default_initialized;
	(void)assigned;

	MaxAlign array_of[2] = {};
	MaxAlign *pointer = &array_of[0];
	EXPECT_EQ(&array_of[0], pointer);

	struct DerivedFromMaxAlign : MaxAlign
	{
	};
	DerivedFromMaxAlign derived;
	(void)derived;

	MaxAlign returned = echo_max_align(value_initialized);
	(void)returned;
}

TEST(CstddefSpecialMembers, NoDeletedOrPrivateSpecialMembers)
{
	MaxAlign a = MaxAlign();
	MaxAlign b(a);
	MaxAlign c = MaxAlign();
	c = a;
	(void)b;
	(void)c;

	{
		MaxAlign scoped = MaxAlign();
		(void)scoped;
	}

	const MaxAlign constant_source = MaxAlign();
	MaxAlign target(constant_source);
	(void)target;

	struct DerivedCopy : MaxAlign
	{
		DerivedCopy() : MaxAlign() { }
	};
	DerivedCopy derived_source;
	DerivedCopy derived_target(derived_source);
	(void)derived_target;

	EXPECT_GE(sizeof(MaxAlign), sizeof(long double));
	EXPECT_GE(sizeof(MaxAlign), sizeof(void *));
}

TEST(CstddefSpecialMembers, OffsetofAndNullForwarded)
{
	WithMaxAlign object;
	const cxx14::size_t aligned_offset = offsetof(WithMaxAlign, aligned);
	const cxx14::size_t tail_offset = offsetof(WithMaxAlign, tail);
	EXPECT_GE(aligned_offset, 1u);
	EXPECT_GT(tail_offset, aligned_offset);
	EXPECT_EQ(0u, aligned_offset % offsetof(AlignProbe, value));
	(void)object;

	void *null_pointer = NULL;
	EXPECT_TRUE(null_pointer == 0);
}
