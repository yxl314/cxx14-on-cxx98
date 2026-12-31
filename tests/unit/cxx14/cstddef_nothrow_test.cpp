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

typedef cxx14::max_align_t max_align_type;

}

TEST(CstddefNothrow, MaxAlignNothrowSpecialMemberTraitsAreTrue)
{
	EXPECT_TRUE(
	    (cxx14::is_nothrow_default_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_assignable<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<max_align_type>::value));
}

TEST(CstddefNothrow, MaxAlignNothrowConstructibleTraitsFollowAvailability)
{
	EXPECT_TRUE((cxx14::is_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_constructible<max_align_type,
	                                     const max_align_type &>::value));
	EXPECT_TRUE(
	    (cxx14::is_nothrow_constructible<max_align_type,
	                                     const max_align_type &>::value));

	EXPECT_FALSE(
	    (cxx14::is_constructible<max_align_type, int>::value));
	EXPECT_FALSE(
	    (cxx14::is_nothrow_constructible<max_align_type, int>::value));
	EXPECT_FALSE(
	    (cxx14::is_constructible<max_align_type, long double>::value));
	EXPECT_FALSE(
	    (cxx14::is_nothrow_constructible<max_align_type, long double>::value));
}

TEST(CstddefNothrow, NothrowClaimsImplyUsability)
{
	EXPECT_TRUE((
	    !cxx14::is_nothrow_default_constructible<max_align_type>::value
	    || cxx14::is_default_constructible<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_copy_constructible<max_align_type>::value
	    || cxx14::is_copy_constructible<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_move_constructible<max_align_type>::value
	    || cxx14::is_move_constructible<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_copy_assignable<max_align_type>::value
	    || cxx14::is_copy_assignable<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_move_assignable<max_align_type>::value
	    || cxx14::is_move_assignable<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_destructible<max_align_type>::value
	    || cxx14::is_destructible<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_constructible<max_align_type,
	                                     const max_align_type &>::value
	    || cxx14::is_constructible<max_align_type,
	                               const max_align_type &>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_assignable<max_align_type &,
	                                  const max_align_type &>::value
	    || cxx14::is_assignable<max_align_type &,
	                            const max_align_type &>::value));
}

TEST(CstddefNothrow, ScalarAliasNothrowFamiliesAreTrue)
{
	EXPECT_TRUE((cxx14::is_nothrow_default_constructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_constructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_assignable<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<cxx14::size_t>::value));

	EXPECT_TRUE(
	    (cxx14::is_nothrow_default_constructible<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_constructible<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_assignable<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<cxx14::ptrdiff_t>::value));
}

TEST(CstddefNothrow, MaxAlignSpecialMembersAreUsableAtRuntime)
{
	max_align_type empty = max_align_type();
	max_align_type full = {0, 0, 0, 0};
	max_align_type copied(empty);
	max_align_type assigned = max_align_type();
	assigned = copied;
	max_align_type value_initialized = max_align_type();

	(void)full;
	(void)assigned;
	(void)value_initialized;

	cxx14::size_t sz = 0;
	cxx14::ptrdiff_t diff = 0;
	sz = sz + 1;
	diff = diff - 1;
	EXPECT_EQ(static_cast<cxx14::size_t>(1), sz);
	EXPECT_EQ(static_cast<cxx14::ptrdiff_t>(-1), diff);
}
