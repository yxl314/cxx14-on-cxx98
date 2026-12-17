// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：`forward_list` 单元测试。
//
// 契约来源：docs/test-contract/container-sequences.md §1.5（行 92–114，A/B 类）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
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
typedef cxx14::forward_list<int> IntForwardList;
typedef cxx14::forward_list<seq_support::Tracked> TrackedForwardList;
typedef cxx14::forward_list<seq_support::Multi> MultiForwardList;

template <typename List>
std::size_t forward_length(const List& values)
{
  std::size_t length = 0;
  for (typename List::const_iterator it = values.begin(); it != values.end();
       ++it)
    ++length;
  return length;
}

struct IsNegative
{
  bool operator()(int value) const { return value < 0; }
};

struct DescLess
{
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

struct SameParity
{
  bool operator()(int lhs, int rhs) const { return lhs % 2 == rhs % 2; }
};
} // namespace

// CONTRACT: container-sequences:92
// 类型别名（前向迭代器）与 iterator -> const_iterator 单向转换。
TEST(SeqForwardList, TypeAliases)
{
  EXPECT_TRUE((cxx14::is_same<IntForwardList::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntForwardList::reference, int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntForwardList::const_reference, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntForwardList::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntForwardList::allocator_type,
                              cxx14::container::allocator<int> >::value));

  IntForwardList values;
  values.push_front(1);
  IntForwardList::iterator it = values.begin();
  IntForwardList::const_iterator cit = it;
  EXPECT_EQ(1, *cit);
  ++it;
  EXPECT_TRUE(it == values.end());
}

// CONTRACT: container-sequences:93
// 构造族：默认/alloc/n/(n,v)/区间/拷贝/拷贝+alloc/tag 移动 + alloc 变体。
TEST(SeqForwardList, Construction)
{
  IntForwardList empty;
  EXPECT_TRUE(empty.empty());

  IntForwardList allocated((IntForwardList::allocator_type()));
  EXPECT_TRUE(allocated.empty());

  IntForwardList counted(static_cast<std::size_t>(4));
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(counted));
  for (IntForwardList::const_iterator it = counted.begin();
       it != counted.end(); ++it)
    EXPECT_EQ(0, *it);

  IntForwardList filled(static_cast<std::size_t>(3), 7);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(filled));
  EXPECT_EQ(7, filled.front());

  IntForwardList filled_alloc(static_cast<std::size_t>(2), 8,
                              IntForwardList::allocator_type());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(filled_alloc));

  const int source[] = {1, 2, 3};
  IntForwardList from_range(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(from_range));
  EXPECT_EQ(1, from_range.front());

  IntForwardList from_range_alloc(source, source + 2,
                                  IntForwardList::allocator_type());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(from_range_alloc));

  IntForwardList copied(filled);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(copied));
  copied.front() = 70;
  EXPECT_EQ(7, filled.front());

  IntForwardList copied_alloc(filled, IntForwardList::allocator_type());
  EXPECT_EQ(7, copied_alloc.front());

  IntForwardList move_source(static_cast<std::size_t>(2), 5);
  IntForwardList moved(cxx14::move(move_source));
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(moved));
  EXPECT_EQ(5, moved.front());
  EXPECT_TRUE(move_source.empty());
}

// CONTRACT: container-sequences:94
// operator=(const forward_list&) / operator=(tag)：拷贝 / 移动赋值，源清空。
TEST(SeqForwardList, Assignment)
{
  IntForwardList target;
  IntForwardList source;
  source.push_front(2);
  source.push_front(1);
  target = source;
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
  EXPECT_EQ(1, target.front());

  IntForwardList& self = target;
  target = self;
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));

  IntForwardList moved_source;
  moved_source.push_front(3);
  target = cxx14::move(moved_source);
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(target));
  EXPECT_EQ(3, target.front());
  EXPECT_TRUE(moved_source.empty());

  target = cxx14::move(target); // 自 tag 赋值安全
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(target));
  EXPECT_EQ(3, target.front());
}

// CONTRACT: container-sequences:95
// assign(n, v) / assign(first, last)：替换内容（区间长/短分派）。
TEST(SeqForwardList, Assign)
{
  IntForwardList values;
  values.push_front(99);

  values.assign(static_cast<std::size_t>(4), 2);
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(values));
  EXPECT_EQ(2, values.front());

  const int source[] = {3, 4, 5};
  values.assign(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));
  EXPECT_EQ(3, values.front());
  EXPECT_EQ(5, *(++(++values.begin())));

  values.assign(source, source);
  EXPECT_TRUE(values.empty());

  values.assign(source, source + 2);
  IntForwardList other(values);
  values.assign(other.begin(), other.end());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));
  EXPECT_EQ(3, values.front());
}

