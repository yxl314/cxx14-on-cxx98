// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

TEST(TypeTraitsExplicitSafeBool, SafeBoolIdiomConversions)
{
  EXPECT_TRUE((cxx14::is_convertible<int, long>::value));
  EXPECT_TRUE((cxx14::is_convertible<long, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, double>::value));
  EXPECT_TRUE((cxx14::is_convertible<double, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, bool>::value));
  EXPECT_TRUE((cxx14::is_convertible<bool, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, void*>::value));
  EXPECT_FALSE((cxx14::is_convertible<void*, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, int*>::value));
}

TEST(TypeTraitsExplicitSafeBool, ImplicitConversionOperatorsAndChains)
{
  EXPECT_TRUE((cxx14::is_convertible<int*, void*>::value));
  EXPECT_TRUE((cxx14::is_convertible<int*, const int*>::value));
  EXPECT_FALSE((cxx14::is_convertible<const int*, int*>::value));
  EXPECT_FALSE((cxx14::is_convertible<void*, int*>::value));
  EXPECT_FALSE((cxx14::is_convertible<int (*)(int), void (*)()>::value));
  EXPECT_TRUE((cxx14::is_convertible<int&, const int&>::value));
  EXPECT_FALSE((cxx14::is_convertible<const int&, int&>::value));
  EXPECT_TRUE((cxx14::is_convertible<int[3], int*>::value));
}

TEST(TypeTraitsExplicitSafeBool, ExplicitCtorAndCopyBoundaries)
{
  EXPECT_TRUE((cxx14::is_convertible<const char*, void*>::value) == false);
  EXPECT_TRUE((cxx14::is_convertible<char*, const void*>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, const int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int&, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int&, int&>::value));
}
