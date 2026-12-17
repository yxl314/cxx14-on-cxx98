// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：构造 / 赋值 / 转换 / pair 互操作 / 异常安全。
// 从 docs/test-contract/tuple.md 的 A/B 契约行出发（#1~#9、#26）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>（含 pair 互操作）、
// <cxx14/move/move.hpp>（tag 移动载体）、<cxx14/type_traits/type_traits.hpp>。
// 纯 C++98；无平台/编译器分支；gtest_main 提供入口。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/tuple/support_tuple_types.hpp"

namespace
{

typedef cxx14::tuple<int> t1;
typedef cxx14::tuple<int, long> t2;
typedef cxx14::tuple<int, long, short> t3;
typedef cxx14::tuple<int, long, short, char> t4;
typedef cxx14::tuple<int, long, short, char, unsigned> t5;
typedef cxx14::tuple<int, long, short, char, unsigned, double> t6;
typedef cxx14::tuple<int, long, short, char, unsigned, double, float> t7;
typedef cxx14::tuple<int, int, int, int, int, int, int, int> t8;

typedef cxx14::tuple<long> l1;
typedef cxx14::tuple<long, long> l2;
typedef cxx14::tuple<long, long, long> l3;
typedef cxx14::tuple<long, long, long, long> l4;
typedef cxx14::tuple<long, long, long, long, long> l5;
typedef cxx14::tuple<long, long, long, long, long, long> l6;
typedef cxx14::tuple<long, long, long, long, long, long, long> l7;
typedef cxx14::tuple<long, long, long, long, long, long, long, long> l8;

} // namespace

// CONTRACT: tuple:1 —— 0 元特化：默认/拷贝构造、拷贝赋值、成员/自由 swap、比较
TEST(TupleConstruct, ZeroArityValueSemantics)
{
  cxx14::tuple<> a;
  cxx14::tuple<> b;
  a = b;                        // 拷贝赋值
  cxx14::tuple<> c(a);          // 拷贝构造
  a.swap(c);                    // 成员 swap
  cxx14::swap(a, b);            // 自由 swap
  a.swap(a);                    // 自交换安全

  EXPECT_EQ(1u, sizeof(cxx14::tuple<>));
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
  EXPECT_FALSE(a < b);
  EXPECT_TRUE(a <= b);
  EXPECT_FALSE(a > b);
  EXPECT_TRUE(a >= b);
}

// CONTRACT: tuple:2 —— 默认构造 0~8 元：元素值初始化（内建为 0）
// CONTRACT: tuple:3 —— explicit 逐元素构造 1~8 元：逐元素拷贝构造
TEST(TupleConstruct, DefaultAndElementwiseArities)
{
  // 默认构造：内建元素值初始化为 0
  cxx14::tuple<> d0;
  (void)d0; // 0 元默认构造本身即被测行为（值语义见 ZeroArityValueSemantics）
  t1 d1;
  t2 d2;
  t3 d3;
  t4 d4;
  t5 d5;
  t6 d6;
  t7 d7;
  t8 d8;

  EXPECT_EQ(0, cxx14::get<0>(d1));
  EXPECT_EQ(0, cxx14::get<1>(d2));
  EXPECT_EQ(0, cxx14::get<2>(d3));
  EXPECT_EQ(0, cxx14::get<3>(d4));
  EXPECT_EQ(0, cxx14::get<4>(d5));
  EXPECT_EQ(0, cxx14::get<5>(d6));
  EXPECT_EQ(0, cxx14::get<6>(d7));
  EXPECT_EQ(0, cxx14::get<7>(d8));
  EXPECT_EQ(0, cxx14::get<0>(d8));

  // 逐元素构造：1~8 元
  t1 e1(1);
  t2 e2(1, 2);
  t3 e3(1, 2, 3);
  t4 e4(1, 2, 3, 4);
  t5 e5(1, 2, 3, 4, 5);
  t6 e6(1, 2, 3, 4, 5, 6);
  t7 e7(1, 2, 3, 4, 5, 6, 7);
  t8 e8(1, 2, 3, 4, 5, 6, 7, 8);

  EXPECT_EQ(1, cxx14::get<0>(e1));
  EXPECT_EQ(2, cxx14::get<1>(e2));
  EXPECT_EQ(3, cxx14::get<2>(e3));
  EXPECT_EQ(4, cxx14::get<3>(e4));
  EXPECT_EQ(5, cxx14::get<4>(e5));
  EXPECT_EQ(6, cxx14::get<5>(e6));
  EXPECT_EQ(7, cxx14::get<6>(e7));
  EXPECT_EQ(8, cxx14::get<7>(e8));
  EXPECT_EQ(1, cxx14::get<0>(e8));
}

