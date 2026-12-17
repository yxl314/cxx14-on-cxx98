// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：工厂函数 make_tuple / tie / forward_as_tuple 与 ignore 占位。
// 从 docs/test-contract/tuple.md 的 A/B 契约行出发（#14~#17）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>、<cxx14/move/move.hpp>、
// <cxx14/type_traits/type_traits.hpp>、<cxx14/functional/functional.hpp>
// （reference_wrapper 解包）。纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/tuple/support_tuple_types.hpp"

// CONTRACT: tuple:14 —— make_tuple 0~8 元：结果元素 decay
TEST(TupleMakeTie, MakeTupleArities)
{
  cxx14::tuple<> none = cxx14::make_tuple();
  EXPECT_EQ(0u, cxx14::tuple_size<cxx14::tuple<> >::value);
  (void)none;

  EXPECT_EQ(1, cxx14::get<0>(cxx14::make_tuple(1)));
  EXPECT_EQ(1, cxx14::get<0>(cxx14::make_tuple(1, 2)));
  EXPECT_EQ(2, cxx14::get<1>(cxx14::make_tuple(1, 2)));

  EXPECT_EQ(1, cxx14::get<0>(cxx14::make_tuple(1, 2, 3)));
  EXPECT_EQ(2, cxx14::get<1>(cxx14::make_tuple(1, 2, 3)));
  EXPECT_EQ(3, cxx14::get<2>(cxx14::make_tuple(1, 2, 3)));

  EXPECT_EQ(4, cxx14::get<3>(cxx14::make_tuple(1, 2, 3, 4)));
  EXPECT_EQ(5, cxx14::get<4>(cxx14::make_tuple(1, 2, 3, 4, 5)));
  EXPECT_EQ(6, cxx14::get<5>(cxx14::make_tuple(1, 2, 3, 4, 5, 6)));
  EXPECT_EQ(7, cxx14::get<6>(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7)));
  EXPECT_EQ(8, cxx14::get<7>(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8)));

  // 结果类型：内建实参按值 decay（不是引用）
  EXPECT_EQ(1, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(1)));
  EXPECT_EQ(2, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(2L)));
  EXPECT_EQ(3, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(3UL)));
}

// CONTRACT: tuple:14 —— 引用 -> 值、数组/字面量 -> 指针（保留数组元素 const）、
// tag 载体 -> 移动、reference_wrapper -> 引用
TEST(TupleMakeTie, MakeTupleDecayArraysLiteralsAndReferenceWrapper)
{
  // 左值引用 decay 为值：结果修改不回写原对象
  int value = 5;
  cxx14::tuple<int> decayed = cxx14::make_tuple(value);
  EXPECT_EQ(1, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(value)));
  cxx14::get<0>(decayed) = 6;
  EXPECT_EQ(5, value);

  // 数组：const 保留（const char*），非 const 数组得 char*
  const char text[] = "abc";
  cxx14::tuple<const char *> from_const_array = cxx14::make_tuple(text);
  EXPECT_STREQ("abc", cxx14::get<0>(from_const_array));
  EXPECT_EQ(4, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(text)));

  char buffer[] = "xyz";
  cxx14::tuple<char *> from_array = cxx14::make_tuple(buffer);
  EXPECT_STREQ("xyz", cxx14::get<0>(from_array));
  EXPECT_EQ(5, tuple_test_support::make_tuple_type_code(cxx14::make_tuple(buffer)));

  // 字符串字面量：const char*
  EXPECT_EQ(4, tuple_test_support::make_tuple_type_code(cxx14::make_tuple("lit")));

  // tag 移动载体：经移动入口构造，源被搬空（C++98 的返回值仍需可拷贝消费）
  tuple_test_support::tag_moved source(9);
  tuple_test_support::tag_moved::tag_calls() = 0;
  cxx14::tuple<tuple_test_support::tag_moved> moved =
    cxx14::make_tuple(cxx14::move(source));
  EXPECT_EQ(9, cxx14::get<0>(moved).value);
  EXPECT_EQ(-1, source.value);
  EXPECT_EQ(1, tuple_test_support::tag_moved::tag_calls());

  // reference_wrapper<X> 解包为 X&（T-03 修复回归）
  int referent = 3;
  cxx14::tuple<int &> unwrapped = cxx14::make_tuple(cxx14::ref(referent));
  EXPECT_EQ(6, tuple_test_support::make_tuple_type_code(
                 cxx14::make_tuple(cxx14::ref(referent))));
  cxx14::get<0>(unwrapped) = 30;
  EXPECT_EQ(30, referent);

  cxx14::tuple<const int &> const_unwrapped =
    cxx14::make_tuple(cxx14::cref(referent));
  EXPECT_EQ(7, tuple_test_support::make_tuple_type_code(
                 cxx14::make_tuple(cxx14::cref(referent))));
  EXPECT_EQ(30, cxx14::get<0>(const_unwrapped));
}