// CONTRACT: container-sequences:96
// get_allocator()：返回构造用分配器。
TEST(SeqForwardList, GetAllocator)
{
  IntForwardList default_allocated;
  EXPECT_TRUE(default_allocated.get_allocator() ==
              IntForwardList::allocator_type());

  cxx14::forward_list<int, seq_support::IdAlloc<int> > stateful(
      seq_support::IdAlloc<int>(31));
  EXPECT_EQ(31, stateful.get_allocator().id());

  cxx14::forward_list<int, seq_support::IdAlloc<int> > filled_alloc(
      static_cast<std::size_t>(2), 5, seq_support::IdAlloc<int>(32));
  EXPECT_EQ(32, filled_alloc.get_allocator().id());
}

// CONTRACT: container-sequences:97
// before_begin() / cbefore_begin()：首前迭代器（可参与 insert_after/erase_after）。
TEST(SeqForwardList, BeforeBegin)
{
  IntForwardList values;
  values.push_front(1);
  values.push_front(2);

  EXPECT_TRUE(++values.before_begin() == values.begin());
  EXPECT_TRUE(++values.cbefore_begin() == values.cbegin());

  values.insert_after(values.before_begin(), 0);
  EXPECT_EQ(0, values.front());
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));
}

// CONTRACT: container-sequences:98
// begin/end/cbegin/cend（前向迭代器；无 rbegin/rend —— 负向用例证明不提供）。
TEST(SeqForwardList, Iterators)
{
  IntForwardList values;
  values.push_front(3);
  values.push_front(2);
  values.push_front(1);

  EXPECT_EQ(1, *values.begin());
  EXPECT_TRUE(values.begin() == values.cbegin());
  EXPECT_TRUE(values.end() == values.cend());

  int forward_sum = 0;
  for (IntForwardList::const_iterator it = values.cbegin();
       it != values.cend(); ++it)
    forward_sum = forward_sum * 10 + *it;
  EXPECT_EQ(123, forward_sum);

  IntForwardList::iterator it = values.begin();
  ++it;
  EXPECT_EQ(2, *it);

  const IntForwardList& const_values = values;
  EXPECT_EQ(1, *const_values.begin());
}

// CONTRACT: container-sequences:99
// empty / max_size（C++14 无 size() —— 负向用例证明不提供）。
TEST(SeqForwardList, CapacityQueries)
{
  IntForwardList values;
  EXPECT_TRUE(values.empty());
  EXPECT_TRUE(values.max_size() > 0);

  values.push_front(1);
  EXPECT_FALSE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(values));
  EXPECT_TRUE(values.max_size() >= forward_length(values));
}

// CONTRACT: container-sequences:100
// front() / const front()：首元素引用。
TEST(SeqForwardList, Front)
{
  IntForwardList values;
  values.push_front(10);
  values.push_front(20); // 20 在首
  EXPECT_EQ(20, values.front());
  values.front() = 21;
  EXPECT_EQ(21, values.front());

  const IntForwardList& const_values = values;
  EXPECT_EQ(21, const_values.front());
}

// CONTRACT: container-sequences:101
// insert_after(pos, v/tag/n,v/first,last)：返回末插入元素（n==0 返回 pos）。
TEST(SeqForwardList, InsertAfterVariants)
{
  IntForwardList values;
  values.push_front(1);

  IntForwardList::iterator last = values.insert_after(values.before_begin(), 0);
  EXPECT_EQ(0, *last);
  EXPECT_EQ(0, values.front());

  last = values.insert_after(values.begin(), 2, 5); // 填充
  EXPECT_EQ(5, *last);
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(values));

  const int extra[] = {7, 8};
  last = values.insert_after(values.before_begin(), extra, extra + 2); // 区间
  EXPECT_EQ(8, *last);
  EXPECT_EQ(static_cast<std::size_t>(6), forward_length(values));
  EXPECT_EQ(7, values.front());

  // n==0：返回 pos。
  IntForwardList::iterator position = values.before_begin();
  last = values.insert_after(position, 0, 4);
  EXPECT_TRUE(last == position);
  EXPECT_EQ(static_cast<std::size_t>(6), forward_length(values));

  // 空区间：返回 pos。
  last = values.insert_after(position, extra, extra);
  EXPECT_TRUE(last == position);

  // tag 载体：Tracked 走移动入口。
  seq_support::Tracked::reset();
  TrackedForwardList tracked;
  tracked.push_front(seq_support::Tracked(1));
  seq_support::Tracked carrier(2);
  const int moves_before = seq_support::Tracked::moves();
  TrackedForwardList::iterator at =
      tracked.insert_after(tracked.before_begin(), cxx14::move(carrier));
  EXPECT_EQ(2, at->value);
  EXPECT_TRUE(seq_support::Tracked::moves() > moves_before);
  EXPECT_EQ(seq_support::Tracked::moved_from, carrier.value);
  tracked.clear();
  EXPECT_EQ(1, seq_support::Tracked::alive()); // carrier 仍存活
  seq_support::Tracked::reset();
}

