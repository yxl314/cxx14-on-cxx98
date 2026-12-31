// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

TEST(TypeTraitsConstruct, IsConstructible)
{

  EXPECT_TRUE(cxx14::is_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<int, double>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, void*>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
}

TEST(TypeTraitsConstruct, IsTriviallyConstructible)
{

  EXPECT_TRUE(cxx14::is_trivially_constructible<int>::value);
  EXPECT_TRUE(
      (cxx14::is_trivially_constructible<int, const int&>::value));
  EXPECT_FALSE((cxx14::is_trivially_constructible<int, int, int>::value));
}

TEST(TypeTraitsConstruct, IsNothrowConstructible)
{

  EXPECT_TRUE(cxx14::is_nothrow_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, const int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
}

TEST(TypeTraitsConstruct, IsDefaultConstructible)
{

  EXPECT_TRUE(cxx14::is_default_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<int&>::value);
}

TEST(TypeTraitsConstruct, IsTriviallyDefaultConstructible)
{

  EXPECT_TRUE(cxx14::is_trivially_default_constructible<int>::value);
}

TEST(TypeTraitsConstruct, IsNothrowDefaultConstructible)
{

  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<int>::value);
}

TEST(TypeTraitsConstruct, IsCopyConstructible)
{

  EXPECT_TRUE(cxx14::is_copy_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_copy_constructible<void>::value);
  EXPECT_EQ(cxx14::is_copy_constructible<int>::value,
            (cxx14::is_constructible<int, const int&>::value));
}

TEST(TypeTraitsConstruct, IsTriviallyCopyConstructible)
{

  EXPECT_TRUE(cxx14::is_trivially_copy_constructible<int>::value);
}

TEST(TypeTraitsConstruct, IsNothrowCopyConstructible)
{

  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<int>::value);
}

TEST(TypeTraitsConstruct, MoveConstructibleFollowsCopyBoundary)
{

  EXPECT_TRUE(cxx14::is_move_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<int>::value);
}

TEST(TypeTraitsConstruct, TriviallyMoveConstructibleFollowsTrivialCopy)
{

  EXPECT_TRUE(cxx14::is_trivially_move_constructible<int>::value);
}
