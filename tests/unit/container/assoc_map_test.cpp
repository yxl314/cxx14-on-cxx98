// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联容器半区：`map` 单元测试（构造/赋值/迭代器/容量/修改器/查找/
// 观察器/at/operator[]/非成员比较）。
//
// 契约来源：docs/test-contract/container-associative.md §1.1 的 A/B 行（#1–#11）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "unit/container/assoc_support_alloc.hpp"
#include "unit/container/assoc_support_types.hpp"

namespace
{

typedef cxx14::map<int, long> IntMap;
typedef cxx14::map<int, int, assoc_support::StatefulLess> StatefulMap;

// 按迭代器顺序收集 key（契约：有序容器按 key 升序）。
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

} // namespace

// CONTRACT: container-associative:1
// 类型别名与标准一致；value_type 为 pair<const Key, T>，迭代器单向可转换。
TEST(AssocMap, TypeAliases)
{
  EXPECT_TRUE((cxx14::is_same<IntMap::key_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::mapped_type, long>::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::value_type,
                              cxx14::pair<const int, long> >::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::value_type::first_type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::value_type::second_type, long>::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::key_compare,
                              cxx14::container::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::allocator_type,
                              cxx14::container::allocator<
                                  cxx14::pair<const int, long> > >::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::iterator, IntMap::const_iterator>::value
               == false));
  EXPECT_TRUE((cxx14::is_same<IntMap::reverse_iterator,
                              IntMap::const_reverse_iterator>::value == false));
  EXPECT_TRUE((cxx14::is_same<IntMap::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::reference, IntMap::value_type&>::value));
  EXPECT_TRUE((cxx14::is_same<IntMap::const_reference,
                              const IntMap::value_type&>::value));

  IntMap m;
  m.insert(cxx14::make_pair(1, 10));
  IntMap::iterator it = m.begin();
  IntMap::const_iterator cit = it; // iterator -> const_iterator 单向转换
  EXPECT_EQ(1, cit->first);
  EXPECT_EQ(cit, m.cbegin());
  EXPECT_FALSE(it == m.end());

  IntMap::value_compare vc = m.value_comp();
  IntMap::value_type lower(1, 10L);
  IntMap::value_type upper(2, 0L);
  EXPECT_TRUE(vc(lower, upper));
  EXPECT_FALSE(vc(upper, lower));
}

