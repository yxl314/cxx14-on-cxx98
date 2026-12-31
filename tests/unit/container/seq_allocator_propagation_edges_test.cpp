// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <stdexcept>

#include "unit/container/allocator_edge_support.hpp"

namespace
{

typedef alloc_edge::PoccaAlloc<int> IntPocca;
typedef alloc_edge::StatelessPoccaAlloc<int> IntStateless;
typedef cxx14::vector<int, IntPocca> PoccaVector;
typedef cxx14::vector<int, IntStateless> StatelessVector;
typedef cxx14::deque<int, IntPocca> PoccaDeque;
typedef cxx14::deque<int, IntStateless> StatelessDeque;
typedef cxx14::list<int, IntPocca> PoccaList;
typedef cxx14::list<int, IntStateless> StatelessList;
typedef cxx14::forward_list<int, IntPocca> PoccaForwardList;
typedef cxx14::forward_list<int, IntStateless> StatelessForwardList;

typedef alloc_edge::PoccaAlloc<bool> BoolPocca;
typedef alloc_edge::StatelessPoccaAlloc<bool> BoolStateless;
typedef cxx14::vector<bool, BoolPocca> PoccaBoolVector;
typedef cxx14::vector<bool, BoolStateless> StatelessBoolVector;

template <typename ForwardContainer>
std::size_t element_count(const ForwardContainer& values)
{
  std::size_t count = 0;
  for (typename ForwardContainer::const_iterator it = values.begin();
       it != values.end(); ++it)
    ++count;
  return count;
}

void expect_vector_after_unequal_assign(const PoccaVector& target)
{
  EXPECT_EQ(2, target.get_allocator().id());
  ASSERT_EQ(static_cast<std::size_t>(2), target.size());
  EXPECT_EQ(11, target[0]);
  EXPECT_EQ(12, target[1]);
}

}

TEST(SeqAllocatorPropagationEdges, VectorCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    PoccaVector source((IntPocca(1)));
    source.push_back(11);
    source.push_back(12);
    PoccaVector target((IntPocca(1)));
    target.push_back(99);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_EQ(11, target[0]);
    EXPECT_EQ(12, target[1]);
    EXPECT_EQ(static_cast<std::size_t>(2), source.size());

    StatelessVector stateless_source;
    stateless_source.push_back(21);
    StatelessVector stateless_target;
    stateless_target.push_back(22);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), stateless_target.size());
    EXPECT_EQ(21, stateless_target[0]);
    EXPECT_EQ(static_cast<std::size_t>(1), stateless_source.size());

    PoccaVector unequal_source((IntPocca(2)));
    unequal_source.push_back(11);
    unequal_source.push_back(12);
    PoccaVector unequal_target((IntPocca(3)));
    unequal_target.push_back(90);
    unequal_target = unequal_source;
    expect_vector_after_unequal_assign(unequal_target);
    EXPECT_EQ(static_cast<std::size_t>(2), unequal_source.size());

    PoccaVector empty_source((IntPocca(4)));
    PoccaVector empty_target((IntPocca(5)));
    empty_target.push_back(50);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
    EXPECT_TRUE(empty_source.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
  EXPECT_GT(alloc_edge::Ledger::destructor_calls(), 0L);
}

TEST(SeqAllocatorPropagationEdges, VectorBoolCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    PoccaBoolVector source((BoolPocca(1)));
    source.push_back(true);
    source.push_back(false);
    PoccaBoolVector target((BoolPocca(1)));
    target.push_back(true);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_TRUE(target[0]);
    EXPECT_FALSE(target[1]);

    StatelessBoolVector stateless_source;
    stateless_source.push_back(true);
    StatelessBoolVector stateless_target;
    stateless_target.push_back(false);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), stateless_target.size());
    EXPECT_TRUE(stateless_target[0]);

    PoccaBoolVector unequal_source((BoolPocca(2)));
    unequal_source.push_back(false);
    unequal_source.push_back(true);
    PoccaBoolVector unequal_target((BoolPocca(3)));
    unequal_target.push_back(true);
    unequal_target = unequal_source;
    EXPECT_EQ(2, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_FALSE(unequal_target[0]);
    EXPECT_TRUE(unequal_target[1]);

    PoccaBoolVector empty_source((BoolPocca(4)));
    PoccaBoolVector empty_target((BoolPocca(5)));
    empty_target.push_back(true);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}

