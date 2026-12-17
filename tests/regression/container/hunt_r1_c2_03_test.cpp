// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归用例：HUNT-R1-C2-03 —— 8 类关联/无序容器的 tag 移动赋值必须按
// propagate_on_container_move_assignment 分派（C++14 [container.requirements.
// general]/11）：POC-MA=true 且实例不等 → 传播分配器并 O(1) 接管源节点；
// POC-MA 缺失/false 且实例不等 → 用目标分配器重建、源节点由源分配器释放。
// 当前实现曾把 POC-MA 硬编码为 false_type，POC-MA=true 被忽略。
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
typedef hunt_r1_c2::PlainAlloc<int> PlainSetAlloc;
typedef hunt_r1_c2::PlainAlloc<cxx14::pair<const int, int> > PlainMapAlloc;

typedef cxx14::map<int, int, cxx14::container::less<int>, MapAlloc> PropMap;
typedef cxx14::multimap<int, int, cxx14::container::less<int>, MapAlloc>
    PropMultiMap;
typedef cxx14::set<int, cxx14::container::less<int>, SetAlloc> PropSet;
typedef cxx14::multiset<int, cxx14::container::less<int>, SetAlloc>
    PropMultiSet;
typedef cxx14::unordered_map<int, int, cxx14::hash<int>, cxx14::equal_to<int>,
                             MapAlloc>
    PropUnorderedMap;
typedef cxx14::unordered_multimap<int, int, cxx14::hash<int>,
                                  cxx14::equal_to<int>, MapAlloc>
    PropUnorderedMultiMap;
typedef cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<int>,
                             SetAlloc>
    PropUnorderedSet;
typedef cxx14::unordered_multiset<int, cxx14::hash<int>, cxx14::equal_to<int>,
                                  SetAlloc>
    PropUnorderedMultiSet;

typedef cxx14::map<int, int, cxx14::container::less<int>, PlainMapAlloc>
    PlainMap;
typedef cxx14::set<int, cxx14::container::less<int>, PlainSetAlloc>
    PlainSet;

} // namespace

