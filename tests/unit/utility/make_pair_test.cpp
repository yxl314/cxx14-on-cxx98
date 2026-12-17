// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：make_pair 的类型推导（decay）与 reference_wrapper 解包。
//
// 来源：docs/test-contract/utility.md §1 的 A/B 契约行（#21）。
// 只使用公开接口：<cxx14/utility/utility.hpp>、<cxx14/type_traits/type_traits.hpp>、
// <cxx14/functional/functional.hpp>（reference_wrapper 属 functional 模块公开面）。
// 无平台/编译器分支。K2（C++98 按值形参 → move-only 实参不可用）由负向用例固化，
// 本文件只验证可用形态。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/functional.hpp>

#include <string>

#include "unit/utility/support_utility.hpp"

// CONTRACT: utility:21
TEST(UtilityMakePair, DecayRules)
{
  // #21 基本类型：按值形参 → pair<T1,T2> 元素为传入类型本身。
  EXPECT_TRUE((utility_test::same_type(
               cxx14::make_pair(1, 2.5),
               static_cast<cxx14::pair<int, double>*>(0))));
  cxx14::pair<int, double> basic = cxx14::make_pair(1, 2.5);
  EXPECT_EQ(1, basic.first);
  EXPECT_EQ(2.5, basic.second);

  // #21 数组 decay 为指针（顶层数组不进入 pair 元素）。
  int numbers[3] = { 1, 2, 3 };
  EXPECT_TRUE((utility_test::same_type(
               cxx14::make_pair(numbers, 1),
               static_cast<cxx14::pair<int*, int>*>(0))));
  cxx14::pair<int*, int> from_array = cxx14::make_pair(numbers, 1);
  EXPECT_EQ(&numbers[0], from_array.first);
  EXPECT_EQ(3, from_array.first[2]);

  const int const_numbers[2] = { 4, 5 };
  EXPECT_TRUE((utility_test::same_type(
               cxx14::make_pair(const_numbers, 1),
               static_cast<cxx14::pair<const int*, int>*>(0))));

  // #21 函数 decay 为函数指针。
  EXPECT_TRUE((utility_test::same_type(
               cxx14::make_pair(utility_test::free_function, 1),
               static_cast<cxx14::pair<int (*)(int), int>*>(0))));
  cxx14::pair<int (*)(int), int> from_function =
    cxx14::make_pair(utility_test::free_function, 1);
  EXPECT_EQ(8, from_function.first(7));

  // #21 顶层 cv 被按值形参剥掉。
  const int const_value = 9;
  EXPECT_TRUE((utility_test::same_type(
               cxx14::make_pair(const_value, 1),
               static_cast<cxx14::pair<int, int>*>(0))));
  cxx14::pair<int, int> from_const = cxx14::make_pair(const_value, 1);
  EXPECT_EQ(9, from_const.first);

  // 字符串字面量：const char[N] decay 为 const char*。
  EXPECT_TRUE((utility_test::same_type(
               cxx14::make_pair("text", 1),
               static_cast<cxx14::pair<const char*, int>*>(0))));
  cxx14::pair<const char*, int> from_literal = cxx14::make_pair("text", 1);
  EXPECT_EQ(std::string("text"), std::string(from_literal.first));

  // 元素类型取实参类型（不是 make_pair 的模板形参）后按值拷贝。
  std::string source = "source";
  cxx14::pair<std::string, int> from_lvalue = cxx14::make_pair(source, 2);
  EXPECT_EQ("source", from_lvalue.first);
  source = "mutated";
  EXPECT_EQ("source", from_lvalue.first); // 按值：独立副本
}

// CONTRACT: utility:21
TEST(UtilityMakePair, ReferenceWrapperUnwrapping)
{
  // #21 reference_wrapper<T> 解包为 T&（BUG-UTILITY-006 回归）。
  int x = 1;
  EXPECT_TRUE((utility_test::same_type(
               cxx14::make_pair(cxx14::ref(x), 2),
               static_cast<cxx14::pair<int&, int>*>(0))));

  cxx14::pair<int&, int> wrapped = cxx14::make_pair(cxx14::ref(x), 2);
  EXPECT_EQ(&x, &wrapped.first);
  EXPECT_EQ(1, wrapped.first);
  wrapped.first = 11;
  EXPECT_EQ(11, x);

  // cref 解包为 const T&：可读、绑同一对象。
  const int cx = 5;
  EXPECT_TRUE((utility_test::same_type(
               cxx14::make_pair(cxx14::cref(cx), 3),
               static_cast<cxx14::pair<const int&, int>*>(0))));

  cxx14::pair<const int&, int> const_wrapped =
    cxx14::make_pair(cxx14::cref(cx), 3);
  EXPECT_EQ(&cx, &const_wrapped.first);
  EXPECT_EQ(5, const_wrapped.first);

  // 两个元素都被解包。
  int a = 6;
  int b = 7;
  cxx14::pair<int&, int&> both =
    cxx14::make_pair(cxx14::ref(a), cxx14::ref(b));
  EXPECT_EQ(&a, &both.first);
  EXPECT_EQ(&b, &both.second);
  both.second = 70;
  EXPECT_EQ(70, b);
}
