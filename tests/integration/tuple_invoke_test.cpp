// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

int sum_two(int first, int second) { return first + second; }
int subtract(int first, int second) { return first - second; }

struct accumulator
{
  explicit accumulator(int base) : base(base) { }
  int add(int value) const { return base + value; }
  int base;
};

struct weighted_point
{
  weighted_point(int x, int y, int z) : weight(x * 100 + y * 10 + z) { }
  int weight;
};

}

TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)
{
  const cxx14::tuple<int, int> inputs = cxx14::make_tuple(3, 4);
  EXPECT_EQ(3, cxx14::get<0>(inputs));
  EXPECT_EQ(4, cxx14::get<1>(inputs));
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<cxx14::tuple<int, int> >::value));

  EXPECT_EQ(1, cxx14::bind(&subtract, cxx14::placeholders::_2,
                           cxx14::placeholders::_1)(cxx14::get<0>(inputs),
                                                    cxx14::get<1>(inputs)));
  EXPECT_EQ(-1, cxx14::bind(&subtract, cxx14::placeholders::_1,
                            cxx14::placeholders::_2)(cxx14::get<0>(inputs),
                                                     cxx14::get<1>(inputs)));

  cxx14::function<int(int, int)> reversed = cxx14::bind(
    &subtract, cxx14::placeholders::_2, cxx14::placeholders::_1);
  EXPECT_EQ(1, reversed(3, 4));

  int first = 3;
  int second = 4;
  EXPECT_EQ(7, cxx14::invoke(&sum_two, first, second));
  const accumulator object(100);
  EXPECT_EQ(103, cxx14::invoke(&accumulator::add, object, first));
  EXPECT_EQ(104, cxx14::invoke(&accumulator::add, &object, second));

  const cxx14::pair<int, int> pair_value = cxx14::make_pair(5, 6);
  EXPECT_EQ(5, cxx14::get<0>(pair_value));
  EXPECT_EQ(6, cxx14::get<1>(pair_value));
  int left = 0;
  int right = 0;
  cxx14::tie(left, right) = cxx14::make_tuple(8, 9);
  EXPECT_EQ(8, left);
  EXPECT_EQ(9, right);
}

TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)
{
  typedef CXX14_TYPELIST_3(int, int, int) three_ints;
  EXPECT_EQ(3u, (unsigned)(cxx14::tuple_size<three_ints>::value));

  typedef cxx14::variadic::construct<weighted_point, three_ints> builder;
  EXPECT_EQ(3, (int)builder::arity);
  weighted_point *created = builder::apply(1, 2, 3);
  ASSERT_TRUE(created != 0);
  EXPECT_EQ(123, created->weight);
  delete created;

  typedef cxx14::make_index_sequence<3>::type index_encoding;
  EXPECT_EQ(3u, (unsigned)(cxx14::tuple_size<index_encoding>::value));
  EXPECT_EQ(3u, (unsigned)cxx14::index_sequence<index_encoding>::size);

  typedef cxx14::index_sequence_for<three_ints>::type for_three;
  EXPECT_EQ(3u, (unsigned)(cxx14::tuple_size<for_three>::value));

  EXPECT_TRUE(((bool)(cxx14::is_same<
               cxx14::tuple_element<0, cxx14::tuple<int, char> >::type,
               int>::value)));
  EXPECT_TRUE(((bool)(cxx14::is_same<cxx14::pair<int, long>::first_type,
                              int>::value)));
  EXPECT_FALSE((bool)(cxx14::is_same<three_ints, cxx14::null_type>::value));
}