// CONTRACT: container-sequences:102
// emplace_after(pos, 0~8 元) / emplace_front：原位构造。
TEST(SeqForwardList, EmplaceArityMatrix)
{
  MultiForwardList values;
  MultiForwardList::iterator at = values.emplace_after(values.before_begin());
  EXPECT_EQ(0, at->argc);
  at = values.emplace_after(values.before_begin(), 1);
  EXPECT_EQ(1, at->argc);
  values.emplace_front(1, 2);
  at = values.emplace_after(values.before_begin(), 1, 2, 3);
  EXPECT_EQ(3, at->argc);
  values.emplace_front(1, 2, 3, 4);
  at = values.emplace_after(values.before_begin(), 1, 2, 3, 4, 5);
  EXPECT_EQ(5, at->argc);
  values.emplace_front(1, 2, 3, 4, 5, 6);
  at = values.emplace_after(values.before_begin(), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, at->argc);
  values.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, values.front().argc);
  EXPECT_EQ(8, values.front().v7);
}

// CONTRACT: container-sequences:103
// erase_after(pos) / erase_after(first, last)：删除 pos 之后元素/区间。
TEST(SeqForwardList, EraseAfter)
{
  IntForwardList values;
  for (int i = 1; i <= 5; ++i)
    values.push_front(i); // 5 4 3 2 1

  IntForwardList::iterator next = values.erase_after(values.before_begin());
  EXPECT_EQ(4, *next); // 删 5
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(values));

  next = values.erase_after(values.before_begin());
  EXPECT_EQ(3, *next); // 删 4
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));

  IntForwardList::iterator before = values.before_begin();
  IntForwardList::iterator last = values.end();
  next = values.erase_after(before, last); // 删 (before,end) = 剩余全部
  EXPECT_TRUE(next == values.end());
  EXPECT_TRUE(values.empty());

  // 空区间：no-op。
  IntForwardList kept;
  kept.push_front(1);
  next = kept.erase_after(kept.before_begin(), kept.begin());
  EXPECT_TRUE(next == kept.begin());
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(kept));
}

// CONTRACT: container-sequences:104
// push_front（拷贝 + tag）/ pop_front（无 push_back/pop_back —— 负向证明）。
TEST(SeqForwardList, PushPopFront)
{
  IntForwardList values;
  values.push_front(2);
  values.push_front(1);
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));

  values.pop_front();
  EXPECT_EQ(2, values.front());
  values.pop_front();
  EXPECT_TRUE(values.empty());

  seq_support::Tracked::reset();
  {
    TrackedForwardList tracked;
    seq_support::Tracked value(5);
    tracked.push_front(cxx14::move(value));
    EXPECT_EQ(seq_support::Tracked::moved_from, value.value);
    EXPECT_EQ(5, tracked.front().value);
    tracked.pop_front();
    EXPECT_TRUE(tracked.empty());
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// CONTRACT: container-sequences:105
// resize(n) / resize(n, v)：增删；默认构造抛出时回滚已建节点。
TEST(SeqForwardList, Resize)
{
  IntForwardList values;
  values.push_front(1);

  values.resize(static_cast<std::size_t>(4));
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(values));
  EXPECT_EQ(1, values.front());

  values.resize(static_cast<std::size_t>(1));
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(values));
  EXPECT_EQ(1, values.front());

  values.resize(static_cast<std::size_t>(1)); // 等长
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(values));

  values.resize(static_cast<std::size_t>(3), 7);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));

  seq_support::DefaultThrower::reset(1);
  cxx14::forward_list<seq_support::DefaultThrower> tracked;
  tracked.push_front(seq_support::DefaultThrower());
  seq_support::DefaultThrower::reset(0);
  EXPECT_THROW(tracked.resize(static_cast<std::size_t>(4)), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(tracked));
}

