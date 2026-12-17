// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：`array` 单元测试。
//
// 契约来源：docs/test-contract/container-sequences.md §1.1（行 1–14，A 类）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>

// CONTRACT: container-sequences:1
// CONTRACT: container-sequences:2
// CONTRACT: container-sequences:4
// CONTRACT: container-sequences:5
// 聚合初始化、元素连续存储、operator[]/front/back/data（const 与非 const）。
TEST(SeqArray, AggregateInitializationAndElementAccess)
{
  cxx14::array<int, 3> values = {{1, 2, 3}};

  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_FALSE(values.empty());
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(3, values.back());

  values[0] = 10;
  values[2] = 30;
  EXPECT_EQ(10, values[0]);
  EXPECT_EQ(2, values[1]);
  EXPECT_EQ(30, values[2]);

  const cxx14::array<int, 3>& const_values = values;
  EXPECT_EQ(10, const_values[0]);
  EXPECT_EQ(2, const_values[1]);
  EXPECT_EQ(30, const_values[2]);
  EXPECT_EQ(10, const_values.front());
  EXPECT_EQ(30, const_values.back());

  // 连续存储：data() 指向首元素，且 &a[i] == data() + i。
  int* raw = values.data();
  const int* const_raw = const_values.data();
  EXPECT_EQ(raw, &values[0]);
  EXPECT_EQ(const_raw, &const_values[0]);
  EXPECT_EQ(raw + 0, &values[0]);
  EXPECT_EQ(raw + 1, &values[1]);
  EXPECT_EQ(raw + 2, &values[2]);
  EXPECT_EQ(30, raw[2]);
  EXPECT_EQ(30, const_raw[2]);
}

// CONTRACT: container-sequences:8
// size()/max_size()/empty()：size 恒为 N；N==0 的零长数组必须被支持。
TEST(SeqArray, SizeMaxSizeAndEmptyIncludingZeroExtent)
{
  const cxx14::array<long, 4> four = {{1, 2, 3, 4}};
  EXPECT_EQ(static_cast<std::size_t>(4), four.size());
  EXPECT_EQ(four.size(), four.max_size());
  EXPECT_FALSE(four.empty());

  cxx14::array<int, 0> empty = {{}};
  EXPECT_EQ(static_cast<std::size_t>(0), empty.size());
  EXPECT_EQ(static_cast<std::size_t>(0), empty.max_size());
  EXPECT_TRUE(empty.empty());
  EXPECT_TRUE(empty.begin() == empty.end());
  EXPECT_EQ(static_cast<int*>(0), empty.data());
}

// CONTRACT: container-sequences:3
// at()：越界抛 out_of_range（const / 非 const 两版），合法下标返回正常引用。
TEST(SeqArray, AtChecksBoundsAndThrowsOutOfRange)
{
  cxx14::array<int, 3> values = {{7, 8, 9}};

  EXPECT_EQ(7, values.at(0));
  EXPECT_EQ(9, values.at(2));
  values.at(1) = 80;
  EXPECT_EQ(80, values[1]);

  const cxx14::array<int, 3>& const_values = values;
  EXPECT_EQ(80, const_values.at(1));

  EXPECT_THROW(values.at(3), std::out_of_range);
  EXPECT_THROW(const_values.at(3), std::out_of_range);
}

// CONTRACT: container-sequences:6
// CONTRACT: container-sequences:7
// begin/cbegin/end/cend 与 rbegin/crbegin/rend/crend（指针迭代器语义）。
TEST(SeqArray, IteratorsAndReverseIterators)
{
  cxx14::array<int, 4> values = {{1, 2, 3, 4}};

  EXPECT_EQ(values.data(), values.begin());
  EXPECT_EQ(values.data() + 4, values.end());
  EXPECT_EQ(4, values.end() - values.begin());
  EXPECT_EQ(1, *values.begin());
  EXPECT_EQ(4, *(values.end() - 1));

  const cxx14::array<int, 4>& const_values = values;
  EXPECT_EQ(const_values.data(), const_values.begin());
  EXPECT_EQ(const_values.data() + 4, const_values.end());
  EXPECT_EQ(const_values.cbegin(), const_values.begin());
  EXPECT_EQ(const_values.cend(), const_values.end());
  EXPECT_EQ(1, *const_values.cbegin());
  EXPECT_EQ(4, *(const_values.cend() - 1));

  EXPECT_EQ(4, *values.rbegin());
  EXPECT_EQ(1, *(values.rend() - 1));
  EXPECT_EQ(4, static_cast<int>(values.rend() - values.rbegin()));

  EXPECT_EQ(4, *const_values.rbegin());
  EXPECT_EQ(1, *(const_values.rend() - 1));
  EXPECT_EQ(const_values.rbegin(), const_values.crbegin());
  EXPECT_EQ(const_values.rend(), const_values.crend());

  int sum = 0;
  for (cxx14::array<int, 4>::const_iterator it = const_values.cbegin();
       it != const_values.cend(); ++it)
    sum += *it;
  EXPECT_EQ(10, sum);

  int reverse_sum = 0;
  for (cxx14::array<int, 4>::const_reverse_iterator it = const_values.crbegin();
       it != const_values.crend(); ++it)
    reverse_sum = reverse_sum * 10 + *it;
  EXPECT_EQ(4321, reverse_sum);
}