// REGRESSION: HUNT-R1-C2-03
TEST(ContainerRegression, HuntR1C203MoveAssignmentPropagatesAllocatorWithPocma)
{
  hunt_r1_c2::Ledger::reset();
  {
    // 有序 4 类：源 id=5、目标 id=3，POC-MA=true → 目标改用 5 且 O(1) 接管。
    PropMap map_source((MapAlloc(5)));
    map_source.insert(cxx14::make_pair(1, 10));
    map_source.insert(cxx14::make_pair(2, 20));
    const int* map_first = &(*map_source.begin()).second;
    PropMap map_target((MapAlloc(3)));
    map_target.insert(cxx14::make_pair(9, 90));
    map_target = cxx14::move(map_source);
    EXPECT_EQ(5, map_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), map_target.size());
    EXPECT_TRUE(map_source.empty());
    EXPECT_EQ(map_first, &(*map_target.begin()).second); // 节点被接管（O(1)）

    PropMultiMap multimap_source((MapAlloc(6)));
    multimap_source.insert(cxx14::make_pair(1, 10));
    multimap_source.insert(cxx14::make_pair(1, 20));
    PropMultiMap multimap_target((MapAlloc(4)));
    multimap_target = cxx14::move(multimap_source);
    EXPECT_EQ(6, multimap_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), multimap_target.size());
    EXPECT_TRUE(multimap_source.empty());

    PropSet set_source((SetAlloc(5)));
    set_source.insert(1);
    set_source.insert(2);
    const int* set_first = &*set_source.begin();
    PropSet set_target((SetAlloc(3)));
    set_target.insert(9);
    set_target = cxx14::move(set_source);
    EXPECT_EQ(5, set_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), set_target.size());
    EXPECT_TRUE(set_source.empty());
    EXPECT_EQ(set_first, &*set_target.begin());

    PropMultiSet multiset_source((SetAlloc(6)));
    multiset_source.insert(1);
    multiset_source.insert(1);
    PropMultiSet multiset_target((SetAlloc(4)));
    multiset_target = cxx14::move(multiset_source);
    EXPECT_EQ(6, multiset_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), multiset_target.size());
    EXPECT_TRUE(multiset_source.empty());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());

  hunt_r1_c2::Ledger::reset();
  {
    // 无序 4 类：同语义（POC-MA=true → 传播 + O(1) 接管）。
    PropUnorderedMap umap_source((MapAlloc(5)));
    umap_source.insert(cxx14::make_pair(1, 10));
    umap_source.insert(cxx14::make_pair(2, 20));
    const int* umap_first = &(*umap_source.begin()).second;
    PropUnorderedMap umap_target((MapAlloc(3)));
    umap_target.insert(cxx14::make_pair(9, 90));
    umap_target = cxx14::move(umap_source);
    EXPECT_EQ(5, umap_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), umap_target.size());
    EXPECT_TRUE(umap_source.empty());
    EXPECT_EQ(umap_first, &(*umap_target.begin()).second);

    PropUnorderedMultiMap umultimap_source((MapAlloc(6)));
    umultimap_source.insert(cxx14::make_pair(1, 10));
    umultimap_source.insert(cxx14::make_pair(1, 20));
    PropUnorderedMultiMap umultimap_target((MapAlloc(4)));
    umultimap_target = cxx14::move(umultimap_source);
    EXPECT_EQ(6, umultimap_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), umultimap_target.size());
    EXPECT_TRUE(umultimap_source.empty());

    PropUnorderedSet uset_source((SetAlloc(5)));
    uset_source.insert(1);
    uset_source.insert(2);
    const int* uset_first = &*uset_source.begin();
    PropUnorderedSet uset_target((SetAlloc(3)));
    uset_target.insert(9);
    uset_target = cxx14::move(uset_source);
    EXPECT_EQ(5, uset_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), uset_target.size());
    EXPECT_TRUE(uset_source.empty());
    EXPECT_EQ(uset_first, &*uset_target.begin());

    PropUnorderedMultiSet umultiset_source((SetAlloc(6)));
    umultiset_source.insert(1);
    umultiset_source.insert(1);
    PropUnorderedMultiSet umultiset_target((SetAlloc(4)));
    umultiset_target = cxx14::move(umultiset_source);
    EXPECT_EQ(6, umultiset_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), umultiset_target.size());
    EXPECT_TRUE(umultiset_source.empty());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}

// REGRESSION: HUNT-R1-C2-03
TEST(ContainerRegression, HuntR1C203MoveAssignmentKeepsAllocatorWithoutPocma)
{
  // 分配器没有 POC-MA 钩子且实例不等：目标保持自己的分配器实例，元素逐元素
  // 搬到目标分配器的节点，源清空（源节点由源分配器释放，不跨 allocator）。
  hunt_r1_c2::Ledger::reset();
  {
    PlainMap map_source((PlainMapAlloc(5)));
    map_source.insert(cxx14::make_pair(1, 10));
    map_source.insert(cxx14::make_pair(2, 20));
    PlainMap map_target((PlainMapAlloc(3)));
    map_target.insert(cxx14::make_pair(9, 90));
    map_target = cxx14::move(map_source);
    EXPECT_EQ(3, map_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), map_target.size());
    EXPECT_TRUE(map_target.find(1) != map_target.end());
    EXPECT_TRUE(map_target.find(9) == map_target.end());
    EXPECT_TRUE(map_source.empty());

    PlainSet set_source((PlainSetAlloc(6)));
    set_source.insert(1);
    PlainSet set_target((PlainSetAlloc(4)));
    set_target = cxx14::move(set_source);
    EXPECT_EQ(4, set_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(1), set_target.size());
    EXPECT_TRUE(set_source.empty());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}