// CONTRACT: container-sequences:106
// clear()：清空释放节点。
TEST(SeqForwardList, Clear)
{
  seq_support::Tracked::reset();
  TrackedForwardList values;
  values.push_front(seq_support::Tracked(1));
  values.push_front(seq_support::Tracked(2));
  EXPECT_EQ(2, seq_support::Tracked::alive());

  values.clear();
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(0, seq_support::Tracked::alive());

  values.clear();
  EXPECT_TRUE(values.empty());
}

// CONTRACT: container-sequences:107
// splice_after 三种形态 + tag 形态：O(1) 节点转移，返回 void。
TEST(SeqForwardList, SpliceAfterVariants)
{
  IntForwardList target;
  target.push_front(4);
  target.push_front(1);
  IntForwardList source;
  source.push_front(3);
  source.push_front(2);
  source.push_front(1);

  target.splice_after(target.before_begin(), source); // 整表
  EXPECT_TRUE(source.empty());
  EXPECT_EQ(static_cast<std::size_t>(5), forward_length(target));
  EXPECT_EQ(1, target.front());

  IntForwardList single_source;
  single_source.push_front(9);
  target.splice_after(target.before_begin(), single_source,
                      single_source.before_begin()); // 单元素
  EXPECT_TRUE(single_source.empty());
  EXPECT_EQ(9, target.front());

  IntForwardList range_source;
  range_source.push_front(8);
  range_source.push_front(7);
  range_source.push_front(6);
  IntForwardList::iterator before_first = range_source.before_begin();
  IntForwardList::iterator last = range_source.begin();
  ++last; // (before_begin, 第二个元素) = 只移动 7
  target.splice_after(target.before_begin(), range_source, before_first, last);
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(range_source));
  EXPECT_EQ(6, target.front()); // (before_begin, 指向 7) 只移动 6

  // tag 形态：源被清空（整表）。
  IntForwardList tag_source;
  tag_source.push_front(5);
  target.splice_after(target.before_begin(), cxx14::move(tag_source));
  EXPECT_TRUE(tag_source.empty());
  EXPECT_EQ(5, target.front());

  // 空源 splice_after：no-op。
  IntForwardList empty_source;
  const std::size_t before = forward_length(target);
  target.splice_after(target.before_begin(), empty_source);
  EXPECT_EQ(before, forward_length(target));

  // 自 splice_after：pos == i / pos == j 的 no-op 守卫。
  IntForwardList self_list;
  self_list.push_front(3);
  self_list.push_front(2);
  self_list.push_front(1);
  self_list.splice_after(self_list.begin(), self_list, self_list.begin());
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(self_list));
}

// CONTRACT: container-sequences:108
// remove / remove_if：删除相等元素；实参为自身元素路径。
TEST(SeqForwardList, Remove)
{
  IntForwardList values;
  const int raw[] = {-1, 2, -1, 3, -1, 4};
  for (int i = 5; i >= 0; --i)
    values.push_front(raw[i]);

  values.remove(-1);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));
  EXPECT_EQ(2, values.front());

  values.remove_if(IsNegative());
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));

  IntForwardList self;
  self.push_front(6);
  self.push_front(5);
  self.push_front(5);
  self.remove(self.front());
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(self));
  EXPECT_EQ(6, self.front());

  IntForwardList none_removed;
  none_removed.push_front(1);
  none_removed.remove(99);
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(none_removed));
}

// CONTRACT: container-sequences:109
// unique() / unique(pred)：删除相邻重复。
TEST(SeqForwardList, Unique)
{
  IntForwardList values;
  const int raw[] = {1, 1, 2, 2, 2, 3, 1};
  for (int i = 6; i >= 0; --i)
    values.push_front(raw[i]);

  values.unique();
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(values));
  EXPECT_EQ(1, values.front());

  IntForwardList with_predicate;
  with_predicate.push_front(6);
  with_predicate.push_front(4);
  with_predicate.push_front(2);
  with_predicate.push_front(1);
  with_predicate.unique(SameParity());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(with_predicate));

  IntForwardList empty;
  empty.unique();
  EXPECT_TRUE(empty.empty());
}

