// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/tuple/support_tuple_types.hpp"

TEST(TupleMakeTie, MakeTupleArities)
{
  cxx14::tuple<> none = cxx14::make_tuple();
  EXPECT_EQ(0u, cxx14::tuple_size<cxx14::tuple<> >::value);
  (void)none;

  EXPECT_EQ(1, cxx14::get<0>(cxx14::make_tuple(1)));
  EXPECT_EQ(1, cxx14::get<0>(cxx14::make_tuple(1, 2)));
  EXPECT_EQ(2, cxx14::get<1>(cxx14::make_tuple(1, 2)));

  EXPECT_EQ(1, cxx14::get<0>(cxx14::make_tuple(1, 2, 3)));
  EXPECT_EQ(2, cxx14::get<1>(cxx14::make_tuple(1, 2, 3)));
  EXPECT_EQ(3, cxx14::get<2>(cxx14::make_tuple(1, 2, 3)));

  EXPECT_EQ(4, cxx14::get<3>(cxx14::make_tuple(1, 2, 3, 4)));
  EXPECT_EQ(5, cxx14::get<4>(cxx14::make_tuple(1, 2, 3, 4, 5)));
  EXPECT_EQ(6, cxx14::get<5>(cxx14::make_tuple(1, 2, 3, 4, 5, 6)));
  EXPECT_EQ(7, cxx14::get<6>(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7)));
  EXPECT_EQ(8, cxx14::get<7>(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8)));

  EXPECT_EQ(1, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(1)));
  EXPECT_EQ(2, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(2L)));
  EXPECT_EQ(3, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(3UL)));
}

TEST(TupleMakeTie, MakeTupleDecayArraysLiteralsAndReferenceWrapper)
{
  int value = 5;
  cxx14::tuple<int> decayed = cxx14::make_tuple(value);
  EXPECT_EQ(1, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(value)));
  cxx14::get<0>(decayed) = 6;
  EXPECT_EQ(5, value);

  const char text[] = "abc";
  cxx14::tuple<const char *> from_const_array = cxx14::make_tuple(text);
  EXPECT_STREQ("abc", cxx14::get<0>(from_const_array));
  EXPECT_EQ(4, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(text)));

  char buffer[] = "xyz";
  cxx14::tuple<char *> from_array = cxx14::make_tuple(buffer);
  EXPECT_STREQ("xyz", cxx14::get<0>(from_array));
  EXPECT_EQ(5, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(buffer)));

  EXPECT_EQ(4, tuple_test_support::make_tuple_type_code(cxx14::make_tuple("lit")));

  tuple_test_support::tag_moved source(9);
  tuple_test_support::tag_moved::tag_calls() = 0;
  cxx14::tuple<tuple_test_support::tag_moved> moved =
    cxx14::make_tuple(cxx14::move(source));
  EXPECT_EQ(9, cxx14::get<0>(moved).value);
  EXPECT_EQ(-1, source.value);
  EXPECT_EQ(1, tuple_test_support::tag_moved::tag_calls());

  int referent = 3;
  cxx14::tuple<int &> unwrapped = cxx14::make_tuple(cxx14::ref(referent));
  EXPECT_EQ(6, tuple_test_support::make_tuple_type_code(
                 cxx14::make_tuple(cxx14::ref(referent))));
  cxx14::get<0>(unwrapped) = 30;
  EXPECT_EQ(30, referent);

  cxx14::tuple<const int &> const_unwrapped =
    cxx14::make_tuple(cxx14::cref(referent));
  EXPECT_EQ(7, tuple_test_support::make_tuple_type_code(
                 cxx14::make_tuple(cxx14::cref(referent))));
  EXPECT_EQ(30, cxx14::get<0>(const_unwrapped));
}