// CONTRACT: tuple:4 —— 转发构造（B 类：按值定长形参；可隐式转换的 1 元形态）
TEST(TupleConstruct, ForwardingConstructorBoundary)
{
  // 1 元隐式转换构造（C++14 条件 explicit 的 C++98 近似，B 类边界）
  cxx14::tuple<int> implicit_value = 5;
  EXPECT_EQ(5, cxx14::get<0>(implicit_value));
  EXPECT_TRUE((cxx14::is_convertible<int, cxx14::tuple<int> >::value));

  // 短整型实参：模板转发入口（精确匹配优先于 const int& 元素逐元素构造）
  cxx14::tuple<int> forwarded(short(9));
  EXPECT_EQ(9, cxx14::get<0>(forwarded));

  cxx14::tuple<int, long, short, char, unsigned, double, float, bool> forwarded8(
    short(1), 2, short(3), 4, 5u, 6.5, 7.5f, true);
  EXPECT_EQ(1, cxx14::get<0>(forwarded8));
  EXPECT_EQ(2, cxx14::get<1>(forwarded8));
  EXPECT_EQ(3, cxx14::get<2>(forwarded8));
  EXPECT_EQ(4, cxx14::get<3>(forwarded8));
  EXPECT_EQ(5u, cxx14::get<4>(forwarded8));
  EXPECT_EQ(6.5, cxx14::get<5>(forwarded8));
  EXPECT_EQ(7.5f, cxx14::get<6>(forwarded8));
  EXPECT_TRUE(cxx14::get<7>(forwarded8));
}

// CONTRACT: tuple:5 —— 拷贝构造 / 拷贝赋值：逐元素拷贝；自赋值安全
TEST(TupleConstruct, CopyConstructionAndAssignment)
{
  t8 src(1, 2, 3, 4, 5, 6, 7, 8);

  t8 copy(src);
  EXPECT_TRUE(copy == src);

  t8 assigned;
  assigned = src;
  EXPECT_TRUE(assigned == src);

  t8 &self = assigned;
  assigned = self;                      // 自赋值安全
  EXPECT_TRUE(assigned == src);
  EXPECT_EQ(7, cxx14::get<6>(assigned));

  // 引用元素拷贝后仍绑定同一对象
  int x = 1;
  cxx14::tuple<int &> ref_tuple(x);
  cxx14::tuple<int &> ref_copy(ref_tuple);
  cxx14::get<0>(ref_copy) = 9;
  EXPECT_EQ(9, x);

  // 0 元拷贝
  cxx14::tuple<> empty_source;
  cxx14::tuple<> empty_copy(empty_source);
  EXPECT_TRUE(empty_copy == empty_source);
}

