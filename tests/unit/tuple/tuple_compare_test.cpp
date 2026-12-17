// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：比较六件套（字典序 / 短路 / 异构同元数 / 嵌套 / 异常透传）。
// 从 docs/test-contract/tuple.md 的 A/B 契约行出发（#21、#42）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>、<cxx14/type_traits/type_traits.hpp>。
// 纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>

#include <string>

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

// CONTRACT: tuple:21 —— 比较六件套：逐元素字典序（0~8 元全部实例化）
TEST(TupleCompare, SixOperatorsAllArities)
{
  // 0 元：空 tuple 恒等
  tuple_test_support::six_compare_result r0 =
    tuple_test_support::compare_six(cxx14::tuple<>(), cxx14::tuple<>());
  EXPECT_TRUE(r0.eq);
  EXPECT_FALSE(r0.ne);
  EXPECT_FALSE(r0.lt);
  EXPECT_TRUE(r0.le);
  EXPECT_FALSE(r0.gt);
  EXPECT_TRUE(r0.ge);

  // 1~8 元：相等与“第 k 位不同”两侧
  {
    t1 a(1);
    t1 b(2);
    tuple_test_support::six_compare_result same = tuple_test_support::compare_six(a, a);
    EXPECT_TRUE(same.eq);
    EXPECT_FALSE(same.lt);
    EXPECT_TRUE(same.le);
    tuple_test_support::six_compare_result less = tuple_test_support::compare_six(a, b);
    EXPECT_FALSE(less.eq);
    EXPECT_TRUE(less.ne);
    EXPECT_TRUE(less.lt);
    EXPECT_TRUE(less.le);
    EXPECT_FALSE(less.gt);
    EXPECT_FALSE(less.ge);
  }
  {
    t2 a(1, 2);
    t2 b(1, 3);
    tuple_test_support::six_compare_result less = tuple_test_support::compare_six(a, b);
    EXPECT_TRUE(less.lt);
    EXPECT_FALSE(less.gt);
    tuple_test_support::six_compare_result greater = tuple_test_support::compare_six(b, a);
    EXPECT_FALSE(greater.lt);
    EXPECT_TRUE(greater.gt);
  }
  {
    t3 a(1, 2, 3);
    t3 b(1, 2, 4);
    EXPECT_TRUE(tuple_test_support::compare_six(a, b).lt);
    EXPECT_TRUE(tuple_test_support::compare_six(a, a).eq);
  }
  {
    t4 a(1, 2, 3, 4);
    t4 b(2, 0, 0, 0);
    EXPECT_TRUE(tuple_test_support::compare_six(a, b).lt);
  }
  {
    t5 a(1, 2, 3, 4, 5);
    t5 b(1, 2, 3, 4, 6);
    EXPECT_TRUE(tuple_test_support::compare_six(a, b).lt);
  }
  {
    t6 a(1, 2, 3, 4, 5, 6);
    t6 b(1, 2, 3, 4, 5, 7);
    EXPECT_TRUE(tuple_test_support::compare_six(a, b).lt);
  }
  {
    t7 a(1, 2, 3, 4, 5, 6, 7);
    t7 b(1, 2, 3, 4, 5, 6, 8);
    EXPECT_TRUE(tuple_test_support::compare_six(a, b).lt);
  }
  {
    t8 a(1, 2, 3, 4, 5, 6, 7, 8);
    t8 b(1, 2, 3, 4, 5, 6, 7, 9);
    EXPECT_TRUE(tuple_test_support::compare_six(a, b).lt);
    EXPECT_TRUE(tuple_test_support::compare_six(b, a).gt);
    EXPECT_TRUE(tuple_test_support::compare_six(a, a).eq);
    EXPECT_TRUE(tuple_test_support::compare_six(a, a).ge);
  }
}

// CONTRACT: tuple:21 —— 异构同元数比较（元素类型不同，A-007 回归）
TEST(TupleCompare, HeterogeneousSameArityComparison)
{
  cxx14::tuple<int> a(1);
  cxx14::tuple<long> b(2);
  EXPECT_TRUE(a < b);
  EXPECT_TRUE(a <= b);
  EXPECT_FALSE(a == b);
  EXPECT_TRUE(a != b);
  EXPECT_FALSE(a > b);
  EXPECT_TRUE(b > a);

  cxx14::tuple<int, long> c(1, 5);
  cxx14::tuple<long, int> d(2, 0);
  EXPECT_TRUE(c < d);       // 第 0 位决定（1 < 2）
  EXPECT_FALSE(c > d);
  EXPECT_TRUE(d > c);

  cxx14::tuple<short, char> e(short(3), char(4));
  cxx14::tuple<int, int> f(3, 4);
  EXPECT_TRUE(e == f);
  EXPECT_FALSE(e < f);
  EXPECT_TRUE(e <= f);
  EXPECT_TRUE(e >= f);
  EXPECT_FALSE(e > f);
}

