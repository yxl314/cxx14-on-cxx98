// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

template <typename T>
struct has_underlying_type
{
  template <typename U>
  static char test(char (*)[sizeof(typename cxx14::underlying_type<U>::type)]);

  template <typename U>
  static char (&test(...))[2];

  enum { value = sizeof(test<T>(0)) == 1 };
};

template <typename T>
typename cxx14::enable_if<cxx14::is_integral<T>::value, int>::type
enabled_for_integral(T)
{
  return 1;
}
}

TEST(TypeTraitsTransformOther, Decay)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<const int&>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int&>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3]>::type, int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3][4]>::type,
                              int (*)[4]>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int ()>::type, int (*)()>::value));
}

TEST(TypeTraitsTransformOther, Conditional)
{

  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<true, int, long>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<false, int, long>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<true, int&, long&>::type,
                              int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<false, int*, long*>::type,
                              long*>::value));
}

TEST(TypeTraitsTransformOther, EnableIf)
{

  EXPECT_EQ(1, enabled_for_integral(42));
  EXPECT_EQ(1, enabled_for_integral<long>(0L));
}

TEST(TypeTraitsTransformOther, CommonTypeTwoArguments)
{

  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<int, long>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<const int&, const long&>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<void, void>::type,
                              void>::value));
}

TEST(TypeTraitsTransformOther, CommonTypeThreeToEightArguments)
{

  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<char, short, int>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<char, short, int, long>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<
                   cxx14::common_type<char, short, int, long, float, double,
                                     long double>::type,
                   long double>::value));
  EXPECT_TRUE((cxx14::is_same<
                   cxx14::common_type<char, short, int, long, float, double,
                                     long double, unsigned int>::type,
                   long double>::value));
}

TEST(TypeTraitsTransformOther, UnderlyingTypeCxx98HonestFailureBoundary)
{
  ttfix::static_check<(sizeof(cxx14::underlying_type<ttfix::Color>) > 0)>();
  ttfix::static_check<(sizeof(cxx14::underlying_type<ttfix::BigEnum>) > 0)>();
  EXPECT_TRUE(cxx14::is_enum<ttfix::Color>::value);
  EXPECT_TRUE(cxx14::is_enum<ttfix::BigEnum>::value);
  EXPECT_TRUE(static_cast<bool>(has_underlying_type<ttfix::Color>::value)
              == static_cast<bool>(has_underlying_type<ttfix::BigEnum>::value));
}