// CONTRACT: tuple:6 —— 转换拷贝构造 / 转换拷贝赋值（同元数 1~8 元）
TEST(TupleConstruct, ConvertingCopyAndAssignment)
{
  t1 s1(1);
  l1 c1(s1);
  l1 ci1 = s1;
  l1 a1;
  a1 = s1;
  EXPECT_EQ(1, cxx14::get<0>(c1));
  EXPECT_EQ(1, cxx14::get<0>(ci1));
  EXPECT_EQ(1, cxx14::get<0>(a1));

  t2 s2(1, 2);
  l2 c2(s2);
  l2 ci2 = s2;
  l2 a2;
  a2 = s2;
  EXPECT_EQ(2, cxx14::get<1>(c2));
  EXPECT_EQ(2, cxx14::get<1>(ci2));
  EXPECT_EQ(2, cxx14::get<1>(a2));

  t3 s3(1, 2, 3);
  l3 c3(s3);
  l3 ci3 = s3;
  l3 a3;
  a3 = s3;
  EXPECT_EQ(3, cxx14::get<2>(c3));
  EXPECT_EQ(3, cxx14::get<2>(ci3));
  EXPECT_EQ(3, cxx14::get<2>(a3));

  t4 s4(1, 2, 3, 4);
  l4 c4(s4);
  l4 ci4 = s4;
  l4 a4;
  a4 = s4;
  EXPECT_EQ(4, cxx14::get<3>(c4));
  EXPECT_EQ(4, cxx14::get<3>(ci4));
  EXPECT_EQ(4, cxx14::get<3>(a4));

  t5 s5(1, 2, 3, 4, 5);
  l5 c5(s5);
  l5 ci5 = s5;
  l5 a5;
  a5 = s5;
  EXPECT_EQ(5, cxx14::get<4>(c5));
  EXPECT_EQ(5, cxx14::get<4>(ci5));
  EXPECT_EQ(5, cxx14::get<4>(a5));

  t6 s6(1, 2, 3, 4, 5, 6);
  l6 c6(s6);
  l6 ci6 = s6;
  l6 a6;
  a6 = s6;
  EXPECT_EQ(6, cxx14::get<5>(c6));
  EXPECT_EQ(6, cxx14::get<5>(ci6));
  EXPECT_EQ(6, cxx14::get<5>(a6));

  t7 s7(1, 2, 3, 4, 5, 6, 7);
  l7 c7(s7);
  l7 ci7 = s7;
  l7 a7;
  a7 = s7;
  EXPECT_EQ(7, cxx14::get<6>(c7));
  EXPECT_EQ(7, cxx14::get<6>(ci7));
  EXPECT_EQ(7, cxx14::get<6>(a7));

  t8 s8(1, 2, 3, 4, 5, 6, 7, 8);
  l8 c8(s8);
  l8 ci8 = s8;
  l8 a8;
  a8 = s8;
  EXPECT_EQ(8, cxx14::get<7>(c8));
  EXPECT_EQ(8, cxx14::get<7>(ci8));
  EXPECT_EQ(8, cxx14::get<7>(a8));

  // 转换构造的拷贝初始化（恒非 explicit 近似）：make_tuple 结果可赋给不同元素类型
  cxx14::tuple<long> from_make = cxx14::make_tuple(42);
  EXPECT_EQ(42, cxx14::get<0>(from_make));
}

// CONTRACT: tuple:7 —— 移动构造 / 移动赋值（tag 载体）：源元素被搬空
TEST(TupleConstruct, TagMoveConstructors)
{
  tuple_test_support::move_only source(5);
  cxx14::tuple<tuple_test_support::move_only> moved_from(cxx14::move(source));
  EXPECT_EQ(5, cxx14::get<0>(moved_from).value);
  EXPECT_EQ(-1, source.value);                     // 源被搬空

  cxx14::tuple<tuple_test_support::move_only> target(cxx14::move(moved_from));
  EXPECT_EQ(5, cxx14::get<0>(target).value);
  EXPECT_EQ(-1, cxx14::get<0>(moved_from).value);  // 源被搬空

  cxx14::tuple<tuple_test_support::move_only> assigned;
  assigned = cxx14::move(target);
  EXPECT_EQ(5, cxx14::get<0>(assigned).value);
  EXPECT_EQ(-1, cxx14::get<0>(target).value);

  // 8 元 tag 移动构造/赋值：递归移动整条元素链
  t8 src8(1, 2, 3, 4, 5, 6, 7, 8);
  t8 moved8(cxx14::move(src8));
  EXPECT_EQ(8, cxx14::get<7>(moved8));

  t8 assigned8;
  assigned8 = cxx14::move(moved8);
  EXPECT_EQ(1, cxx14::get<0>(assigned8));
}

// CONTRACT: tuple:8 —— 转换移动构造 / 转换移动赋值（同元数，元素可转换）
TEST(TupleConstruct, ConvertingMoveConstructors)
{
  t1 s1(1);
  l1 m1(cxx14::move(s1));
  l1 ma1;
  ma1 = cxx14::move(s1);
  EXPECT_EQ(1, cxx14::get<0>(m1));
  EXPECT_EQ(1, cxx14::get<0>(ma1));

  t2 s2(1, 2);
  l2 m2(cxx14::move(s2));
  l2 ma2;
  ma2 = cxx14::move(s2);
  EXPECT_EQ(2, cxx14::get<1>(m2));
  EXPECT_EQ(2, cxx14::get<1>(ma2));

  t3 s3(1, 2, 3);
  l3 m3(cxx14::move(s3));
  l3 ma3;
  ma3 = cxx14::move(s3);
  EXPECT_EQ(3, cxx14::get<2>(m3));
  EXPECT_EQ(3, cxx14::get<2>(ma3));

  t4 s4(1, 2, 3, 4);
  l4 m4(cxx14::move(s4));
  l4 ma4;
  ma4 = cxx14::move(s4);
  EXPECT_EQ(4, cxx14::get<3>(m4));
  EXPECT_EQ(4, cxx14::get<3>(ma4));

  t5 s5(1, 2, 3, 4, 5);
  l5 m5(cxx14::move(s5));
  l5 ma5;
  ma5 = cxx14::move(s5);
  EXPECT_EQ(5, cxx14::get<4>(m5));
  EXPECT_EQ(5, cxx14::get<4>(ma5));

  t6 s6(1, 2, 3, 4, 5, 6);
  l6 m6(cxx14::move(s6));
  l6 ma6;
  ma6 = cxx14::move(s6);
  EXPECT_EQ(6, cxx14::get<5>(m6));
  EXPECT_EQ(6, cxx14::get<5>(ma6));

  t7 s7(1, 2, 3, 4, 5, 6, 7);
  l7 m7(cxx14::move(s7));
  l7 ma7;
  ma7 = cxx14::move(s7);
  EXPECT_EQ(7, cxx14::get<6>(m7));
  EXPECT_EQ(7, cxx14::get<6>(ma7));

  t8 s8(1, 2, 3, 4, 5, 6, 7, 8);
  l8 m8(cxx14::move(s8));
  l8 ma8;
  ma8 = cxx14::move(s8);
  EXPECT_EQ(8, cxx14::get<7>(m8));
  EXPECT_EQ(8, cxx14::get<7>(ma8));
}

