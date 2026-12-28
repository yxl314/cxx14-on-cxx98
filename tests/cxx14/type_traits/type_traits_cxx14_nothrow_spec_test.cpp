// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

TEST(TypeTraitsNothrowExceptionSpec, DefaultCtorRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<int*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<void>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<int>::value));
  EXPECT_FALSE((cxx14::is_default_constructible<int&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, CopyCtorRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<void>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<int[3]>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<int>::value));
  EXPECT_FALSE((cxx14::is_copy_constructible<int[3]>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, CopyAssignRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<const int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<int[3]>::value));
  EXPECT_TRUE((cxx14::is_nothrow_assignable<int&, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int&, void*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int, int>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, ConstructibleFromIntRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, double>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int*, int*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int&, int&>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, DestructibleRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int[3]>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int[2][3]>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<void>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<int()>::value));
  EXPECT_TRUE((cxx14::is_destructible<int[3]>::value));
  EXPECT_FALSE((cxx14::is_destructible<void>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, NothrowImpliesUsable)
{
  EXPECT_TRUE((!cxx14::is_nothrow_default_constructible<int>::value
               || cxx14::is_default_constructible<int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_copy_constructible<int>::value
               || cxx14::is_copy_constructible<int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_copy_assignable<int>::value
               || cxx14::is_copy_assignable<int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_destructible<int[2]>::value
               || cxx14::is_destructible<int[2]>::value));
}
