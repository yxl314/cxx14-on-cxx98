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
#include <stdexcept>

#include "unit/container/seq_support_alloc.hpp"
#include "unit/container/seq_support_types.hpp"

namespace
{
typedef cxx14::list<int> IntList;
typedef cxx14::list<seq_support::Tracked> TrackedList;
typedef cxx14::list<seq_support::Multi> MultiList;

struct IsOdd
{
  bool operator()(int value) const { return value % 2 != 0; }
};

struct AbsLess
{
  bool operator()(int lhs, int rhs) const
  {
    const int a = lhs < 0 ? -lhs : lhs;
    const int b = rhs < 0 ? -rhs : rhs;
    return a < b;
  }
};

struct DescLess
{
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

struct SameParity
{
  bool operator()(int lhs, int rhs) const { return lhs % 2 == rhs % 2; }
};
}

TEST(SeqList, TypeAliases)
{
  EXPECT_TRUE((cxx14::is_same<IntList::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntList::reference, int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntList::const_reference, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntList::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntList::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntList::allocator_type,
                              cxx14::container::allocator<int> >::value));

  IntList values;
  values.push_back(1);
  IntList::iterator it = values.begin();
  IntList::const_iterator cit = it;
  EXPECT_EQ(1, *cit);
  ++it;
  EXPECT_TRUE(it == values.end());
  --it;
  EXPECT_EQ(1, *it);
}

TEST(SeqList, Construction)
{
  IntList empty;
  EXPECT_TRUE(empty.empty());

  IntList allocated((IntList::allocator_type()));
  EXPECT_TRUE(allocated.empty());

  IntList counted(static_cast<std::size_t>(4));
  EXPECT_EQ(static_cast<std::size_t>(4), counted.size());
  for (IntList::const_iterator it = counted.begin(); it != counted.end(); ++it)
    EXPECT_EQ(0, *it);

  IntList filled(static_cast<std::size_t>(3), 7);
  EXPECT_EQ(static_cast<std::size_t>(3), filled.size());
  EXPECT_EQ(7, filled.front());
  EXPECT_EQ(7, filled.back());

  IntList filled_alloc(static_cast<std::size_t>(2), 8,
                       IntList::allocator_type());
  EXPECT_EQ(static_cast<std::size_t>(2), filled_alloc.size());

  const int source[] = {1, 2, 3};
  IntList from_range(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), from_range.size());
  EXPECT_EQ(3, from_range.back());

  IntList from_range_alloc(source, source + 2, IntList::allocator_type());
  EXPECT_EQ(static_cast<std::size_t>(2), from_range_alloc.size());

  IntList copied(filled);
  EXPECT_EQ(filled.size(), copied.size());
  copied.front() = 70;
  EXPECT_EQ(7, filled.front());

  IntList copied_alloc(filled, IntList::allocator_type());
  EXPECT_EQ(7, copied_alloc.front());

  IntList move_source(static_cast<std::size_t>(2), 5);
  IntList moved(cxx14::move(move_source));
  EXPECT_EQ(static_cast<std::size_t>(2), moved.size());
  EXPECT_EQ(5, moved.front());
  EXPECT_TRUE(move_source.empty());
}

TEST(SeqList, Assignment)
{
  IntList target;
  IntList source;
  source.push_back(1);
  source.push_back(2);
  target = source;
  EXPECT_EQ(source.size(), target.size());
  EXPECT_EQ(2, target.back());

  IntList& self = target;
  target = self;
  EXPECT_EQ(static_cast<std::size_t>(2), target.size());

  IntList moved_source;
  moved_source.push_back(3);
  target = cxx14::move(moved_source);
  EXPECT_EQ(static_cast<std::size_t>(1), target.size());
  EXPECT_EQ(3, target.front());
  EXPECT_TRUE(moved_source.empty());

  target = cxx14::move(target);
  EXPECT_EQ(static_cast<std::size_t>(1), target.size());
  EXPECT_EQ(3, target.front());
}

