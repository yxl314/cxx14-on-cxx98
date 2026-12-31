// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/iterator/support_iterator_fixtures.hpp"

TEST(MoveIterator, TypedefsAndConstruction)
{
  typedef cxx14::move_iterator<iterator_test_support::movable*> move_type;
  EXPECT_TRUE((cxx14::is_same<move_type::iterator_type,
                              iterator_test_support::movable*>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::value_type,
                              iterator_test_support::movable>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::pointer,
                              iterator_test_support::movable*>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::reference,
                              cxx14::tag<iterator_test_support::movable> >::value));

  typedef cxx14::move_iterator<int*> int_move_type;
  EXPECT_TRUE((cxx14::is_same<int_move_type::reference, int>::value));
  EXPECT_TRUE((cxx14::is_same<int_move_type::value_type, int>::value));

  iterator_test_support::movable values[3];
  values[0].value = 1;
  values[1].value = 2;
  values[2].value = 3;

  move_type default_constructed;
  EXPECT_TRUE(default_constructed.base() == 0);

  move_type first(values);
  EXPECT_TRUE(first.base() == values);

  cxx14::move_iterator<const iterator_test_support::movable*> const_first(first);
  EXPECT_TRUE(const_first.base() == values);
  cxx14::move_iterator<int*> int_first(0);
  cxx14::move_iterator<const int*> const_int_first(int_first);
  EXPECT_TRUE(const_int_first.base() == 0);
}

TEST(MoveIterator, TagMoveSemantics)
{
  iterator_test_support::movable values[3];
  values[0].value = 1;
  values[1].value = 2;
  values[2].value = 3;

  cxx14::move_iterator<iterator_test_support::movable*> first(values);
  EXPECT_EQ(values, first.base());
  EXPECT_TRUE(first.operator->() == values);
  iterator_test_support::movable consumed(*first);
  EXPECT_EQ(1, consumed.value);
  EXPECT_EQ(-1, values[0].value);

  int numbers[4] = {10, 20, 30, 40};
  cxx14::move_iterator<int*> number_first(numbers + 1);
  EXPECT_EQ(20, *number_first);
  EXPECT_TRUE(number_first.operator->() == numbers + 1);

  cxx14::move_iterator<int*> steps(numbers + 1);
  EXPECT_TRUE((++steps).base() == numbers + 2);
  cxx14::move_iterator<int*> post_increment = steps++;
  EXPECT_TRUE(post_increment.base() == numbers + 2);
  EXPECT_TRUE(steps.base() == numbers + 3);
  cxx14::move_iterator<int*> post_decrement = steps--;
  EXPECT_TRUE(post_decrement.base() == numbers + 3);
  EXPECT_TRUE(steps.base() == numbers + 2);
  EXPECT_TRUE((--steps).base() == numbers + 1);

  EXPECT_TRUE((number_first + 2).base() == numbers + 3);
  EXPECT_TRUE((number_first - 1).base() == numbers);
  cxx14::move_iterator<int*> compound(numbers + 1);
  compound += 2;
  EXPECT_TRUE(compound.base() == numbers + 3);
  compound -= 1;
  EXPECT_TRUE(compound.base() == numbers + 2);
  EXPECT_EQ(30, number_first[1]);
  EXPECT_EQ(40, number_first[2]);
}

TEST(MoveIterator, ProxyReferencePreserved)
{
  typedef cxx14::move_iterator<iterator_test_support::proxy_iterator> move_type;
  EXPECT_TRUE((cxx14::is_same<move_type::reference,
                              iterator_test_support::proxy_reference>::value));
  EXPECT_FALSE((cxx14::is_reference<move_type::reference>::value));

  int numbers[3] = {1, 2, 3};
  const iterator_test_support::proxy_iterator proxy_first(numbers);
  move_type first(proxy_first);
  *first = 5;
  EXPECT_EQ(5, numbers[0]);
  first[1] = 6;
  EXPECT_EQ(6, numbers[1]);

  iterator_test_support::proxy_reference reference = *first;
  reference = 7;
  EXPECT_EQ(7, numbers[0]);
  EXPECT_EQ(7, first[0].get());
}

TEST(MoveIterator, ComparisonsSameAndCrossType)
{
  int numbers[5] = {0, 1, 2, 3, 4};

  cxx14::move_iterator<int*> low(numbers + 2);
  cxx14::move_iterator<int*> high(numbers + 4);
  cxx14::move_iterator<int*> low_copy(numbers + 2);
  EXPECT_TRUE(low == low_copy);
  EXPECT_FALSE(low == high);
  EXPECT_TRUE(low != high);
  EXPECT_TRUE(low < high);
  EXPECT_TRUE(high > low);
  EXPECT_TRUE(low <= high);
  EXPECT_TRUE(high >= low);
  EXPECT_TRUE(low <= low_copy);
  EXPECT_TRUE(low >= low_copy);
  EXPECT_EQ(2, high - low);
  EXPECT_EQ(-2, low - high);

  cxx14::move_iterator<const int*> const_low(low);
  cxx14::move_iterator<const int*> const_high(high);
  EXPECT_TRUE(const_low == low);
  EXPECT_TRUE(low == const_low);
  EXPECT_FALSE(const_low == high);
  EXPECT_TRUE(const_low != high);
  EXPECT_TRUE(const_low < high);
  EXPECT_TRUE(high > const_low);
  EXPECT_TRUE(const_low <= high);
  EXPECT_TRUE(high >= const_low);
  EXPECT_EQ(2, const_high - low);
  EXPECT_EQ(-2, const_low - high);

  EXPECT_EQ(numbers + 3, (1 + low).base());
  EXPECT_EQ(numbers + 1, (-1 + low).base());
}

TEST(MoveIterator, MakeMoveIteratorAndKnownBoundary)
{
  int numbers[3] = {10, 20, 30};
  cxx14::move_iterator<int*> made = cxx14::make_move_iterator(numbers + 1);
  EXPECT_TRUE(made.base() == numbers + 1);
  EXPECT_EQ(20, *made);

  iterator_test_support::movable values[2];
  values[0].value = 4;
  values[1].value = 5;
  cxx14::move_iterator<iterator_test_support::movable*> made_movable =
    cxx14::make_move_iterator(values);
  EXPECT_TRUE(made_movable.base() == values);
  iterator_test_support::movable consumed(*made_movable);
  EXPECT_EQ(4, consumed.value);
  EXPECT_EQ(-1, values[0].value);

  typedef cxx14::move_iterator<const iterator_test_support::movable*>
    const_move_type;
  EXPECT_TRUE((cxx14::is_same<const_move_type::value_type,
                              iterator_test_support::movable>::value));
  EXPECT_TRUE((cxx14::is_same<const_move_type::reference,
                              const iterator_test_support::movable&>::value));

  typedef cxx14::move_iterator<const int*> const_int_move_type;
  EXPECT_TRUE((cxx14::is_same<const_int_move_type::reference, int>::value));
}
