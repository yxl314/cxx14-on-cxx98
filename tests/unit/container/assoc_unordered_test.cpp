// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 无序关联容器半区：`unordered_map` / `unordered_multimap` /
// `unordered_set` / `unordered_multiset` 单元测试（类型别名/构造/赋值/迭代器/
// 容量/修改器/查找/桶接口/局部迭代器/哈希策略/失效语义/观察器/分配器/比较）。
//
// 契约来源：docs/test-contract/container-associative.md §1.2 的 A/B 行（#12–#25）。
// 不断言实现定义量（raw bucket_count 具体值、迭代顺序）；只断言契约承诺：
// 桶求和不变式、局部迭代器计数、load_factor 上界、reserve 后无 rehash、
// 引用/指针稳定性、均摊复杂度（计数器在 assoc_contract_test 中）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>

#include "unit/container/assoc_support_alloc.hpp"
#include "unit/container/assoc_support_types.hpp"

namespace
{

typedef cxx14::unordered_map<int, int> IntUMap;
typedef cxx14::unordered_multimap<int, int> IntUMultiMap;
typedef cxx14::unordered_set<int> IntUSet;
typedef cxx14::unordered_multiset<int> IntUMultiSet;

} // namespace

// CONTRACT: container-associative:12
// 类型别名：key_type/mapped_type/value_type/hasher/key_equal/allocator_type/
// 四种迭代器/size_type/difference_type 与标准一致。
TEST(AssocUnordered, TypeAliases)
{
  EXPECT_TRUE((cxx14::is_same<IntUMap::key_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntUMap::mapped_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntUMap::value_type,
                              cxx14::pair<const int, int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntUMap::hasher, cxx14::hash<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntUMap::key_equal,
                              cxx14::equal_to<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntUMap::allocator_type,
                              cxx14::container::allocator<
                                  cxx14::pair<const int, int> > >::value));
  EXPECT_TRUE((cxx14::is_same<IntUMap::iterator,
                              IntUMap::const_iterator>::value == false));
  EXPECT_TRUE((cxx14::is_same<IntUMap::local_iterator,
                              IntUMap::const_local_iterator>::value == false));
  EXPECT_TRUE((cxx14::is_same<IntUMap::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntUMap::difference_type,
                              std::ptrdiff_t>::value));

  EXPECT_TRUE((cxx14::is_same<IntUMultiMap::mapped_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntUMultiMap::value_type,
                              cxx14::pair<const int, int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntUMultiMap::hasher, cxx14::hash<int> >::value));

  EXPECT_TRUE((cxx14::is_same<IntUSet::key_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntUSet::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntUSet::hasher, cxx14::hash<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntUSet::key_equal,
                              cxx14::equal_to<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntUSet::allocator_type,
                              cxx14::container::allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntUSet::local_iterator,
                              IntUSet::const_local_iterator>::value == false));

  EXPECT_TRUE((cxx14::is_same<IntUMultiSet::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntUMultiSet::hasher, cxx14::hash<int> >::value));
}

// CONTRACT: container-associative:13
// 构造族：默认/桶数/桶数+hash+eq/桶数+hash+eq+alloc/单参 allocator/
// 范围族（3 个形态）/拷贝/拷贝+alloc/tag 移动。
TEST(AssocUnordered, Constructors)
{
  IntUMap defaulted;
  EXPECT_TRUE(defaulted.empty());
  EXPECT_TRUE(defaulted.bucket_count() > 0);

  IntUMap bucket_counted(32);
  EXPECT_TRUE(bucket_counted.empty());
  EXPECT_TRUE(bucket_counted.bucket_count() >= 32);

  int hash_calls = 0;
  int eq_calls = 0;
  cxx14::unordered_map<int, int, assoc_support::StatefulHash,
                       assoc_support::StatefulEq>
      stateful(16, assoc_support::StatefulHash(7, &hash_calls),
               assoc_support::StatefulEq(8, &eq_calls));
  EXPECT_EQ(7, stateful.hash_function().id);
  EXPECT_EQ(8, stateful.key_eq().id);

  typedef cxx14::unordered_map<
      int, int, cxx14::hash<int>, cxx14::equal_to<int>,
      assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocUMap;
  AllocUMap with_alloc(
      16, cxx14::hash<int>(), cxx14::equal_to<int>(),
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(3));
  EXPECT_EQ(3, with_alloc.get_allocator().id());

  AllocUMap alloc_only(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(4));
  EXPECT_EQ(4, alloc_only.get_allocator().id());

  const cxx14::pair<int, int> source[] = {cxx14::make_pair(1, 10),
                                          cxx14::make_pair(2, 20),
                                          cxx14::make_pair(3, 30)};
  IntUMap from_range(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), from_range.size());
  IntUMap from_range_n(source, source + 3, 8);
  EXPECT_EQ(static_cast<std::size_t>(3), from_range_n.size());
  AllocUMap from_range_n_alloc(
      source, source + 3, 8,
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(5));
  EXPECT_EQ(5, from_range_n_alloc.get_allocator().id());
  AllocUMap from_range_hash_alloc(
      source, source + 3, 8, cxx14::hash<int>(),
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(6));
  EXPECT_EQ(6, from_range_hash_alloc.get_allocator().id());

  IntUMap copied(from_range);
  EXPECT_EQ(from_range.size(), copied.size());
  EXPECT_TRUE(copied.find(2) != copied.end());
  copied[2] = 99;
  EXPECT_EQ(20, from_range[2]); // 深拷贝

  AllocUMap copied_alloc(
      from_range_n_alloc,
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(7));
  EXPECT_EQ(7, copied_alloc.get_allocator().id());
  EXPECT_EQ(from_range_n_alloc.size(), copied_alloc.size());

  IntUMap move_source;
  move_source.insert(cxx14::make_pair(1, 10));
  IntUMap moved(cxx14::move(move_source));
  EXPECT_EQ(static_cast<std::size_t>(1), moved.size());
  EXPECT_EQ(static_cast<std::size_t>(0), move_source.size());

  // 其余三类容器的最小构造矩阵。
  IntUMultiMap defaulted_multi;
  EXPECT_TRUE(defaulted_multi.empty());
  IntUMultiMap multi_range(source, source + 3, 8);
  EXPECT_EQ(static_cast<std::size_t>(3), multi_range.size());
  IntUMultiMap multi_moved(cxx14::move(multi_range));
  EXPECT_EQ(static_cast<std::size_t>(3), multi_moved.size());

  IntUSet defaulted_set;
  EXPECT_TRUE(defaulted_set.empty());
  const int int_source[] = {1, 2, 2};
  IntUSet set_range(int_source, int_source + 3, 8);
  EXPECT_EQ(static_cast<std::size_t>(2), set_range.size()); // 重复键去重
  IntUSet set_moved(cxx14::move(set_range));
  EXPECT_EQ(static_cast<std::size_t>(2), set_moved.size());
  typedef cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<int>,
                               assoc_support::TagAlloc<int> >
      AllocUSet;
  AllocUSet set_alloc(8, cxx14::hash<int>(), cxx14::equal_to<int>(),
                      assoc_support::TagAlloc<int>(2));
  EXPECT_EQ(2, set_alloc.get_allocator().id());

  IntUMultiSet defaulted_multiset;
  EXPECT_TRUE(defaulted_multiset.empty());
  IntUMultiSet multiset_range(int_source, int_source + 3, 8);
  EXPECT_EQ(static_cast<std::size_t>(3), multiset_range.size());
  IntUMultiSet multiset_moved(cxx14::move(multiset_range));
  EXPECT_EQ(static_cast<std::size_t>(3), multiset_moved.size());
}

