// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联/无序容器半区：分配器扩展构造（桶数/范围形态）单元测试。
//
// 契约来源：docs/test-contract/container-associative.md
//   * 行 2（有序容器构造族）：`map/multimap(InputIt, InputIt, const Alloc&)`
//     （C++14 [map.cons]/[multimap.cons] 分配器扩展范围构造）；
//   * 行 13（无序容器构造族）：`unordered_*(size_type, const Alloc&)` 与
//     `unordered_*(size_type, const Hasher&, const Alloc&)`（C++14
//     [unord.req]/[unord.map.cons] 等）；
//   * 行 10/24（分配器感知）：`get_allocator()` 返回构造用分配器，桶/节点分配
//     记在传入 allocator 上，失败路径不泄漏。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <new>

#include "unit/container/assoc_support_alloc.hpp"

namespace
{

typedef assoc_support::TagAlloc<int> SetAlloc;
typedef assoc_support::TagAlloc<cxx14::pair<const int, int> > MapAlloc;

typedef cxx14::map<int, int, cxx14::container::less<int>, MapAlloc> AllocMap;
typedef cxx14::multimap<int, int, cxx14::container::less<int>, MapAlloc>
    AllocMultiMap;
typedef cxx14::unordered_map<int, int, cxx14::hash<int>, cxx14::equal_to<int>,
                            MapAlloc>
    AllocUnorderedMap;
typedef cxx14::unordered_multimap<int, int, cxx14::hash<int>,
                                  cxx14::equal_to<int>, MapAlloc>
    AllocUnorderedMultiMap;
typedef cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<int>,
                            SetAlloc>
    AllocUnorderedSet;
typedef cxx14::unordered_multiset<int, cxx14::hash<int>, cxx14::equal_to<int>,
                                  SetAlloc>
    AllocUnorderedMultiSet;

// 分配失败注入：构造期第一次 allocate 即抛 bad_alloc。
typedef assoc_support::ThrowingAlloc<cxx14::pair<const int, int> > ThrowMapAlloc;
typedef assoc_support::ThrowingAlloc<int> ThrowSetAlloc;
typedef cxx14::map<int, int, cxx14::container::less<int>, ThrowMapAlloc>
    ThrowMap;
typedef cxx14::unordered_map<int, int, cxx14::hash<int>, cxx14::equal_to<int>,
                             ThrowMapAlloc>
    ThrowUnorderedMap;

void fill_pairs(AllocMap& values, int count)
{
  for (int i = 1; i <= count; ++i)
    values.insert(cxx14::make_pair(i, i * 10));
}

} // namespace

