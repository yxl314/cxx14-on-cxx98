// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：成员 swap / 自由 swap / ADL 定制 swap / 引用元素交换 /
// move-only 元素交换。
// 从 docs/test-contract/tuple.md 的 A/B 契约行出发（#19、#20、#25）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>、<cxx14/move/move.hpp>。
// 纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>

#include "unit/tuple/support_tuple_types.hpp"

namespace
{

typedef cxx14::tuple<int> t1;
typedef cxx14::tuple<int, int> t2;
typedef cxx14::tuple<int, int, int> t3;
typedef cxx14::tuple<int, int, int, int> t4;
typedef cxx14::tuple<int, int, int, int, int> t5;
typedef cxx14::tuple<int, int, int, int, int, int> t6;
typedef cxx14::tuple<int, int, int, int, int, int, int> t7;
typedef cxx14::tuple<int, int, int, int, int, int, int, int> t8;

} // namespace

// CONTRACT: tuple:19 —— 成员 swap：逐元素交换（0~8 元）；自交换安全
TEST(TupleSwap, MemberSwapArities)
{
  {
    cxx14::tuple<> a;
    cxx14::tuple<> b;
    a.swap(b);
    a.swap(a);
    EXPECT_TRUE(a == b);
  }
  {
    t1 a(1);
    t1 b(2);
    a.swap(b);
    EXPECT_EQ(2, cxx14::get<0>(a));
    EXPECT_EQ(1, cxx14::get<0>(b));
    a.swap(a);
    EXPECT_EQ(2, cxx14::get<0>(a));
  }
  {
    t2 a(1, 2);
    t2 b(3, 4);
    a.swap(b);
    EXPECT_EQ(3, cxx14::get<0>(a));
    EXPECT_EQ(2, cxx14::get<1>(b));
  }
  {
    t3 a(1, 2, 3);
    t3 b(4, 5, 6);
    a.swap(b);
    EXPECT_EQ(5, cxx14::get<1>(a));
    EXPECT_EQ(2, cxx14::get<1>(b));
  }
  {
    t4 a(1, 2, 3, 4);
    t4 b(5, 6, 7, 8);
    a.swap(b);
    EXPECT_EQ(8, cxx14::get<3>(a));
    EXPECT_EQ(4, cxx14::get<3>(b));
  }
  {
    t5 a(1, 2, 3, 4, 5);
    t5 b(6, 7, 8, 9, 10);
    a.swap(b);
    EXPECT_EQ(9, cxx14::get<3>(a));
    EXPECT_EQ(4, cxx14::get<3>(b));
  }
  {
    t6 a(1, 2, 3, 4, 5, 6);
    t6 b(7, 8, 9, 10, 11, 12);
    a.swap(b);
    EXPECT_EQ(11, cxx14::get<4>(a));
    EXPECT_EQ(5, cxx14::get<4>(b));
  }
  {
    t7 a(1, 2, 3, 4, 5, 6, 7);
    t7 b(8, 9, 10, 11, 12, 13, 14);
    a.swap(b);
    EXPECT_EQ(13, cxx14::get<5>(a));
    EXPECT_EQ(6, cxx14::get<5>(b));
  }
  {
    t8 a(1, 2, 3, 4, 5, 6, 7, 8);
    t8 b(9, 10, 11, 12, 13, 14, 15, 16);
    a.swap(b);
    EXPECT_EQ(16, cxx14::get<7>(a));
    EXPECT_EQ(8, cxx14::get<7>(b));
    a.swap(a);
    EXPECT_EQ(16, cxx14::get<7>(a));
    EXPECT_EQ(9, cxx14::get<0>(a));
  }
}

// CONTRACT: tuple:20 —— 自由 swap：委托成员 swap（0~8 元；ADL 可找到）
TEST(TupleSwap, FreeSwapArities)
{
  {
    cxx14::tuple<> a;
    cxx14::tuple<> b;
    tuple_test_support::free_swap(a, b);
    EXPECT_TRUE(a == b);
  }
  {
    t1 a(1);
    t1 b(2);
    tuple_test_support::free_swap(a, b);
    EXPECT_EQ(2, cxx14::get<0>(a));
    EXPECT_EQ(1, cxx14::get<0>(b));
  }
  {
    t2 a(1, 2);
    t2 b(3, 4);
    tuple_test_support::free_swap(a, b);
    EXPECT_EQ(3, cxx14::get<0>(a));
    EXPECT_EQ(2, cxx14::get<1>(b));
  }
  {
    t3 a(1, 2, 3);
    t3 b(4, 5, 6);
    tuple_test_support::free_swap(a, b);
    EXPECT_EQ(6, cxx14::get<2>(a));
    EXPECT_EQ(3, cxx14::get<2>(b));
  }
  {
    t4 a(1, 2, 3, 4);
    t4 b(5, 6, 7, 8);
    tuple_test_support::free_swap(a, b);
    EXPECT_EQ(5, cxx14::get<0>(a));
    EXPECT_EQ(1, cxx14::get<0>(b));
  }
  {
    t5 a(1, 2, 3, 4, 5);
    t5 b(6, 7, 8, 9, 10);
    tuple_test_support::free_swap(a, b);
    EXPECT_EQ(10, cxx14::get<4>(a));
    EXPECT_EQ(5, cxx14::get<4>(b));
  }
  {
    t6 a(1, 2, 3, 4, 5, 6);
    t6 b(7, 8, 9, 10, 11, 12);
    tuple_test_support::free_swap(a, b);
    EXPECT_EQ(7, cxx14::get<0>(a));
    EXPECT_EQ(1, cxx14::get<0>(b));
  }
  {
    t7 a(1, 2, 3, 4, 5, 6, 7);
    t7 b(8, 9, 10, 11, 12, 13, 14);
    tuple_test_support::free_swap(a, b);
    EXPECT_EQ(14, cxx14::get<6>(a));
    EXPECT_EQ(7, cxx14::get<6>(b));
  }
  {
    t8 a(1, 2, 3, 4, 5, 6, 7, 8);
    t8 b(9, 10, 11, 12, 13, 14, 15, 16);
    tuple_test_support::free_swap(a, b);
    EXPECT_EQ(16, cxx14::get<7>(a));
    EXPECT_EQ(8, cxx14::get<7>(b));
  }
}

