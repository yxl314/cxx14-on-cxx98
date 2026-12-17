// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联/无序容器半区：分配器传播（allocator propagation）单元测试。
//
// 契约来源：docs/test-contract/container-associative.md §1.1 #2/#10/#11 与
// §1.2 #13/#14/#24：
//   * 单参分配器构造（CONTAINER-002）；
//   * copy+alloc 用传入 allocator 逐元素复制（A-R4-CONTAINER-003/004）；
//   * tag move+alloc 按运行期 allocator 相等性分派——相等 O(1) 接管（源变空），
//     不等则目标 allocator 重建节点后清空源（禁止跨 allocator deallocate 的 UB）；
//   * copy assign 不传播 allocator；tag move assign 同样按相等性分派；
//   * get_allocator() 返回构造用分配器；分配/释放按 allocator 分账配平。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/assoc_support_alloc.hpp"
#include "unit/container/assoc_support_types.hpp"

namespace
{

typedef assoc_support::TagAlloc<int> SetAlloc;
typedef assoc_support::TagAlloc<cxx14::pair<const int, int> > MapAlloc;

typedef cxx14::map<int, int, cxx14::container::less<int>, MapAlloc> AllocMap;
typedef cxx14::multimap<int, int, cxx14::container::less<int>, MapAlloc>
    AllocMultiMap;
typedef cxx14::set<int, cxx14::container::less<int>, SetAlloc> AllocSet;
typedef cxx14::multiset<int, cxx14::container::less<int>, SetAlloc>
    AllocMultiSet;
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

// ---- 通用检查（只依赖容器公开面：size/empty/find/get_allocator） ----------

template <typename Container, typename Alloc>
void check_copy_alloc(const Container& src, const Alloc& alloc, int alloc_id,
                      std::size_t expected_size)
{
  Container copy(src, alloc);
  EXPECT_EQ(expected_size, copy.size());
  EXPECT_EQ(alloc_id, copy.get_allocator().id());
  EXPECT_TRUE(copy.find(1) != copy.end());
  EXPECT_EQ(expected_size, src.size()); // 源容器不被修改
}

template <typename Container, typename Alloc>
void check_tag_move_alloc_equal(Container src, const Alloc& alloc, int alloc_id,
                                std::size_t expected_size)
{
  Container dst(cxx14::move(src), alloc);
  EXPECT_EQ(alloc_id, dst.get_allocator().id());
  EXPECT_EQ(expected_size, dst.size());
  EXPECT_TRUE(dst.find(1) != dst.end());
  EXPECT_TRUE(src.empty()); // 相等 -> O(1) 接管，源变空
}

template <typename Container, typename Alloc>
void check_tag_move_alloc_unequal(Container src, const Alloc& alloc,
                                  int alloc_id, std::size_t expected_size)
{
  Container dst(cxx14::move(src), alloc);
  EXPECT_EQ(alloc_id, dst.get_allocator().id());
  EXPECT_EQ(expected_size, dst.size());
  EXPECT_TRUE(dst.find(1) != dst.end());
  EXPECT_TRUE(src.empty()); // 不等 -> 目标 allocator 重建后清空源
  EXPECT_TRUE(assoc_support::AllocLedger::allocations(alloc_id) > 0);
}

template <typename Container>
void check_tag_move_assign_equal(Container target, Container source,
                                 int target_alloc_id,
                                 std::size_t expected_size)
{
  target = cxx14::move(source);
  EXPECT_EQ(target_alloc_id, target.get_allocator().id());
  EXPECT_EQ(expected_size, target.size());
  EXPECT_TRUE(target.find(1) != target.end());
  EXPECT_TRUE(source.empty());
}

template <typename Container>
void check_tag_move_assign_unequal(Container target, Container source,
                                   int target_alloc_id,
                                   std::size_t expected_size)
{
  target = cxx14::move(source);
  EXPECT_EQ(target_alloc_id, target.get_allocator().id()); // 目标 allocator 不变
  EXPECT_EQ(expected_size, target.size());
  EXPECT_TRUE(target.find(1) != target.end());
  EXPECT_TRUE(source.empty());
}

template <typename Container>
void fill_keys(Container& c, int count)
{
  for (int i = 1; i <= count; ++i)
    c.insert(i);
}

template <typename Container>
void fill_pairs(Container& c, int count)
{
  for (int i = 1; i <= count; ++i)
    c.insert(cxx14::make_pair(i, i * 10));
}

} // namespace

