// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/assoc_support_alloc.hpp"

namespace
{

typedef assoc_support::TagAlloc<int> SetAlloc;
typedef assoc_support::TagAlloc<cxx14::pair<const int, int> > MapAlloc;

typedef cxx14::map<int, int, cxx14::container::less<int>, MapAlloc> AllocMap;
typedef cxx14::multimap<int, int, cxx14::container::less<int>, MapAlloc>
    AllocMultiMap;
typedef cxx14::multiset<int, cxx14::container::less<int>, SetAlloc>
    AllocMultiSet;

void fill_pairs(AllocMap& values, int count)
{
  for (int i = 1; i <= count; ++i)
    values.insert(cxx14::make_pair(i, i * 10));
}

}

TEST(AssocAllocatorCtorEdges, MapTagMoveWithAllocatorEqualAndUnequal)
{
  assoc_support::AllocLedger::reset();
  {
    AllocMap source((MapAlloc(1)));
    fill_pairs(source, 2);
    AllocMap equal_target(cxx14::move(source), MapAlloc(1));
    EXPECT_EQ(1, equal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), equal_target.size());
    EXPECT_TRUE(equal_target.find(1) != equal_target.end());
    EXPECT_TRUE(equal_target.find(2) != equal_target.end());
    EXPECT_TRUE(source.empty());

    AllocMap unequal_source((MapAlloc(2)));
    fill_pairs(unequal_source, 2);
    AllocMap unequal_target(cxx14::move(unequal_source), MapAlloc(3));
    EXPECT_EQ(3, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_TRUE(unequal_target.find(1) != unequal_target.end());
    EXPECT_TRUE(unequal_target.find(2) != unequal_target.end());
    EXPECT_TRUE(unequal_source.empty());
    EXPECT_GT(assoc_support::AllocLedger::allocations(3), 0L);
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

TEST(AssocAllocatorCtorEdges, MultiMapTagMoveWithAllocatorEqualAndUnequal)
{
  assoc_support::AllocLedger::reset();
  {
    AllocMultiMap source((MapAlloc(1)));
    source.insert(cxx14::make_pair(1, 10));
    source.insert(cxx14::make_pair(1, 20));
    AllocMultiMap equal_target(cxx14::move(source), MapAlloc(1));
    EXPECT_EQ(1, equal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), equal_target.size());
    EXPECT_EQ(static_cast<std::size_t>(2), equal_target.count(1));
    EXPECT_TRUE(source.empty());

    AllocMultiMap unequal_source((MapAlloc(2)));
    unequal_source.insert(cxx14::make_pair(1, 10));
    unequal_source.insert(cxx14::make_pair(1, 20));
    AllocMultiMap unequal_target(cxx14::move(unequal_source), MapAlloc(3));
    EXPECT_EQ(3, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_EQ(static_cast<std::size_t>(2), unequal_target.count(1));
    EXPECT_TRUE(unequal_source.empty());
    EXPECT_GT(assoc_support::AllocLedger::allocations(3), 0L);
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

TEST(AssocAllocatorCtorEdges, MultiSetTagMoveWithAllocatorEqualAndUnequal)
{
  assoc_support::AllocLedger::reset();
  {
    AllocMultiSet source((SetAlloc(1)));
    source.insert(5);
    source.insert(5);
    AllocMultiSet equal_target(cxx14::move(source), SetAlloc(1));
    EXPECT_EQ(1, equal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), equal_target.size());
    EXPECT_EQ(static_cast<std::size_t>(2), equal_target.count(5));
    EXPECT_TRUE(source.empty());

    AllocMultiSet unequal_source((SetAlloc(2)));
    unequal_source.insert(5);
    unequal_source.insert(5);
    AllocMultiSet unequal_target(cxx14::move(unequal_source), SetAlloc(3));
    EXPECT_EQ(3, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_EQ(static_cast<std::size_t>(2), unequal_target.count(5));
    EXPECT_TRUE(unequal_source.empty());
    EXPECT_GT(assoc_support::AllocLedger::allocations(3), 0L);
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}