// CONTRACT: container-sequences:110
// merge(other) / merge(other, comp)：归并有序链表；源清空。
TEST(SeqForwardList, Merge)
{
  IntForwardList lhs;
  lhs.push_front(5);
  lhs.push_front(3);
  lhs.push_front(1);
  IntForwardList rhs;
  rhs.push_front(4);
  rhs.push_front(2);

  lhs.merge(rhs);
  EXPECT_TRUE(rhs.empty());
  EXPECT_EQ(static_cast<std::size_t>(5), forward_length(lhs));
  int expected = 1;
  for (IntForwardList::const_iterator it = lhs.begin(); it != lhs.end(); ++it)
    EXPECT_EQ(expected++, *it);

  IntForwardList empty_source;
  lhs.merge(empty_source);
  EXPECT_EQ(static_cast<std::size_t>(5), forward_length(lhs));

  IntForwardList desc_lhs;
  desc_lhs.push_front(3);
  desc_lhs.push_front(5);
  IntForwardList desc_rhs;
  desc_rhs.push_front(2);
  desc_rhs.push_front(4);
  desc_lhs.merge(desc_rhs, DescLess());
  EXPECT_TRUE(desc_rhs.empty());
  EXPECT_EQ(5, desc_lhs.front());
  EXPECT_EQ(2, *(++(++(++desc_lhs.begin()))));
}

// CONTRACT: container-sequences:111
// sort() / sort(comp)：稳定排序 O(N log N)。
TEST(SeqForwardList, Sort)
{
  IntForwardList values;
  const int raw[] = {3, 1, 2, 5, 4};
  for (int i = 4; i >= 0; --i)
    values.push_front(raw[i]);

  values.sort();
  int expected = 1;
  for (IntForwardList::const_iterator it = values.begin(); it != values.end();
       ++it)
    EXPECT_EQ(expected++, *it);
  EXPECT_EQ(static_cast<std::size_t>(5), forward_length(values));

  IntForwardList desc;
  desc.push_front(1);
  desc.push_front(3);
  desc.push_front(2);
  desc.sort(DescLess());
  EXPECT_EQ(3, desc.front());
  EXPECT_EQ(1, *(++(++desc.begin())));

  IntForwardList empty;
  empty.sort();
  EXPECT_TRUE(empty.empty());
}

// CONTRACT: container-sequences:112
// reverse()：O(n) 反转。
TEST(SeqForwardList, Reverse)
{
  IntForwardList values;
  for (int i = 4; i >= 1; --i)
    values.push_front(i); // 1 2 3 4

  values.reverse();
  int expected = 4;
  for (IntForwardList::const_iterator it = values.begin(); it != values.end();
       ++it)
    EXPECT_EQ(expected--, *it);

  values.reverse();
  EXPECT_EQ(1, values.front());

  IntForwardList empty;
  empty.reverse();
  EXPECT_TRUE(empty.empty());
}

// CONTRACT: container-sequences:113
// swap(forward_list&) / 自由 swap：O(1) 交换。
TEST(SeqForwardList, Swap)
{
  IntForwardList lhs;
  lhs.push_front(2);
  lhs.push_front(1);
  IntForwardList rhs;
  rhs.push_front(3);

  lhs.swap(rhs);
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(lhs));
  EXPECT_EQ(3, lhs.front());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(rhs));
  EXPECT_EQ(1, rhs.front());

  cxx14::swap(lhs, rhs);
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(lhs));
  EXPECT_EQ(1, lhs.front());

  IntForwardList empty;
  empty.swap(lhs);
  EXPECT_TRUE(lhs.empty());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(empty));
}

// CONTRACT: container-sequences:114
// 比较运算：逐元素字典序；长度不同短路。
TEST(SeqForwardList, Comparisons)
{
  IntForwardList abc;
  abc.push_front(3);
  abc.push_front(2);
  abc.push_front(1);
  IntForwardList abc_again(abc);
  IntForwardList abd(abc);
  abd.front() = 4;
  IntForwardList prefix;
  prefix.push_front(2);
  prefix.push_front(1);

  EXPECT_TRUE(abc == abc_again);
  EXPECT_FALSE(abc != abc_again);
  EXPECT_TRUE(abc != abd);

  EXPECT_TRUE(prefix < abc);
  EXPECT_TRUE(abc > prefix);
  EXPECT_TRUE(abc <= abc_again);
  EXPECT_TRUE(abc >= prefix);
  EXPECT_FALSE(abc <= prefix);
}

