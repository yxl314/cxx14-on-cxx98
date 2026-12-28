// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/seq_support_alloc.hpp"

namespace
{

typedef cxx14::list<int> IntList;
typedef cxx14::forward_list<int> IntForwardList;

struct Descending
{
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

template <typename List>
std::size_t forward_length(const List& values)
{
  std::size_t length = 0;
  for (typename List::const_iterator it = values.begin(); it != values.end();
       ++it)
    ++length;
  return length;
}

}

TEST(SeqListForwardPaths, ListTagMoveFromEmpty)
{
  IntList empty;
  IntList moved(cxx14::move(empty));
  EXPECT_TRUE(moved.empty());
  EXPECT_TRUE(empty.empty());

  IntList source;
  source.push_back(7);
  source.push_back(8);
  IntList stolen(cxx14::move(source));
  EXPECT_EQ(static_cast<std::size_t>(2), stolen.size());
  EXPECT_EQ(7, stolen.front());
  EXPECT_TRUE(source.empty());
}

TEST(SeqListForwardPaths, ListSpliceRangeArms)
{
  IntList values;
  for (int i = 0; i < 5; ++i)
    values.push_back(i);

  IntList source;
  source.push_back(9);
  source.push_back(8);

  IntList::iterator position = values.begin();
  ++position;
  IntList::const_iterator same = source.begin();
  values.splice(position, source, same, same);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(static_cast<std::size_t>(2), source.size());

  IntList::const_iterator first = values.begin();
  IntList::const_iterator last = first;
  ++last;
  values.splice(values.end(), values, first, last);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(0, values.back());

  IntList::const_iterator source_first = source.begin();
  IntList::const_iterator source_last = source.end();
  values.splice(values.begin(), source, source_first, source_last);
  EXPECT_EQ(static_cast<std::size_t>(7), values.size());
  EXPECT_TRUE(source.empty());
}

TEST(SeqListForwardPaths, ListEqualityArms)
{
  IntList one;
  one.push_back(1);
  IntList one_two;
  one_two.push_back(1);
  one_two.push_back(2);
  IntList one_three;
  one_three.push_back(1);
  one_three.push_back(3);

  EXPECT_TRUE(one == IntList(one));
  EXPECT_FALSE(one == one_two);
  EXPECT_FALSE(one_two == one);
  EXPECT_FALSE(one_two == one_three);
}

TEST(SeqListForwardPaths, ListSwapEmptyArms)
{
  IntList empty;
  IntList nonempty;
  nonempty.push_back(1);
  nonempty.push_back(2);

  empty.swap(nonempty);
  EXPECT_EQ(static_cast<std::size_t>(2), empty.size());
  EXPECT_TRUE(nonempty.empty());
  EXPECT_EQ(1, empty.front());

  IntList empty_a;
  IntList empty_b;
  empty_a.swap(empty_b);
  EXPECT_TRUE(empty_a.empty());
  EXPECT_TRUE(empty_b.empty());

  IntList one;
  one.push_back(3);
  IntList two;
  two.push_back(4);
  one.swap(two);
  EXPECT_EQ(3, two.front());
  EXPECT_EQ(4, one.front());
}

TEST(SeqListForwardPaths, ForwardListTagMoveAssignEqualAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::forward_list<int, Alloc> IdForwardList;
  seq_support::AllocStats::reset();
  {
    IdForwardList source(Alloc(1));
    source.push_front(1);
    source.push_front(2);
    IdForwardList target(Alloc(1));
    target.push_front(9);

    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
    EXPECT_EQ(2, target.front());
    EXPECT_TRUE(source.empty());

    IdForwardList empty_source(Alloc(1));
    target = cxx14::move(empty_source);
    EXPECT_TRUE(target.empty());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdForwardList source(Alloc(1));
    source.push_front(1);
    source.push_front(2);
    IdForwardList target(Alloc(2));
    target.push_front(9);

    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
    EXPECT_EQ(2, target.front());
    EXPECT_EQ(2, target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), forward_length(source));
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqListForwardPaths, ForwardListAssignShrink)
{
  IntForwardList values;
  for (int i = 5; i >= 1; --i)
    values.push_front(i);
  EXPECT_EQ(static_cast<std::size_t>(5), forward_length(values));

  values.assign(static_cast<std::size_t>(2), 9);
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));
  EXPECT_EQ(9, values.front());

  values.assign(static_cast<std::size_t>(2), 7);
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));
  EXPECT_EQ(7, values.front());

  values.assign(static_cast<std::size_t>(4), 7);
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(values));
  EXPECT_EQ(7, values.front());
}

TEST(SeqListForwardPaths, ForwardListSpliceAfterGuards)
{
  IntForwardList values;
  values.push_front(3);
  values.push_front(2);
  values.push_front(1);

  IntForwardList::iterator last = values.begin();
  ++last;
  ++last;
  values.splice_after(values.before_begin(), values, last);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));

  IntForwardList::iterator first = values.begin();
  IntForwardList::iterator second = first;
  ++second;
  values.splice_after(second, values, first);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));

  IntForwardList target;
  target.push_front(9);
  values.splice_after(target.before_begin(), values, values.before_begin());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
  EXPECT_EQ(1, target.front());
  EXPECT_EQ(9, *(++target.begin()));
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));
}

TEST(SeqListForwardPaths, ForwardListEqualityArms)
{
  IntForwardList empty;
  IntForwardList one;
  one.push_front(1);
  IntForwardList one_two;
  one_two.push_front(2);
  one_two.push_front(1);
  IntForwardList one_three;
  one_three.push_front(3);
  one_three.push_front(1);
  IntForwardList two_one;
  two_one.push_front(1);
  two_one.push_front(2);

  EXPECT_TRUE(empty == IntForwardList(empty));
  EXPECT_TRUE(one == IntForwardList(one));
  EXPECT_FALSE(one == one_two);
  EXPECT_FALSE(one_two == one);
  EXPECT_FALSE(one_two == one_three);
  EXPECT_FALSE(one_two == two_one);
}