TEST(SeqAllocatorPropagationEdges, DequeCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    PoccaDeque source((IntPocca(1)));
    source.push_back(11);
    source.push_back(12);
    PoccaDeque target((IntPocca(1)));
    target.push_back(90);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_EQ(11, target[0]);
    EXPECT_EQ(12, target[1]);

    StatelessDeque stateless_source;
    stateless_source.push_back(21);
    StatelessDeque stateless_target;
    stateless_target.push_back(22);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), stateless_target.size());
    EXPECT_EQ(21, stateless_target[0]);

    PoccaDeque unequal_source((IntPocca(2)));
    unequal_source.push_back(11);
    unequal_source.push_back(12);
    PoccaDeque unequal_target((IntPocca(3)));
    unequal_target.push_back(90);
    unequal_target = unequal_source;
    EXPECT_EQ(2, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_EQ(11, unequal_target[0]);
    EXPECT_EQ(12, unequal_target[1]);
    EXPECT_EQ(static_cast<std::size_t>(2), unequal_source.size());

    PoccaDeque empty_source((IntPocca(4)));
    PoccaDeque empty_target((IntPocca(5)));
    empty_target.push_back(50);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
  EXPECT_GT(alloc_edge::Ledger::destructor_calls(), 0L);
}

TEST(SeqAllocatorPropagationEdges, ListCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    PoccaList source((IntPocca(1)));
    source.push_back(11);
    source.push_back(12);
    PoccaList target((IntPocca(1)));
    target.push_back(90);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_EQ(11, *target.begin());
    EXPECT_EQ(12, *(++target.begin()));

    StatelessList stateless_source;
    stateless_source.push_back(21);
    StatelessList stateless_target;
    stateless_target.push_back(22);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), stateless_target.size());
    EXPECT_EQ(21, *stateless_target.begin());

    PoccaList unequal_source((IntPocca(2)));
    unequal_source.push_back(11);
    unequal_source.push_back(12);
    PoccaList unequal_target((IntPocca(3)));
    unequal_target.push_back(90);
    unequal_target = unequal_source;
    EXPECT_EQ(2, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_EQ(11, *unequal_target.begin());
    EXPECT_EQ(12, *(++unequal_target.begin()));
    EXPECT_EQ(static_cast<std::size_t>(2), unequal_source.size());

    PoccaList empty_source((IntPocca(4)));
    PoccaList empty_target((IntPocca(5)));
    empty_target.push_back(50);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}

TEST(SeqAllocatorPropagationEdges, ForwardListCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    PoccaForwardList source((IntPocca(1)));
    source.push_front(12);
    source.push_front(11);
    PoccaForwardList target((IntPocca(1)));
    target.push_front(90);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), element_count(target));
    EXPECT_EQ(11, *target.begin());
    EXPECT_EQ(12, *(++target.begin()));

    StatelessForwardList stateless_source;
    stateless_source.push_front(21);
    StatelessForwardList stateless_target;
    stateless_target.push_front(22);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), element_count(stateless_target));
    EXPECT_EQ(21, *stateless_target.begin());

    PoccaForwardList unequal_source((IntPocca(2)));
    unequal_source.push_front(12);
    unequal_source.push_front(11);
    PoccaForwardList unequal_target((IntPocca(3)));
    unequal_target.push_front(90);
    unequal_target = unequal_source;
    EXPECT_EQ(2, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), element_count(unequal_target));
    EXPECT_EQ(11, *unequal_target.begin());
    EXPECT_EQ(12, *(++unequal_target.begin()));

    PoccaForwardList empty_source((IntPocca(4)));
    PoccaForwardList empty_target((IntPocca(5)));
    empty_target.push_front(50);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}
