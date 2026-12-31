// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include "unit/tuple/support_tuple_types.hpp"

TEST(TupleBoundary, PairTupleInterface)
{
  cxx14::pair<int, double> value(1, 2.5);

  EXPECT_EQ(2u, (cxx14::tuple_size<cxx14::pair<int, double> >::value));
  EXPECT_TRUE((cxx14::is_same<int,
    cxx14::tuple_element<0, cxx14::pair<int, double> >::type>::value));
  EXPECT_TRUE((cxx14::is_same<double,
    cxx14::tuple_element<1, cxx14::pair<int, double> >::type>::value));

  EXPECT_EQ(1, cxx14::get<0>(value));
  EXPECT_EQ(2.5, cxx14::get<1>(value));

  cxx14::get<0>(value) = 9;
  EXPECT_EQ(9, value.first);
  cxx14::get<1>(value) = 9.5;
  EXPECT_EQ(9.5, value.second);

  cxx14::pair<int, double> other(3, 4.5);
  cxx14::swap(value, other);
  EXPECT_EQ(3, value.first);
  EXPECT_EQ(4.5, value.second);
  EXPECT_EQ(9, other.first);
  EXPECT_EQ(9.5, other.second);
}

TEST(TupleBoundary, PiecewiseConstructTypeVisible)
{
  const cxx14::piecewise_construct_t &reference = cxx14::piecewise_construct;
  EXPECT_EQ(&cxx14::piecewise_construct, &reference);

  cxx14::piecewise_construct_t copy(reference);
  EXPECT_NE(&copy, &reference);
  cxx14::piecewise_construct_t assigned;
  assigned = copy;
  EXPECT_NE(&assigned, &copy);
}

TEST(TupleBoundary, ImplementationHelpersReachedThroughPublicBehavior)
{
  cxx14::tuple<int, int, int, int, int, int, int, int> value =
    cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4),
                     cxx14::make_tuple(5, 6, 7, 8));

  EXPECT_EQ(8u, (cxx14::tuple_size<
    cxx14::tuple<int, int, int, int, int, int, int, int> >::value));
  EXPECT_EQ(1, cxx14::get<0>(value));
  EXPECT_EQ(8, cxx14::get<7>(value));

  int head = 0;
  int tail = 0;
  cxx14::tie(head, cxx14::ignore, cxx14::ignore, cxx14::ignore,
             cxx14::ignore, cxx14::ignore, cxx14::ignore, tail) = value;
  EXPECT_EQ(1, head);
  EXPECT_EQ(8, tail);
}

TEST(TupleBoundary, ArityEightIsSupportedMaximum)
{
  cxx14::tuple<int, int, int, int, int, int, int, int> value(
    1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8u, (cxx14::tuple_size<
    cxx14::tuple<int, int, int, int, int, int, int, int> >::value));
  EXPECT_EQ(1, cxx14::get<0>(value));
  EXPECT_EQ(8, cxx14::get<7>(value));

  cxx14::tuple<int, int, int, int, int, int, int, int> made =
    cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_TRUE(made == value);
}

TEST(TupleBoundary, TupleCatSourceAndArityLimits)
{
  EXPECT_EQ(8, cxx14::get<7>(cxx14::tuple_cat(
    cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5, 6, 7, 8))));

  EXPECT_EQ(1, cxx14::get<0>(cxx14::tuple_cat(cxx14::make_tuple(1))));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>()) == cxx14::tuple<>());
  EXPECT_EQ(2, cxx14::get<1>(cxx14::tuple_cat(cxx14::tuple<>(),
                                               cxx14::make_tuple(1, 2))));

}

TEST(TupleBoundary, ForwardAsTupleLvalueOnly)
{
  int value = 1;
  cxx14::tuple<int &> forwarded = cxx14::forward_as_tuple(value);
  cxx14::get<0>(forwarded) = 2;
  EXPECT_EQ(2, value);

  long wide = 3;
  cxx14::tuple<long &> forwarded_wide = cxx14::forward_as_tuple(wide);
  cxx14::get<0>(forwarded_wide) = 4;
  EXPECT_EQ(4, wide);

}

TEST(TupleBoundary, TupleCatLvalueSources)
{
  cxx14::tuple<int, long> left(1, 2);
  cxx14::tuple<double> right(3.5);

  cxx14::tuple<int, long, double> combined = cxx14::tuple_cat(left, right);
  EXPECT_EQ(1, cxx14::get<0>(combined));
  EXPECT_EQ(2, cxx14::get<1>(combined));
  EXPECT_EQ(3.5, cxx14::get<2>(combined));

}

TEST(TupleBoundary, GetTypeLvalueForm)
{
  cxx14::tuple<int, long> value(1, 2);
  int &by_int = cxx14::get<int>(value);
  by_int = 11;
  EXPECT_EQ(11, cxx14::get<0>(value));

  const cxx14::tuple<int, long> &const_value = value;
  const int &const_int = cxx14::get<int>(const_value);
  EXPECT_EQ(11, const_int);

}

TEST(TupleBoundary, ElementTypesMustBeStorable)
{
  cxx14::tuple<int> builtin(1);
  EXPECT_EQ(1, cxx14::get<0>(builtin));

  int pointee = 0;
  cxx14::tuple<int *> pointer(&pointee);
  EXPECT_EQ(&pointee, cxx14::get<0>(pointer));

  cxx14::tuple<tuple_test_support::empty1> empty;
  (void)empty;

  cxx14::tuple<const int> const_value(2);
  EXPECT_EQ(2, cxx14::get<0>(const_value));

}

TEST(TupleBoundary, ReferenceElementBindsLvalue)
{
  int value = 1;
  cxx14::tuple<int &> reference(value);
  cxx14::get<0>(reference) = 2;
  EXPECT_EQ(2, value);

  cxx14::tuple<int &> copy(reference);
  cxx14::get<0>(copy) = 3;
  EXPECT_EQ(3, value);

}

TEST(TupleBoundary, SingleElementImplicitConstruction)
{
  cxx14::tuple<int> from_int = 1;
  EXPECT_EQ(1, cxx14::get<0>(from_int));

  cxx14::tuple<long> from_long = 2L;
  EXPECT_EQ(2, cxx14::get<0>(from_long));

  cxx14::tuple<int> from_short = static_cast<short>(3);
  EXPECT_EQ(3, cxx14::get<0>(from_short));

}

TEST(TupleBoundary, GetTypeRequiresUniqueOccurrence)
{
  cxx14::tuple<int, long, double> value(1, 2, 3.5);
  EXPECT_EQ(1, cxx14::get<int>(value));
  EXPECT_EQ(2, cxx14::get<long>(value));
  EXPECT_EQ(3.5, cxx14::get<double>(value));

}
