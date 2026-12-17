// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联容器半区：`multimap` / `multiset` 单元测试。
//
// 契约来源：docs/test-contract/container-associative.md §1.1 的 A/B 行
// （#1–#8、#10、#11；多重容器语义：等价键可重复、insert 返回 iterator、
// count/equal_range 返回多个、比较按多重集）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <utility>

#include "unit/container/assoc_support_alloc.hpp"
#include "unit/container/assoc_support_types.hpp"

namespace
{

typedef cxx14::multimap<int, long> IntMultiMap;
typedef cxx14::multiset<int> IntMultiSet;
typedef cxx14::multimap<int, int, assoc_support::StatefulLess> StatefulMultiMap;
typedef cxx14::multiset<int, assoc_support::StatefulLess> StatefulMultiSet;

template <typename Container>
void collect_keys(const Container& c, int* keys, std::size_t capacity,
                  std::size_t* count)
{
  std::size_t n = 0;
  for (typename Container::const_iterator it = c.begin(); it != c.end(); ++it)
    {
      if (n < capacity)
        keys[n] = it->first;
      ++n;
    }
  *count = n;
}

template <typename Container>
void collect_values(const Container& c, int* values, std::size_t capacity,
                    std::size_t* count)
{
  std::size_t n = 0;
  for (typename Container::const_iterator it = c.begin(); it != c.end(); ++it)
    {
      if (n < capacity)
        values[n] = *it;
      ++n;
    }
  *count = n;
}

} // namespace

// CONTRACT: container-associative:1
// 类型别名：multimap 的 value_type = pair<const Key, T> 且有 value_compare；
// multiset 的 key_type == value_type 且 value_compare == key_compare。
TEST(AssocMulti, TypeAliases)
{
  EXPECT_TRUE((cxx14::is_same<IntMultiMap::key_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiMap::mapped_type, long>::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiMap::value_type,
                              cxx14::pair<const int, long> >::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiMap::key_compare,
                              cxx14::container::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiMap::allocator_type,
                              cxx14::container::allocator<
                                  cxx14::pair<const int, long> > >::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiMap::iterator,
                              IntMultiMap::const_iterator>::value == false));

  EXPECT_TRUE((cxx14::is_same<IntMultiSet::key_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiSet::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiSet::key_compare,
                              cxx14::container::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiSet::value_compare,
                              IntMultiSet::key_compare>::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiSet::allocator_type,
                              cxx14::container::allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiSet::iterator,
                              IntMultiSet::const_iterator>::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiSet::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntMultiSet::difference_type,
                              std::ptrdiff_t>::value));
}