// CONTRACT: container-associative:14
// 赋值：copy assign（不传播 allocator）、tag 移动赋值（含自赋值）。
TEST(AssocUnordered, Assignment)
{
  typedef cxx14::unordered_map<
      int, int, cxx14::hash<int>, cxx14::equal_to<int>,
      assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocUMap;
  assoc_support::AllocLedger::reset();
  {
    AllocUMap lhs(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    lhs.insert(cxx14::make_pair(1, 10));
    AllocUMap rhs(assoc_support::TagAlloc<cxx14::pair<const int, int> >(2));
    rhs.insert(cxx14::make_pair(2, 20));
    lhs = rhs;
    EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());
    EXPECT_EQ(1, lhs.get_allocator().id());
    EXPECT_TRUE(lhs.find(2) != lhs.end());
    AllocUMap &self = lhs;
    lhs = self;
    EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());

    AllocUMap equal_target(
        assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    equal_target.insert(cxx14::make_pair(9, 90));
    AllocUMap equal_source(
        assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    equal_source.insert(cxx14::make_pair(3, 30));
    equal_target = cxx14::move(equal_source);
    EXPECT_EQ(1, equal_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(1), equal_target.size());
    EXPECT_EQ(static_cast<std::size_t>(0), equal_source.size());

    AllocUMap unequal_target(
        assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    unequal_target.insert(cxx14::make_pair(9, 90));
    AllocUMap unequal_source(
        assoc_support::TagAlloc<cxx14::pair<const int, int> >(2));
    unequal_source.insert(cxx14::make_pair(3, 30));
    unequal_source.insert(cxx14::make_pair(4, 40));
    unequal_target = cxx14::move(unequal_source);
    EXPECT_EQ(1, unequal_target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_EQ(static_cast<std::size_t>(0), unequal_source.size());

    IntUMap self_tag;
    self_tag.insert(cxx14::make_pair(1, 1));
    self_tag = cxx14::move(self_tag);
    EXPECT_EQ(static_cast<std::size_t>(1), self_tag.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  IntUMultiMap multi;
  multi.insert(cxx14::make_pair(1, 10));
  IntUMultiMap &self_multi = multi;
  multi = self_multi;
  EXPECT_EQ(static_cast<std::size_t>(1), multi.size());
  IntUMultiSet multi_set;
  multi_set.insert(1);
  IntUMultiSet &self_multi_set = multi_set;
  multi_set = self_multi_set;
  EXPECT_EQ(static_cast<std::size_t>(1), multi_set.size());
}

// CONTRACT: container-associative:15
// 迭代器：begin/end/cbegin/cend 遍历每个元素恰好一次（无反向迭代器，标准如此）。
TEST(AssocUnordered, Iterators)
{
  IntUMap m;
  for (int i = 0; i < 16; ++i)
    m.insert(cxx14::make_pair(i, i * 10));
  EXPECT_EQ(static_cast<std::size_t>(16), m.size());

  int seen[16];
  for (int i = 0; i < 16; ++i)
    seen[i] = 0;
  std::size_t count = 0;
  for (IntUMap::iterator it = m.begin(); it != m.end(); ++it)
    {
      ++seen[it->first];
      ++count;
    }
  EXPECT_EQ(static_cast<std::size_t>(16), count);
  for (int i = 0; i < 16; ++i)
    EXPECT_EQ(1, seen[i]);

  const IntUMap& cm = m;
  std::size_t const_count = 0;
  for (IntUMap::const_iterator it = cm.begin(); it != cm.end(); ++it)
    ++const_count;
  EXPECT_EQ(static_cast<std::size_t>(16), const_count);
  EXPECT_EQ(cm.begin(), m.cbegin());
  EXPECT_EQ(cm.end(), m.cend());

  IntUMultiMap multi;
  multi.insert(cxx14::make_pair(1, 10));
  multi.insert(cxx14::make_pair(1, 11));
  std::size_t multi_count = 0;
  for (IntUMultiMap::iterator it = multi.begin(); it != multi.end(); ++it)
    ++multi_count;
  EXPECT_EQ(static_cast<std::size_t>(2), multi_count);

  IntUSet s;
  s.insert(1);
  s.insert(2);
  std::size_t set_count = 0;
  for (IntUSet::const_iterator it = s.cbegin(); it != s.cend(); ++it)
    ++set_count;
  EXPECT_EQ(static_cast<std::size_t>(2), set_count);

  IntUMultiSet multi_set;
  multi_set.insert(1);
  multi_set.insert(1);
  std::size_t multi_set_count = 0;
  for (IntUMultiSet::const_iterator it = multi_set.cbegin();
       it != multi_set.cend(); ++it)
    ++multi_set_count;
  EXPECT_EQ(static_cast<std::size_t>(2), multi_set_count);
}

// CONTRACT: container-associative:16
// 容量：empty / size / max_size。
TEST(AssocUnordered, Capacity)
{
  IntUMap m;
  EXPECT_TRUE(m.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), m.size());
  EXPECT_TRUE(m.max_size() > 0);
  m.insert(cxx14::make_pair(1, 1));
  m.insert(cxx14::make_pair(1, 2)); // 唯一键：第二次不插入
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
  EXPECT_FALSE(m.empty());
  m.clear();
  EXPECT_TRUE(m.empty());

  IntUMultiMap multi;
  multi.insert(cxx14::make_pair(1, 1));
  multi.insert(cxx14::make_pair(1, 2));
  EXPECT_EQ(static_cast<std::size_t>(2), multi.size());
  EXPECT_TRUE(multi.max_size() > 0);

  IntUSet s;
  s.insert(1);
  s.insert(1);
  EXPECT_EQ(static_cast<std::size_t>(1), s.size());
  EXPECT_TRUE(s.max_size() > 0);

  IntUMultiSet multi_set;
  multi_set.insert(1);
  multi_set.insert(1);
  EXPECT_EQ(static_cast<std::size_t>(2), multi_set.size());
  EXPECT_TRUE(multi_set.max_size() > 0);
}

// CONTRACT: container-associative:17
// 修改器：insert（value/tag/hint/range/互操作 pair）、emplace 0~8、emplace_hint、
// erase（pos/const_iterator/range/key）、clear、swap。
TEST(AssocUnordered, Modifiers)
{
  IntUMap m;
  cxx14::pair<IntUMap::iterator, bool> inserted =
      m.insert(cxx14::make_pair(1, 10));
  EXPECT_TRUE(inserted.second);
  EXPECT_EQ(1, inserted.first->first);
  inserted = m.insert(cxx14::make_pair(1, 99));
  EXPECT_FALSE(inserted.second);

  IntUMap::value_type tagged(cxx14::make_pair(2, 20));
  EXPECT_TRUE(m.insert(cxx14::move(tagged)).second);
  m.insert(m.begin(), cxx14::make_pair(3, 30)); // hint + iterator
  m.insert(m.cbegin(), cxx14::make_pair(4, 40)); // hint + const_iterator
  IntUMap::value_type tagged_hint(cxx14::make_pair(5, 50));
  m.insert(m.cbegin(), cxx14::move(tagged_hint));
  m.insert(std::make_pair(6, 60)); // std::pair 互操作
  m.insert(cxx14::make_pair(7, 70)); // cxx14::pair 互操作
  const cxx14::pair<int, int> range[] = {cxx14::make_pair(8, 80),
                                         cxx14::make_pair(9, 90)};
  m.insert(range, range + 2);
  EXPECT_EQ(static_cast<std::size_t>(9), m.size());

  // emplace 0~8 元。
  cxx14::unordered_map<int, assoc_support::Multi> em;
  em.emplace();
  em.emplace(cxx14::make_pair(1, assoc_support::Multi(1)));
  em.emplace(2, assoc_support::Multi(2));
  em.emplace(3, 3, 4);
  em.emplace(4, 1, 2, 3);
  em.emplace(5, 1, 2, 3, 4);
  em.emplace(6, 1, 2, 3, 4, 5);
  em.emplace(7, 1, 2, 3, 4, 5, 6);
  em.emplace(8, 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(static_cast<std::size_t>(9), em.size());
  EXPECT_EQ(6, em.find(7)->second.argc);

  cxx14::unordered_map<int, assoc_support::Multi> hint_em;
  hint_em.emplace_hint(hint_em.end());
  hint_em.emplace_hint(hint_em.end(),
                        cxx14::make_pair(1, assoc_support::Multi(1)));
  hint_em.emplace_hint(hint_em.end(), 2, assoc_support::Multi(2));
  hint_em.emplace_hint(hint_em.end(), 3, 1, 2);
  hint_em.emplace_hint(hint_em.end(), 4, 1, 2, 3);
  hint_em.emplace_hint(hint_em.end(), 5, 1, 2, 3, 4);
  hint_em.emplace_hint(hint_em.end(), 6, 1, 2, 3, 4, 5);
  hint_em.emplace_hint(hint_em.end(), 7, 1, 2, 3, 4, 5, 6);
  hint_em.emplace_hint(hint_em.end(), 8, 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(static_cast<std::size_t>(9), hint_em.size());

  // erase 五种形态。
  IntUMap erasing;
  for (int i = 1; i <= 6; ++i)
    erasing.insert(cxx14::make_pair(i, i * 10));
  IntUMap::iterator next = erasing.erase(erasing.begin()); // iterator
  EXPECT_TRUE(next != erasing.end());
  next = erasing.erase(erasing.cbegin()); // const_iterator
  EXPECT_TRUE(next != erasing.end());
  EXPECT_EQ(static_cast<std::size_t>(1), erasing.erase(4));
  EXPECT_EQ(static_cast<std::size_t>(0), erasing.erase(4));
  IntUMap::iterator last = erasing.erase(erasing.begin(), erasing.end());
  EXPECT_TRUE(last == erasing.end());
  EXPECT_TRUE(erasing.empty());

  IntUMap range_erasing;
  range_erasing.insert(cxx14::make_pair(1, 1));
  range_erasing.insert(cxx14::make_pair(2, 2));
  IntUMap::iterator range_last =
      range_erasing.erase(range_erasing.cbegin(), range_erasing.cend());
  EXPECT_TRUE(range_last == range_erasing.end());

  IntUMap left;
  left.insert(cxx14::make_pair(1, 1));
  IntUMap right;
  right.insert(cxx14::make_pair(2, 2));
  right.insert(cxx14::make_pair(3, 3));
  left.swap(right);
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());
  cxx14::swap(left, right);
  EXPECT_EQ(static_cast<std::size_t>(1), left.size());
  std::swap(left, right);
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());

  // move-only 键：2 元 emplace(move(k), v) 可用（COMPOSITE-003）。
  cxx14::unordered_map<assoc_support::MoveKey, int, assoc_support::MoveKeyHash,
                       assoc_support::MoveKeyEq>
      move_key_map;
  assoc_support::MoveKey key(5);
  move_key_map.emplace(cxx14::move(key), 50);
  EXPECT_EQ(assoc_support::MoveKey::moved_from, key.value);
  const assoc_support::MoveKey lookup_key(5);
  EXPECT_EQ(50, move_key_map.find(lookup_key)->second);

  // 多值容器修改器：insert 返回 iterator、等价键可重复。
  IntUMultiMap multi;
  IntUMultiMap::iterator multi_it = multi.insert(cxx14::make_pair(1, 10));
  EXPECT_EQ(1, multi_it->first);
  multi.insert(cxx14::make_pair(1, 11));
  EXPECT_EQ(static_cast<std::size_t>(2), multi.size());
  multi.insert(multi.cbegin(), cxx14::make_pair(2, 20));
  multi.insert(std::make_pair(2, 21));
  multi.insert(cxx14::make_pair(3, 30));
  EXPECT_EQ(static_cast<std::size_t>(2), multi.erase(2)); // 删除全部等价键
  EXPECT_EQ(static_cast<std::size_t>(3), multi.size());
  multi.clear();
  EXPECT_TRUE(multi.empty());

  IntUSet s;
  s.insert(1);
  int tag_value = 2;
  EXPECT_TRUE(s.insert(cxx14::move(tag_value)).second);
  s.insert(s.cbegin(), 3);
  int hint_value = 4;
  s.insert(s.cbegin(), cxx14::move(hint_value));
  const int set_range[] = {5, 6};
  s.insert(set_range, set_range + 2);
  EXPECT_EQ(static_cast<std::size_t>(6), s.size());
  EXPECT_TRUE(s.erase(s.begin()) != s.end());
  EXPECT_EQ(static_cast<std::size_t>(1), s.erase(2));
  IntUSet set_left;
  set_left.insert(1);
  IntUSet set_right;
  set_right.insert(2);
  set_left.swap(set_right);
  EXPECT_EQ(static_cast<std::size_t>(1), set_left.size());
  cxx14::swap(set_left, set_right);
  std::swap(set_left, set_right);

  IntUMultiSet multi_set;
  multi_set.insert(1);
  multi_set.insert(1);
  multi_set.insert(multi_set.cbegin(), 2);
  EXPECT_EQ(static_cast<std::size_t>(3), multi_set.size());
  EXPECT_EQ(static_cast<std::size_t>(2), multi_set.erase(1));
  multi_set.insert(3);
  multi_set.insert(4);
  IntUMultiSet::iterator multi_set_last =
      multi_set.erase(multi_set.begin(), multi_set.end());
  EXPECT_TRUE(multi_set_last == multi_set.end());
  multi_set.clear();
  EXPECT_TRUE(multi_set.empty());
}

// CONTRACT: container-associative:18
// 查找：count/find/equal_range 的 const/非 const 形态；等键组在迭代中连续相邻。
TEST(AssocUnordered, Lookup)
{
  IntUMap m;
  for (int i = 1; i <= 5; ++i)
    m.insert(cxx14::make_pair(i * 10, i));
  EXPECT_EQ(static_cast<std::size_t>(1), m.count(30));
  EXPECT_EQ(static_cast<std::size_t>(0), m.count(35));
  EXPECT_EQ(30, m.find(30)->first);
  EXPECT_TRUE(m.find(35) == m.end());
  const IntUMap& cm = m;
  EXPECT_EQ(30, cm.find(30)->first);
  EXPECT_TRUE(cm.find(35) == cm.end());
  cxx14::pair<IntUMap::iterator, IntUMap::iterator> range = m.equal_range(30);
  EXPECT_EQ(30, range.first->first);
  EXPECT_TRUE(m.equal_range(35).first == m.equal_range(35).second);
  cxx14::pair<IntUMap::const_iterator, IntUMap::const_iterator> crange =
      cm.equal_range(30);
  EXPECT_EQ(30, crange.first->first);

  // 多值容器：等价键组连续相邻（标准 [unord.req] 要求）。
  IntUMultiMap multi;
  for (int key = 1; key <= 4; ++key)
    for (int value = 0; value < 2; ++value)
      multi.insert(cxx14::make_pair(key, key * 10 + value));
  EXPECT_EQ(static_cast<std::size_t>(2), multi.count(2));
  EXPECT_EQ(static_cast<std::size_t>(0), multi.count(9));
  cxx14::pair<IntUMultiMap::iterator, IntUMultiMap::iterator> group =
      multi.equal_range(2);
  std::size_t length = 0;
  int last_key = -1;
  bool contiguous = true;
  for (IntUMultiMap::iterator it = multi.begin(); it != multi.end(); ++it)
    {
      if (it->first == 2)
        ++length;
      if (it == group.first)
        {
          // 从 group.first 到 group.second 之间必须全为等价键。
          for (IntUMultiMap::iterator walk = group.first;
               walk != group.second; ++walk)
            if (walk->first != 2)
              contiguous = false;
        }
      last_key = it->first;
    }
  EXPECT_EQ(static_cast<std::size_t>(2), length);
  EXPECT_TRUE(contiguous);
  EXPECT_TRUE(last_key >= 1 && last_key <= 4);
  const IntUMultiMap& cmulti = multi;
  EXPECT_EQ(static_cast<std::size_t>(2), cmulti.count(2));
  EXPECT_EQ(2, cmulti.find(2)->first);
  cxx14::pair<IntUMultiMap::const_iterator, IntUMultiMap::const_iterator>
      cgroup = cmulti.equal_range(2);
  EXPECT_TRUE(cgroup.first != cgroup.second);

  IntUSet s;
  s.insert(1);
  s.insert(2);
  EXPECT_EQ(static_cast<std::size_t>(1), s.count(1));
  EXPECT_EQ(static_cast<std::size_t>(0), s.count(9));
  EXPECT_TRUE(s.find(9) == s.end());
  EXPECT_TRUE(s.equal_range(9).first == s.equal_range(9).second);
  EXPECT_EQ(s.end(), s.find(9));
  const IntUSet& cs = s;
  EXPECT_EQ(1, *cs.find(1));
  EXPECT_TRUE(cs.find(9) == cs.end());

  IntUMultiSet multi_set;
  multi_set.insert(1);
  multi_set.insert(1);
  multi_set.insert(2);
  EXPECT_EQ(static_cast<std::size_t>(2), multi_set.count(1));
  EXPECT_EQ(static_cast<std::size_t>(1), multi_set.count(2));
  EXPECT_TRUE(multi_set.find(9) == multi_set.end());
  cxx14::pair<IntUMultiSet::iterator, IntUMultiSet::iterator> set_group =
      multi_set.equal_range(1);
  std::size_t set_length = 0;
  for (IntUMultiSet::iterator it = set_group.first; it != set_group.second; ++it)
    {
      EXPECT_EQ(1, *it);
      ++set_length;
    }
  EXPECT_EQ(static_cast<std::size_t>(2), set_length);
}

// CONTRACT: container-associative:19
// 桶接口：桶数 > 0、max_bucket_count 上界、Σ bucket_size == size、bucket(key) 有效。
TEST(AssocUnordered, BucketInterface)
{
  IntUMap m;
  EXPECT_TRUE(m.bucket_count() > 0);
  EXPECT_TRUE(m.max_bucket_count() >= m.bucket_count());
  {
    std::size_t empty_total = 0;
    for (std::size_t bucket = 0; bucket < m.bucket_count(); ++bucket)
      empty_total += m.bucket_size(bucket);
    EXPECT_EQ(static_cast<std::size_t>(0), empty_total);
  }

  for (int i = 0; i < 20; ++i)
    m.insert(cxx14::make_pair(i, i));
  std::size_t total = 0;
  for (std::size_t bucket = 0; bucket < m.bucket_count(); ++bucket)
    total += m.bucket_size(bucket);
  EXPECT_EQ(m.size(), total);
  EXPECT_TRUE(m.bucket(3) < m.bucket_count());

  const IntUMap& cm = m;
  std::size_t const_total = 0;
  for (std::size_t bucket = 0; bucket < cm.bucket_count(); ++bucket)
    const_total += cm.bucket_size(bucket);
  EXPECT_EQ(cm.size(), const_total);
  EXPECT_TRUE(cm.bucket(3) < cm.bucket_count());
  EXPECT_EQ(cm.bucket_count(), m.bucket_count());

  IntUMultiMap multi;
  multi.insert(cxx14::make_pair(1, 10));
  multi.insert(cxx14::make_pair(1, 11));
  multi.insert(cxx14::make_pair(2, 20));
  std::size_t multi_total = 0;
  for (std::size_t bucket = 0; bucket < multi.bucket_count(); ++bucket)
    multi_total += multi.bucket_size(bucket);
  EXPECT_EQ(multi.size(), multi_total);

  IntUSet s;
  s.insert(1);
  s.insert(2);
  std::size_t set_total = 0;
  for (std::size_t bucket = 0; bucket < s.bucket_count(); ++bucket)
    set_total += s.bucket_size(bucket);
  EXPECT_EQ(s.size(), set_total);
  EXPECT_TRUE(s.max_bucket_count() >= s.bucket_count());

  IntUMultiSet multi_set;
  multi_set.insert(1);
  multi_set.insert(1);
  std::size_t multi_set_total = 0;
  for (std::size_t bucket = 0; bucket < multi_set.bucket_count(); ++bucket)
    multi_set_total += multi_set.bucket_size(bucket);
  EXPECT_EQ(multi_set.size(), multi_set_total);
}

// CONTRACT: container-associative:20
// 局部迭代器：单桶遍历元素数 == bucket_size；合计 == size；const/非 const。
TEST(AssocUnordered, LocalIterators)
{
  IntUMap m;
  for (int i = 0; i < 12; ++i)
    m.insert(cxx14::make_pair(i, i));
  std::size_t total = 0;
  for (std::size_t bucket = 0; bucket < m.bucket_count(); ++bucket)
    {
      std::size_t in_bucket = 0;
      for (IntUMap::local_iterator it = m.begin(bucket); it != m.end(bucket);
           ++it)
        ++in_bucket;
      EXPECT_EQ(m.bucket_size(bucket), in_bucket);
      total += in_bucket;
    }
  EXPECT_EQ(m.size(), total);

  const IntUMap& cm = m;
  std::size_t const_total = 0;
  for (std::size_t bucket = 0; bucket < cm.bucket_count(); ++bucket)
    {
      std::size_t in_bucket = 0;
      for (IntUMap::const_local_iterator it = cm.begin(bucket);
           it != cm.end(bucket); ++it)
        ++in_bucket;
      EXPECT_EQ(cm.bucket_size(bucket), in_bucket);
      std::size_t c_in_bucket = 0;
      for (IntUMap::const_local_iterator it = cm.cbegin(bucket);
           it != cm.cend(bucket); ++it)
        ++c_in_bucket;
      EXPECT_EQ(cm.bucket_size(bucket), c_in_bucket);
      const_total += in_bucket;
    }
  EXPECT_EQ(cm.size(), const_total);

  IntUMultiMap multi;
  multi.insert(cxx14::make_pair(1, 10));
  multi.insert(cxx14::make_pair(1, 11));
  multi.insert(cxx14::make_pair(2, 20));
  std::size_t multi_total = 0;
  for (std::size_t bucket = 0; bucket < multi.bucket_count(); ++bucket)
    {
      std::size_t in_bucket = 0;
      for (IntUMultiMap::const_local_iterator it = multi.begin(bucket);
           it != multi.end(bucket); ++it)
        ++in_bucket;
      EXPECT_EQ(multi.bucket_size(bucket), in_bucket);
      multi_total += in_bucket;
    }
  EXPECT_EQ(multi.size(), multi_total);

  IntUSet s;
  s.insert(1);
  s.insert(2);
  s.insert(3);
  std::size_t set_total = 0;
  for (std::size_t bucket = 0; bucket < s.bucket_count(); ++bucket)
    {
      std::size_t in_bucket = 0;
      for (IntUSet::const_local_iterator it = s.begin(bucket);
           it != s.end(bucket); ++it)
        ++in_bucket;
      EXPECT_EQ(s.bucket_size(bucket), in_bucket);
      set_total += in_bucket;
    }
  EXPECT_EQ(s.size(), set_total);

  IntUMultiSet multi_set;
  multi_set.insert(1);
  multi_set.insert(1);
  multi_set.insert(2);
  std::size_t multi_set_total = 0;
  for (std::size_t bucket = 0; bucket < multi_set.bucket_count(); ++bucket)
    multi_set_total += multi_set.bucket_size(bucket);
  EXPECT_EQ(multi_set.size(), multi_set_total);
}

// CONTRACT: container-associative:21
// 哈希策略：load_factor ≤ max_load_factor；rehash/reserve 桶数下界；
// reserve 后插入不 rehash（桶数不变）。
TEST(AssocUnordered, HashPolicy)
{
  IntUMap m;
  for (int i = 0; i < 20; ++i)
    m.insert(cxx14::make_pair(i, i));
  EXPECT_TRUE(m.load_factor() <= m.max_load_factor());
  EXPECT_FLOAT_EQ(1.0f, m.max_load_factor()); // libstdc++/std 默认值
  m.max_load_factor(2.0f);
  EXPECT_FLOAT_EQ(2.0f, m.max_load_factor());

  m.rehash(64);
  EXPECT_TRUE(m.bucket_count() >= 64);
  const float load = m.load_factor();
  EXPECT_TRUE(load <= m.max_load_factor());
  m.rehash(0); // 收缩到最小桶数：仍满足下界
  EXPECT_TRUE(static_cast<float>(m.bucket_count()) * m.max_load_factor()
              >= static_cast<float>(m.size()));

  m.reserve(100);
  EXPECT_TRUE(static_cast<float>(m.bucket_count()) * m.max_load_factor()
              >= 100.0f);

  // reserve 之后插入到预留容量内：桶数不变（无 rehash）。
  int hash_calls = 0;
  cxx14::unordered_map<int, int, assoc_support::IdentityHash> reserved(
      0, assoc_support::IdentityHash(&hash_calls));
  reserved.reserve(2048);
  const std::size_t bucket_count_before = reserved.bucket_count();
  for (int i = 0; i < 1024; ++i)
    reserved.insert(cxx14::make_pair(i, i));
  EXPECT_EQ(bucket_count_before, reserved.bucket_count());
  EXPECT_TRUE(reserved.load_factor() <= reserved.max_load_factor());

  // 其余三类容器同样满足 load_factor 上界与 reserve 下界。
  IntUMultiMap multi;
  multi.insert(cxx14::make_pair(1, 10));
  multi.insert(cxx14::make_pair(1, 11));
  multi.reserve(64);
  EXPECT_TRUE(multi.load_factor() <= multi.max_load_factor());
  multi.rehash(32);
  EXPECT_TRUE(multi.bucket_count() >= 32);

  IntUSet s;
  s.insert(1);
  s.insert(2);
  s.reserve(64);
  EXPECT_TRUE(s.load_factor() <= s.max_load_factor());
  s.rehash(0);
  EXPECT_TRUE(static_cast<float>(s.bucket_count()) * s.max_load_factor()
              >= static_cast<float>(s.size()));

  IntUMultiSet multi_set;
  multi_set.insert(1);
  multi_set.insert(1);
  multi_set.reserve(32);
  EXPECT_TRUE(multi_set.load_factor() <= multi_set.max_load_factor());
  multi_set.rehash(16);
  EXPECT_TRUE(multi_set.bucket_count() >= 16);
}

// CONTRACT: container-associative:22
// 迭代器失效：rehash 后迭代器失效但引用/指针保持有效；reserve 后未 rehash 时
// 迭代器保持有效。
TEST(AssocUnordered, IteratorValidity)
{
  IntUMap m;
  for (int i = 0; i < 8; ++i)
    m.insert(cxx14::make_pair(i, i * 10));

  IntUMap::iterator it = m.find(3);
  int* pointer = &it->second;
  const std::size_t size_before = m.size();
  m.rehash(m.bucket_count() * 8 + 17); // 触发 rehash
  EXPECT_EQ(size_before, m.size());
  EXPECT_EQ(30, *pointer); // 引用/指针仍有效
  EXPECT_EQ(pointer, &m.find(3)->second);

  // reserve 到同一目标桶数（mlf=1）不 rehash：迭代器保持有效。
  m.rehash(1000);
  IntUMap::iterator stable = m.find(5);
  const std::size_t stable_bucket_count = m.bucket_count();
  m.reserve(1000); // 与 rehash(1000) 的目标桶数一致：桶数不变
  EXPECT_EQ(stable_bucket_count, m.bucket_count());
  EXPECT_TRUE(stable == m.find(5));

  IntUSet s;
  s.insert(1);
  s.insert(2);
  IntUSet::iterator set_it = s.find(1);
  const int* set_pointer = &*set_it;
  s.rehash(s.bucket_count() * 8 + 17);
  EXPECT_EQ(1, *set_pointer);
  EXPECT_EQ(set_pointer, &*s.find(1));

  IntUMultiMap multi;
  multi.insert(cxx14::make_pair(1, 10));
  multi.insert(cxx14::make_pair(1, 11));
  IntUMultiMap::iterator multi_it = multi.find(1);
  int* multi_pointer = &multi_it->second;
  multi.rehash(multi.bucket_count() * 4 + 7);
  EXPECT_TRUE(*multi_pointer == 10 || *multi_pointer == 11);
  EXPECT_EQ(multi_pointer, &multi.find(1)->second);

  IntUMultiSet multi_set;
  multi_set.insert(7);
  multi_set.insert(8);
  IntUMultiSet::iterator multi_set_it = multi_set.find(7);
  const int* multi_set_pointer = &*multi_set_it;
  multi_set.rehash(multi_set.bucket_count() * 4 + 7);
  EXPECT_EQ(7, *multi_set_pointer);
}

// CONTRACT: container-associative:23
// 观察器：hash_function/key_eq 返回构造时的副本（含状态哈希/相等谓词）。
TEST(AssocUnordered, Observers)
{
  int hash_calls = 0;
  int eq_calls = 0;
  cxx14::unordered_map<int, int, assoc_support::StatefulHash,
                       assoc_support::StatefulEq>
      m(8, assoc_support::StatefulHash(7, &hash_calls),
        assoc_support::StatefulEq(8, &eq_calls));
  EXPECT_EQ(7, m.hash_function().id);
  EXPECT_EQ(8, m.key_eq().id);
  m.insert(cxx14::make_pair(1, 10));
  EXPECT_TRUE(hash_calls > 0);
  EXPECT_TRUE(m.key_eq()(1, 1));
  EXPECT_FALSE(m.key_eq()(1, 2));
  EXPECT_TRUE(eq_calls > 0);

  // 默认哈希与公开 cxx14::hash 一致（关系，不比较具体数值）。
  IntUMap plain;
  plain.insert(cxx14::make_pair(3, 30));
  EXPECT_EQ(cxx14::hash<int>()(3), plain.hash_function()(3));
  EXPECT_TRUE(plain.key_eq()(3, 3));
  EXPECT_FALSE(plain.key_eq()(3, 4));

  IntUMultiMap multi;
  EXPECT_EQ(cxx14::hash<int>()(5), multi.hash_function()(5));
  EXPECT_TRUE(multi.key_eq()(5, 5));
  IntUSet s;
  EXPECT_EQ(cxx14::hash<int>()(6), s.hash_function()(6));
  EXPECT_TRUE(s.key_eq()(6, 6));
  IntUMultiSet multi_set;
  EXPECT_EQ(cxx14::hash<int>()(7), multi_set.hash_function()(7));
  EXPECT_TRUE(multi_set.key_eq()(7, 7));
}

// CONTRACT: container-associative:24
// 分配器感知：get_allocator 返回构造用分配器；分配/释放配平。
TEST(AssocUnordered, AllocatorBalance)
{
  assoc_support::AllocLedger::reset();
  typedef cxx14::unordered_map<
      int, int, cxx14::hash<int>, cxx14::equal_to<int>,
      assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocUMap;
  {
    AllocUMap m(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    EXPECT_EQ(1, m.get_allocator().id());
    for (int i = 0; i < 32; ++i)
      m.insert(cxx14::make_pair(i, i));
    EXPECT_TRUE(assoc_support::AllocLedger::allocations(1) > 0);

    AllocUMap copy(m);
    EXPECT_EQ(1, copy.get_allocator().id());
    EXPECT_EQ(m.size(), copy.size());
    AllocUMap assigned(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    assigned = copy;
    EXPECT_EQ(copy.size(), assigned.size());
    AllocUMap other(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    other.insert(cxx14::make_pair(99, 99));
    m.swap(other);
    EXPECT_EQ(static_cast<std::size_t>(1), m.size());
    m.clear();
    EXPECT_TRUE(m.empty());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  typedef cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<int>,
                               assoc_support::TagAlloc<int> >
      AllocUSet;
  {
    AllocUSet s(assoc_support::TagAlloc<int>(2));
    EXPECT_EQ(2, s.get_allocator().id());
    for (int i = 0; i < 16; ++i)
      s.insert(i);
    EXPECT_TRUE(assoc_support::AllocLedger::allocations(2) > 0);
    AllocUSet copy(s);
    AllocUSet assigned(assoc_support::TagAlloc<int>(2));
    assigned = copy;
    EXPECT_EQ(copy.size(), assigned.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:25
// 非成员比较：==/!=（无序容器无 <）；四类失败路径（大小/键缺失/映射值/多重性）。
TEST(AssocUnordered, Comparisons)
{
  IntUMap empty;
  IntUMap one;
  one.insert(cxx14::make_pair(1, 10));
  IntUMap one_copy(one);
  IntUMap missing_key;
  missing_key.insert(cxx14::make_pair(2, 10));
  IntUMap different_value;
  different_value.insert(cxx14::make_pair(1, 11));

  IntUMap empty_other;
  EXPECT_TRUE(empty == empty_other); // 等价关系（不同对象）
  EXPECT_TRUE(one == one_copy);
  EXPECT_FALSE(one == empty); // 大小不同
  EXPECT_FALSE(one == missing_key); // 键缺失
  EXPECT_FALSE(one == different_value); // 映射值不同
  EXPECT_TRUE(one != empty);
  EXPECT_TRUE(one != missing_key);
  EXPECT_TRUE(one != different_value);

  IntUMultiMap multi;
  multi.insert(cxx14::make_pair(1, 10));
  multi.insert(cxx14::make_pair(1, 11));
  multi.insert(cxx14::make_pair(2, 20));
  IntUMultiMap multi_copy(multi);
  EXPECT_TRUE(multi == multi_copy);
  IntUMultiMap multi_missing;
  multi_missing.insert(cxx14::make_pair(1, 10));
  multi_missing.insert(cxx14::make_pair(3, 20));
  multi_missing.insert(cxx14::make_pair(3, 21));
  EXPECT_FALSE(multi == multi_missing); // 键缺失
  IntUMultiMap multi_value;
  multi_value.insert(cxx14::make_pair(1, 10));
  multi_value.insert(cxx14::make_pair(1, 11));
  multi_value.insert(cxx14::make_pair(2, 99));
  EXPECT_FALSE(multi == multi_value); // 映射值不同
  IntUMultiMap multi_size;
  multi_size.insert(cxx14::make_pair(1, 10));
  EXPECT_FALSE(multi == multi_size); // 大小不同
  EXPECT_TRUE(multi != multi_size);

  IntUMultiSet multi_set;
  multi_set.insert(1);
  multi_set.insert(1);
  multi_set.insert(2);
  IntUMultiSet multi_set_copy(multi_set);
  EXPECT_TRUE(multi_set == multi_set_copy);
  IntUMultiSet multi_set_multiplicity;
  multi_set_multiplicity.insert(1);
  multi_set_multiplicity.insert(2);
  multi_set_multiplicity.insert(2);
  EXPECT_FALSE(multi_set == multi_set_multiplicity); // 多重性不同
  EXPECT_TRUE(multi_set != multi_set_multiplicity);
  IntUMultiSet multi_set_size;
  multi_set_size.insert(1);
  EXPECT_FALSE(multi_set == multi_set_size);

  IntUSet s;
  s.insert(1);
  s.insert(2);
  IntUSet s_copy(s);
  EXPECT_TRUE(s == s_copy);
  IntUSet s_missing;
  s_missing.insert(1);
  s_missing.insert(3);
  EXPECT_FALSE(s == s_missing);
  EXPECT_TRUE(s != s_missing);
  IntUSet s_size;
  s_size.insert(1);
  EXPECT_FALSE(s == s_size);
}
