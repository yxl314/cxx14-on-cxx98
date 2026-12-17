// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联容器半区：`set` 单元测试（构造/赋值/迭代器/容量/修改器/查找/
// 观察器/分配器/非成员比较）。
//
// 契约来源：docs/test-contract/container-associative.md §1.1 的 A/B 行（#1–#8、#10、#11）。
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

typedef cxx14::set<int> IntSet;
typedef cxx14::set<int, assoc_support::StatefulLess> StatefulSet;
typedef cxx14::set<assoc_support::Tracked> TrackedSet;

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
// 类型别名与标准一致；set 的 key_type == value_type，iterator 即 const_iterator。
TEST(AssocSet, TypeAliases)
{
  EXPECT_TRUE((cxx14::is_same<IntSet::key_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::key_compare,
                              cxx14::container::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::value_compare,
                              IntSet::key_compare>::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::allocator_type,
                              cxx14::container::allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::iterator,
                              IntSet::const_iterator>::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::reverse_iterator,
                              IntSet::const_reverse_iterator>::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::reference, IntSet::value_type&>::value));
  EXPECT_TRUE((cxx14::is_same<IntSet::const_reference,
                              const IntSet::value_type&>::value));
}

// CONTRACT: container-associative:2
// 构造族：默认/比较器/比较器+分配器/单参分配器/范围族/拷贝/拷贝+alloc/tag 移动。
TEST(AssocSet, Constructors)
{
  IntSet defaulted;
  EXPECT_TRUE(defaulted.empty());

  StatefulSet by_compare((assoc_support::StatefulLess(3)));
  EXPECT_EQ(3, by_compare.key_comp().bias);

  typedef cxx14::set<int, assoc_support::StatefulLess,
                     assoc_support::TagAlloc<int> >
      AllocSet;
  AllocSet by_compare_alloc((assoc_support::StatefulLess(4)),
                            assoc_support::TagAlloc<int>(2));
  EXPECT_EQ(4, by_compare_alloc.key_comp().bias);
  EXPECT_EQ(2, by_compare_alloc.get_allocator().id());

  AllocSet by_alloc(assoc_support::TagAlloc<int>(5));
  EXPECT_TRUE(by_alloc.empty());
  EXPECT_EQ(5, by_alloc.get_allocator().id());

  const int source[] = {3, 1, 2, 3};
  IntSet from_range(source, source + 4);
  EXPECT_EQ(static_cast<std::size_t>(3), from_range.size());
  EXPECT_EQ(static_cast<std::size_t>(1), from_range.count(2));

  AllocSet from_range_alloc(source, source + 4,
                            assoc_support::StatefulLess(6),
                            assoc_support::TagAlloc<int>(6));
  EXPECT_EQ(static_cast<std::size_t>(3), from_range_alloc.size());
  EXPECT_EQ(6, from_range_alloc.key_comp().bias);
  EXPECT_EQ(6, from_range_alloc.get_allocator().id());

  IntSet copied(from_range);
  EXPECT_EQ(from_range.size(), copied.size());
  copied.erase(1);
  EXPECT_EQ(static_cast<std::size_t>(1), from_range.count(1)); // 深拷贝

  AllocSet copied_alloc(from_range_alloc, assoc_support::TagAlloc<int>(7));
  EXPECT_EQ(from_range_alloc.size(), copied_alloc.size());
  EXPECT_EQ(7, copied_alloc.get_allocator().id());

  IntSet move_source;
  move_source.insert(11);
  move_source.insert(12);
  IntSet moved(cxx14::move(move_source));
  EXPECT_EQ(static_cast<std::size_t>(2), moved.size());
  EXPECT_EQ(static_cast<std::size_t>(0), move_source.size());

  StatefulSet tagged_source((assoc_support::StatefulLess(9)));
  tagged_source.insert(21);
  StatefulSet tagged(cxx14::move(tagged_source));
  EXPECT_EQ(9, tagged.key_comp().bias);
  EXPECT_EQ(static_cast<std::size_t>(1), tagged.size());

  AllocSet equal_source(assoc_support::TagAlloc<int>(1));
  equal_source.insert(31);
  equal_source.insert(32);
  AllocSet equal_target(cxx14::move(equal_source), assoc_support::TagAlloc<int>(1));
  EXPECT_EQ(1, equal_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(2), equal_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), equal_source.size());

  AllocSet unequal_source(assoc_support::TagAlloc<int>(1));
  unequal_source.insert(41);
  unequal_source.insert(42);
  AllocSet unequal_target(cxx14::move(unequal_source),
                          assoc_support::TagAlloc<int>(3));
  EXPECT_EQ(3, unequal_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(2), unequal_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), unequal_source.size());
}

