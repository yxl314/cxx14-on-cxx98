// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>

#include "unit/tuple/support_tuple_types.hpp"

TEST(TupleCat, SingleSourceArities)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>()) == cxx14::tuple<>());
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1)) == cxx14::make_tuple(1));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2)) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3)) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
}

TEST(TupleCat, EmptyFirstSource)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::tuple<>()) == cxx14::tuple<>());
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1)) == cxx14::make_tuple(1));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2)) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3)) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
}

TEST(TupleCat, NonEmptySourcePairs)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2)) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3)) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3)) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5), cxx14::make_tuple(6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5), cxx14::make_tuple(6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5), cxx14::make_tuple(6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6), cxx14::make_tuple(7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6), cxx14::make_tuple(7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7), cxx14::make_tuple(8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
}

TEST(TupleCat, EmptySecondSource)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::tuple<>()) == cxx14::make_tuple(1));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::tuple<>()) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
}

TEST(TupleCat, KeepsReferenceAndConstElementTypes)
{
  int x = 1;
  cxx14::tuple<int &> ref_source(x);
  cxx14::tuple<int &> ref_cat = cxx14::tuple_cat(ref_source);
  EXPECT_EQ(1, tuple_test_support::cat_type_code(cxx14::tuple_cat(ref_source)));
  cxx14::get<0>(ref_cat) = 42;
  EXPECT_EQ(42, x);

  const int constant = 7;
  cxx14::tuple<const int &> cref_source(constant);
  cxx14::tuple<const int &> cref_cat = cxx14::tuple_cat(cref_source);
  EXPECT_EQ(4, tuple_test_support::cat_type_code(cxx14::tuple_cat(cref_source)));
  EXPECT_EQ(7, cxx14::get<0>(cref_cat));

  cxx14::tuple<const int> value_const(5);
  EXPECT_EQ(2, tuple_test_support::cat_type_code(cxx14::tuple_cat(value_const)));

  cxx14::tuple<int &, const int> mixed =
    cxx14::tuple_cat(cxx14::tuple<int &>(x), cxx14::tuple<const int>(9));
  EXPECT_EQ(3, tuple_test_support::cat_type_code(
                 cxx14::tuple_cat(cxx14::tuple<int &>(x),
                                  cxx14::tuple<const int>(9))));
  cxx14::get<0>(mixed) = 43;
  EXPECT_EQ(43, x);
  EXPECT_EQ(9, cxx14::get<1>(mixed));

  cxx14::tuple<int> value_source(1);
  EXPECT_EQ(5, tuple_test_support::cat_type_code(cxx14::tuple_cat(value_source)));
}

TEST(TupleCat, EmptySourcesAndMixedValueTypes)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::tuple<>()) ==
              cxx14::tuple<>());

  cxx14::tuple<int, long> left(1, 2);
  cxx14::tuple<double, char> right(3.5, 'a');
  cxx14::tuple<int, long, double, char> combined =
    cxx14::tuple_cat(left, right);
  EXPECT_EQ(1, cxx14::get<0>(combined));
  EXPECT_EQ(2, cxx14::get<1>(combined));
  EXPECT_EQ(3.5, cxx14::get<2>(combined));
  EXPECT_EQ('a', cxx14::get<3>(combined));

  cxx14::tuple<short, unsigned> ints(short(5), 6u);
  cxx14::tuple<float> floats(7.5f);
  cxx14::tuple<short, unsigned, float> promoted =
    cxx14::tuple_cat(ints, floats);
  EXPECT_EQ(5, cxx14::get<0>(promoted));
  EXPECT_EQ(6u, cxx14::get<1>(promoted));
  EXPECT_EQ(7.5f, cxx14::get<2>(promoted));
}