// CONTRACT: container-sequences:9
// CONTRACT: container-sequences:10
// fill() 覆盖全部元素；成员 swap() 交换全部元素。
TEST(SeqArray, FillAndMemberSwap)
{
  cxx14::array<int, 3> lhs = {{1, 2, 3}};
  cxx14::array<int, 3> rhs = {{4, 5, 6}};

  lhs.fill(7);
  EXPECT_EQ(7, lhs[0]);
  EXPECT_EQ(7, lhs[1]);
  EXPECT_EQ(7, lhs[2]);

  lhs.swap(rhs);
  EXPECT_EQ(4, lhs[0]);
  EXPECT_EQ(5, lhs[1]);
  EXPECT_EQ(6, lhs[2]);
  EXPECT_EQ(7, rhs[0]);
  EXPECT_EQ(7, rhs[1]);
  EXPECT_EQ(7, rhs[2]);

  rhs.fill(0);
  for (cxx14::array<int, 3>::size_type i = 0; i < rhs.size(); ++i)
    EXPECT_EQ(0, rhs[i]);
}

// CONTRACT: container-sequences:11
// CONTRACT: container-sequences:12
// tuple 协议：get<I>（左值/const 左值）与 tuple_size/tuple_element 偏特化。
TEST(SeqArray, TupleProtocol)
{
  cxx14::array<int, 3> values = {{11, 22, 33}};

  EXPECT_EQ(11, cxx14::get<0>(values));
  EXPECT_EQ(22, cxx14::get<1>(values));
  EXPECT_EQ(33, cxx14::get<2>(values));

  cxx14::get<0>(values) = 110;
  EXPECT_EQ(110, values[0]);

  const cxx14::array<int, 3>& const_values = values;
  EXPECT_EQ(110, cxx14::get<0>(const_values));
  EXPECT_EQ(22, cxx14::get<1>(const_values));
  EXPECT_EQ(33, cxx14::get<2>(const_values));

  const std::size_t tuple_len =
    cxx14::tuple_size<cxx14::array<int, 3> >::value;
  EXPECT_EQ(static_cast<std::size_t>(3), tuple_len);

  cxx14::tuple_element<0, cxx14::array<int, 3> >::type first = 5;
  cxx14::tuple_element<2, cxx14::array<int, 3> >::type last = 6;
  EXPECT_EQ(5, first);
  EXPECT_EQ(6, last);
}

// CONTRACT: container-sequences:13
// 六个自由比较运算符：逐元素字典序。
TEST(SeqArray, ComparisonOperators)
{
  const cxx14::array<int, 3> abc = {{1, 2, 3}};
  const cxx14::array<int, 3> abc_again = {{1, 2, 3}};
  const cxx14::array<int, 3> abd = {{1, 2, 4}};
  const cxx14::array<int, 3> abb = {{1, 2, 2}};

  EXPECT_TRUE(abc == abc_again);
  EXPECT_FALSE(abc != abc_again);
  EXPECT_FALSE(abc == abd);
  EXPECT_TRUE(abc != abd);

  EXPECT_TRUE(abc < abd);
  EXPECT_FALSE(abd < abc);
  EXPECT_TRUE(abc <= abc_again);
  EXPECT_TRUE(abc <= abd);
  EXPECT_FALSE(abd <= abc);

  EXPECT_TRUE(abd > abc);
  EXPECT_FALSE(abc > abd);
  EXPECT_TRUE(abd >= abc);
  EXPECT_TRUE(abc >= abc_again);
  EXPECT_FALSE(abc >= abd);

  EXPECT_TRUE(abb < abc);
  EXPECT_TRUE(abc > abb);
}

// CONTRACT: container-sequences:14
// 自由函数 swap(a, b) 等价于成员 swap。
TEST(SeqArray, NonMemberSwap)
{
  cxx14::array<int, 3> lhs = {{1, 2, 3}};
  cxx14::array<int, 3> rhs = {{4, 5, 6}};

  cxx14::swap(lhs, rhs);

  EXPECT_EQ(4, lhs[0]);
  EXPECT_EQ(5, lhs[1]);
  EXPECT_EQ(6, lhs[2]);
  EXPECT_EQ(1, rhs[0]);
  EXPECT_EQ(2, rhs[1]);
  EXPECT_EQ(3, rhs[2]);
}
