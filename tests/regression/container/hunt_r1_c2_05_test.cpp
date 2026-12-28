// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "regression/container/hunt_r1_c2_support.hpp"

namespace
{

typedef hunt_r1_c2::NoDefaultCompare NoDefaultCompare;
typedef hunt_r1_c2::PropAlloc<int> SetAlloc;
typedef hunt_r1_c2::PropAlloc<cxx14::pair<const int, int> > MapAlloc;

typedef cxx14::set<int, NoDefaultCompare, SetAlloc> NoDefaultSet;
typedef cxx14::multiset<int, NoDefaultCompare, SetAlloc> NoDefaultMultiSet;
typedef cxx14::map<int, int, NoDefaultCompare, MapAlloc> NoDefaultMap;
typedef cxx14::multimap<int, int, NoDefaultCompare, MapAlloc>
    NoDefaultMultiMap;

}

TEST(ContainerRegression, HuntR1C205MoveAllocConstructionKeepsComparator)
{
  hunt_r1_c2::Ledger::reset();
  {
    NoDefaultSet set_equal(NoDefaultCompare(1), SetAlloc(1));
    set_equal.insert(1);
    set_equal.insert(2);
    NoDefaultSet set_equal_dst(cxx14::move(set_equal), SetAlloc(1));
    EXPECT_EQ(1, set_equal_dst.key_comp().state);
    EXPECT_EQ(static_cast<std::size_t>(2), set_equal_dst.size());
    EXPECT_TRUE(set_equal.empty());

    NoDefaultSet set_unequal(NoDefaultCompare(1), SetAlloc(1));
    set_unequal.insert(1);
    set_unequal.insert(2);
    NoDefaultSet set_unequal_dst(cxx14::move(set_unequal), SetAlloc(2));
    EXPECT_EQ(1, set_unequal_dst.key_comp().state);
    EXPECT_EQ(static_cast<std::size_t>(2), set_unequal_dst.size());
    EXPECT_TRUE(set_unequal.empty());
    EXPECT_EQ(2, *set_unequal_dst.begin());

    NoDefaultMultiSet multiset_unequal(NoDefaultCompare(1), SetAlloc(1));
    multiset_unequal.insert(1);
    multiset_unequal.insert(1);
    NoDefaultMultiSet multiset_dst(cxx14::move(multiset_unequal), SetAlloc(2));
    EXPECT_EQ(1, multiset_dst.key_comp().state);
    EXPECT_EQ(static_cast<std::size_t>(2), multiset_dst.size());
    EXPECT_TRUE(multiset_unequal.empty());

    NoDefaultMap map_unequal(NoDefaultCompare(1), MapAlloc(1));
    map_unequal.insert(cxx14::make_pair(1, 10));
    map_unequal.insert(cxx14::make_pair(2, 20));
    NoDefaultMap map_dst(cxx14::move(map_unequal), MapAlloc(2));
    EXPECT_EQ(1, map_dst.key_comp().state);
    EXPECT_EQ(static_cast<std::size_t>(2), map_dst.size());
    EXPECT_TRUE(map_unequal.empty());

    NoDefaultMultiMap multimap_unequal(NoDefaultCompare(1), MapAlloc(1));
    multimap_unequal.insert(cxx14::make_pair(1, 10));
    multimap_unequal.insert(cxx14::make_pair(1, 20));
    NoDefaultMultiMap multimap_dst(cxx14::move(multimap_unequal), MapAlloc(2));
    EXPECT_EQ(1, multimap_dst.key_comp().state);
    EXPECT_EQ(static_cast<std::size_t>(2), multimap_dst.size());
    EXPECT_TRUE(multimap_unequal.empty());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}

TEST(ContainerRegression, HuntR1C205MoveAllocConstructionKeepsStatefulComparator)
{
  hunt_r1_c2::Ledger::reset();
  {
    NoDefaultSet source(NoDefaultCompare(7), SetAlloc(3));
    source.insert(1);
    source.insert(2);
    source.insert(3);
    NoDefaultSet target(cxx14::move(source), SetAlloc(3));
    EXPECT_EQ(7, target.key_comp().state);
    EXPECT_EQ(static_cast<std::size_t>(3), target.size());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}