// CONTRACT: container-associative:2
// 构造族：默认/比较器/比较器+分配器/单参分配器/范围族/拷贝/拷贝+alloc/tag 移动。
TEST(AssocMulti, Constructors)
{
  IntMultiMap defaulted_map;
  EXPECT_TRUE(defaulted_map.empty());
  StatefulMultiMap by_compare_map((assoc_support::StatefulLess(3)));
  EXPECT_EQ(3, by_compare_map.key_comp().bias);

  typedef cxx14::multimap<int, int, assoc_support::StatefulLess,
                          assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocMultiMap;
  AllocMultiMap by_compare_alloc_map(
      (assoc_support::StatefulLess(4)),
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(2));
  EXPECT_EQ(4, by_compare_alloc_map.key_comp().bias);
  EXPECT_EQ(2, by_compare_alloc_map.get_allocator().id());

  AllocMultiMap by_alloc_map(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(5));
  EXPECT_EQ(5, by_alloc_map.get_allocator().id());

  const cxx14::pair<int, int> map_source[] = {cxx14::make_pair(3, 30),
                                              cxx14::make_pair(1, 10),
                                              cxx14::make_pair(1, 11)};
  IntMultiMap from_range_map(map_source, map_source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), from_range_map.size());
  EXPECT_EQ(static_cast<std::size_t>(2), from_range_map.count(1));

  AllocMultiMap from_range_alloc_map(
      map_source, map_source + 3, assoc_support::StatefulLess(6),
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(6));
  EXPECT_EQ(6, from_range_alloc_map.key_comp().bias);
  EXPECT_EQ(6, from_range_alloc_map.get_allocator().id());

  IntMultiMap copied_map(from_range_map);
  EXPECT_EQ(from_range_map.size(), copied_map.size());
  AllocMultiMap copied_alloc_map(
      from_range_alloc_map,
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(7));
  EXPECT_EQ(from_range_alloc_map.size(), copied_alloc_map.size());
  EXPECT_EQ(7, copied_alloc_map.get_allocator().id());

  IntMultiMap move_map_source;
  move_map_source.insert(cxx14::make_pair(1, 1));
  IntMultiMap moved_map(cxx14::move(move_map_source));
  EXPECT_EQ(static_cast<std::size_t>(1), moved_map.size());
  EXPECT_EQ(static_cast<std::size_t>(0), move_map_source.size());

  AllocMultiMap equal_map_source(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  equal_map_source.insert(cxx14::make_pair(1, 10));
  AllocMultiMap equal_map_target(
      cxx14::move(equal_map_source),
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  EXPECT_EQ(1, equal_map_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(1), equal_map_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), equal_map_source.size());

  AllocMultiMap unequal_map_source(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  unequal_map_source.insert(cxx14::make_pair(1, 10));
  AllocMultiMap unequal_map_target(
      cxx14::move(unequal_map_source),
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(3));
  EXPECT_EQ(3, unequal_map_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(1), unequal_map_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), unequal_map_source.size());

  IntMultiSet defaulted_set;
  EXPECT_TRUE(defaulted_set.empty());
  StatefulMultiSet by_compare_set((assoc_support::StatefulLess(8)));
  EXPECT_EQ(8, by_compare_set.key_comp().bias);

  typedef cxx14::multiset<int, assoc_support::StatefulLess,
                          assoc_support::TagAlloc<int> >
      AllocMultiSet;
  AllocMultiSet by_compare_alloc_set((assoc_support::StatefulLess(9)),
                                     assoc_support::TagAlloc<int>(2));
  EXPECT_EQ(9, by_compare_alloc_set.key_comp().bias);
  EXPECT_EQ(2, by_compare_alloc_set.get_allocator().id());
  AllocMultiSet by_alloc_set(assoc_support::TagAlloc<int>(5));
  EXPECT_EQ(5, by_alloc_set.get_allocator().id());

  const int set_source[] = {3, 1, 1};
  IntMultiSet from_range_set(set_source, set_source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), from_range_set.size());
  EXPECT_EQ(static_cast<std::size_t>(2), from_range_set.count(1));
  AllocMultiSet from_range_alloc_set(set_source, set_source + 3,
                                     assoc_support::StatefulLess(6),
                                     assoc_support::TagAlloc<int>(6));
  EXPECT_EQ(static_cast<std::size_t>(3), from_range_alloc_set.size());
  EXPECT_EQ(6, from_range_alloc_set.key_comp().bias);
  EXPECT_EQ(6, from_range_alloc_set.get_allocator().id());

  IntMultiSet copied_set(from_range_set);
  EXPECT_EQ(from_range_set.size(), copied_set.size());
  AllocMultiSet copied_alloc_set(from_range_alloc_set,
                                 assoc_support::TagAlloc<int>(7));
  EXPECT_EQ(7, copied_alloc_set.get_allocator().id());

  IntMultiSet move_set_source;
  move_set_source.insert(4);
  IntMultiSet moved_set(cxx14::move(move_set_source));
  EXPECT_EQ(static_cast<std::size_t>(1), moved_set.size());
  EXPECT_EQ(static_cast<std::size_t>(0), move_set_source.size());

  AllocMultiSet equal_set_source(assoc_support::TagAlloc<int>(1));
  equal_set_source.insert(4);
  AllocMultiSet equal_set_target(cxx14::move(equal_set_source),
                                 assoc_support::TagAlloc<int>(1));
  EXPECT_EQ(1, equal_set_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(1), equal_set_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), equal_set_source.size());

  AllocMultiSet unequal_set_source(assoc_support::TagAlloc<int>(1));
  unequal_set_source.insert(4);
  AllocMultiSet unequal_set_target(cxx14::move(unequal_set_source),
                                   assoc_support::TagAlloc<int>(3));
  EXPECT_EQ(3, unequal_set_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(1), unequal_set_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), unequal_set_source.size());
}