// CONTRACT: tuple:15 —— tie 0~8 元：返回引用 tuple，赋值写穿实参
TEST(TupleMakeTie, TieAritiesAndAssignment)
{
  int a = 0;
  long b = 0;
  short c = 0;
  char d = 0;
  unsigned e = 0;
  double f = 0.0;
  float g = 0.0f;
  bool h = false;

  cxx14::tuple<> empty = cxx14::tie();
  EXPECT_EQ(0u, cxx14::tuple_size<cxx14::tuple<> >::value);
  (void)empty;

  cxx14::tie(a) = cxx14::make_tuple(1);
  EXPECT_EQ(1, a);

  cxx14::tie(a, b) = cxx14::make_tuple(1, 2L);
  EXPECT_EQ(1, a);
  EXPECT_EQ(2, b);

  cxx14::tie(a, b, c) = cxx14::make_tuple(1, 2L, short(3));
  EXPECT_EQ(3, c);

  cxx14::tie(a, b, c, d) = cxx14::make_tuple(1, 2L, short(3), char(4));
  EXPECT_EQ(4, d);

  cxx14::tie(a, b, c, d, e) =
    cxx14::make_tuple(1, 2L, short(3), char(4), 5u);
  EXPECT_EQ(5u, e);

  cxx14::tie(a, b, c, d, e, f) =
    cxx14::make_tuple(1, 2L, short(3), char(4), 5u, 6.5);
  EXPECT_EQ(6.5, f);

  cxx14::tie(a, b, c, d, e, f, g) =
    cxx14::make_tuple(1, 2L, short(3), char(4), 5u, 6.5, 7.5f);
  EXPECT_EQ(7.5f, g);

  cxx14::tie(a, b, c, d, e, f, g, h) =
    cxx14::make_tuple(11, 12L, short(13), char(14), 15u, 16.5, 17.5f, true);
  EXPECT_EQ(11, a);
  EXPECT_EQ(12, b);
  EXPECT_EQ(13, c);
  EXPECT_EQ(14, d);
  EXPECT_EQ(15u, e);
  EXPECT_EQ(16.5, f);
  EXPECT_EQ(17.5f, g);
  EXPECT_TRUE(h);

  // 跨值类型赋值（不同元素类型的 tuple -> 引用 tuple）
  long wide = 0;
  cxx14::tie(wide) = cxx14::make_tuple(9);
  EXPECT_EQ(9, wide);
}

// CONTRACT: tuple:16 —— ignore：任意右值可赋且无副作用；可作 tie 占位
TEST(TupleMakeTie, IgnorePlaceholder)
{
  int x = 0;
  int y = 0;

  cxx14::tie(cxx14::ignore, x, cxx14::ignore, y) =
    cxx14::make_tuple(1, 2, 3, 4);
  EXPECT_EQ(2, x);
  EXPECT_EQ(4, y);

  // 赋值运算符返回自身引用，且不写任何对象
  const cxx14::_Swallow_assign &returned = (cxx14::ignore = 5);
  EXPECT_EQ(&cxx14::ignore, &returned);

  cxx14::ignore = 3.5;
  EXPECT_EQ(2, x);
  EXPECT_EQ(4, y);

  // 链式赋值
  cxx14::ignore = cxx14::ignore = 7;
  EXPECT_EQ(2, x);
}

// CONTRACT: tuple:17 —— forward_as_tuple 0~8 元：返回 tuple<T&...> 转发引用
TEST(TupleMakeTie, ForwardAsTuple)
{
  cxx14::tuple<> none = cxx14::forward_as_tuple();
  EXPECT_EQ(0u, cxx14::tuple_size<cxx14::tuple<> >::value);
  (void)none;

  int a = 1;
  long b = 2;
  cxx14::tuple<int &> f1 = cxx14::forward_as_tuple(a);
  EXPECT_EQ(1, tuple_test_support::forward_tuple_type_code(
                 cxx14::forward_as_tuple(a)));
  EXPECT_EQ(1, cxx14::get<0>(f1));
  cxx14::get<0>(f1) = 10;
  EXPECT_EQ(10, a);

  cxx14::tuple<long &> f2 = cxx14::forward_as_tuple(b);
  EXPECT_EQ(2, tuple_test_support::forward_tuple_type_code(
                 cxx14::forward_as_tuple(b)));
  cxx14::get<0>(f2) = 20;
  EXPECT_EQ(20, b);

  int v0 = 0;
  int v1 = 1;
  int v2 = 2;
  int v3 = 3;
  int v4 = 4;
  int v5 = 5;
  int v6 = 6;
  int v7 = 7;
  cxx14::tuple<int &, int &, int &, int &, int &, int &, int &, int &> f8 =
    cxx14::forward_as_tuple(v0, v1, v2, v3, v4, v5, v6, v7);
  EXPECT_EQ(0, cxx14::get<0>(f8));
  EXPECT_EQ(3, cxx14::get<3>(f8));
  EXPECT_EQ(7, cxx14::get<7>(f8));
  cxx14::get<0>(f8) = 100;
  cxx14::get<7>(f8) = 107;
  EXPECT_EQ(100, v0);
  EXPECT_EQ(107, v7);
}