TEST(SeqList, Assign)
{
  IntList values;
  values.push_back(1);

  values.assign(static_cast<std::size_t>(4), 2);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(2, values.front());
  EXPECT_EQ(2, values.back());

  const int source[] = {3, 4, 5};
  values.assign(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(3, values.front());
  EXPECT_EQ(5, values.back());

  values.assign(source, source);
  EXPECT_TRUE(values.empty());

  values.assign(source, source + 2);
  IntList other(values);
  values.assign(other.begin(), other.end());
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(4, values.back());
}

TEST(SeqList, GetAllocator)
{
  IntList default_allocated;
  EXPECT_TRUE(default_allocated.get_allocator() == IntList::allocator_type());

  cxx14::list<int, seq_support::IdAlloc<int> > stateful(
      seq_support::IdAlloc<int>(21));
  EXPECT_EQ(21, stateful.get_allocator().id());

  cxx14::list<int, seq_support::IdAlloc<int> > filled_alloc(
      static_cast<std::size_t>(2), 5, seq_support::IdAlloc<int>(22));
  EXPECT_EQ(22, filled_alloc.get_allocator().id());
  EXPECT_EQ(static_cast<std::size_t>(2), filled_alloc.size());
}

TEST(SeqList, CapacityQueries)
{
  IntList values;
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), values.size());
  EXPECT_TRUE(values.max_size() > 0);

  for (int i = 0; i < 5; ++i)
    values.push_back(i);
  EXPECT_FALSE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_TRUE(values.max_size() >= values.size());

  std::size_t distance = 0;
  for (IntList::const_iterator it = values.begin(); it != values.end(); ++it)
    ++distance;
  EXPECT_EQ(values.size(), distance);
}

TEST(SeqList, FrontAndBack)
{
  IntList values;
  values.push_back(10);
  values.push_back(20);
  EXPECT_EQ(10, values.front());
  EXPECT_EQ(20, values.back());
  values.front() = 11;
  values.back() = 21;
  EXPECT_EQ(11, values.front());
  EXPECT_EQ(21, values.back());

  const IntList& const_values = values;
  EXPECT_EQ(11, const_values.front());
  EXPECT_EQ(21, const_values.back());
}

TEST(SeqList, Iterators)
{
  IntList values;
  for (int i = 1; i <= 4; ++i)
    values.push_back(i);

  EXPECT_EQ(1, *values.begin());
  EXPECT_EQ(4, *values.rbegin());
  EXPECT_EQ(1, *(values.rend().base() == values.begin() ? values.begin()
                                                        : values.begin()));
  EXPECT_TRUE(values.rbegin() == values.crbegin());
  EXPECT_TRUE(values.rend() == values.crend());
  EXPECT_TRUE(values.begin() == values.cbegin());
  EXPECT_TRUE(values.end() == values.cend());

  int forward_sum = 0;
  for (IntList::const_iterator it = values.cbegin(); it != values.cend(); ++it)
    forward_sum += *it;
  EXPECT_EQ(10, forward_sum);

  int reverse_sum = 0;
  for (IntList::const_reverse_iterator it = values.crbegin();
       it != values.crend(); ++it)
    reverse_sum = reverse_sum * 10 + *it;
  EXPECT_EQ(4321, reverse_sum);

  const IntList& const_values = values;
  EXPECT_EQ(1, *const_values.begin());
  EXPECT_EQ(4, *const_values.rbegin());

  IntList::iterator it = values.begin();
  ++it;
  ++it;
  EXPECT_EQ(3, *it);
  --it;
  EXPECT_EQ(2, *it);
}