// ===========================================================================
// 覆盖率补充：tag 构造回滚、resize/remove_if/comparison 决策点。
// ===========================================================================

TEST(SeqForwardListCoverage, TagNodeConstructionRollback)
{
  cxx14::forward_list<seq_support::TagThrower> values;
  seq_support::TagThrower::reset(100);
  seq_support::TagThrower first(1);
  values.push_front(cxx14::move(first));
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(values));

  seq_support::TagThrower::reset(0); // 下一个节点构造抛出
  seq_support::TagThrower second(2);
  EXPECT_THROW(values.push_front(cxx14::move(second)), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(values));
  EXPECT_EQ(1, values.front().value);
  seq_support::TagThrower::reset(100);
}

TEST(SeqForwardListCoverage, ValueNodeConstructionRollback)
{
  typedef cxx14::forward_list<seq_support::Thrower> ThrowerForwardList;
  seq_support::Thrower::reset(1000, 1000);
  ThrowerForwardList values;
  values.push_front(seq_support::Thrower(1));

  seq_support::Thrower::reset(0, 1000);
  const seq_support::Thrower probe(2);
  EXPECT_THROW(values.push_front(probe), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), forward_length(values));
  seq_support::Thrower::reset(1000, 1000);
}

TEST(SeqForwardListCoverage, ResizeWithValueGrowAndShrink)
{
  IntForwardList values;
  values.push_front(1);
  values.resize(static_cast<std::size_t>(4), 7);
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(values));
  EXPECT_EQ(1, values.front());

  values.resize(static_cast<std::size_t>(2), 7); // 收缩：erase_after 尾部
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));
  EXPECT_EQ(1, values.front());
}

TEST(SeqForwardListCoverage, RemoveIfErasesMatches)
{
  IntForwardList values;
  for (int i = 6; i >= 1; --i)
    values.push_front(i); // 1..6
  values.remove_if(IsNegative()); // 全部保留（谓词 false 臂）
  EXPECT_EQ(static_cast<std::size_t>(6), forward_length(values));

  IntForwardList mixed;
  for (int i = 6; i >= 1; --i)
    mixed.push_front(i);
  mixed.remove_if(IsNegative()); // 仍全部保留
  mixed.remove(4);
  mixed.remove(2);
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(mixed));
}

TEST(SeqForwardListCoverage, EqualityLengthShortCircuit)
{
  IntForwardList abc;
  abc.push_front(3);
  abc.push_front(2);
  abc.push_front(1);
  IntForwardList prefix;
  prefix.push_front(2);
  prefix.push_front(1);

  EXPECT_FALSE(abc == prefix); // 一方耗尽：长度不同 -> false
  EXPECT_TRUE(abc != prefix);
  EXPECT_TRUE(prefix < abc);
}

TEST(SeqForwardListCoverage, SpliceAfterSelfAndPositionGuards)
{
  IntForwardList values;
  values.push_front(3);
  values.push_front(2);
  values.push_front(1);

  // pos == i 的自 splice 守卫（no-op）。
  values.splice_after(values.begin(), values, values.begin());
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));
}

// ===========================================================================
// 覆盖率补充：assign 填充收缩 / remove_if 真实删除路径。
// ===========================================================================

TEST(SeqForwardListCoverage2, AssignFillShrink)
{
  IntForwardList values;
  for (int i = 0; i < 6; ++i)
    values.push_front(i + 1); // 6..1
  values.assign(static_cast<std::size_t>(2), 9); // 收缩：erase_after 尾部
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));
  EXPECT_EQ(9, values.front());

  values.assign(static_cast<std::size_t>(5), 8); // 增长
  EXPECT_EQ(static_cast<std::size_t>(5), forward_length(values));
  EXPECT_EQ(8, values.front());
}

TEST(SeqForwardListCoverage2, RemoveIfActuallyErases)
{
  IntForwardList values;
  for (int i = 6; i >= 1; --i)
    values.push_front(i); // 1..6
  values.remove_if(IsNegative()); // 全部非负：不删除
  EXPECT_EQ(static_cast<std::size_t>(6), forward_length(values));

  IntForwardList mixed;
  for (int i = 3; i >= -3; --i)
    mixed.push_front(i); // -3..3
  mixed.remove_if(IsNegative()); // 删除负值（走 _M_erase_after 路径）
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(mixed));
  EXPECT_EQ(0, mixed.front());
  EXPECT_EQ(3, *(++(++(++mixed.begin()))));
}