// CONTRACT: tuple:19 —— ADL 定制 swap 必须被调用（BUG-TUPLE-003 回归）
TEST(TupleSwap, AdlCustomSwap)
{
  tuple_test_support::adl_swapped first(1);
  tuple_test_support::adl_swapped second(2);
  cxx14::tuple<tuple_test_support::adl_swapped> a(first);
  cxx14::tuple<tuple_test_support::adl_swapped> b(second);

  tuple_test_support::adl_swap_calls() = 0;
  a.swap(b);
  EXPECT_EQ(1, tuple_test_support::adl_swap_calls());
  EXPECT_EQ(2, cxx14::get<0>(a).value);
  EXPECT_EQ(1, cxx14::get<0>(b).value);

  // 2 元：只有定制 swap 元素走 ADL，内建元素仍正常交换
  cxx14::tuple<tuple_test_support::adl_swapped, int> c(
    tuple_test_support::adl_swapped(3), 4);
  cxx14::tuple<tuple_test_support::adl_swapped, int> d(
    tuple_test_support::adl_swapped(5), 6);
  tuple_test_support::adl_swap_calls() = 0;
  tuple_test_support::free_swap(c, d);
  EXPECT_EQ(1, tuple_test_support::adl_swap_calls());
  EXPECT_EQ(5, cxx14::get<0>(c).value);
  EXPECT_EQ(3, cxx14::get<0>(d).value);
  EXPECT_EQ(6, cxx14::get<1>(c));
  EXPECT_EQ(4, cxx14::get<1>(d));
}

// CONTRACT: tuple:19 —— 引用元素交换被引用对象的值
TEST(TupleSwap, ReferenceElementSwap)
{
  int x = 1;
  int y = 2;

  cxx14::tuple<int &> a(x);
  cxx14::tuple<int &> b(y);
  a.swap(b);
  EXPECT_EQ(2, x);
  EXPECT_EQ(1, y);

  cxx14::swap(a, b);
  EXPECT_EQ(1, x);
  EXPECT_EQ(2, y);

  // 2 元引用元素：逐元素交换被引用对象
  int p = 10;
  int q = 20;
  int r = 30;
  cxx14::tuple<int &, int &> first(p, q);
  cxx14::tuple<int &, int &> second(r, q);
  first.swap(second);
  EXPECT_EQ(30, p);
  EXPECT_EQ(20, q);
  EXPECT_EQ(10, r);
}

// CONTRACT: tuple:25 —— move-only 元素：仅 tag 移动入口也可 swap / 移动
TEST(TupleSwap, MoveOnlyElements)
{
  tuple_test_support::move_only first(1);
  tuple_test_support::move_only second(2);

  cxx14::tuple<tuple_test_support::move_only> a(cxx14::move(first));
  cxx14::tuple<tuple_test_support::move_only> b(cxx14::move(second));
  EXPECT_EQ(1, cxx14::get<0>(a).value);
  EXPECT_EQ(2, cxx14::get<0>(b).value);

  a.swap(b);
  EXPECT_EQ(2, cxx14::get<0>(a).value);
  EXPECT_EQ(1, cxx14::get<0>(b).value);

  cxx14::swap(a, b);
  EXPECT_EQ(1, cxx14::get<0>(a).value);
  EXPECT_EQ(2, cxx14::get<0>(b).value);

  // 2 元 move-only
  tuple_test_support::move_only third(3);
  tuple_test_support::move_only fourth(4);
  cxx14::tuple<tuple_test_support::move_only, tuple_test_support::move_only> c(
    cxx14::move(third), cxx14::move(fourth));
  cxx14::tuple<tuple_test_support::move_only, tuple_test_support::move_only> d;
  d = cxx14::move(c);
  EXPECT_EQ(3, cxx14::get<0>(d).value);
  EXPECT_EQ(4, cxx14::get<1>(d).value);
  EXPECT_EQ(-1, cxx14::get<0>(c).value);
  EXPECT_EQ(-1, cxx14::get<1>(c).value);
}