TEST(SeqList, InsertVariants)
{
  IntList values;
  values.push_back(1);
  values.push_back(4);

  IntList::iterator inserted = values.insert(++values.begin(), 2);
  EXPECT_EQ(2, *inserted);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());

  inserted = values.insert(values.end(), 2, 9);
  EXPECT_EQ(9, *inserted);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(9, values.back());

  const int extra[] = {7, 8};
  inserted = values.insert(values.begin(), extra, extra + 2);
  EXPECT_EQ(7, *inserted);
  EXPECT_EQ(static_cast<std::size_t>(7), values.size());
  EXPECT_EQ(7, values.front());
  EXPECT_EQ(8, *(++values.begin()));

  IntList::iterator position = values.begin();
  ++position;
  inserted = values.insert(position, 0, 5);
  EXPECT_TRUE(inserted == position);
  EXPECT_EQ(static_cast<std::size_t>(7), values.size());

  seq_support::Tracked::reset();
  TrackedList tracked;
  tracked.push_back(seq_support::Tracked(1));
  tracked.push_back(seq_support::Tracked(3));
  seq_support::Tracked carrier(2);
  const int moves_before = seq_support::Tracked::moves();
  TrackedList::iterator at = tracked.insert(tracked.begin(), cxx14::move(carrier));
  EXPECT_EQ(2, at->value);
  EXPECT_TRUE(seq_support::Tracked::moves() > moves_before);
  EXPECT_EQ(seq_support::Tracked::moved_from, carrier.value);
  tracked.clear();
  EXPECT_EQ(1, seq_support::Tracked::alive());
  seq_support::Tracked::reset();
}

TEST(SeqList, EmplaceArityMatrix)
{
  MultiList values;
  MultiList::iterator inserted = values.emplace(values.end());
  EXPECT_EQ(0, inserted->argc);
  values.emplace_back(1);
  values.emplace_front(1, 2);
  inserted = values.emplace(values.end(), 1, 2, 3);
  EXPECT_EQ(3, inserted->argc);
  values.emplace_back(1, 2, 3, 4);
  values.emplace_front(1, 2, 3, 4, 5);
  inserted = values.emplace(values.begin(), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, inserted->argc);
  values.emplace_back(1, 2, 3, 4, 5, 6, 7);
  values.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, values.front().argc);
  EXPECT_EQ(7, values.back().argc);
  EXPECT_EQ(8, values.front().v7);

  MultiList::iterator middle = values.emplace(++values.begin(), 41, 42);
  EXPECT_EQ(2, middle->argc);
  EXPECT_EQ(41, middle->v0);
  EXPECT_EQ(42, middle->v1);
}

TEST(SeqList, Erase)
{
  IntList values;
  for (int i = 1; i <= 5; ++i)
    values.push_back(i);

  IntList::iterator next = values.erase(values.begin());
  EXPECT_EQ(2, *next);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());

  next = values.erase(values.begin());
  EXPECT_EQ(3, *next);

  IntList::iterator first = ++values.begin();
  IntList::iterator last = values.end();
  next = values.erase(first, last);
  EXPECT_TRUE(next == values.end());
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_EQ(3, values.front());

  next = values.erase(values.begin(), values.begin());
  EXPECT_TRUE(values.begin() == next);
}

TEST(SeqList, PushPop)
{
  IntList values;
  values.push_back(2);
  values.push_front(1);
  values.push_back(3);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(3, values.back());

  values.pop_front();
  EXPECT_EQ(2, values.front());
  values.pop_back();
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_EQ(2, values.back());

  seq_support::Tracked::reset();
  {
    TrackedList tracked;
    seq_support::Tracked back(1);
    tracked.push_back(cxx14::move(back));
    EXPECT_EQ(seq_support::Tracked::moved_from, back.value);
    seq_support::Tracked front(2);
    tracked.push_front(cxx14::move(front));
    EXPECT_EQ(seq_support::Tracked::moved_from, front.value);
    EXPECT_EQ(2, tracked.front().value);
    EXPECT_EQ(1, tracked.back().value);
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

TEST(SeqList, Resize)
{
  IntList values;
  values.push_back(1);
  values.push_back(2);

  values.resize(static_cast<std::size_t>(5));
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(0, values.back());

  values.resize(static_cast<std::size_t>(2));
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(2, values.back());

  values.resize(static_cast<std::size_t>(2));
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  values.resize(static_cast<std::size_t>(4), 7);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(7, values.back());

  seq_support::DefaultThrower::reset(1);
  cxx14::list<seq_support::DefaultThrower> tracked;
  tracked.push_back(seq_support::DefaultThrower());
  seq_support::DefaultThrower::reset(0);
  EXPECT_THROW(tracked.resize(static_cast<std::size_t>(4)), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), tracked.size());
}

TEST(SeqList, Clear)
{
  seq_support::Tracked::reset();
  TrackedList values;
  values.push_back(seq_support::Tracked(1));
  values.push_back(seq_support::Tracked(2));
  EXPECT_EQ(2, seq_support::Tracked::alive());

  values.clear();
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), values.size());
  EXPECT_EQ(0, seq_support::Tracked::alive());

  values.clear();
  EXPECT_TRUE(values.empty());
}

