// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/seq_support_types.hpp"

namespace
{
typedef cxx14::vector<seq_support::Multi> MultiVector;
typedef cxx14::deque<seq_support::Multi> MultiDeque;
typedef cxx14::list<seq_support::Multi> MultiList;
typedef cxx14::forward_list<seq_support::Multi> MultiForwardList;

typedef cxx14::vector<seq_support::MoveOnly> MoveOnlyVector;
typedef cxx14::deque<seq_support::MoveOnly> MoveOnlyDeque;
typedef cxx14::list<seq_support::MoveOnly> MoveOnlyList;
typedef cxx14::forward_list<seq_support::MoveOnly> MoveOnlyForwardList;

template <typename List>
std::size_t forward_length(const List& values)
{
  std::size_t length = 0;
  for (typename List::const_iterator it = values.begin(); it != values.end();
       ++it)
    ++length;
  return length;
}
}

TEST(SeqBoundaries, EmplaceArityUpperBoundIsEight)
{
  MultiVector vector_values;
  vector_values.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, vector_values.back().argc);
  EXPECT_EQ(8, vector_values.back().v7);

  MultiDeque deque_values;
  deque_values.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, deque_values.back().argc);
  deque_values.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, deque_values.front().argc);

  MultiList list_values;
  list_values.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, list_values.back().argc);
  MultiList::iterator list_at = list_values.emplace(list_values.begin(), 1, 2, 3,
                                                    4, 5, 6, 7, 8);
  EXPECT_EQ(8, list_at->argc);

  MultiForwardList forward_values;
  forward_values.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, forward_values.front().argc);
  MultiForwardList::iterator forward_at = forward_values.emplace_after(
      forward_values.before_begin(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, forward_at->argc);
  EXPECT_EQ(8, forward_at->v7);
}

TEST(SeqBoundaries, MoveOnlyElementsUseTagEntry)
{
  MoveOnlyVector vector_values;
  seq_support::MoveOnly vector_first(1);
  vector_values.push_back(cxx14::move(vector_first));
  seq_support::MoveOnly vector_second(2);
  vector_values.push_back(cxx14::move(vector_second));
  EXPECT_EQ(static_cast<std::size_t>(2), vector_values.size());
  EXPECT_EQ(1, vector_values[0].value);
  EXPECT_EQ(2, vector_values[1].value);

  MoveOnlyDeque deque_values;
  seq_support::MoveOnly deque_back(3);
  deque_values.push_back(cxx14::move(deque_back));
  seq_support::MoveOnly deque_front(4);
  deque_values.push_front(cxx14::move(deque_front));
  seq_support::MoveOnly deque_mid(5);
  deque_values.insert(deque_values.begin() + 1, cxx14::move(deque_mid));
  EXPECT_EQ(static_cast<std::size_t>(3), deque_values.size());
  EXPECT_EQ(4, deque_values.front().value);
  EXPECT_EQ(5, deque_values[1].value);

  MoveOnlyList list_values;
  seq_support::MoveOnly list_back(6);
  list_values.push_back(cxx14::move(list_back));
  seq_support::MoveOnly list_front(7);
  list_values.push_front(cxx14::move(list_front));
  seq_support::MoveOnly list_mid(8);
  list_values.insert(++list_values.begin(), cxx14::move(list_mid));
  EXPECT_EQ(static_cast<std::size_t>(3), list_values.size());

  MoveOnlyForwardList forward_values;
  seq_support::MoveOnly forward_front(9);
  forward_values.push_front(cxx14::move(forward_front));
  seq_support::MoveOnly forward_after(10);
  forward_values.insert_after(forward_values.before_begin(),
                              cxx14::move(forward_after));
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(forward_values));
  EXPECT_EQ(10, forward_values.front().value);

  MoveOnlyVector growing;
  for (int i = 0; i < 8; ++i)
    {
      seq_support::MoveOnly value(i);
      growing.push_back(cxx14::move(value));
    }
  EXPECT_EQ(static_cast<std::size_t>(8), growing.size());
  EXPECT_EQ(0, growing[0].value);
  EXPECT_EQ(7, growing[7].value);
}