// CONTRACT: tuple:21 —— 嵌套 tuple 与自定义 operator< 的逐元素比较
TEST(TupleCompare, NestedAndCustomTypes)
{
  cxx14::tuple<cxx14::tuple<int> > a(cxx14::make_tuple(1));
  cxx14::tuple<cxx14::tuple<int> > b(cxx14::make_tuple(2));
  EXPECT_TRUE(a < b);
  EXPECT_FALSE(a == b);

  cxx14::tuple<cxx14::tuple<int, int>, int> c(
    cxx14::make_tuple(1, 2), 3);
  cxx14::tuple<cxx14::tuple<int, int>, int> d(
    cxx14::make_tuple(1, 2), 4);
  EXPECT_TRUE(c < d);
  EXPECT_TRUE(c != d);
  EXPECT_TRUE(c <= d);

  cxx14::tuple<tuple_test_support::nested_value> e(
    tuple_test_support::nested_value(1));
  cxx14::tuple<tuple_test_support::nested_value> f(
    tuple_test_support::nested_value(2));
  EXPECT_TRUE(e < f);
  EXPECT_FALSE(e == f);
}

// CONTRACT: tuple:21 —— 元素比较抛异常：异常原样透传
TEST(TupleCompare, ThrowingComparisonPropagates)
{
  typedef cxx14::tuple<tuple_test_support::throwing_compare,
                       tuple_test_support::throwing_compare> throwing_tuple;
  typedef cxx14::tuple<tuple_test_support::throwing_compare,
                       tuple_test_support::throwing_compare> other_tuple;

  throwing_tuple a(tuple_test_support::throwing_compare(1),
                   tuple_test_support::throwing_compare(7));
  other_tuple b(tuple_test_support::throwing_compare(1),
                tuple_test_support::throwing_compare(8));

  EXPECT_THROW((void)(a == b), tuple_test_support::test_error);
  EXPECT_THROW((void)(a < b), tuple_test_support::test_error);

  // 不抛的形态仍正常给出结果
  other_tuple c(tuple_test_support::throwing_compare(1),
                tuple_test_support::throwing_compare(8));
  other_tuple d(tuple_test_support::throwing_compare(1),
                tuple_test_support::throwing_compare(9));
  EXPECT_TRUE(c < d);
}

// CONTRACT: tuple:42 —— 比较短路语义：第 k 个元素决定后不再比较后续元素
TEST(TupleCompare, ShortCircuitSemantics)
{
  typedef cxx14::tuple<tuple_test_support::counted,
                       tuple_test_support::counted,
                       tuple_test_support::counted> counted_tuple;

  // 相等：== 逐元素比较全部 3 次
  tuple_test_support::counted_reset();
  counted_tuple same_a(tuple_test_support::counted(1),
                       tuple_test_support::counted(2),
                       tuple_test_support::counted(3));
  counted_tuple same_b(tuple_test_support::counted(1),
                       tuple_test_support::counted(2),
                       tuple_test_support::counted(3));
  EXPECT_TRUE(same_a == same_b);
  EXPECT_EQ(3, tuple_test_support::counted_eq_calls());

  // 第 0 位决定：只比较 1 次
  tuple_test_support::counted_reset();
  counted_tuple first_diff(tuple_test_support::counted(9),
                           tuple_test_support::counted(2),
                           tuple_test_support::counted(3));
  EXPECT_FALSE(same_a == first_diff);
  EXPECT_EQ(1, tuple_test_support::counted_eq_calls());

  // 第 1 位决定：比较 2 次
  tuple_test_support::counted_reset();
  counted_tuple second_diff(tuple_test_support::counted(1),
                            tuple_test_support::counted(9),
                            tuple_test_support::counted(3));
  EXPECT_FALSE(same_a == second_diff);
  EXPECT_EQ(2, tuple_test_support::counted_eq_calls());

  // < ：第 0 位 a0 < b0 时一次调用即短路
  tuple_test_support::counted_reset();
  counted_tuple less_first(tuple_test_support::counted(0),
                           tuple_test_support::counted(2),
                           tuple_test_support::counted(3));
  EXPECT_TRUE(less_first < same_a);
  EXPECT_EQ(1, tuple_test_support::counted_lt_calls());

  // < ：a0 > b0 时两次调用（a0 < b0 为假，b0 < a0 为真）后短路
  tuple_test_support::counted_reset();
  EXPECT_FALSE(same_a < less_first);
  EXPECT_EQ(2, tuple_test_support::counted_lt_calls());

  // < ：前两位相等、第 2 位决定 -> 每元素 2 次调用，共 6 次
  tuple_test_support::counted_reset();
  counted_tuple last_greater(tuple_test_support::counted(1),
                             tuple_test_support::counted(2),
                             tuple_test_support::counted(9));
  EXPECT_TRUE(same_a < last_greater);
  EXPECT_EQ(5, tuple_test_support::counted_lt_calls());

  // 完全相等：< 判假且同样 6 次调用（无额外比较）
  tuple_test_support::counted_reset();
  EXPECT_FALSE(same_a < same_b);
  EXPECT_EQ(6, tuple_test_support::counted_lt_calls());
}
