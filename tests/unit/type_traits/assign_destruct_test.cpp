// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

TEST(TypeTraitsAssign, IsAssignable)
{

  EXPECT_TRUE((cxx14::is_assignable<int&, int>::value));
  EXPECT_TRUE((cxx14::is_assignable<int&, double>::value));
  EXPECT_FALSE((cxx14::is_assignable<int&, void*>::value));
  EXPECT_FALSE((cxx14::is_assignable<int, int>::value));
  EXPECT_FALSE((cxx14::is_assignable<const int&, int>::value));
}

TEST(TypeTraitsAssign, IsTriviallyAssignable)
{

  EXPECT_FALSE((cxx14::is_trivially_assignable<int&, void*>::value));
  EXPECT_FALSE((cxx14::is_trivially_assignable<int, int>::value));
  EXPECT_TRUE((!cxx14::is_trivially_assignable<int&, int>::value
               || cxx14::is_assignable<int&, int>::value));
  EXPECT_TRUE(
      static_cast<bool>(cxx14::is_trivially_assignable<int&, int>::value)
      == static_cast<bool>(
             cxx14::is_trivially_assignable<int&, double>::value));
}

TEST(TypeTraitsAssign, IsNothrowAssignable)
{

  EXPECT_FALSE((cxx14::is_nothrow_assignable<int&, void*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int, int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_assignable<int&, int>::value
               || cxx14::is_assignable<int&, int>::value));
}

TEST(TypeTraitsAssign, IsCopyAssignable)
{

  EXPECT_TRUE(static_cast<bool>(cxx14::is_copy_assignable<int>::value));
  EXPECT_FALSE(static_cast<bool>(cxx14::is_copy_assignable<const int>::value));
}

TEST(TypeTraitsAssign, IsTriviallyCopyAssignable)
{

  EXPECT_TRUE(cxx14::is_trivially_copy_assignable<int>::value);
}

TEST(TypeTraitsAssign, IsNothrowCopyAssignable)
{

  EXPECT_TRUE(cxx14::is_nothrow_copy_assignable<int>::value);
}

TEST(TypeTraitsAssign, MoveAssignableFollowsCopyBoundary)
{

  EXPECT_TRUE(cxx14::is_move_assignable<int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_assignable<int>::value);
  EXPECT_TRUE(
      static_cast<bool>(cxx14::is_nothrow_move_assignable<int>::value)
      == static_cast<bool>(cxx14::is_nothrow_copy_assignable<int>::value));
}

TEST(TypeTraitsAssign, IsTriviallyMoveAssignableFollowsTrivialCopy)
{

  EXPECT_TRUE(cxx14::is_trivially_move_assignable<int>::value);
}

TEST(TypeTraitsDestruct, IsDestructible)
{

  EXPECT_TRUE(cxx14::is_destructible<int>::value);
  EXPECT_TRUE(cxx14::is_destructible<int*>::value);
  EXPECT_TRUE(cxx14::is_destructible<int[3]>::value);
  EXPECT_FALSE(cxx14::is_destructible<void>::value);
}

TEST(TypeTraitsDestruct, IsTriviallyDestructible)
{

  EXPECT_TRUE(cxx14::is_trivially_destructible<int>::value);
  EXPECT_TRUE(cxx14::is_trivially_destructible<int[3]>::value);
}

TEST(TypeTraitsDestruct, IsNothrowDestructible)
{

  EXPECT_TRUE(cxx14::is_nothrow_destructible<int>::value);
  EXPECT_FALSE(cxx14::is_nothrow_destructible<void>::value);
}

TEST(TypeTraitsProperty, IsTrivial)
{

  EXPECT_TRUE(cxx14::is_trivial<int>::value);
}

TEST(TypeTraitsProperty, IsTriviallyCopyable)
{

  EXPECT_TRUE(cxx14::is_trivially_copyable<int>::value);
}

TEST(TypeTraitsProperty, IsStandardLayout)
{

  EXPECT_TRUE(cxx14::is_standard_layout<int>::value);
}
