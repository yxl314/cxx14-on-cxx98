// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归用例：HUNT-R1-C2-02 —— 有序 4 类（map/multimap/set/multiset）拷贝赋值
// 必须在 propagate_on_container_copy_assignment=true 时传播分配器实例
// （C++14 [container.requirements.general]/9）；当前实现曾删除该分支，
// 目标保持旧分配器，与 unordered 4 类行为不一致。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "regression/container/hunt_r1_c2_support.hpp"

namespace
{

typedef hunt_r1_c2::PropAlloc<int> SetAlloc;
typedef hunt_r1_c2::PropAlloc<cxx14::pair<const int, int> > MapAlloc;

typedef cxx14::map<int, int, cxx14::container::less<int>, MapAlloc> PropMap;
typedef cxx14::multimap<int, int, cxx14::container::less<int>, MapAlloc>
    PropMultiMap;
typedef cxx14::set<int, cxx14::container::less<int>, SetAlloc> PropSet;
typedef cxx14::multiset<int, cxx14::container::less<int>, SetAlloc>
    PropMultiSet;

typedef hunt_r1_c2::PlainAlloc<int> PlainSetAlloc;
typedef hunt_r1_c2::PlainAlloc<cxx14::pair<const int, int> > PlainMapAlloc;
typedef cxx14::map<int, int, cxx14::container::less<int>, PlainMapAlloc>
    PlainMap;

} // namespace

// REGRESSION: HUNT-R1-C2-02
TEST(ContainerRegression, HuntR1C202CopyAssignmentPropagatesAllocator)
{
  hunt_r1_c2::Ledger::reset();
  {
    // 源 id=5，目标 id=3，实例不等：目标必须改用 5（源实例）。
    PropMap source((MapAlloc(5)));
    source.insert(cxx14::make_pair(1, 10));
    source.insert(cxx14::make_pair(2, 20));
    PropMap target((MapAlloc(3)));
    target.insert(cxx14::make_pair(9, 90));
    target = source;
    EXPECT_EQ(5, target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_TRUE(target.find(1) != target.end());
    EXPECT_TRUE(target.find(9) == target.end());
    EXPECT_EQ(static_cast<std::size_t>(2), source.size()); // 源不被修改

    PropMultiMap msource((MapAlloc(6)));
    msource.insert(cxx14::make_pair(1, 10));
    msource.insert(cxx14::make_pair(1, 20));
    PropMultiMap mtarget((MapAlloc(4)));
    mtarget = msource;
    EXPECT_EQ(6, mtarget.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), mtarget.size());

    PropSet ssource((SetAlloc(5)));
    ssource.insert(1);
    PropSet starget((SetAlloc(3)));
    starget.insert(9);
    starget = ssource;
    EXPECT_EQ(5, starget.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(1), starget.size());
    EXPECT_TRUE(starget.find(1) != starget.end());
    EXPECT_TRUE(starget.find(9) == starget.end());

    PropMultiSet mssource((SetAlloc(6)));
    mssource.insert(1);
    mssource.insert(1);
    PropMultiSet mstarget((SetAlloc(4)));
    mstarget = mssource;
    EXPECT_EQ(6, mstarget.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), mstarget.size());
  }
  // 旧存储由旧实例释放、新存储由传播后的实例释放：按 id 分账必须配平
  // （跨 allocator 释放会破坏本断言）。
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}

// REGRESSION: HUNT-R1-C2-02
TEST(ContainerRegression, HuntR1C202CopyAssignmentKeepsAllocatorWithoutPocca)
{
  // 分配器没有 POC-CA 钩子：拷贝赋值保持目标分配器实例（[container.
  // requirements.general]/9 的 false 分支），元素仍被完整复制。
  hunt_r1_c2::Ledger::reset();
  {
    PlainMap source((PlainMapAlloc(5)));
    source.insert(cxx14::make_pair(1, 10));
    PlainMap target((PlainMapAlloc(3)));
    target.insert(cxx14::make_pair(9, 90));
    target = source;
    EXPECT_EQ(3, target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(1), target.size());
    EXPECT_TRUE(target.find(1) != target.end());
    EXPECT_TRUE(target.find(9) == target.end());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}
