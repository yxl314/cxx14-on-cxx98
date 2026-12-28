// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/iterator/support_iterator_fixtures.hpp"

TEST(InsertIterators, BackInserterWrites)
{
  iterator_test_support::tag_sequence sequence;

  EXPECT_TRUE(sequence.operator&() == 0);

  typedef cxx14::back_insert_iterator<iterator_test_support::tag_sequence>
    back_type;
  EXPECT_TRUE((cxx14::is_same<back_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::difference_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::pointer, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::reference, void>::value));

  back_type iterator(sequence);
  *iterator = iterator_test_support::movable(1);
  iterator = iterator_test_support::movable(2);
  ASSERT_EQ(2u, sequence.items().size());
  EXPECT_EQ(1, sequence.items()[0].value);
  EXPECT_EQ(2, sequence.items()[1].value);

  EXPECT_TRUE(&*iterator == &iterator);
  EXPECT_TRUE(&(++iterator) == &iterator);
  back_type previous = iterator++;
  *previous = iterator_test_support::movable(3);
  ASSERT_EQ(3u, sequence.items().size());
  EXPECT_EQ(3, sequence.items()[2].value);

  iterator_test_support::movable source(7);
  *iterator = cxx14::move(source);
  EXPECT_EQ(7, sequence.items().back().value);
  EXPECT_EQ(-1, source.value);
  EXPECT_EQ(1, sequence.tag_back_calls);

  back_type made = cxx14::back_inserter(sequence);
  *made = iterator_test_support::movable(8);
  EXPECT_EQ(8, sequence.items().back().value);
}

TEST(InsertIterators, FrontInserterWrites)
{
  iterator_test_support::tag_sequence sequence;
  EXPECT_TRUE(sequence.operator&() == 0);

  typedef cxx14::front_insert_iterator<iterator_test_support::tag_sequence>
    front_type;
  EXPECT_TRUE((cxx14::is_same<front_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<front_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<front_type::container_type,
                              iterator_test_support::tag_sequence>::value));

  front_type iterator(sequence);
  *iterator = iterator_test_support::movable(1);
  iterator = iterator_test_support::movable(2);
  *iterator = iterator_test_support::movable(3);
  ASSERT_EQ(3u, sequence.items().size());
  EXPECT_EQ(3, sequence.items()[0].value);
  EXPECT_EQ(2, sequence.items()[1].value);
  EXPECT_EQ(1, sequence.items()[2].value);

  EXPECT_TRUE(&*iterator == &iterator);
  EXPECT_TRUE(&(++iterator) == &iterator);
  front_type previous = iterator++;
  *previous = iterator_test_support::movable(4);
  EXPECT_EQ(4, sequence.items()[0].value);

  iterator_test_support::movable source(9);
  *iterator = cxx14::move(source);
  EXPECT_EQ(9, sequence.items()[0].value);
  EXPECT_EQ(-1, source.value);
  EXPECT_EQ(1, sequence.tag_front_calls);

  front_type made = cxx14::front_inserter(sequence);
  *made = iterator_test_support::movable(5);
  EXPECT_EQ(5, sequence.items()[0].value);
}

TEST(InsertIterators, InsertInserterWrites)
{
  iterator_test_support::tag_sequence sequence;
  EXPECT_TRUE(sequence.operator&() == 0);
  sequence.push_back(iterator_test_support::movable(1));
  sequence.push_back(iterator_test_support::movable(9));

  typedef cxx14::insert_iterator<iterator_test_support::tag_sequence> insert_type;
  EXPECT_TRUE((cxx14::is_same<insert_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<insert_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<insert_type::difference_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<insert_type::container_type,
                              iterator_test_support::tag_sequence>::value));

  insert_type iterator(sequence, sequence.items().begin() + 1);
  *iterator = iterator_test_support::movable(2);
  ++iterator;
  *iterator = iterator_test_support::movable(3);
  ASSERT_EQ(4u, sequence.items().size());
  EXPECT_EQ(1, sequence.items()[0].value);
  EXPECT_EQ(2, sequence.items()[1].value);
  EXPECT_EQ(3, sequence.items()[2].value);
  EXPECT_EQ(9, sequence.items()[3].value);

  EXPECT_TRUE(&*iterator == &iterator);
  EXPECT_TRUE(&(++iterator) == &iterator);
  EXPECT_TRUE(&(iterator++) == &iterator);

  iterator_test_support::movable source(4);
  insert_type tail(sequence, sequence.items().end());
  tail = cxx14::move(source);
  EXPECT_EQ(4, sequence.items().back().value);
  EXPECT_EQ(-1, source.value);
  EXPECT_EQ(1, sequence.tag_insert_calls);

  insert_type made =
    cxx14::inserter(sequence, sequence.items().begin());
  *made = iterator_test_support::movable(0);
  EXPECT_EQ(0, sequence.items()[0].value);
}