// CONTRACT: container-associative:3
// 赋值：copy assign 不传播 allocator；tag 移动赋值相等/不等分派；自赋值安全。
TEST(AssocSet, Assignment)
{
  assoc_support::AllocLedger::reset();
  {
  typedef cxx14::set<int, cxx14::container::less<int>,
                     assoc_support::TagAlloc<int> >
      AllocSet;

  AllocSet lhs(assoc_support::TagAlloc<int>(1));
  lhs.insert(1);
  AllocSet rhs(assoc_support::TagAlloc<int>(2));
  rhs.insert(2);
  lhs = rhs;
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.count(2));
  EXPECT_EQ(1, lhs.get_allocator().id());
  AllocSet &self = lhs;
  lhs = self;
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());

  AllocSet equal_target(assoc_support::TagAlloc<int>(1));
  equal_target.insert(9);
  AllocSet equal_source(assoc_support::TagAlloc<int>(1));
  equal_source.insert(3);
  equal_source.insert(4);
  equal_target = cxx14::move(equal_source);
  EXPECT_EQ(1, equal_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(2), equal_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), equal_source.size());

  AllocSet unequal_target(assoc_support::TagAlloc<int>(1));
  unequal_target.insert(9);
  AllocSet unequal_source(assoc_support::TagAlloc<int>(2));
  unequal_source.insert(3);
  unequal_source.insert(4);
  unequal_target = cxx14::move(unequal_source);
  EXPECT_EQ(1, unequal_target.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(2), unequal_target.size());
  EXPECT_EQ(static_cast<std::size_t>(0), unequal_source.size());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());

  IntSet self_tag;
  self_tag.insert(1);
  self_tag.insert(2);
  self_tag = cxx14::move(self_tag);
  EXPECT_EQ(static_cast<std::size_t>(2), self_tag.size());
}

// CONTRACT: container-associative:4
// 迭代器：按 key 升序；反向对称；cbegin/cend/crbegin/crend；const 形态。
TEST(AssocSet, Iterators)
{
  IntSet s;
  EXPECT_TRUE(s.begin() == s.end());
  EXPECT_TRUE(s.cbegin() == s.cend());

  s.insert(5);
  s.insert(1);
  s.insert(3);
  s.insert(2);
  s.insert(4);

  const int expected[] = {1, 2, 3, 4, 5};
  int values[8];
  std::size_t count = 0;
  collect_values(s, values, 8, &count);
  EXPECT_EQ(static_cast<std::size_t>(5), count);
  for (std::size_t i = 0; i < 5; ++i)
    EXPECT_EQ(expected[i], values[i]);

  std::size_t reverse_count = 0;
  int reverse_values[8];
  for (IntSet::reverse_iterator it = s.rbegin(); it != s.rend(); ++it)
    {
      reverse_values[reverse_count] = *it;
      ++reverse_count;
    }
  EXPECT_EQ(static_cast<std::size_t>(5), reverse_count);
  for (std::size_t i = 0; i < 5; ++i)
    EXPECT_EQ(expected[4 - i], reverse_values[i]);

  const IntSet& const_set = s;
  EXPECT_EQ(1, *const_set.begin());
  EXPECT_EQ(1, *const_set.cbegin());
  EXPECT_EQ(5, *const_set.rbegin());
  EXPECT_EQ(5, *const_set.crbegin());
  EXPECT_TRUE(const_set.end() == s.end());
  EXPECT_TRUE(const_set.rend() == s.rend());
  IntSet::const_iterator cit = s.begin();
  EXPECT_TRUE(cit == s.begin());
}

// CONTRACT: container-associative:5
// 容量：empty / size / max_size 随插入/清空变化。
TEST(AssocSet, Capacity)
{
  IntSet s;
  EXPECT_TRUE(s.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), s.size());
  EXPECT_TRUE(s.max_size() > s.size());
  s.insert(1);
  s.insert(1);
  EXPECT_EQ(static_cast<std::size_t>(1), s.size());
  s.insert(2);
  EXPECT_FALSE(s.empty());
  EXPECT_EQ(static_cast<std::size_t>(2), s.size());
  s.clear();
  EXPECT_TRUE(s.empty());
}