// CONTRACT: container-associative:3
// 赋值：copy assign 不传播 allocator；tag 移动赋值相等/不等分派；自赋值安全。
TEST(AssocMulti, Assignment)
{
  assoc_support::AllocLedger::reset();
  {
  typedef cxx14::multimap<int, int, cxx14::container::less<int>,
                          assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocMultiMap;

  AllocMultiMap lhs(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  lhs.insert(cxx14::make_pair(1, 10));
  AllocMultiMap rhs(assoc_support::TagAlloc<cxx14::pair<const int, int> >(2));
  rhs.insert(cxx14::make_pair(2, 20));
  lhs = rhs;
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());
  EXPECT_EQ(1, lhs.get_allocator().id());
  AllocMultiMap &self = lhs;
  lhs = self;
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());

  AllocMultiMap equal_target(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  equal_target.insert(cxx14::make_pair(9, 90));
  AllocMultiMap equal_source(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  equal_source.insert(cxx14::make_pair(3, 30));
  equal_target = cxx14::move(equal_source);
  EXPECT_EQ(static_cast<std::size_t>(1), equal_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), equal_source.size());

  AllocMultiMap unequal_target(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  unequal_target.insert(cxx14::make_pair(9, 90));
  AllocMultiMap unequal_source(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(2));
  unequal_source.insert(cxx14::make_pair(3, 30));
  unequal_source.insert(cxx14::make_pair(3, 31));
  unequal_target = cxx14::move(unequal_source);
  EXPECT_EQ(1, unequal_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(2), unequal_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), unequal_source.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  IntMultiSet self_tag;
  self_tag.insert(1);
  self_tag.insert(1);
  self_tag = cxx14::move(self_tag);
  EXPECT_EQ(static_cast<std::size_t>(2), self_tag.size());
}

// CONTRACT: container-associative:4
// 迭代器：等价键在 key 升序中相邻；反向对称；cbegin/cend/crbegin/crend。
TEST(AssocMulti, Iterators)
{
  IntMultiMap m;
  EXPECT_TRUE(m.begin() == m.end());
  m.insert(cxx14::make_pair(2, 20));
  m.insert(cxx14::make_pair(1, 10));
  m.insert(cxx14::make_pair(2, 21));
  m.insert(cxx14::make_pair(1, 11));
  m.insert(cxx14::make_pair(3, 30));

  int keys[8];
  std::size_t count = 0;
  collect_keys(m, keys, 8, &count);
  EXPECT_EQ(static_cast<std::size_t>(5), count);
  EXPECT_EQ(1, keys[0]);
  EXPECT_EQ(1, keys[1]);
  EXPECT_EQ(2, keys[2]);
  EXPECT_EQ(2, keys[3]);
  EXPECT_EQ(3, keys[4]);

  IntMultiMap::reverse_iterator rit = m.rbegin();
  EXPECT_EQ(3, rit->first);
  ++rit;
  EXPECT_EQ(2, rit->first);
  EXPECT_EQ(3, m.crbegin()->first);
  EXPECT_EQ(m.rend(), m.crend());
  const IntMultiMap& cm = m;
  EXPECT_EQ(1, cm.begin()->first);

  IntMultiSet s;
  s.insert(2);
  s.insert(1);
  s.insert(2);
  int values[8];
  std::size_t value_count = 0;
  collect_values(s, values, 8, &value_count);
  EXPECT_EQ(static_cast<std::size_t>(3), value_count);
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);
  EXPECT_EQ(2, values[2]);
  EXPECT_EQ(2, *s.rbegin());
  EXPECT_EQ(2, *s.crbegin()); // 反向迭代器指向末元素
}

// CONTRACT: container-associative:5
// 容量：empty / size / max_size 随插入/清空变化（重复键计入 size）。
TEST(AssocMulti, Capacity)
{
  IntMultiMap m;
  EXPECT_TRUE(m.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), m.size());
  EXPECT_TRUE(m.max_size() > 0);
  m.insert(cxx14::make_pair(1, 1));
  m.insert(cxx14::make_pair(1, 2));
  EXPECT_EQ(static_cast<std::size_t>(2), m.size());
  EXPECT_FALSE(m.empty());
  m.clear();
  EXPECT_TRUE(m.empty());

  IntMultiSet s;
  EXPECT_TRUE(s.empty());
  s.insert(1);
  s.insert(1);
  EXPECT_EQ(static_cast<std::size_t>(2), s.size());
  EXPECT_TRUE(s.max_size() > 0);
  s.clear();
  EXPECT_EQ(static_cast<std::size_t>(0), s.size());
}