TEST(TupleMakeTie, TieAritiesAndAssignment)
{
  int a = 0;
  long b = 0;
  short c = 0;
  char d = 0;
  unsigned e = 0;
  double f = 0.0;
  float g = 0.0f;
  bool h = false;

  cxx14::tuple<> empty = cxx14::tie();
  EXPECT_EQ(0u, cxx14::tuple_size<cxx14::tuple<> >::value);
  (void)empty;

  cxx14::tie(a) = cxx14::make_tuple(1);
  EXPECT_EQ(1, a);

  cxx14::tie(a, b) = cxx14::make_tuple(1, 2L);
  EXPECT_EQ(1, a);
  EXPECT_EQ(2, b);

  cxx14::tie(a, b, c) = cxx14::make_tuple(1, 2L, short(3));
  EXPECT_EQ(3, c);

  cxx14::tie(a, b, c, d) = cxx14::make_tuple(1, 2L, short(3), char(4));
  EXPECT_EQ(4, d);

  cxx14::tie(a, b, c, d, e) =
    cxx14::make_tuple(1, 2L, short(3), char(4), 5u);
  EXPECT_EQ(5u, e);

  cxx14::tie(a, b, c, d, e, f) =
    cxx14::make_tuple(1, 2L, short(3), char(4), 5u, 6.5);
  EXPECT_EQ(6.5, f);

  cxx14::tie(a, b, c, d, e, f, g) =
    cxx14::make_tuple(1, 2L, short(3), char(4), 5u, 6.5, 7.5f);
  EXPECT_EQ(7.5f, g);

  cxx14::tie(a, b, c, d, e, f, g, h) =
    cxx14::make_tuple(11, 12L, short(13), char(14), 15u, 16.5, 17.5f, true);
  EXPECT_EQ(11, a);
  EXPECT_EQ(12, b);
  EXPECT_EQ(13, c);
  EXPECT_EQ(14, d);
  EXPECT_EQ(15u, e);
  EXPECT_EQ(16.5, f);
  EXPECT_EQ(17.5f, g);
  EXPECT_TRUE(h);

  long wide = 0;
  cxx14::tie(wide) = cxx14::make_tuple(9);
  EXPECT_EQ(9, wide);
}

TEST(TupleMakeTie, IgnorePlaceholder)
{
  int x = 0;
  int y = 0;

  cxx14::tie(cxx14::ignore, x, cxx14::ignore, y) =
    cxx14::make_tuple(1, 2, 3, 4);
  EXPECT_EQ(2, x);
  EXPECT_EQ(4, y);

  const cxx14::_Swallow_assign &returned = (cxx14::ignore = 5);
  EXPECT_EQ(&cxx14::ignore, &returned);

  cxx14::ignore = 3.5;
  EXPECT_EQ(2, x);
  EXPECT_EQ(4, y);

  cxx14::ignore = cxx14::ignore = 7;
  EXPECT_EQ(2, x);
}

TEST(TupleMakeTie, ForwardAsTuple)
{
  cxx14::tuple<> none = cxx14::forward_as_tuple();
  EXPECT_EQ(0u, cxx14::tuple_size<cxx14::tuple<> >::value);
  (void)none;

  int a = 1;
  long b = 2;
  cxx14::tuple<int &> f1 = cxx14::forward_as_tuple(a);
  EXPECT_EQ(1, tuple_test_support::forward_tuple_type_code(
                 cxx14::forward_as_tuple(a)));
  EXPECT_EQ(1, cxx14::get<0>(f1));
  cxx14::get<0>(f1) = 10;
  EXPECT_EQ(10, a);

  cxx14::tuple<long &> f2 = cxx14::forward_as_tuple(b);
  EXPECT_EQ(2, tuple_test_support::forward_tuple_type_code(
                 cxx14::forward_as_tuple(b)));
  cxx14::get<0>(f2) = 20;
  EXPECT_EQ(20, b);

  int v0 = 0;
  int v1 = 1;
  int v2 = 2;
  int v3 = 3;
  int v4 = 4;
  int v5 = 5;
  int v6 = 6;
  int v7 = 7;
  cxx14::tuple<int &, int &, int &, int &, int &, int &, int &, int &> f8 =
    cxx14::forward_as_tuple(v0, v1, v2, v3, v4, v5, v6, v7);
  EXPECT_EQ(0, cxx14::get<0>(f8));
  EXPECT_EQ(3, cxx14::get<3>(f8));
  EXPECT_EQ(7, cxx14::get<7>(f8));
  cxx14::get<0>(f8) = 100;
  cxx14::get<7>(f8) = 107;
  EXPECT_EQ(100, v0);
  EXPECT_EQ(107, v7);
}
