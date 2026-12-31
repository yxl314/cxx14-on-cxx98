// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/seq_support_alloc.hpp"

namespace
{
template <typename Container>
void fill_sequence(Container& values, int count)
{
  for (int i = 0; i < count; ++i)
    values.push_back(i + 1);
}

template <typename Container>
void fill_front_sequence(Container& values, int count)
{
  for (int i = count; i > 0; --i)
    values.push_front(i);
}

template <typename Container>
long element_count(const Container& values)
{
  long count = 0;
  for (typename Container::const_iterator it = values.begin();
       it != values.end(); ++it)
    ++count;
  return count;
}
}

TEST(SeqAllocator, VectorTagMovesDispatchOnRuntimeAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::vector<int, Alloc> IdVector;

  seq_support::AllocStats::reset();
  {
    IdVector source(Alloc(1));
    fill_sequence(source, 4);
    const int* storage = source.data();
    const long allocations_before = seq_support::AllocStats::total_allocations();

    IdVector moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(4), moved.size());
    EXPECT_EQ(1, moved[0]);
    EXPECT_EQ(4, moved[3]);
    EXPECT_EQ(storage, moved.data());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(1, moved.get_allocator().id());
    EXPECT_EQ(allocations_before, seq_support::AllocStats::total_allocations());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdVector source(Alloc(1));
    fill_sequence(source, 3);
    IdVector moved(cxx14::move(source), Alloc(2));

    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_EQ(1, moved[0]);
    EXPECT_EQ(3, moved[2]);
    EXPECT_EQ(2, moved.get_allocator().id());
    EXPECT_TRUE(source.empty());
    EXPECT_TRUE(seq_support::AllocStats::allocation_count()[2] > 0);
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdVector target(Alloc(3));
    fill_sequence(target, 2);
    IdVector source(Alloc(3));
    fill_sequence(source, 5);

    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(5), target.size());
    EXPECT_EQ(5, target[4]);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(3, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdVector target(Alloc(4));
    fill_sequence(target, 2);
    IdVector source(Alloc(5));
    fill_sequence(source, 3);

    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(3), target.size());
    EXPECT_EQ(3, target[2]);
    EXPECT_EQ(4, target.get_allocator().id());
    EXPECT_TRUE(source.empty());
    EXPECT_TRUE(seq_support::AllocStats::allocation_count()[4] > 0);
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdVector self(Alloc(6));
    fill_sequence(self, 2);
    self = cxx14::move(self);
    EXPECT_EQ(static_cast<std::size_t>(2), self.size());
    EXPECT_EQ(2, self[1]);
    EXPECT_EQ(6, self.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  typedef seq_support::IdAlloc<bool> BoolAlloc;
  typedef cxx14::vector<bool, BoolAlloc> IdBoolVector;
  seq_support::AllocStats::reset();
  {
    IdBoolVector source(BoolAlloc(7));
    source.push_back(true);
    source.push_back(false);
    source.push_back(true);
    const long allocations_before = seq_support::AllocStats::total_allocations();

    IdBoolVector moved(cxx14::move(source), BoolAlloc(7));
    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_TRUE(moved[0]);
    EXPECT_FALSE(moved[1]);
    EXPECT_TRUE(moved[2]);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(7, moved.get_allocator().id());
    EXPECT_EQ(allocations_before, seq_support::AllocStats::total_allocations());

    IdBoolVector unequal_source(BoolAlloc(7));
    unequal_source.push_back(true);
    unequal_source.push_back(true);
    IdBoolVector unequal(cxx14::move(unequal_source), BoolAlloc(2));
    EXPECT_EQ(static_cast<std::size_t>(2), unequal.size());
    EXPECT_TRUE(unequal[1]);
    EXPECT_TRUE(unequal_source.empty());
    EXPECT_EQ(2, unequal.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqAllocator, DequeTagMovesDispatchOnRuntimeAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::deque<int, Alloc> IdDeque;

  seq_support::AllocStats::reset();
  {
    IdDeque source(Alloc(1));
    fill_sequence(source, 4);
    IdDeque moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(4), moved.size());
    EXPECT_EQ(1, moved.front());
    EXPECT_EQ(4, moved.back());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(1, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdDeque source(Alloc(1));
    fill_sequence(source, 3);
    IdDeque moved(cxx14::move(source), Alloc(2));
    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_EQ(3, moved.back());
    EXPECT_EQ(2, moved.get_allocator().id());
    EXPECT_TRUE(source.empty());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdDeque target(Alloc(3));
    fill_sequence(target, 2);
    IdDeque source(Alloc(4));
    fill_sequence(source, 3);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(3), target.size());
    EXPECT_EQ(3, target.back());
    EXPECT_EQ(3, target.get_allocator().id());
    EXPECT_TRUE(source.empty());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdDeque self(Alloc(5));
    fill_sequence(self, 2);
    self = cxx14::move(self);
    EXPECT_EQ(static_cast<std::size_t>(2), self.size());
    EXPECT_EQ(1, self.front());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqAllocator, ListTagMovesDispatchOnRuntimeAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::list<int, Alloc> IdList;

  seq_support::AllocStats::reset();
  {
    IdList source(Alloc(1));
    fill_sequence(source, 3);
    IdList moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_EQ(1, moved.front());
    EXPECT_EQ(3, moved.back());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(1, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdList source(Alloc(1));
    fill_sequence(source, 3);
    IdList moved(cxx14::move(source), Alloc(2));
    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_EQ(1, moved.front());
    EXPECT_EQ(2, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdList target(Alloc(3));
    fill_sequence(target, 2);
    IdList source(Alloc(3));
    fill_sequence(source, 4);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(4), target.size());
    EXPECT_EQ(4, target.back());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(3, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdList target(Alloc(4));
    fill_sequence(target, 1);
    IdList source(Alloc(5));
    fill_sequence(source, 3);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(3), target.size());
    EXPECT_EQ(3, target.back());
    EXPECT_EQ(4, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdList self(Alloc(6));
    fill_sequence(self, 2);
    self = cxx14::move(self);
    EXPECT_EQ(static_cast<std::size_t>(2), self.size());
    EXPECT_EQ(1, self.front());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqAllocator, ForwardListTagMovesDispatchOnRuntimeAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::forward_list<int, Alloc> IdForwardList;

  seq_support::AllocStats::reset();
  {
    IdForwardList source(Alloc(1));
    fill_front_sequence(source, 3);
    IdForwardList moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(3), element_count(moved));
    EXPECT_EQ(1, moved.front());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(1, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdForwardList source(Alloc(1));
    fill_front_sequence(source, 3);
    IdForwardList moved(cxx14::move(source), Alloc(2));
    EXPECT_EQ(static_cast<std::size_t>(3), element_count(moved));
    EXPECT_EQ(1, moved.front());
    EXPECT_EQ(2, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdForwardList target(Alloc(3));
    fill_front_sequence(target, 2);
    IdForwardList source(Alloc(3));
    fill_front_sequence(source, 4);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(4), element_count(target));
    EXPECT_EQ(1, target.front());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(3, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdForwardList target(Alloc(4));
    fill_front_sequence(target, 1);
    IdForwardList source(Alloc(5));
    fill_front_sequence(source, 3);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(3), element_count(target));
    EXPECT_EQ(1, target.front());
    EXPECT_EQ(4, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdForwardList self(Alloc(6));
    fill_front_sequence(self, 2);
    self = cxx14::move(self);
    EXPECT_EQ(static_cast<std::size_t>(2), element_count(self));
    EXPECT_EQ(1, self.front());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}