// CONTRACT: container-associative:2
// CONTRACT: container-associative:10
// map：单参 allocator 构造、copy+alloc、tag move+alloc（相等/不等）、tag 移动赋值。
TEST(AssocAllocator, MapPropagation)
{
  assoc_support::AllocLedger::reset();
  {
    AllocMap by_alloc(MapAlloc(1));
    EXPECT_EQ(1, by_alloc.get_allocator().id());
    fill_pairs(by_alloc, 3);

    AllocMap by_compare_alloc(cxx14::container::less<int>(), MapAlloc(1));
    EXPECT_EQ(1, by_compare_alloc.get_allocator().id());

    check_copy_alloc(by_alloc, MapAlloc(2), 2, 3);
    check_copy_alloc(by_alloc, MapAlloc(1), 1, 3);
    check_tag_move_alloc_equal(by_alloc, MapAlloc(1), 1, 3);
    check_tag_move_alloc_unequal(by_alloc, MapAlloc(3), 3, 3);

    check_tag_move_assign_equal(AllocMap(MapAlloc(1)), by_alloc, 1, 3);

    AllocMap assign_source(MapAlloc(2));
    fill_pairs(assign_source, 3);
    check_tag_move_assign_unequal(AllocMap(MapAlloc(1)), assign_source, 1, 3);

    // copy assign 不传播 allocator。
    AllocMap copy_target(MapAlloc(1));
    copy_target.insert(cxx14::make_pair(9, 90));
    copy_target = by_alloc;
    EXPECT_EQ(1, copy_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(3), copy_target.size());

    // 自 tag 赋值安全（no-op）。
    by_alloc = cxx14::move(by_alloc);
    EXPECT_EQ(static_cast<std::size_t>(3), by_alloc.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:2
// CONTRACT: container-associative:10
// multimap：allocator 扩展构造与 tag 移动（round 4 补齐的形态）。
TEST(AssocAllocator, MultiMapPropagation)
{
  assoc_support::AllocLedger::reset();
  {
    AllocMultiMap by_alloc(MapAlloc(1));
    EXPECT_EQ(1, by_alloc.get_allocator().id());
    fill_pairs(by_alloc, 3);

    check_copy_alloc(by_alloc, MapAlloc(2), 2, 3);
    check_tag_move_alloc_equal(by_alloc, MapAlloc(1), 1, 3);
    check_tag_move_alloc_unequal(by_alloc, MapAlloc(3), 3, 3);
    check_tag_move_assign_equal(AllocMultiMap(MapAlloc(1)), by_alloc, 1, 3);

    AllocMultiMap assign_source(MapAlloc(2));
    fill_pairs(assign_source, 3);
    check_tag_move_assign_unequal(AllocMultiMap(MapAlloc(1)), assign_source, 1, 3);
    by_alloc = cxx14::move(by_alloc);
    EXPECT_EQ(static_cast<std::size_t>(3), by_alloc.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:2
// CONTRACT: container-associative:10
// set：单参 allocator 构造、copy+alloc、tag move+alloc（相等/不等）。
TEST(AssocAllocator, SetPropagation)
{
  assoc_support::AllocLedger::reset();
  {
    AllocSet by_alloc(SetAlloc(1));
    EXPECT_EQ(1, by_alloc.get_allocator().id());
    fill_keys(by_alloc, 3);

    check_copy_alloc(by_alloc, SetAlloc(2), 2, 3);
    check_tag_move_alloc_equal(by_alloc, SetAlloc(1), 1, 3);
    check_tag_move_alloc_unequal(by_alloc, SetAlloc(3), 3, 3);
    check_tag_move_assign_equal(AllocSet(SetAlloc(1)), by_alloc, 1, 3);

    AllocSet assign_source(SetAlloc(2));
    fill_keys(assign_source, 3);
    check_tag_move_assign_unequal(AllocSet(SetAlloc(1)), assign_source, 1, 3);

    AllocSet copy_target(SetAlloc(1));
    copy_target.insert(9);
    copy_target = by_alloc;
    EXPECT_EQ(1, copy_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(3), copy_target.size());

    by_alloc = cxx14::move(by_alloc);
    EXPECT_EQ(static_cast<std::size_t>(3), by_alloc.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:2
// CONTRACT: container-associative:10
// multiset：allocator 扩展构造与 tag 移动（BUG-TESTREWRITE-CONTAINER-001 回归）。
TEST(AssocAllocator, MultiSetPropagation)
{
  assoc_support::AllocLedger::reset();
  {
    AllocMultiSet by_alloc(SetAlloc(1));
    EXPECT_EQ(1, by_alloc.get_allocator().id());
    fill_keys(by_alloc, 3);

    check_copy_alloc(by_alloc, SetAlloc(2), 2, 3);
    check_tag_move_alloc_equal(by_alloc, SetAlloc(1), 1, 3);
    check_tag_move_alloc_unequal(by_alloc, SetAlloc(3), 3, 3);
    check_tag_move_assign_equal(AllocMultiSet(SetAlloc(1)), by_alloc, 1, 3);
    by_alloc = cxx14::move(by_alloc);
    EXPECT_EQ(static_cast<std::size_t>(3), by_alloc.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:13
// CONTRACT: container-associative:24
// unordered_map：allocator 扩展构造、copy+alloc 保留 hash/eq 状态、tag 移动赋值。
TEST(AssocAllocator, UnorderedMapPropagation)
{
  assoc_support::AllocLedger::reset();
  typedef cxx14::unordered_map<int, int, assoc_support::StatefulHash,
                               assoc_support::StatefulEq, MapAlloc>
      StatefulAllocUnorderedMap;
  int hash_calls = 0;
  int eq_calls = 0;
  {
    StatefulAllocUnorderedMap by_alloc(
        0, assoc_support::StatefulHash(7, &hash_calls),
        assoc_support::StatefulEq(8, &eq_calls), MapAlloc(1));
    EXPECT_EQ(1, by_alloc.get_allocator().id());
    EXPECT_EQ(7, by_alloc.hash_function().id);
    EXPECT_EQ(8, by_alloc.key_eq().id);
    fill_pairs(by_alloc, 3);

    StatefulAllocUnorderedMap copy(by_alloc, MapAlloc(2));
    EXPECT_EQ(2, copy.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(3), copy.size());
    EXPECT_EQ(7, copy.hash_function().id); // copy+alloc 保留源 hash/eq
    EXPECT_EQ(8, copy.key_eq().id);
    EXPECT_TRUE(copy.find(1) != copy.end());

    check_tag_move_alloc_equal(by_alloc, MapAlloc(1), 1, 3);
    check_tag_move_alloc_unequal(by_alloc, MapAlloc(3), 3, 3);

    AllocUnorderedMap assign_source(MapAlloc(2));
    fill_pairs(assign_source, 3);
    check_tag_move_assign_unequal(AllocUnorderedMap(MapAlloc(1)), assign_source,
                                  1, 3);
    by_alloc = cxx14::move(by_alloc);
    EXPECT_EQ(static_cast<std::size_t>(3), by_alloc.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:13
// CONTRACT: container-associative:24
// unordered_multimap：allocator 扩展构造与 tag 移动（A-R4-CONTAINER-002 回归）。
TEST(AssocAllocator, UnorderedMultiMapPropagation)
{
  assoc_support::AllocLedger::reset();
  {
    AllocUnorderedMultiMap by_alloc(MapAlloc(1));
    EXPECT_EQ(1, by_alloc.get_allocator().id());
    fill_pairs(by_alloc, 3);

    check_copy_alloc(by_alloc, MapAlloc(2), 2, 3);
    check_tag_move_alloc_equal(by_alloc, MapAlloc(1), 1, 3);
    check_tag_move_alloc_unequal(by_alloc, MapAlloc(3), 3, 3);
    check_tag_move_assign_equal(AllocUnorderedMultiMap(MapAlloc(1)), by_alloc, 1,
                                3);

    AllocUnorderedMultiMap assign_source(MapAlloc(2));
    fill_pairs(assign_source, 3);
    check_tag_move_assign_unequal(AllocUnorderedMultiMap(MapAlloc(1)),
                                  assign_source, 1, 3);
    by_alloc = cxx14::move(by_alloc);
    EXPECT_EQ(static_cast<std::size_t>(3), by_alloc.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:13
// CONTRACT: container-associative:24
// unordered_set：allocator 扩展构造与 tag 移动（BUG-TESTREWRITE-CONTAINER-001 回归）。
TEST(AssocAllocator, UnorderedSetPropagation)
{
  assoc_support::AllocLedger::reset();
  {
    AllocUnorderedSet by_alloc(SetAlloc(1));
    EXPECT_EQ(1, by_alloc.get_allocator().id());
    fill_keys(by_alloc, 3);

    check_copy_alloc(by_alloc, SetAlloc(2), 2, 3);
    check_tag_move_alloc_equal(by_alloc, SetAlloc(1), 1, 3);
    check_tag_move_alloc_unequal(by_alloc, SetAlloc(3), 3, 3);
    check_tag_move_assign_equal(AllocUnorderedSet(SetAlloc(1)), by_alloc, 1, 3);

    AllocUnorderedSet set_assign_source(SetAlloc(2));
    fill_keys(set_assign_source, 3);
    check_tag_move_assign_unequal(AllocUnorderedSet(SetAlloc(1)),
                                  set_assign_source, 1, 3);
    by_alloc = cxx14::move(by_alloc);
    EXPECT_EQ(static_cast<std::size_t>(3), by_alloc.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:13
// CONTRACT: container-associative:24
// unordered_multiset：allocator 扩展构造与 tag 移动。
TEST(AssocAllocator, UnorderedMultiSetPropagation)
{
  assoc_support::AllocLedger::reset();
  {
    AllocUnorderedMultiSet by_alloc(SetAlloc(1));
    EXPECT_EQ(1, by_alloc.get_allocator().id());
    fill_keys(by_alloc, 3);

    check_copy_alloc(by_alloc, SetAlloc(2), 2, 3);
    check_tag_move_alloc_equal(by_alloc, SetAlloc(1), 1, 3);
    check_tag_move_alloc_unequal(by_alloc, SetAlloc(3), 3, 3);
    check_tag_move_assign_equal(AllocUnorderedMultiSet(SetAlloc(1)), by_alloc, 1,
                                3);

    AllocUnorderedMultiSet multiset_assign_source(SetAlloc(2));
    fill_keys(multiset_assign_source, 3);
    check_tag_move_assign_unequal(AllocUnorderedMultiSet(SetAlloc(1)),
                                  multiset_assign_source, 1, 3);
    by_alloc = cxx14::move(by_alloc);
    EXPECT_EQ(static_cast<std::size_t>(3), by_alloc.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}