// CONTRACT: container-associative:6
// multimap 修改器：insert（value/tag/hint/range/互操作 pair）返回 iterator、
// 等价键重复插入、emplace 0~8、emplace_hint、erase(pos/range/key)、swap。
TEST(AssocMulti, MultiMapModifiers)
{
  IntMultiMap m;
  IntMultiMap::iterator it = m.insert(cxx14::make_pair(1, 10));
  EXPECT_EQ(1, it->first);
  EXPECT_EQ(10, it->second);
  it = m.insert(cxx14::make_pair(1, 11)); // 等价键可重复
  EXPECT_EQ(11, it->second);
  EXPECT_EQ(static_cast<std::size_t>(2), m.size());

  IntMultiMap::value_type tagged(cxx14::make_pair(2, 20));
  EXPECT_EQ(2, m.insert(cxx14::move(tagged))->first);

  m.insert(m.begin(), cxx14::make_pair(3, 30)); // hint + iterator
  m.insert(m.cbegin(), cxx14::make_pair(3, 31)); // hint + const_iterator
  IntMultiMap::value_type tagged_hint(cxx14::make_pair(4, 40));
  m.insert(m.cbegin(), cxx14::move(tagged_hint));

  m.insert(std::make_pair(5, 50)); // std::pair 互操作
  m.insert(cxx14::make_pair(6, 60)); // cxx14::pair 互操作

  const cxx14::pair<int, int> range[] = {cxx14::make_pair(7, 70),
                                         cxx14::make_pair(7, 71)};
  m.insert(range, range + 2);
  EXPECT_EQ(static_cast<std::size_t>(2), m.count(3));
  EXPECT_EQ(static_cast<std::size_t>(2), m.count(7));

  // emplace 0~8 元。
  cxx14::multimap<int, assoc_support::Multi> em;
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

  cxx14::multimap<int, assoc_support::Multi> hint_em;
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

  // erase(pos) / erase(const_iterator) / erase(range) / erase(key)。
  IntMultiMap erasing;
  erasing.insert(cxx14::make_pair(1, 1));
  erasing.insert(cxx14::make_pair(2, 2));
  erasing.insert(cxx14::make_pair(3, 3));
  IntMultiMap::iterator next = erasing.erase(erasing.begin());
  EXPECT_EQ(2, next->first);
  next = erasing.erase(erasing.cbegin());
  EXPECT_EQ(3, next->first);
  EXPECT_EQ(static_cast<std::size_t>(1), erasing.erase(3));
  EXPECT_EQ(static_cast<std::size_t>(0), erasing.erase(3));
  IntMultiMap::iterator last = erasing.erase(erasing.begin(), erasing.end());
  EXPECT_TRUE(last == erasing.end());

  // swap 成员与非成员。
  IntMultiMap left;
  left.insert(cxx14::make_pair(1, 1));
  IntMultiMap right;
  right.insert(cxx14::make_pair(2, 2));
  right.insert(cxx14::make_pair(2, 3));
  left.swap(right);
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());
  cxx14::swap(left, right);
  EXPECT_EQ(static_cast<std::size_t>(1), left.size());
  std::swap(left, right);
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());
}

