// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联容器半区：allocator-extended 构造的相等/不等分派单元测试
// —— R2 覆盖率收口。
//
// 覆盖目标（R2 修复引入的 map/multimap/multiset tag 移动 + 指定分配器构造）：
//   * 分配器实例相等 → O(1) 接管源红黑树（源变空、节点不重分配）；
//   * 分配器实例不等 → 用传入分配器逐元素重建节点后清空源（源节点由源
//     allocator 释放，禁止跨 allocator deallocate 的 UB）。
// 有状态分配器按运行期 id 判等；断言：元素/顺序、源变空、目标分配器实例、
// 按 id 分账配平（跨 allocator 释放会破坏分账）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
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

} // namespace

// map：tag 移动 + 指定分配器，实例相等/不等两臂。
TEST(AssocAllocatorCtorEdges, MapTagMoveWithAllocatorEqualAndUnequal)
{
  assoc_support::AllocLedger::reset();
  {
    // 实例相等：接管树（源变空），目标分配器实例 == 传入实例。
    AllocMap source((MapAlloc(1)));
    fill_pairs(source, 2);
    AllocMap equal_target(cxx14::move(source), MapAlloc(1));
    EXPECT_EQ(1, equal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), equal_target.size());
    EXPECT_TRUE(equal_target.find(1) != equal_target.end());
    EXPECT_TRUE(equal_target.find(2) != equal_target.end());
    EXPECT_TRUE(source.empty());

    // 实例不等：用传入实例逐元素重建，源节点由源实例释放后清空。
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

// multimap：同上（允许重复键，验证按元素个数重建）。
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

// multiset：同上（键容器，签名差异覆盖）。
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
