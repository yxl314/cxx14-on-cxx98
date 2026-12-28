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

typedef cxx14::max_align_t MaxAlign;

struct AlignProbe
{
	char head;
	MaxAlign value;
};

struct WithCharAndMaxAlign
{
	char head;
	MaxAlign aligned;
};

}

TEST(CstddefImplicit, SizeTypesImplicitIntegralConversions)
{
	EXPECT_TRUE((cxx14::is_convertible<int, cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::size_t, int>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::size_t, cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::ptrdiff_t, cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_convertible<double, cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::size_t, bool>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::ptrdiff_t, bool>::value));
	EXPECT_FALSE((cxx14::is_convertible<void *, cxx14::size_t>::value));
	EXPECT_FALSE((cxx14::is_convertible<cxx14::size_t, void *>::value));
	EXPECT_FALSE((cxx14::is_convertible<void *, cxx14::ptrdiff_t>::value));

	cxx14::size_t s = 42;
	int i = static_cast<int>(s);
	EXPECT_EQ(42, i);
	cxx14::ptrdiff_t d = s;
	EXPECT_EQ(42, d);
	cxx14::size_t s2 = d;
	EXPECT_EQ(42u, s2);
	double fractional = 1.5;
	cxx14::size_t from_double = static_cast<cxx14::size_t>(fractional);
	EXPECT_EQ(1u, from_double);

	cxx14::size_t zero = 0;
	cxx14::size_t one = 1;
	if (one)
		SUCCEED();
	EXPECT_FALSE(one == 0);
	bool bz = zero;
	bool bo = one;
	EXPECT_FALSE(bz);
	EXPECT_TRUE(bo);
	cxx14::ptrdiff_t minus_one = -1;
	bool bn = minus_one;
	EXPECT_TRUE(bn);

	int arr[3] = {0, 1, 2};
	cxx14::ptrdiff_t diff = &arr[2] - &arr[0];
	EXPECT_EQ(2, diff);
}

TEST(CstddefImplicit, MaxAlignHasNoImplicitConversions)
{
	EXPECT_FALSE((cxx14::is_convertible<int, MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_convertible<MaxAlign, int>::value));
	EXPECT_FALSE((cxx14::is_convertible<MaxAlign, bool>::value));
	EXPECT_FALSE((cxx14::is_convertible<MaxAlign, void *>::value));
	EXPECT_FALSE((cxx14::is_convertible<void *, MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_convertible<MaxAlign, MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_convertible<const MaxAlign &, MaxAlign>::value));
}

TEST(CstddefImplicit, MaxAlignAggregateInitializationForms)
{
	MaxAlign empty_initialized = MaxAlign();
	MaxAlign full_initialized = {0, 0, 0, 0};
	(void)empty_initialized;
	(void)full_initialized;

	MaxAlign value_initialized = MaxAlign();
	MaxAlign copy_initialized = value_initialized;
	MaxAlign copy_constructed(value_initialized);
	(void)copy_initialized;
	(void)copy_constructed;

	AlignProbe probe = {0, {0, 0, 0, 0}};
	EXPECT_EQ(0, static_cast<int>(probe.head));

	WithCharAndMaxAlign holder = {'x', {0, 0, 0, 0}};
	EXPECT_EQ('x', holder.head);

	MaxAlign array_of[2] = {};
	(void)array_of;

	MaxAlign returned = MaxAlign();
	(void)returned;
}

TEST(CstddefImplicit, NullAndZeroPointerConversions)
{
	void *vp = NULL;
	int *ip = NULL;
	MaxAlign *mp = NULL;
	EXPECT_TRUE(vp == 0);
	EXPECT_TRUE(ip == 0);
	EXPECT_TRUE(mp == 0);

	void *vp0 = 0;
	MaxAlign *mp0 = 0;
	EXPECT_TRUE(vp0 == 0);
	EXPECT_TRUE(mp0 == 0);

	int *ip2 = NULL;
	EXPECT_TRUE(ip2 == static_cast<int *>(0));
	const void *null_pointer = NULL;
	EXPECT_TRUE(null_pointer == static_cast<const void *>(0));

	MaxAlign object = MaxAlign();
	MaxAlign *pointer = &object;
	pointer = NULL;
	EXPECT_TRUE(pointer == 0);
}

namespace
{

cxx14::size_t passthrough_size(cxx14::size_t value)
{
	return value;
}

}

TEST(CstddefImplicit, OffsetofResultImplicitConversions)
{
	const cxx14::size_t as_size = offsetof(AlignProbe, value);
	const int as_int = offsetof(AlignProbe, value);
	const bool as_bool = offsetof(AlignProbe, value) != 0;
	const cxx14::size_t plus_one = offsetof(AlignProbe, value) + 1;

	EXPECT_EQ(offsetof(AlignProbe, value), as_size);
	EXPECT_EQ(static_cast<int>(as_size), as_int);
	EXPECT_TRUE(as_bool);
	EXPECT_EQ(as_size + 1, plus_one);

	EXPECT_EQ(as_size, passthrough_size(offsetof(AlignProbe, value)));

	if (offsetof(AlignProbe, value))
		SUCCEED();

	const cxx14::size_t aligned_offset = offsetof(WithCharAndMaxAlign, aligned);
	EXPECT_GE(aligned_offset, 1u);
}