TEST(SeqList, Splice)
{
  IntList target;
  target.push_back(1);
  target.push_back(4);
  IntList source;
  source.push_back(2);
  source.push_back(3);

  const int target_copies = 0;
  (void)target_copies;
  target.splice(++target.begin(), source);
  EXPECT_TRUE(source.empty());
  EXPECT_EQ(static_cast<std::size_t>(4), target.size());
  EXPECT_EQ(1, target.front());
  EXPECT_EQ(4, target.back());

  IntList single_source;
  single_source.push_back(9);
  IntList::iterator position = target.begin();
  target.splice(position, single_source, single_source.begin());
  EXPECT_TRUE(single_source.empty());
  EXPECT_EQ(static_cast<std::size_t>(5), target.size());
  EXPECT_EQ(9, target.front());

  IntList range_source;
  range_source.push_back(7);
  range_source.push_back(8);
  range_source.push_back(10);
  IntList::iterator range_first = range_source.begin();
  IntList::iterator range_last = range_source.end();
  --range_last;
  target.splice(target.end(), range_source, range_first, range_last);
  EXPECT_EQ(static_cast<std::size_t>(1), range_source.size());
  EXPECT_EQ(10, range_source.front());
  EXPECT_EQ(static_cast<std::size_t>(7), target.size());
  EXPECT_EQ(8, target.back());

  IntList self_list;
  self_list.push_back(1);
  self_list.push_back(2);
  self_list.push_back(3);
  self_list.splice(self_list.end(), self_list);
  EXPECT_EQ(static_cast<std::size_t>(3), self_list.size());
  self_list.splice(self_list.begin(), self_list, ++self_list.begin());
  EXPECT_EQ(static_cast<std::size_t>(3), self_list.size());

  IntList empty_source;
  target.splice(target.end(), empty_source);
  EXPECT_TRUE(empty_source.empty());
}

TEST(SeqList, Remove)
{
  IntList values;
  const int raw[] = {1, 2, 1, 3, 1, 4};
  for (int i = 0; i < 6; ++i)
    values.push_back(raw[i]);

  values.remove(1);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(2, values.front());
  EXPECT_EQ(4, values.back());

  values.remove_if(IsOdd());
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(2, values.front());
  EXPECT_EQ(4, values.back());

  IntList self;
  self.push_back(5);
  self.push_back(6);
  self.push_back(5);
  self.remove(self.front());
  EXPECT_EQ(static_cast<std::size_t>(1), self.size());
  EXPECT_EQ(6, self.front());

  IntList none_removed;
  none_removed.push_back(1);
  none_removed.remove(99);
  EXPECT_EQ(static_cast<std::size_t>(1), none_removed.size());
}

TEST(SeqList, Unique)
{
  IntList values;
  const int raw[] = {1, 1, 2, 2, 2, 3, 1};
  for (int i = 0; i < 7; ++i)
    values.push_back(raw[i]);

  values.unique();
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(1, values.back());

  IntList with_predicate;
  with_predicate.push_back(1);
  with_predicate.push_back(2);
  with_predicate.push_back(4);
  with_predicate.push_back(6);
  with_predicate.unique(SameParity());
  EXPECT_EQ(static_cast<std::size_t>(2), with_predicate.size());

  IntList single;
  single.push_back(1);
  single.unique();
  EXPECT_EQ(static_cast<std::size_t>(1), single.size());

  IntList empty;
  empty.unique();
  EXPECT_TRUE(empty.empty());
}