// CONTRACT: container-associative:2
// 构造族：默认/比较器/比较器+分配器/单参分配器/范围族/拷贝/拷贝+alloc/tag 移动。
TEST(AssocMap, Constructors)
{
  assoc_support::AllocLedger::reset();
  {
  IntMap defaulted;
  EXPECT_TRUE(defaulted.empty());

  StatefulMap by_compare((assoc_support::StatefulLess(3)));
  EXPECT_TRUE(by_compare.empty());
  EXPECT_EQ(3, by_compare.key_comp().bias);

  typedef cxx14::map<int, int, assoc_support::StatefulLess,
                     assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocMap;
  AllocMap by_compare_alloc((assoc_support::StatefulLess(4)),
                            assoc_support::TagAlloc<cxx14::pair<const int, int> >(
                                2));
  EXPECT_TRUE(by_compare_alloc.empty());
  EXPECT_EQ(4, by_compare_alloc.key_comp().bias);
  EXPECT_EQ(2, by_compare_alloc.get_allocator().id());

  typedef cxx14::map<int, int, cxx14::container::less<int>,
                     assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocOnlyMap;
  AllocOnlyMap by_alloc(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(5));
  EXPECT_TRUE(by_alloc.empty());
  EXPECT_EQ(5, by_alloc.get_allocator().id());

  const cxx14::pair<int, int> source[] = {cxx14::make_pair(3, 30),
                                          cxx14::make_pair(1, 10),
                                          cxx14::make_pair(2, 20)};
  IntMap from_range(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), from_range.size());
  EXPECT_EQ(10, from_range[1]);
  EXPECT_EQ(30, from_range[3]);

  AllocMap from_range_comp(source, source + 3,
                           assoc_support::StatefulLess(6),
                           assoc_support::TagAlloc<cxx14::pair<const int, int> >(
                               6));
  EXPECT_EQ(static_cast<std::size_t>(3), from_range_comp.size());
  EXPECT_EQ(6, from_range_comp.key_comp().bias);
  EXPECT_EQ(6, from_range_comp.get_allocator().id());

  IntMap copied(from_range);
  EXPECT_EQ(from_range.size(), copied.size());
  copied[1] = 11;
  EXPECT_EQ(10, from_range[1]); // 深拷贝

  AllocMap copied_alloc(
      from_range_comp,
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(7));
  EXPECT_EQ(from_range_comp.size(), copied_alloc.size());
  EXPECT_EQ(7, copied_alloc.get_allocator().id());

  IntMap move_source;
  move_source.insert(cxx14::make_pair(1, 1));
  move_source.insert(cxx14::make_pair(2, 2));
  IntMap moved(cxx14::move(move_source));
  EXPECT_EQ(static_cast<std::size_t>(2), moved.size());
  EXPECT_EQ(static_cast<std::size_t>(0), move_source.size());

  StatefulMap tagged_source((assoc_support::StatefulLess(9)));
  tagged_source.insert(cxx14::make_pair(5, 50));
  StatefulMap tagged(cxx14::move(tagged_source));
  EXPECT_EQ(9, tagged.key_comp().bias);
  EXPECT_EQ(static_cast<std::size_t>(1), tagged.size());

  // tag 移动 + allocator：相等 -> 接管；不等 -> 目标 allocator 重建。
  typedef cxx14::map<int, int, cxx14::container::less<int>,
                     assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      TagAllocMap;
  TagAllocMap alloc_move_source(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  alloc_move_source.insert(cxx14::make_pair(1, 10));
  alloc_move_source.insert(cxx14::make_pair(2, 20));
  TagAllocMap alloc_moved_equal(
      cxx14::move(alloc_move_source),
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  EXPECT_EQ(1, alloc_moved_equal.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(2), alloc_moved_equal.size());
  EXPECT_EQ(static_cast<std::size_t>(0), alloc_move_source.size());

  TagAllocMap alloc_move_source2(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  alloc_move_source2.insert(cxx14::make_pair(1, 10));
  alloc_move_source2.insert(cxx14::make_pair(2, 20));
  TagAllocMap alloc_moved_unequal(
      cxx14::move(alloc_move_source2),
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(3));
  EXPECT_EQ(3, alloc_moved_unequal.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(2), alloc_moved_unequal.size());
  EXPECT_EQ(static_cast<std::size_t>(0), alloc_move_source2.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:3
// 赋值：copy assign 不传播 allocator；tag 移动赋值按 allocator 相等性分派；
// 自赋值 / 自 tag 赋值安全。
TEST(AssocMap, Assignment)
{
  assoc_support::AllocLedger::reset();
  {
  typedef cxx14::map<int, int, cxx14::container::less<int>,
                     assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocMap;

  AllocMap lhs(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  lhs.insert(cxx14::make_pair(1, 10));
  AllocMap rhs(assoc_support::TagAlloc<cxx14::pair<const int, int> >(2));
  rhs.insert(cxx14::make_pair(2, 20));

  lhs = rhs;
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());
  EXPECT_EQ(20, lhs[2]);
  EXPECT_EQ(1, lhs.get_allocator().id()); // copy assign 不传播 allocator
  EXPECT_EQ(2, rhs.get_allocator().id());

  AllocMap &self = lhs;
  lhs = self; // 拷贝自赋值安全
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());

  AllocMap equal_target(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  equal_target.insert(cxx14::make_pair(9, 90));
  AllocMap equal_source(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  equal_source.insert(cxx14::make_pair(3, 30));
  equal_source.insert(cxx14::make_pair(4, 40));
  equal_target = cxx14::move(equal_source);
  EXPECT_EQ(1, equal_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(2), equal_target.size());
  EXPECT_EQ(30, equal_target[3]);
  EXPECT_EQ(static_cast<std::size_t>(0), equal_source.size());

  AllocMap unequal_target(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
  unequal_target.insert(cxx14::make_pair(9, 90));
  AllocMap unequal_source(
      assoc_support::TagAlloc<cxx14::pair<const int, int> >(2));
  unequal_source.insert(cxx14::make_pair(3, 30));
  unequal_source.insert(cxx14::make_pair(4, 40));
  unequal_target = cxx14::move(unequal_source);
  EXPECT_EQ(1, unequal_target.get_allocator().id()); // 目标 allocator 不变
  EXPECT_EQ(static_cast<std::size_t>(2), unequal_target.size());
  EXPECT_EQ(30, unequal_target[3]);
  EXPECT_EQ(static_cast<std::size_t>(0), unequal_source.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  IntMap self_tag;
  self_tag.insert(cxx14::make_pair(1, 10));
  self_tag.insert(cxx14::make_pair(2, 20));
  self_tag = cxx14::move(self_tag); // 自 tag 赋值 = 安全 no-op
  EXPECT_EQ(static_cast<std::size_t>(2), self_tag.size());
  EXPECT_EQ(10, self_tag[1]);
}

// CONTRACT: container-associative:4
// 迭代器：按 key 升序；反向对称；cbegin/cend/crbegin/crend；const 形态。
TEST(AssocMap, Iterators)
{
  IntMap m;
  EXPECT_TRUE(m.begin() == m.end());
  EXPECT_TRUE(m.cbegin() == m.cend());

  m.insert(cxx14::make_pair(5, 50));
  m.insert(cxx14::make_pair(1, 10));
  m.insert(cxx14::make_pair(3, 30));
  m.insert(cxx14::make_pair(2, 20));
  m.insert(cxx14::make_pair(4, 40));

  const int expected[] = {1, 2, 3, 4, 5};
  int keys[8];
  std::size_t count = 0;
  collect_keys(m, keys, 8, &count);
  EXPECT_EQ(static_cast<std::size_t>(5), count);
  for (std::size_t i = 0; i < 5; ++i)
    EXPECT_EQ(expected[i], keys[i]);

  int reverse_keys[8];
  std::size_t reverse_count = 0;
  for (IntMap::reverse_iterator it = m.rbegin(); it != m.rend(); ++it)
    {
      reverse_keys[reverse_count] =
          it->first; // 反向迭代器在有序关联容器按 key 降序
      ++reverse_count;
    }
  EXPECT_EQ(static_cast<std::size_t>(5), reverse_count);
  for (std::size_t i = 0; i < 5; ++i)
    EXPECT_EQ(expected[4 - i], reverse_keys[i]);

  const IntMap& const_map = m;
  EXPECT_EQ(1, const_map.begin()->first);
  EXPECT_EQ(1, const_map.cbegin()->first);
  EXPECT_EQ(5, (*const_map.rbegin()).first);
  EXPECT_EQ(5, (*const_map.crbegin()).first);
  EXPECT_EQ(m.end(), const_map.end());
  EXPECT_EQ(m.rend(), const_map.rend());
  EXPECT_EQ(m.crbegin().base(), m.rbegin().base());

  IntMap::const_iterator cit = m.begin();
  EXPECT_TRUE(cit == m.begin());
}

// CONTRACT: container-associative:5
// 容量：empty / size / max_size 随插入/清空变化。
TEST(AssocMap, Capacity)
{
  IntMap m;
  EXPECT_TRUE(m.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), m.size());
  EXPECT_TRUE(m.max_size() > m.size());

  m.insert(cxx14::make_pair(1, 1));
  EXPECT_FALSE(m.empty());
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
  m.insert(cxx14::make_pair(2, 2));
  EXPECT_EQ(static_cast<std::size_t>(2), m.size());

  m.clear();
  EXPECT_TRUE(m.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), m.size());
}

// CONTRACT: container-associative:6
// 修改器：insert（value/tag/hint/range/互操作 pair）、emplace 0~8、
// emplace_hint、erase（pos/const_iterator/range/key）、swap、clear。
TEST(AssocMap, Modifiers)
{
  IntMap m;
  cxx14::pair<IntMap::iterator, bool> inserted =
      m.insert(cxx14::make_pair(1, 10));
  EXPECT_TRUE(inserted.second);
  EXPECT_EQ(1, inserted.first->first);
  EXPECT_EQ(10, inserted.first->second);

  inserted = m.insert(cxx14::make_pair(1, 99));
  EXPECT_FALSE(inserted.second); // 唯一键：重复插入失败
  EXPECT_EQ(10, inserted.first->second);
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());

  IntMap::value_type tagged(cxx14::make_pair(2, 20));
  EXPECT_TRUE(m.insert(cxx14::move(tagged)).second);

  m.insert(m.begin(), cxx14::make_pair(3, 30)); // hint + iterator
  m.insert(m.cbegin(), cxx14::make_pair(4, 40)); // hint + const_iterator
  IntMap::value_type tagged_hint(cxx14::make_pair(5, 50));
  m.insert(m.cbegin(), cxx14::move(tagged_hint));

  m.insert(std::make_pair(6, 60)); // std::pair 互操作入口
  m.insert(cxx14::make_pair(7, 70)); // cxx14::pair 互操作入口

  const cxx14::pair<int, int> range[] = {cxx14::make_pair(8, 80),
                                         cxx14::make_pair(9, 90)};
  m.insert(range, range + 2);
  EXPECT_EQ(static_cast<std::size_t>(9), m.size());
  EXPECT_EQ(20, m[2]);
  EXPECT_EQ(90, m[9]);

  // emplace 0~8 元（映射值 Multi 的 0~7 元构造 + key）。
  cxx14::map<int, assoc_support::Multi> em;
  em.emplace(); // 0 元：value_type 值初始化
  em.emplace(cxx14::make_pair(1, assoc_support::Multi(1))); // 1 元
  em.emplace(2, assoc_support::Multi(2)); // 2 元
  em.emplace(3, 3, 4); // 3 元
  em.emplace(4, 1, 2, 3); // 4 元
  em.emplace(5, 1, 2, 3, 4); // 5 元
  em.emplace(6, 1, 2, 3, 4, 5); // 6 元
  em.emplace(7, 1, 2, 3, 4, 5, 6); // 7 元
  em.emplace(8, 1, 2, 3, 4, 5, 6, 7); // 8 元
  EXPECT_EQ(static_cast<std::size_t>(9), em.size());
  EXPECT_EQ(0, em[0].argc);
  EXPECT_EQ(1, em[1].argc);
  EXPECT_EQ(1, em[2].argc);
  EXPECT_EQ(2, em[3].argc);
  EXPECT_EQ(3, em[4].argc);
  EXPECT_EQ(4, em[5].argc);
  EXPECT_EQ(5, em[6].argc);
  EXPECT_EQ(6, em[7].argc);
  EXPECT_EQ(7, em[8].argc);
  EXPECT_EQ(7, em[8].argc);

  cxx14::map<int, assoc_support::Multi> hint_map;
  hint_map.emplace_hint(hint_map.end()); // 0 元
  hint_map.emplace_hint(hint_map.end(),
                        cxx14::make_pair(1, assoc_support::Multi(1)));
  hint_map.emplace_hint(hint_map.end(), 2, assoc_support::Multi(2));
  hint_map.emplace_hint(hint_map.end(), 3, 1, 2);
  hint_map.emplace_hint(hint_map.end(), 4, 1, 2, 3);
  hint_map.emplace_hint(hint_map.end(), 5, 1, 2, 3, 4);
  hint_map.emplace_hint(hint_map.end(), 6, 1, 2, 3, 4, 5);
  hint_map.emplace_hint(hint_map.end(), 7, 1, 2, 3, 4, 5, 6);
  hint_map.emplace_hint(hint_map.end(), 8, 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(static_cast<std::size_t>(9), hint_map.size());

  // erase(pos) / erase(const_iterator) / erase(key) / erase(first,last)。
  IntMap erasing;
  for (int i = 1; i <= 6; ++i)
    erasing.insert(cxx14::make_pair(i, i * 10));
  IntMap::iterator next = erasing.erase(erasing.begin());
  EXPECT_EQ(2, next->first);
  EXPECT_EQ(static_cast<std::size_t>(5), erasing.size());
  next = erasing.erase(erasing.cbegin()); // const_iterator 重载
  EXPECT_EQ(3, next->first);
  EXPECT_EQ(static_cast<std::size_t>(4), erasing.size());
  EXPECT_EQ(static_cast<std::size_t>(1), erasing.erase(4));
  EXPECT_EQ(static_cast<std::size_t>(0), erasing.erase(4));
  EXPECT_EQ(static_cast<std::size_t>(3), erasing.size());

  IntMap::iterator last = erasing.erase(erasing.begin(), erasing.end());
  EXPECT_TRUE(last == erasing.end());
  EXPECT_TRUE(erasing.empty());

  // swap：成员 / ADL 非成员。
  IntMap left;
  left.insert(cxx14::make_pair(1, 1));
  IntMap right;
  right.insert(cxx14::make_pair(2, 2));
  right.insert(cxx14::make_pair(3, 3));
  left.swap(right);
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());
  EXPECT_EQ(static_cast<std::size_t>(1), right.size());
  cxx14::swap(left, right); // ADL 非成员 swap
  EXPECT_EQ(static_cast<std::size_t>(1), left.size());
  EXPECT_EQ(static_cast<std::size_t>(2), right.size());
  std::swap(left, right); // 宿主 std::swap 经公开面也可用
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());
}

// CONTRACT: container-associative:7
// 查找：count/find/lower_bound/upper_bound/equal_range 的 const/非 const 形态；
// 等价键区间连续且半开。
TEST(AssocMap, Lookup)
{
  IntMap m;
  for (int i = 1; i <= 5; ++i)
    m.insert(cxx14::make_pair(i * 10, i));

  EXPECT_EQ(static_cast<std::size_t>(1), m.count(30));
  EXPECT_EQ(static_cast<std::size_t>(0), m.count(35));

  EXPECT_EQ(30, m.find(30)->first);
  EXPECT_TRUE(m.find(35) == m.end());
  const IntMap& cm = m;
  EXPECT_EQ(30, cm.find(30)->first);
  EXPECT_TRUE(cm.find(35) == cm.end());

  EXPECT_EQ(30, m.lower_bound(30)->first);
  EXPECT_EQ(40, m.lower_bound(35)->first);
  EXPECT_TRUE(m.lower_bound(60) == m.end());
  EXPECT_EQ(40, m.upper_bound(30)->first);
  EXPECT_TRUE(m.upper_bound(50) == m.end());
  EXPECT_EQ(30, cm.lower_bound(30)->first);
  EXPECT_EQ(40, cm.upper_bound(30)->first);
  EXPECT_TRUE(cm.lower_bound(60) == cm.end());
  EXPECT_TRUE(cm.upper_bound(50) == cm.end());

  cxx14::pair<IntMap::iterator, IntMap::iterator> range = m.equal_range(30);
  EXPECT_EQ(30, range.first->first);
  EXPECT_EQ(40, range.second->first);
  cxx14::pair<IntMap::const_iterator, IntMap::const_iterator> crange =
      cm.equal_range(30);
  EXPECT_EQ(30, crange.first->first);
  EXPECT_EQ(40, crange.second->first);
  EXPECT_TRUE(m.equal_range(35).first == m.equal_range(35).second);
  EXPECT_TRUE(cm.equal_range(35).first == cm.equal_range(35).second);
}

// CONTRACT: container-associative:8
// 观察器：key_comp / value_comp 返回比较器副本；value_comp 只比较 key。
TEST(AssocMap, Observers)
{
  StatefulMap m((assoc_support::StatefulLess(5)));
  m.insert(cxx14::make_pair(1, 100));
  m.insert(cxx14::make_pair(2, 0));

  EXPECT_EQ(5, m.key_comp().bias);
  EXPECT_TRUE(m.key_comp()(1, 2));
  EXPECT_FALSE(m.key_comp()(2, 1));

  // value_comp 只看 key：映射值反向也不改变比较结果。
  StatefulMap::value_compare vc = m.value_comp();
  EXPECT_TRUE(vc(cxx14::make_pair(1, 100), cxx14::make_pair(2, 0)));
  EXPECT_FALSE(vc(cxx14::make_pair(2, 0), cxx14::make_pair(1, 100)));
  EXPECT_FALSE(vc(cxx14::make_pair(1, 100), cxx14::make_pair(1, 0)));

  // 有状态比较器：copy 后状态一致。
  StatefulMap copy(m);
  EXPECT_EQ(5, copy.key_comp().bias);
}

// CONTRACT: container-associative:9
// map 专属：at（越界抛 std::out_of_range）、operator[] 缺省插入、
// operator[](tag<key>) 对 move-only 键可用且已存在键不消耗实参。
TEST(AssocMap, MapAtAndSubscript)
{
  IntMap m;
  m.insert(cxx14::make_pair(1, 10));

  m[1] = 11;
  EXPECT_EQ(11, m.at(1));
  EXPECT_EQ(11, m[1]);
  m[2]; // 缺省插入 0
  EXPECT_EQ(static_cast<std::size_t>(2), m.size());
  EXPECT_EQ(0, m.at(2));

  const IntMap& cm = m;
  EXPECT_EQ(11, cm.at(1));
  EXPECT_THROW(m.at(99), std::out_of_range);
  EXPECT_THROW(cm.at(99), std::out_of_range);
  // 缺失但不是 past-the-end：lower_bound 指向更大键，短路第二臂为真。
  EXPECT_THROW(m.at(0), std::out_of_range);
  EXPECT_THROW(cm.at(0), std::out_of_range);

  // mapped_type 可 tag 构造（Tracked）与不可 tag 构造（int）两条缺省值路径。
  cxx14::map<int, assoc_support::Tracked> tracked_map;
  assoc_support::Tracked::reset();
  {
    cxx14::map<int, assoc_support::Tracked> lifecycle;
    lifecycle[1].value = 7;
    EXPECT_EQ(7, lifecycle[1].value);
  }
  EXPECT_EQ(0, assoc_support::Tracked::alive());

  // move-only 键：tag 形态 operator[] 就地搬移键。
  cxx14::map<assoc_support::MoveKey, int> move_key_map;
  assoc_support::MoveKey key(5);
  move_key_map[cxx14::move(key)] = 50;
  EXPECT_EQ(assoc_support::MoveKey::moved_from, key.value);
  const assoc_support::MoveKey key_five(5);
  EXPECT_EQ(50, move_key_map.find(key_five)->second);

  // 缺失但 lower_bound 指向更大键：key_comp 为真，就地插入。
  assoc_support::MoveKey between(2);
  move_key_map[cxx14::move(between)] = 20;
  EXPECT_EQ(assoc_support::MoveKey::moved_from, between.value);
  const assoc_support::MoveKey key_two(2);
  EXPECT_EQ(20, move_key_map.find(key_two)->second);

  assoc_support::MoveKey existing(5);
  move_key_map[cxx14::move(existing)] = 55; // 已存在：不消耗实参
  EXPECT_EQ(5, existing.value);
  const assoc_support::MoveKey key_five_again(5);
  EXPECT_EQ(55, move_key_map.find(key_five_again)->second);

  // move-only 键 + 可 tag 构造映射值：_M_subscript_tag_value 的 tag 分支。
  cxx14::map<assoc_support::MoveKey, assoc_support::Tracked> tagged_value_map;
  assoc_support::MoveKey another(6);
  tagged_value_map[cxx14::move(another)].value = 66;
  EXPECT_EQ(assoc_support::MoveKey::moved_from, another.value);
  const assoc_support::MoveKey key_six(6);
  EXPECT_EQ(66, tagged_value_map.find(key_six)->second.value);
}

// CONTRACT: container-associative:10
// 分配器感知：get_allocator 返回构造用分配器；构造/插入/拷贝/赋值/swap/clear
// 的分配与释放配平（无泄漏、无跨 allocator 释放）。
TEST(AssocMap, AllocatorBalance)
{
  assoc_support::AllocLedger::reset();
  typedef cxx14::map<int, int, cxx14::container::less<int>,
                     assoc_support::TagAlloc<cxx14::pair<const int, int> > >
      AllocMap;
  {
    AllocMap m(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    EXPECT_EQ(1, m.get_allocator().id());
    for (int i = 0; i < 16; ++i)
      m.insert(cxx14::make_pair(i, i));
    EXPECT_TRUE(assoc_support::AllocLedger::allocations(1) > 0);

    AllocMap copy(m);
    EXPECT_EQ(1, copy.get_allocator().id());
    EXPECT_EQ(m.size(), copy.size());

    AllocMap assigned(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    assigned = copy;
    EXPECT_EQ(1, assigned.get_allocator().id());

    AllocMap other(assoc_support::TagAlloc<cxx14::pair<const int, int> >(1));
    other.insert(cxx14::make_pair(99, 99));
    m.swap(other);
    EXPECT_EQ(static_cast<std::size_t>(1), m.size());
    EXPECT_EQ(static_cast<std::size_t>(16), other.size());
    m.clear();
    EXPECT_TRUE(m.empty());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:11
// 非成员比较：==/!=/</<=/>/>= 按字典序；大小不同与同大小不同值两向均测。
TEST(AssocMap, Comparisons)
{
  IntMap empty;
  IntMap one;
  one.insert(cxx14::make_pair(1, 10));
  IntMap one_other_value;
  one_other_value.insert(cxx14::make_pair(1, 11));
  IntMap two;
  two.insert(cxx14::make_pair(1, 10));
  two.insert(cxx14::make_pair(2, 20));

  IntMap empty_other;
  EXPECT_TRUE(empty == empty_other); // 等价关系（不同对象）
  IntMap one_copy(one);
  EXPECT_TRUE(one == one_copy);
  EXPECT_FALSE(one == empty);
  EXPECT_FALSE(one == one_other_value);
  EXPECT_TRUE(one != empty);
  EXPECT_TRUE(one != one_other_value);

  EXPECT_TRUE(empty < one);
  EXPECT_TRUE(one < two);
  EXPECT_TRUE(one < one_other_value); // 同大小不同映射值：按 pair 字典序
  EXPECT_FALSE(one < one);
  EXPECT_FALSE(two < one);

  EXPECT_TRUE(one <= one);
  EXPECT_TRUE(one <= two);
  EXPECT_FALSE(two <= one);
  EXPECT_TRUE(two > one);
  EXPECT_TRUE(one >= one);
  EXPECT_TRUE(two >= one);
  EXPECT_FALSE(one > two);
  EXPECT_FALSE(one >= two);
}