// CONTRACT: container-associative:2
// CONTRACT: container-associative:10
// map/multimap 分配器扩展范围构造：用传入分配器分配节点、逐元素复制，
// 比较器取默认值；源容器不被修改。
TEST(AssocAllocatorExtendedCtor, OrderedRangeWithAllocator)
{
  assoc_support::AllocLedger::reset();
  {
    AllocMap source((MapAlloc(1)));
    fill_pairs(source, 3);

    AllocMap copied(source.begin(), source.end(), MapAlloc(2));
    EXPECT_EQ(static_cast<std::size_t>(3), copied.size());
    EXPECT_EQ(2, copied.get_allocator().id());
    EXPECT_TRUE(copied.find(1) != copied.end());
    EXPECT_EQ(30, copied.find(3)->second);
    EXPECT_EQ(static_cast<std::size_t>(3), source.size()); // 源不被修改
    EXPECT_GT(assoc_support::AllocLedger::allocations(2), 0L);
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  assoc_support::AllocLedger::reset();
  {
    AllocMultiMap source((MapAlloc(1)));
    source.insert(cxx14::make_pair(1, 10));
    source.insert(cxx14::make_pair(1, 20));
    source.insert(cxx14::make_pair(2, 30));

    AllocMultiMap copied(source.begin(), source.end(), MapAlloc(3));
    EXPECT_EQ(static_cast<std::size_t>(3), copied.size());
    EXPECT_EQ(3, copied.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), copied.count(1));
    EXPECT_EQ(static_cast<std::size_t>(3), source.size());
    EXPECT_GT(assoc_support::AllocLedger::allocations(3), 0L);
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:13
// CONTRACT: container-associative:24
// 无序容器桶数+分配器 / 桶数+哈希器+分配器构造：桶数下界可观察，
// 分配器实例可观察，后续插入记在传入 allocator 上。
TEST(AssocAllocatorExtendedCtor, UnorderedBucketCountWithAllocator)
{
  assoc_support::AllocLedger::reset();
  {
    AllocUnorderedMap by_alloc(17, MapAlloc(2));
    EXPECT_GE(by_alloc.bucket_count(), static_cast<std::size_t>(17));
    EXPECT_EQ(2, by_alloc.get_allocator().id());
    by_alloc.insert(cxx14::make_pair(1, 10));
    EXPECT_EQ(static_cast<std::size_t>(1), by_alloc.size());
    EXPECT_GT(assoc_support::AllocLedger::allocations(2), 0L);

    AllocUnorderedMap by_hash(19, cxx14::hash<int>(), MapAlloc(3));
    EXPECT_GE(by_hash.bucket_count(), static_cast<std::size_t>(19));
    EXPECT_EQ(3, by_hash.get_allocator().id());
    EXPECT_TRUE(by_hash.empty());
    EXPECT_GT(assoc_support::AllocLedger::allocations(3), 0L);
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  assoc_support::AllocLedger::reset();
  {
    AllocUnorderedMultiMap by_alloc(17, MapAlloc(2));
    EXPECT_GE(by_alloc.bucket_count(), static_cast<std::size_t>(17));
    EXPECT_EQ(2, by_alloc.get_allocator().id());
    by_alloc.insert(cxx14::make_pair(1, 10));
    by_alloc.insert(cxx14::make_pair(1, 20));
    EXPECT_EQ(static_cast<std::size_t>(2), by_alloc.size());
    EXPECT_EQ(static_cast<std::size_t>(2), by_alloc.count(1));
    EXPECT_GT(assoc_support::AllocLedger::allocations(2), 0L);

    AllocUnorderedMultiMap by_hash(19, cxx14::hash<int>(), MapAlloc(3));
    EXPECT_GE(by_hash.bucket_count(), static_cast<std::size_t>(19));
    EXPECT_EQ(3, by_hash.get_allocator().id());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  assoc_support::AllocLedger::reset();
  {
    AllocUnorderedSet by_alloc(17, SetAlloc(2));
    EXPECT_GE(by_alloc.bucket_count(), static_cast<std::size_t>(17));
    EXPECT_EQ(2, by_alloc.get_allocator().id());
    by_alloc.insert(1);
    EXPECT_EQ(static_cast<std::size_t>(1), by_alloc.count(1));
    EXPECT_GT(assoc_support::AllocLedger::allocations(2), 0L);

    AllocUnorderedSet by_hash(19, cxx14::hash<int>(), SetAlloc(3));
    EXPECT_GE(by_hash.bucket_count(), static_cast<std::size_t>(19));
    EXPECT_EQ(3, by_hash.get_allocator().id());
    EXPECT_TRUE(by_hash.empty());
    EXPECT_GT(assoc_support::AllocLedger::allocations(3), 0L);
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  assoc_support::AllocLedger::reset();
  {
    AllocUnorderedMultiSet by_alloc(17, SetAlloc(2));
    EXPECT_GE(by_alloc.bucket_count(), static_cast<std::size_t>(17));
    EXPECT_EQ(2, by_alloc.get_allocator().id());
    by_alloc.insert(1);
    by_alloc.insert(1);
    EXPECT_EQ(static_cast<std::size_t>(2), by_alloc.count(1));
    EXPECT_GT(assoc_support::AllocLedger::allocations(2), 0L);

    AllocUnorderedMultiSet by_hash(19, cxx14::hash<int>(), SetAlloc(3));
    EXPECT_GE(by_hash.bucket_count(), static_cast<std::size_t>(19));
    EXPECT_EQ(3, by_hash.get_allocator().id());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:2
// CONTRACT: container-associative:13
// 错误路径：分配器在构造期失败时抛 bad_alloc，已分配资源全部释放（无泄漏），
// 且不产生半构造对象（异常类型与标准一致）。
TEST(AssocAllocatorExtendedCtor, AllocatorFailureDuringConstruction)
{
  assoc_support::AllocLedger::reset();
  {
    AllocMap source((MapAlloc(1)));
    fill_pairs(source, 2);

    assoc_support::ThrowLedger::reset();
    assoc_support::ThrowLedger::armed() = 1;
    bool threw = false;
    try
      {
        ThrowMap failed(source.begin(), source.end(), ThrowMapAlloc());
        (void)failed;
      }
    catch (const std::bad_alloc&)
      {
        threw = true;
      }
    assoc_support::ThrowLedger::armed() = 0;
    EXPECT_TRUE(threw);
    EXPECT_EQ(static_cast<long>(0), assoc_support::ThrowLedger::allocations());
    EXPECT_EQ(assoc_support::ThrowLedger::allocations(),
              assoc_support::ThrowLedger::deallocations());
    EXPECT_EQ(static_cast<std::size_t>(2), source.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  assoc_support::ThrowLedger::reset();
  assoc_support::ThrowLedger::armed() = 1;
  bool threw = false;
  try
    {
      ThrowUnorderedMap failed(17, ThrowMapAlloc());
      (void)failed;
    }
  catch (const std::bad_alloc&)
    {
      threw = true;
    }
  assoc_support::ThrowLedger::armed() = 0;
  EXPECT_TRUE(threw);
  EXPECT_EQ(assoc_support::ThrowLedger::allocations(),
            assoc_support::ThrowLedger::deallocations());
}