// CONTRACT: container-associative:6
// multiset 修改器：insert 返回 iterator、等价键重复、emplace 0~8、emplace_hint、
// erase(pos/range/key)、swap。
TEST(AssocMulti, MultiSetModifiers)
{
  IntMultiSet s;
  IntMultiSet::iterator it = s.insert(1);
  EXPECT_EQ(1, *it);
  it = s.insert(1);
  EXPECT_EQ(1, *it);
  EXPECT_EQ(static_cast<std::size_t>(2), s.size());

  int tagged = 2;
  EXPECT_EQ(2, *s.insert(cxx14::move(tagged)));
  s.insert(s.begin(), 3);
  int hint_tagged = 3;
  s.insert(s.cbegin(), cxx14::move(hint_tagged));

  const int range[] = {4, 4, 5};
  s.insert(range, range + 3);
  EXPECT_EQ(static_cast<std::size_t>(2), s.count(4));
  EXPECT_EQ(static_cast<std::size_t>(1), s.count(5));

  cxx14::multiset<assoc_support::Multi> em;
  em.emplace();
  em.emplace(1);
  em.emplace(1, 2);
  em.emplace(1, 2, 3);
  em.emplace(1, 2, 3, 4);
  em.emplace(1, 2, 3, 4, 5);
  em.emplace(1, 2, 3, 4, 5, 6);
  em.emplace(1, 2, 3, 4, 5, 6, 7);
  em.emplace(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<std::size_t>(9), em.size());

  cxx14::multiset<assoc_support::Multi> hint_em;
  hint_em.emplace_hint(hint_em.begin());
  hint_em.emplace_hint(hint_em.begin(), 1);
  hint_em.emplace_hint(hint_em.begin(), 1, 2);
  hint_em.emplace_hint(hint_em.begin(), 1, 2, 3);
  hint_em.emplace_hint(hint_em.begin(), 1, 2, 3, 4);
  hint_em.emplace_hint(hint_em.begin(), 1, 2, 3, 4, 5);
  hint_em.emplace_hint(hint_em.begin(), 1, 2, 3, 4, 5, 6);
  hint_em.emplace_hint(hint_em.begin(), 1, 2, 3, 4, 5, 6, 7);
  hint_em.emplace_hint(hint_em.begin(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<std::size_t>(9), hint_em.size());

  IntMultiSet erasing;
  erasing.insert(1);
  erasing.insert(1);
  erasing.insert(2);
  IntMultiSet::iterator next = erasing.erase(erasing.begin());
  EXPECT_EQ(1, *next);
  next = erasing.erase(erasing.cbegin());
  EXPECT_EQ(2, *next);
  EXPECT_EQ(static_cast<std::size_t>(1), erasing.erase(2));
  IntMultiSet::iterator last = erasing.erase(erasing.begin(), erasing.end());
  EXPECT_TRUE(last == erasing.end());

  IntMultiSet left;
  left.insert(1);
  IntMultiSet right;
  right.insert(2);
  right.insert(2);
  left.swap(right);
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());
  cxx14::swap(left, right);
  EXPECT_EQ(static_cast<std::size_t>(1), left.size());
  std::swap(left, right);
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());
}