TEST(SeqList, Merge)
{
  IntList lhs;
  lhs.push_back(1);
  lhs.push_back(3);
  lhs.push_back(5);
  IntList rhs;
  rhs.push_back(2);
  rhs.push_back(4);

  lhs.merge(rhs);
  EXPECT_TRUE(rhs.empty());
  EXPECT_EQ(static_cast<std::size_t>(5), lhs.size());
  int expected = 1;
  for (IntList::const_iterator it = lhs.begin(); it != lhs.end(); ++it)
    EXPECT_EQ(expected++, *it);

  IntList self;
  self.push_back(1);
  self.push_back(2);
  self.merge(self);
  EXPECT_EQ(static_cast<std::size_t>(2), self.size());

  IntList empty_source;
  self.merge(empty_source);
  EXPECT_EQ(static_cast<std::size_t>(2), self.size());

  IntList desc_lhs;
  desc_lhs.push_back(5);
  desc_lhs.push_back(3);
  IntList desc_rhs;
  desc_rhs.push_back(4);
  desc_rhs.push_back(2);
  desc_lhs.merge(desc_rhs, DescLess());
  EXPECT_TRUE(desc_rhs.empty());
  EXPECT_EQ(static_cast<std::size_t>(4), desc_lhs.size());
  EXPECT_EQ(5, desc_lhs.front());
  EXPECT_EQ(2, desc_lhs.back());
}

TEST(SeqList, MergeSelfWithComparatorIsNoOp)
{
  IntList self;
  self.push_back(1);
  self.push_back(2);
  self.push_back(3);

  self.merge(self, DescLess());
  EXPECT_EQ(static_cast<std::size_t>(3), self.size());
  int expected = 1;
  for (IntList::const_iterator it = self.begin(); it != self.end(); ++it)
    EXPECT_EQ(expected++, *it);
}

TEST(SeqList, Sort)
{
  IntList values;
  const int raw[] = {3, 1, 2, 5, 4};
  for (int i = 0; i < 5; ++i)
    values.push_back(raw[i]);

  values.sort();
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  int expected = 1;
  for (IntList::const_iterator it = values.begin(); it != values.end(); ++it)
    EXPECT_EQ(expected++, *it);

  IntList desc;
  desc.push_back(1);
  desc.push_back(3);
  desc.push_back(2);
  desc.sort(DescLess());
  EXPECT_EQ(3, desc.front());
  EXPECT_EQ(1, desc.back());

  IntList stable;
  stable.push_back(-1);
  stable.push_back(-3);
  stable.push_back(-2);
  stable.sort(AbsLess());
  EXPECT_EQ(-1, stable.front());
  EXPECT_EQ(-3, stable.back());

  IntList sorted_already;
  sorted_already.push_back(1);
  sorted_already.push_back(2);
  sorted_already.push_back(3);
  sorted_already.sort();
  EXPECT_EQ(1, sorted_already.front());
  EXPECT_EQ(3, sorted_already.back());

  IntList empty;
  empty.sort();
  EXPECT_TRUE(empty.empty());
}

TEST(SeqList, Reverse)
{
  IntList values;
  for (int i = 1; i <= 4; ++i)
    values.push_back(i);

  values.reverse();
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(4, values.front());
  EXPECT_EQ(1, values.back());
  int expected = 4;
  for (IntList::const_iterator it = values.begin(); it != values.end(); ++it)
    EXPECT_EQ(expected--, *it);

  values.reverse();
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(4, values.back());

  IntList empty;
  empty.reverse();
  EXPECT_TRUE(empty.empty());
}

TEST(SeqList, Swap)
{
  IntList lhs;
  lhs.push_back(1);
  lhs.push_back(2);
  IntList rhs;
  rhs.push_back(3);

  lhs.swap(rhs);
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());
  EXPECT_EQ(3, lhs.front());
  EXPECT_EQ(static_cast<std::size_t>(2), rhs.size());
  EXPECT_EQ(1, rhs.front());

  cxx14::swap(lhs, rhs);
  EXPECT_EQ(static_cast<std::size_t>(2), lhs.size());
  EXPECT_EQ(1, lhs.front());
  EXPECT_EQ(static_cast<std::size_t>(1), rhs.size());

  IntList empty;
  empty.swap(rhs);
  EXPECT_TRUE(rhs.empty());
  EXPECT_EQ(static_cast<std::size_t>(1), empty.size());
}