// CONTRACT: tuple:9 —— tuple<T1,T2> 的 pair 互操作（构造 / 赋值 / tag 载体 / 拷贝初始化）
TEST(TupleConstruct, PairInteroperability)
{
  cxx14::pair<int, double> p(1, 2.5);

  cxx14::tuple<long, long> from_pair(p);
  EXPECT_EQ(1, cxx14::get<0>(from_pair));
  EXPECT_EQ(2, cxx14::get<1>(from_pair));

  cxx14::tuple<int, double> copy_init = p;
  EXPECT_EQ(1, cxx14::get<0>(copy_init));
  EXPECT_EQ(2.5, cxx14::get<1>(copy_init));

  cxx14::tuple<long, double> assigned;
  assigned = p;
  EXPECT_EQ(1, cxx14::get<0>(assigned));
  EXPECT_EQ(2.5, cxx14::get<1>(assigned));

  cxx14::tuple<long, double> from_tag(cxx14::move(p));
  EXPECT_EQ(1, cxx14::get<0>(from_tag));
  EXPECT_EQ(2.5, cxx14::get<1>(from_tag));

  cxx14::tuple<long, double> tag_assigned;
  tag_assigned = cxx14::move(p);
  EXPECT_EQ(1, cxx14::get<0>(tag_assigned));
  EXPECT_EQ(2.5, cxx14::get<1>(tag_assigned));

  // tie(...) = make_pair(...)（pair -> tuple 赋值，写穿实参）
  long first = 0;
  double second = 0.0;
  cxx14::tie(first, second) = cxx14::make_pair(7, 8.5);
  EXPECT_EQ(7, first);
  EXPECT_EQ(8.5, second);
}

// CONTRACT: tuple:26 —— 构造异常安全：第 k 个元素抛出 -> 已构造元素全部析构
TEST(TupleConstruct, ExceptionSafetyDestroysConstructedElements)
{
  tuple_test_support::throwing_value::reset();
  {
    tuple_test_support::throwing_value head(1);
    tuple_test_support::throwing_value tail(2);
    const int baseline = tuple_test_support::throwing_value::live();

    // 尾基类（_Inherited）先构造并抛出：无元素被构造，无泄漏
    tuple_test_support::throwing_value::copies() = 0;
    tuple_test_support::throwing_value::throw_at() = 1;
    EXPECT_THROW((
      cxx14::tuple<tuple_test_support::throwing_value,
                   tuple_test_support::throwing_value>(head, tail)),
      tuple_test_support::test_error);
    EXPECT_EQ(baseline, tuple_test_support::throwing_value::live());

    // 头基类（_Base）后构造并抛出：已构造的尾元素必须析构
    tuple_test_support::throwing_value::copies() = 0;
    tuple_test_support::throwing_value::throw_at() = 2;
    EXPECT_THROW((
      cxx14::tuple<tuple_test_support::throwing_value,
                   tuple_test_support::throwing_value>(head, tail)),
      tuple_test_support::test_error);
    EXPECT_EQ(baseline, tuple_test_support::throwing_value::live());

    tuple_test_support::throwing_value::throw_at() = 0;
  }
  EXPECT_EQ(0, tuple_test_support::throwing_value::live());
}