// CONTRACT: container-associative:7
// 查找：count/find/lower_bound/upper_bound/equal_range 的 const/非 const 形态；
// 等价键区间 [lower_bound, upper_bound) 连续且长度为多重性。
TEST(AssocMulti, Lookup)
{
  IntMultiMap m;
  m.insert(cxx14::make_pair(1, 10));
  m.insert(cxx14::make_pair(2, 20));
  m.insert(cxx14::make_pair(2, 21));
  m.insert(cxx14::make_pair(2, 22));
  m.insert(cxx14::make_pair(3, 30));

  EXPECT_EQ(static_cast<std::size_t>(3), m.count(2));
  EXPECT_EQ(static_cast<std::size_t>(0), m.count(9));
  EXPECT_EQ(2, m.find(2)->first);
  EXPECT_TRUE(m.find(9) == m.end());
  const IntMultiMap& cm = m;
  EXPECT_EQ(2, cm.find(2)->first);
  EXPECT_TRUE(cm.find(9) == cm.end());

  EXPECT_EQ(2, m.lower_bound(2)->first);
  EXPECT_EQ(3, m.upper_bound(2)->first);
  EXPECT_EQ(20, m.lower_bound(2)->second);
  EXPECT_TRUE(m.upper_bound(3) == m.end());
  EXPECT_EQ(2, cm.lower_bound(2)->first);
  EXPECT_EQ(3, cm.upper_bound(2)->first);
  EXPECT_TRUE(cm.upper_bound(3) == cm.end());

  cxx14::pair<IntMultiMap::iterator, IntMultiMap::iterator> range =
      m.equal_range(2);
  std::size_t length = 0;
  for (IntMultiMap::iterator walk = range.first; walk != range.second; ++walk)
    {
      EXPECT_EQ(2, walk->first);
      ++length;
    }
  EXPECT_EQ(static_cast<std::size_t>(3), length);
  cxx14::pair<IntMultiMap::const_iterator, IntMultiMap::const_iterator> crange =
      cm.equal_range(2);
  EXPECT_EQ(20, crange.first->second);
  EXPECT_EQ(3, crange.second->first);
  EXPECT_TRUE(m.equal_range(9).first == m.equal_range(9).second);

  IntMultiSet s;
  s.insert(1);
  s.insert(2);
  s.insert(2);
  s.insert(2);
  s.insert(3);
  EXPECT_EQ(static_cast<std::size_t>(3), s.count(2));
  EXPECT_EQ(2, *s.find(2));
  EXPECT_EQ(2, *s.lower_bound(2));
  EXPECT_EQ(3, *s.upper_bound(2));
  EXPECT_TRUE(s.find(9) == s.end());
  cxx14::pair<IntMultiSet::iterator, IntMultiSet::iterator> srange =
      s.equal_range(2);
  std::size_t s_length = 0;
  for (IntMultiSet::iterator walk = srange.first; walk != srange.second; ++walk)
    ++s_length;
  EXPECT_EQ(static_cast<std::size_t>(3), s_length);
  const IntMultiSet& cs = s;
  EXPECT_EQ(2, *cs.find(2));
  EXPECT_EQ(2, *cs.lower_bound(2));
  EXPECT_EQ(3, *cs.upper_bound(2));
  EXPECT_TRUE(cs.equal_range(9).first == cs.equal_range(9).second);
  EXPECT_TRUE(s.upper_bound(8) == s.end()); // upper_bound(8) 越过末元素
}

// CONTRACT: container-associative:8
// 观察器：key_comp / value_comp 返回比较器副本；value_comp 只比较 key。
TEST(AssocMulti, Observers)
{
  StatefulMultiMap m((assoc_support::StatefulLess(5)));
  m.insert(cxx14::make_pair(1, 100));
  m.insert(cxx14::make_pair(2, 0));
  EXPECT_EQ(5, m.key_comp().bias);
  EXPECT_TRUE(m.key_comp()(1, 2));
  StatefulMultiMap::value_compare vc = m.value_comp();
  EXPECT_TRUE(vc(cxx14::make_pair(1, 100), cxx14::make_pair(2, 0)));
  EXPECT_FALSE(vc(cxx14::make_pair(2, 0), cxx14::make_pair(1, 100)));
  EXPECT_FALSE(vc(cxx14::make_pair(1, 100), cxx14::make_pair(1, 0)));

  StatefulMultiSet s((assoc_support::StatefulLess(6)));
  s.insert(1);
  EXPECT_EQ(6, s.key_comp().bias);
  EXPECT_TRUE(s.key_comp()(1, 2));
}