TEST(SeqList, Comparisons)
{
  IntList abc;
  abc.push_back(1);
  abc.push_back(2);
  abc.push_back(3);
  IntList abc_again(abc);
  IntList abd(abc);
  abd.back() = 4;
  IntList prefix;
  prefix.push_back(1);
  prefix.push_back(2);

  EXPECT_TRUE(abc == abc_again);
  EXPECT_FALSE(abc != abc_again);
  EXPECT_FALSE(abc == abd);
  EXPECT_TRUE(abc != abd);

  EXPECT_TRUE(abc < abd);
  EXPECT_TRUE(prefix < abc);
  EXPECT_TRUE(abc > prefix);
  EXPECT_FALSE(abd < abc);

  EXPECT_TRUE(abc <= abc_again);
  EXPECT_TRUE(prefix <= abc);
  EXPECT_TRUE(abc >= prefix);
  EXPECT_TRUE(abd >= abc);
  EXPECT_FALSE(abc <= prefix);
}

TEST(SeqListCoverage, TagNodeConstructionRollback)
{
  cxx14::list<seq_support::TagThrower> values;
  seq_support::TagThrower::reset(100);
  seq_support::TagThrower first(1);
  values.push_back(cxx14::move(first));
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());

  seq_support::TagThrower::reset(0);
  seq_support::TagThrower second(2);
  EXPECT_THROW(values.push_back(cxx14::move(second)), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_EQ(1, values.front().value);
  seq_support::TagThrower::reset(100);
}

