// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/container/hunt_r1_c1_01_test.cpp
//
// HUNT-R1-C1-01（高）：`forward_list::merge(self)` 无限循环（进程挂死）。
//
// 缺陷：GCC 6.4 基线的 merge 实现没有自合并守卫。self-merge 时
// `_M_transfer_after(&head, head._M_next)` 把节点接到自身形成自环，循环不再
// 前进 → 100% CPU 挂死。std（C++14 [forwardlist.ops]，LWG 3088 后 libstdc++
// 15 显式守卫）对 self-merge 规定为 no-op。
//
// 修复：四个公开 merge 重载共用的唯一实现顶部加 `this == addressof(other)`
// 守卫（与 list::merge 一致），self-merge 返回后容器内容/节点次序不变。
//
// 回归判据：修复前 self-merge 会挂死（CTest TIMEOUT 即失败）；修复后必须
// 立即返回且内容完全不变。四个重载（普通/比较器/tag/tag+比较器）全部覆盖。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/语言标准分支。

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

// 把 list 的元素读入固定数组（容量足够），返回实际个数；越界视为失败哨兵。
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

// 构造 {1,3,5}（已按升序）。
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

}  // namespace

// REGRESSION: HUNT-R1-C1-01
TEST(ContainerRegression, HuntR1C101ForwardListSelfMergePlainIsNoOp)
{
  IntForwardList values = make_sorted();

  values.merge(values);  // 缺陷复现点：修复前在此挂死

  EXPECT_EQ(static_cast<std::size_t>(3), count_elements(values));
  expect_odd_sequence(values);
}

// REGRESSION: HUNT-R1-C1-01
TEST(ContainerRegression, HuntR1C101ForwardListSelfMergeWithComparatorIsNoOp)
{
  IntForwardList values = make_sorted();

  values.merge(values, Ascending());  // 缺陷复现点

  EXPECT_EQ(static_cast<std::size_t>(3), count_elements(values));
  expect_odd_sequence(values);
}

// REGRESSION: HUNT-R1-C1-01
TEST(ContainerRegression, HuntR1C101ForwardListSelfMergeTagIsNoOp)
{
  IntForwardList values = make_sorted();

  values.merge(cxx14::move(values));  // tag 重载（C++14 merge(forward_list&&) 等价）

  EXPECT_EQ(static_cast<std::size_t>(3), count_elements(values));
  expect_odd_sequence(values);
}

// REGRESSION: HUNT-R1-C1-01
TEST(ContainerRegression, HuntR1C101ForwardListSelfMergeTagWithComparatorIsNoOp)
{
  IntForwardList values = make_sorted();

  values.merge(cxx14::move(values), Ascending());  // tag + 比较器

  EXPECT_EQ(static_cast<std::size_t>(3), count_elements(values));
  expect_odd_sequence(values);
}

// REGRESSION: HUNT-R1-C1-01
TEST(ContainerRegression, HuntR1C101EmptyForwardListSelfMergeIsNoOp)
{
  IntForwardList values;

  values.merge(values);
  values.merge(values, Ascending());

  EXPECT_EQ(static_cast<std::size_t>(0), count_elements(values));
  EXPECT_TRUE(values.empty());
}

// 修复不得破坏非自合并：两有序表合并仍按升序且源表清空（既有契约行为）。
// REGRESSION: HUNT-R1-C1-01
TEST(ContainerRegression, HuntR1C101ForwardListMergeDistinctListsStillWorks)
{
  IntForwardList lhs = make_sorted();  // {1,3,5}
  IntForwardList rhs;
  rhs.push_front(4);
  rhs.push_front(2);  // {2,4}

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