// CONTRACT: container-associative:10
// 分配器感知：get_allocator 返回构造用分配器；插入/拷贝/赋值/swap/clear 配平。
TEST(AssocMulti, AllocatorBalance)
{
  assoc_support::AllocLedger::reset();
  typedef cxx14::multiset<int, cxx14::container::less<int>,
                         assoc_support::TagAlloc<int> >
      AllocMultiSet;
  {
    AllocMultiSet s(assoc_support::TagAlloc<int>(1));
    EXPECT_EQ(1, s.get_allocator().id());
    for (int i = 0; i < 8; ++i)
      {
        s.insert(i);
        s.insert(i);
      }
    EXPECT_EQ(static_cast<std::size_t>(16), s.size());
    EXPECT_TRUE(assoc_support::AllocLedger::allocations(1) > 0);
    AllocMultiSet copy(s);
    EXPECT_EQ(copy.size(), s.size());
    AllocMultiSet assigned(assoc_support::TagAlloc<int>(1));
    assigned = copy;
    EXPECT_EQ(copy.size(), assigned.size());
    AllocMultiSet other(assoc_support::TagAlloc<int>(1));
    other.insert(99);
    s.swap(other);
    EXPECT_EQ(static_cast<std::size_t>(1), s.size());
    s.clear();
    EXPECT_TRUE(s.empty());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  typedef cxx14::multimap<int, int, cxx14::container::less<int>,
                          assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocMultiMap;
  assoc_support::AllocLedger::reset();
  {
    AllocMultiMap m(assoc_support::TagAlloc<cxx14::pair<const int, int> >(2));
    EXPECT_EQ(2, m.get_allocator().id());
    m.insert(cxx14::make_pair(1, 1));
    m.insert(cxx14::make_pair(1, 2));
    EXPECT_TRUE(assoc_support::AllocLedger::allocations(2) > 0);
    AllocMultiMap copy(m);
    EXPECT_EQ(copy.size(), m.size());
    AllocMultiMap other(assoc_support::TagAlloc<cxx14::pair<const int, int> >(2));
    other.insert(cxx14::make_pair(5, 5));
    m.swap(other);
    EXPECT_EQ(static_cast<std::size_t>(1), m.size());
    m.clear();
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:11
// 非成员比较：多重容器按多重集语义（同大小但多重性不同则不相等）。
TEST(AssocMulti, Comparisons)
{
  IntMultiMap empty;
  IntMultiMap one;
  one.insert(cxx14::make_pair(1, 10));
  IntMultiMap one_other;
  one_other.insert(cxx14::make_pair(1, 11));
  IntMultiMap same_content;
  same_content.insert(cxx14::make_pair(1, 10));
  IntMultiMap two;
  two.insert(cxx14::make_pair(1, 10));
  two.insert(cxx14::make_pair(2, 20));

  IntMultiMap empty_other;
  EXPECT_TRUE(empty == empty_other); // 等价关系（不同对象）
  EXPECT_TRUE(one == same_content);
  EXPECT_FALSE(one == empty);
  EXPECT_FALSE(one == one_other);
  EXPECT_TRUE(one != one_other);
  EXPECT_TRUE(empty < one);
  EXPECT_TRUE(one < two);
  EXPECT_FALSE(one < one);
  EXPECT_TRUE(one <= one);
  EXPECT_TRUE(two > one);
  EXPECT_TRUE(one >= one);
  EXPECT_FALSE(one > two);

  IntMultiSet a;
  a.insert(1);
  a.insert(1);
  a.insert(2);
  IntMultiSet same_a;
  same_a.insert(1);
  same_a.insert(2);
  same_a.insert(1);
  IntMultiSet different_multiplicity;
  different_multiplicity.insert(1);
  different_multiplicity.insert(2);
  different_multiplicity.insert(2);

  EXPECT_TRUE(a == same_a);
  EXPECT_FALSE(a == different_multiplicity);
  EXPECT_TRUE(a != different_multiplicity);
  EXPECT_TRUE(a < different_multiplicity); // {1,1,2} < {1,2,2}
  EXPECT_FALSE(different_multiplicity < a);
  IntMultiSet empty_set;
  EXPECT_TRUE(empty_set < a);
  IntMultiSet empty_set_other;
  EXPECT_TRUE(empty_set == empty_set_other);
}
