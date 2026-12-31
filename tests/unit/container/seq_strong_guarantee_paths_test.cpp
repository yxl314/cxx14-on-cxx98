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

typedef alloc_edge::PoccaAlloc<alloc_edge::ThrowingCopy> ThrowingCopyPocca;
typedef cxx14::vector<alloc_edge::ThrowingCopy, ThrowingCopyPocca>
    ThrowingCopyVector;

typedef alloc_edge::PoccaAlloc<int> IntPocca;
typedef cxx14::vector<int, IntPocca> PoccaVector;

typedef cxx14::list<int> IntList;

struct MergeLess
{
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

}

TEST(SeqStrongGuaranteePaths, VectorCopyAssignmentRollsBackOnElementThrow)
{
  alloc_edge::Ledger::reset();
  alloc_edge::ThrowingCopy::reset(-1);
  {
    ThrowingCopyVector source((ThrowingCopyPocca(1)));
    source.push_back(alloc_edge::ThrowingCopy(11));
    source.push_back(alloc_edge::ThrowingCopy(12));
    ThrowingCopyVector target((ThrowingCopyPocca(2)));
    target.push_back(alloc_edge::ThrowingCopy(90));
    ASSERT_EQ(static_cast<std::size_t>(3), static_cast<std::size_t>(
        alloc_edge::ThrowingCopy::alive()));

    alloc_edge::ThrowingCopy::budget() = 0;
    EXPECT_THROW(target = source, std::runtime_error);
    alloc_edge::ThrowingCopy::budget() = -1;

    EXPECT_EQ(2, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(1), target.size());
    EXPECT_EQ(90, target[0].value);
    ASSERT_EQ(static_cast<std::size_t>(2), source.size());
    EXPECT_EQ(11, source[0].value);
    EXPECT_EQ(3, alloc_edge::ThrowingCopy::alive());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
  EXPECT_EQ(0, alloc_edge::ThrowingCopy::alive());
}

TEST(SeqStrongGuaranteePaths, VectorCopyAssignmentRollsBackOnAllocatorThrow)
{
  alloc_edge::Ledger::reset();
  {
    PoccaVector source((IntPocca(1)));
    source.push_back(11);
    source.push_back(12);
    PoccaVector target((IntPocca(2)));
    target.push_back(90);

    IntPocca::throwing_copy_assignment() = true;
    EXPECT_THROW(target = source, std::runtime_error);
    IntPocca::throwing_copy_assignment() = false;

    EXPECT_TRUE(target.empty());
    EXPECT_EQ(2, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), source.size());
    EXPECT_EQ(11, source[0]);
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}

TEST(SeqStrongGuaranteePaths, VectorCopyAssignmentRollsBackOnAllocatorThrowEmptySource)
{
  alloc_edge::Ledger::reset();
  {
    PoccaVector source((IntPocca(1)));
    PoccaVector target((IntPocca(2)));
    target.push_back(90);

    IntPocca::throwing_copy_assignment() = true;
    EXPECT_THROW(target = source, std::runtime_error);
    IntPocca::throwing_copy_assignment() = false;

    EXPECT_TRUE(target.empty());
    EXPECT_EQ(2, target.get_allocator().id());
    EXPECT_TRUE(source.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}

TEST(SeqStrongGuaranteePaths, VectorTagInsertConstructionThrowKeepsContainerUsable)
{
  alloc_edge::PoisonAssign::reset();
  {
    cxx14::vector<alloc_edge::PoisonAssign> values;
    values.reserve(8);
    values.push_back(alloc_edge::PoisonAssign(1));
    values.push_back(alloc_edge::PoisonAssign(2));
    values.push_back(alloc_edge::PoisonAssign(3));

    alloc_edge::PoisonAssign::poison() = 42;
    bool threw = false;
    {
      alloc_edge::PoisonAssign poisoned(42);
      try
        {
          values.insert(values.begin() + 1,
                        cxx14::tag<alloc_edge::PoisonAssign>(poisoned));
        }
      catch (const std::runtime_error&)
        {
          threw = true;
        }
    }
    alloc_edge::PoisonAssign::poison() = -1000;

    EXPECT_TRUE(threw);
    EXPECT_EQ(static_cast<std::size_t>(8), values.capacity());
    ASSERT_EQ(static_cast<std::size_t>(4), values.size());
    EXPECT_EQ(static_cast<int>(values.size()),
              alloc_edge::PoisonAssign::alive());
    EXPECT_EQ(1, values[0].value);
    EXPECT_EQ(3, values[3].value);

    values.push_back(alloc_edge::PoisonAssign(7));
    EXPECT_EQ(static_cast<std::size_t>(5), values.size());
    EXPECT_EQ(7, values[4].value);
  }
  EXPECT_EQ(0, alloc_edge::PoisonAssign::alive());
}

TEST(SeqStrongGuaranteePaths, ListMergeComparatorTrueArm)
{
  IntList target;
  target.push_back(1);
  target.push_back(3);
  target.push_back(5);
  IntList source;
  source.push_back(2);
  source.push_back(4);
  source.push_back(6);

  target.merge(source, MergeLess());

  ASSERT_EQ(static_cast<std::size_t>(6), target.size());
  EXPECT_TRUE(source.empty());
  const int expected[] = {1, 2, 3, 4, 5, 6};
  std::size_t index = 0;
  for (IntList::const_iterator it = target.begin(); it != target.end(); ++it)
    {
      EXPECT_EQ(expected[index], *it);
      ++index;
    }
  EXPECT_EQ(static_cast<std::size_t>(6), index);
}

TEST(SeqStrongGuaranteePaths, ListSpliceRangePositionEqualsLastIsNoop)
{
  IntList values;
  values.push_back(1);
  values.push_back(2);
  values.push_back(3);

  IntList::iterator first = values.begin();
  ++first;
  values.splice(values.end(), values, first, values.end());

  ASSERT_EQ(static_cast<std::size_t>(3), values.size());
  IntList::const_iterator it = values.begin();
  EXPECT_EQ(1, *it);
  ++it;
  EXPECT_EQ(2, *it);
  ++it;
  EXPECT_EQ(3, *it);
  ++it;
  EXPECT_TRUE(it == values.end());
}