// CONTRACT: container-associative:6
// 修改器：insert（value/tag/hint/range）、emplace 0~8、emplace_hint、
// erase（pos/range/key）、swap、clear。
TEST(AssocSet, Modifiers)
{
  IntSet s;
  cxx14::pair<IntSet::iterator, bool> inserted = s.insert(3);
  EXPECT_TRUE(inserted.second);
  EXPECT_EQ(3, *inserted.first);
  inserted = s.insert(3);
  EXPECT_FALSE(inserted.second);
  EXPECT_EQ(static_cast<std::size_t>(1), s.size());

  // tag 形态：int 无 tag 构造入口 -> 退化为拷贝路径。
  int value = 4;
  EXPECT_TRUE(s.insert(cxx14::move(value)).second);
  EXPECT_EQ(static_cast<std::size_t>(1), s.count(4));

  s.insert(s.begin(), 5); // hint + value
  int hint_value = 6;
  s.insert(s.cbegin(), cxx14::move(hint_value)); // hint + tag

  const int range[] = {7, 8, 9};
  s.insert(range, range + 3);
  EXPECT_EQ(static_cast<std::size_t>(7), s.size());

  // tag 构造入口存在（Tracked 有 tag 构造）：insert(tag) 走就地构造分支。
  TrackedSet tracked_set;
  assoc_support::Tracked tracked(42);
  EXPECT_TRUE(tracked_set.insert(cxx14::move(tracked)).second);
  EXPECT_EQ(assoc_support::Tracked::moved_from, tracked.value);
  assoc_support::Tracked hint_tracked(43);
  tracked_set.insert(tracked_set.cbegin(), cxx14::move(hint_tracked));
  EXPECT_EQ(static_cast<std::size_t>(2), tracked_set.size());

  // emplace 0~8 元（值类型 Multi 的 0~8 元构造）。
  cxx14::set<assoc_support::Multi> em;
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

  cxx14::set<assoc_support::Multi> hint_em;
  hint_em.emplace_hint(hint_em.end());
  hint_em.emplace_hint(hint_em.end(), 1);
  hint_em.emplace_hint(hint_em.end(), 1, 2);
  hint_em.emplace_hint(hint_em.end(), 1, 2, 3);
  hint_em.emplace_hint(hint_em.end(), 1, 2, 3, 4);
  hint_em.emplace_hint(hint_em.end(), 1, 2, 3, 4, 5);
  hint_em.emplace_hint(hint_em.end(), 1, 2, 3, 4, 5, 6);
  hint_em.emplace_hint(hint_em.end(), 1, 2, 3, 4, 5, 6, 7);
  hint_em.emplace_hint(hint_em.end(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<std::size_t>(9), hint_em.size());

  // erase(pos) / erase(range) / erase(key)。
  IntSet erasing;
  for (int i = 1; i <= 6; ++i)
    erasing.insert(i);
  IntSet::iterator next = erasing.erase(erasing.begin());
  EXPECT_EQ(2, *next);
  next = erasing.erase(erasing.cbegin());
  EXPECT_EQ(3, *next);
  EXPECT_EQ(static_cast<std::size_t>(1), erasing.erase(4));
  EXPECT_EQ(static_cast<std::size_t>(0), erasing.erase(4));
  IntSet::iterator last = erasing.erase(erasing.begin(), erasing.end());
  EXPECT_TRUE(last == erasing.end());

  // swap：成员 / ADL 非成员。
  IntSet left;
  left.insert(1);
  IntSet right;
  right.insert(2);
  right.insert(3);
  left.swap(right);
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());
  EXPECT_EQ(static_cast<std::size_t>(1), right.size());
  cxx14::swap(left, right);
  EXPECT_EQ(static_cast<std::size_t>(1), left.size());
  std::swap(left, right);
  EXPECT_EQ(static_cast<std::size_t>(2), left.size());
}