TEST(SeqListCoverage, ValueNodeConstructionRollback)
{
  seq_support::Thrower::reset(1000, 1000);
  cxx14::list<seq_support::Thrower> values;
  values.push_back(seq_support::Thrower(1));

  seq_support::Thrower::reset(0, 1000);
  const seq_support::Thrower probe(2);
  EXPECT_THROW(values.push_back(probe), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  seq_support::Thrower::reset(1000, 1000);
}

TEST(SeqListCoverage, SpliceSingleElementPositionGuards)
{
  IntList values;
  values.push_back(1);
  values.push_back(2);
  values.push_back(3);
  IntList::iterator first = values.begin();
  IntList::iterator second = first;
  ++second;

  values.splice(first, values, first);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  values.splice(second, values, first);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
}

TEST(SeqListCoverage, InsertEmptyInputRangeReturnsPosition)
{
  IntList values;
  values.push_back(1);
  values.push_back(2);
  const int* empty_begin = 0;
  IntList::iterator position = ++values.begin();
  IntList::iterator inserted = values.insert(position, empty_begin, empty_begin);
  EXPECT_TRUE(inserted == position);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
}

TEST(SeqListCoverage, ResizeWithValueShrink)
{
  IntList values;
  for (int i = 1; i <= 5; ++i)
    values.push_back(i);

  values.resize(static_cast<std::size_t>(2), 9);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(2, values.back());
}

TEST(SeqListCoverage, FillAssignShrinkAndGrow)
{
  IntList values;
  for (int i = 1; i <= 5; ++i)
    values.push_back(i);

  values.assign(static_cast<std::size_t>(2), 7);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(7, values.front());

  values.assign(static_cast<std::size_t>(4), 8);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(8, values.back());

  const int source[] = {1, 2, 3, 4, 5, 6};
  values.assign(source, source + 6);
  EXPECT_EQ(static_cast<std::size_t>(6), values.size());
  values.assign(source, source + 2);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
}

TEST(SeqListCoverage, MoveAssignUnequalAllocatorShorterSource)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::list<int, Alloc> IdList;
  seq_support::AllocStats::reset();
  {
    IdList target(Alloc(4));
    for (int i = 0; i < 3; ++i)
      target.push_back(i + 1);
    IdList source(Alloc(5));
    source.push_back(9);

    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(1), target.size());
    EXPECT_EQ(9, target.front());
    EXPECT_EQ(4, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqListCoverage, SortComparatorThrowRollback)
{
  IntList values;
  for (int i = 0; i < 40; ++i)
    values.push_back((i * 17) % 40);

  seq_support::ThrowingLess::reset(5);
  EXPECT_THROW(values.sort(seq_support::ThrowingLess()), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(40), values.size());

  seq_support::ThrowingLess::reset(100000);
  values.sort();
  int expected = 0;
  for (IntList::const_iterator it = values.begin(); it != values.end(); ++it)
    EXPECT_EQ(expected++, *it);
  seq_support::ThrowingLess::reset(100000);
}

TEST(SeqListCoverage, MergeComparatorThrowRollback)
{
  IntList lhs;
  for (int i = 0; i < 20; ++i)
    lhs.push_back(i * 2);
  IntList rhs;
  for (int i = 0; i < 20; ++i)
    rhs.push_back(i * 2 + 1);

  seq_support::ThrowingLess::reset(3);
  EXPECT_THROW(lhs.merge(rhs, seq_support::ThrowingLess()), std::runtime_error);
  EXPECT_TRUE(lhs.size() + rhs.size() == static_cast<std::size_t>(40));

  seq_support::ThrowingLess::reset(100000);
  lhs.merge(rhs, seq_support::ThrowingLess());
  EXPECT_EQ(static_cast<std::size_t>(40), lhs.size());
  EXPECT_TRUE(rhs.empty());
  int expected = 0;
  for (IntList::const_iterator it = lhs.begin(); it != lhs.end(); ++it)
    EXPECT_EQ(expected++, *it);
  seq_support::ThrowingLess::reset(100000);
}

TEST(SeqListCoverage, DefaultAppendRollbackWithCreatedNodes)
{
  typedef cxx14::list<seq_support::DefaultThrower> DefaultList;
  seq_support::DefaultThrower::reset(2);
  DefaultList values;
  values.push_back(seq_support::DefaultThrower());
  seq_support::DefaultThrower::reset(2);
  EXPECT_THROW(values.resize(static_cast<std::size_t>(4)), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
}

TEST(SeqListCoverage2, SortDefaultCompareThrowRollback)
{
  seq_support::ThrowingValue::reset(100000);
  cxx14::list<seq_support::ThrowingValue> values;
  for (int i = 0; i < 40; ++i)
    values.push_back(seq_support::ThrowingValue((i * 13) % 40));

  seq_support::ThrowingValue::reset(7);
  EXPECT_THROW(values.sort(), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(40), values.size());

  seq_support::ThrowingValue::reset(100000);
  values.sort();
  int expected = 0;
  for (cxx14::list<seq_support::ThrowingValue>::const_iterator it =
           values.begin();
       it != values.end(); ++it)
    EXPECT_EQ(expected++, it->value);
  seq_support::ThrowingValue::reset(100000);
}

TEST(SeqListCoverage2, MergeDefaultCompareThrowRollback)
{
  seq_support::ThrowingValue::reset(100000);
  cxx14::list<seq_support::ThrowingValue> lhs;
  for (int i = 0; i < 10; ++i)
    lhs.push_back(seq_support::ThrowingValue(i * 2));
  cxx14::list<seq_support::ThrowingValue> rhs;
  for (int i = 0; i < 10; ++i)
    rhs.push_back(seq_support::ThrowingValue(i * 2 + 1));

  seq_support::ThrowingValue::reset(3);
  EXPECT_THROW(lhs.merge(rhs), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(20), lhs.size() + rhs.size());

  seq_support::ThrowingValue::reset(100000);
  lhs.merge(rhs);
  EXPECT_EQ(static_cast<std::size_t>(20), lhs.size());
  EXPECT_TRUE(rhs.empty());
  seq_support::ThrowingValue::reset(100000);
}

TEST(SeqListCoverage2, UniquePredicateOnEmptyList)
{
  IntList empty;
  empty.unique(SameParity());
  EXPECT_TRUE(empty.empty());
}

TEST(SeqListCoverage, SortSingleElementArms)
{
  IntList single;
  single.push_back(5);
  single.sort();
  EXPECT_EQ(5, single.front());

  IntList single_comp;
  single_comp.push_back(5);
  single_comp.sort(DescLess());
  EXPECT_EQ(5, single_comp.front());

  IntList empty;
  empty.sort();
  EXPECT_TRUE(empty.empty());

  IntList empty_comp;
  empty_comp.sort(DescLess());
  EXPECT_TRUE(empty_comp.empty());
}
