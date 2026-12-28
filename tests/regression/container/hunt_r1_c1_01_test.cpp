// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

namespace
{

typedef cxx14::forward_list<int> IntForwardList;

struct Ascending
{
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

template <typename List>
std::size_t count_elements(const List& values)
{
  std::size_t n = 0;
  for (typename List::const_iterator it = values.begin(); it != values.end();
       ++it)
    ++n;
  return n;
}

template <typename List>
std::size_t copy_elements(const List& values, int* out, std::size_t capacity)
{
  std::size_t n = 0;
  for (typename List::const_iterator it = values.begin(); it != values.end();
       ++it)
  {
    if (n >= capacity)
      return capacity + 1;
    out[n++] = *it;
  }
  return n;
}

IntForwardList make_sorted()
{
  IntForwardList values;
  values.push_front(5);
  values.push_front(3);
  values.push_front(1);
  return values;
}

void expect_odd_sequence(const IntForwardList& values)
{
  int out[8];
  std::size_t n = copy_elements(values, out, 8);
  ASSERT_EQ(static_cast<std::size_t>(3), n);
  EXPECT_EQ(1, out[0]);
  EXPECT_EQ(3, out[1]);
  EXPECT_EQ(5, out[2]);
}

}

TEST(ContainerRegression, HuntR1C101ForwardListSelfMergePlainIsNoOp)
{
  IntForwardList values = make_sorted();

  values.merge(values);

  EXPECT_EQ(static_cast<std::size_t>(3), count_elements(values));
  expect_odd_sequence(values);
}

TEST(ContainerRegression, HuntR1C101ForwardListSelfMergeWithComparatorIsNoOp)
{
  IntForwardList values = make_sorted();

  values.merge(values, Ascending());

  EXPECT_EQ(static_cast<std::size_t>(3), count_elements(values));
  expect_odd_sequence(values);
}

TEST(ContainerRegression, HuntR1C101ForwardListSelfMergeTagIsNoOp)
{
  IntForwardList values = make_sorted();

  values.merge(cxx14::move(values));

  EXPECT_EQ(static_cast<std::size_t>(3), count_elements(values));
  expect_odd_sequence(values);
}

TEST(ContainerRegression, HuntR1C101ForwardListSelfMergeTagWithComparatorIsNoOp)
{
  IntForwardList values = make_sorted();

  values.merge(cxx14::move(values), Ascending());

  EXPECT_EQ(static_cast<std::size_t>(3), count_elements(values));
  expect_odd_sequence(values);
}

TEST(ContainerRegression, HuntR1C101EmptyForwardListSelfMergeIsNoOp)
{
  IntForwardList values;

  values.merge(values);
  values.merge(values, Ascending());

  EXPECT_EQ(static_cast<std::size_t>(0), count_elements(values));
  EXPECT_TRUE(values.empty());
}

TEST(ContainerRegression, HuntR1C101ForwardListMergeDistinctListsStillWorks)
{
  IntForwardList lhs = make_sorted();
  IntForwardList rhs;
  rhs.push_front(4);
  rhs.push_front(2);

  lhs.merge(rhs);

  EXPECT_EQ(static_cast<std::size_t>(5), count_elements(lhs));
  EXPECT_TRUE(rhs.empty());

  int out[8];
  std::size_t n = copy_elements(lhs, out, 8);
  ASSERT_EQ(static_cast<std::size_t>(5), n);
  EXPECT_EQ(1, out[0]);
  EXPECT_EQ(2, out[1]);
  EXPECT_EQ(3, out[2]);
  EXPECT_EQ(4, out[3]);
  EXPECT_EQ(5, out[4]);
}