// CONTRACT: container-associative:7
// 查找：count/find/lower_bound/upper_bound/equal_range 的 const/非 const 形态；
// 等价键区间连续且半开。
TEST(AssocSet, Lookup)
{
  IntSet s;
  for (int i = 1; i <= 5; ++i)
    s.insert(i * 10);

  EXPECT_EQ(static_cast<std::size_t>(1), s.count(30));
  EXPECT_EQ(static_cast<std::size_t>(0), s.count(35));
  EXPECT_EQ(30, *s.find(30));
  EXPECT_TRUE(s.find(35) == s.end());

  const IntSet& cs = s;
  EXPECT_EQ(30, *cs.find(30));
  EXPECT_TRUE(cs.find(35) == cs.end());

  EXPECT_EQ(30, *s.lower_bound(30));
  EXPECT_EQ(40, *s.lower_bound(35));
  EXPECT_TRUE(s.lower_bound(60) == s.end());
  EXPECT_EQ(40, *s.upper_bound(30));
  EXPECT_TRUE(s.upper_bound(50) == s.end());
  EXPECT_EQ(30, *cs.lower_bound(30));
  EXPECT_EQ(40, *cs.upper_bound(30));
  EXPECT_TRUE(cs.lower_bound(60) == cs.end());
  EXPECT_TRUE(cs.upper_bound(50) == cs.end());

  cxx14::pair<IntSet::iterator, IntSet::iterator> range = s.equal_range(30);
  EXPECT_EQ(30, *range.first);
  EXPECT_EQ(40, *range.second);
  cxx14::pair<IntSet::const_iterator, IntSet::const_iterator> crange =
      cs.equal_range(30);
  EXPECT_EQ(30, *crange.first);
  EXPECT_EQ(40, *crange.second);
  EXPECT_TRUE(s.equal_range(35).first == s.equal_range(35).second);
  EXPECT_TRUE(cs.equal_range(35).first == cs.equal_range(35).second);
}

// CONTRACT: container-associative:8
// 观察器：key_comp 返回比较器副本（有状态比较器状态可观察）。
TEST(AssocSet, Observers)
{
  StatefulSet s((assoc_support::StatefulLess(5)));
  s.insert(1);
  s.insert(2);
  EXPECT_EQ(5, s.key_comp().bias);
  EXPECT_TRUE(s.key_comp()(1, 2));
  EXPECT_FALSE(s.key_comp()(2, 1));
  StatefulSet copy(s);
  EXPECT_EQ(5, copy.key_comp().bias);
}

// CONTRACT: container-associative:10
// 分配器感知：get_allocator 返回构造用分配器；插入/拷贝/赋值/swap/clear 配平。
TEST(AssocSet, AllocatorBalance)
{
  assoc_support::AllocLedger::reset();
  typedef cxx14::set<int, cxx14::container::less<int>,
                     assoc_support::TagAlloc<int> >
      AllocSet;
  {
    AllocSet s(assoc_support::TagAlloc<int>(1));
    EXPECT_EQ(1, s.get_allocator().id());
    for (int i = 0; i < 16; ++i)
      s.insert(i);
    EXPECT_TRUE(assoc_support::AllocLedger::allocations(1) > 0);

    AllocSet copy(s);
    EXPECT_EQ(1, copy.get_allocator().id());
    AllocSet assigned(assoc_support::TagAlloc<int>(1));
    assigned = copy;
    EXPECT_EQ(copy.size(), assigned.size());

    AllocSet other(assoc_support::TagAlloc<int>(1));
    other.insert(99);
    s.swap(other);
    EXPECT_EQ(static_cast<std::size_t>(1), s.size());
    EXPECT_EQ(static_cast<std::size_t>(16), other.size());
    s.clear();
    EXPECT_TRUE(s.empty());
  }
  EXPECT_TRUE(assoc_support::AllocLedger::balanced());
}

// CONTRACT: container-associative:11
// 非成员比较：==/!=/</<=/>/>= 按字典序；大小不同与同大小不同值两向均测。
TEST(AssocSet, Comparisons)
{
  IntSet empty;
  IntSet one;
  one.insert(1);
  IntSet one_other;
  one_other.insert(2);
  IntSet two;
  two.insert(1);
  two.insert(2);

  IntSet empty_other;
  EXPECT_TRUE(empty == empty_other); // 等价关系（不同对象）
  IntSet one_copy(one);
  EXPECT_TRUE(one == one_copy);
  EXPECT_FALSE(one == empty);
  EXPECT_FALSE(one == one_other);
  EXPECT_TRUE(one != empty);
  EXPECT_TRUE(one != one_other);

  EXPECT_TRUE(empty < one);
  EXPECT_TRUE(one < two);
  EXPECT_TRUE(one < one_other);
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