TEST(SeqBoundaries, ForwardListSpliceAfterLegalEmptyRange)
{
  cxx14::forward_list<int> target;
  target.push_front(2);
  target.push_front(1);
  cxx14::forward_list<int> source;
  source.push_front(4);
  source.push_front(3);

  target.splice_after(target.before_begin(), source, source.before_begin(),
                      source.begin());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
  EXPECT_EQ(1, target.front());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(source));
  EXPECT_EQ(3, source.front());

  target.splice_after(target.before_begin(), target, target.before_begin(),
                      target.begin());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
  EXPECT_EQ(1, target.front());
}

TEST(SeqBoundaries, DequeShrinkToFitCopySemantics)
{
  seq_support::Tracked::reset();
  {
    cxx14::deque<seq_support::Tracked> values;
    for (int i = 0; i < 50; ++i)
      values.push_back(seq_support::Tracked(i));
    const std::size_t size_before = values.size();

    values.shrink_to_fit();
    EXPECT_EQ(size_before, values.size());
    EXPECT_EQ(0, values.front().value);
    EXPECT_EQ(49, values.back().value);
    EXPECT_EQ(static_cast<int>(size_before), seq_support::Tracked::alive());

    values.shrink_to_fit();
    EXPECT_EQ(size_before, values.size());
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

TEST(SeqBoundaries, MaxSizeInheritedBaseline)
{
  cxx14::vector<int> vector_values;
  EXPECT_EQ(static_cast<std::size_t>(-1) / sizeof(int),
            vector_values.max_size());
  EXPECT_EQ(cxx14::container::allocator<int>().max_size(),
            vector_values.max_size());

  cxx14::deque<int> deque_values;
  cxx14::list<int> list_values;
  cxx14::forward_list<int> forward_values;
  cxx14::array<int, 3> array_values = {{1, 2, 3}};
  EXPECT_TRUE(deque_values.max_size() > 0);
  EXPECT_TRUE(list_values.max_size() > 0);
  EXPECT_TRUE(forward_values.max_size() > 0);
  EXPECT_EQ(static_cast<std::size_t>(3), array_values.max_size());

  const std::size_t vector_before = vector_values.max_size();
  const std::size_t deque_before = deque_values.max_size();
  const std::size_t list_before = list_values.max_size();
  const std::size_t forward_before = forward_values.max_size();

  for (int i = 0; i < 100; ++i)
    {
      vector_values.push_back(i);
      deque_values.push_back(i);
      list_values.push_back(i);
      forward_values.push_front(i);
    }
  EXPECT_EQ(vector_before, vector_values.max_size());
  EXPECT_EQ(deque_before, deque_values.max_size());
  EXPECT_EQ(list_before, list_values.max_size());
  EXPECT_EQ(forward_before, forward_values.max_size());

  EXPECT_TRUE(vector_values.max_size() >= vector_values.size());
  EXPECT_TRUE(deque_values.max_size() >= deque_values.size());
  EXPECT_TRUE(list_values.max_size() >= list_values.size());
  EXPECT_TRUE(forward_values.max_size() >= 100);
}

TEST(SeqBoundaries, MoveOnlyEraseAndReallocation)
{
  MoveOnlyVector vector_values;
  for (int i = 0; i < 6; ++i)
    {
      seq_support::MoveOnly value(i + 1);
      vector_values.push_back(cxx14::move(value));
    }
  vector_values.erase(vector_values.begin() + 2);
  EXPECT_EQ(static_cast<std::size_t>(5), vector_values.size());
  EXPECT_EQ(1, vector_values[0].value);
  EXPECT_EQ(2, vector_values[1].value);
  EXPECT_EQ(4, vector_values[2].value);
  EXPECT_EQ(6, vector_values[4].value);

  MoveOnlyDeque deque_values;
  for (int i = 0; i < 5; ++i)
    {
      seq_support::MoveOnly value(i + 1);
      deque_values.push_back(cxx14::move(value));
    }
  deque_values.erase(deque_values.begin() + 1);
  EXPECT_EQ(static_cast<std::size_t>(4), deque_values.size());
  EXPECT_EQ(1, deque_values.front().value);
  EXPECT_EQ(3, deque_values[1].value);
  EXPECT_EQ(5, deque_values.back().value);
}
