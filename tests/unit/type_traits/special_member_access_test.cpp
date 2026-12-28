// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

TEST(TypeTraitsSpecialMember, SpecialMemberInvariantsAcrossFixtures)
{
  EXPECT_TRUE(cxx14::is_copy_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_move_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_copy_assignable<int>::value);
  EXPECT_TRUE(cxx14::is_move_assignable<int>::value);
  EXPECT_FALSE(cxx14::is_copy_assignable<const int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_trivially_copy_constructible<int>::value);
}

TEST(TypeTraitsSpecialMember, ConstructibleInvariantsAcrossFixtures)
{
  EXPECT_TRUE(cxx14::is_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, void*>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
  EXPECT_TRUE(cxx14::is_default_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<int&>::value);
  EXPECT_TRUE((cxx14::is_constructible<int&, int&>::value));
}

TEST(TypeTraitsSpecialMember, AssignableInvariantsAcrossFixtures)
{
  EXPECT_TRUE((cxx14::is_assignable<int&, int>::value));
  EXPECT_TRUE((cxx14::is_assignable<int&, const int&>::value));
  EXPECT_FALSE((cxx14::is_assignable<int, int>::value));
  EXPECT_FALSE((cxx14::is_assignable<int&, void*>::value));
  EXPECT_TRUE(cxx14::is_move_assignable<int>::value);
}

TEST(TypeTraitsSpecialMember, BoundedArrayTrivialDestructibleRecurses)
{
  EXPECT_TRUE(cxx14::is_destructible<int>::value);
  EXPECT_TRUE(cxx14::is_destructible<int[2][3]>::value);
  EXPECT_TRUE((cxx14::is_destructible<int[2][3]>::value));
  EXPECT_TRUE(cxx14::is_trivially_destructible<int[2][3]>::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<int[2][3]>::value);
  EXPECT_TRUE(cxx14::is_trivially_destructible<int*>::value);
}
