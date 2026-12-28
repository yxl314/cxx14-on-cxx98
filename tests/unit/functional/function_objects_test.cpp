// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/container/container.hpp>

#include <string>

#include "unit/functional/support_functional_fixtures.hpp"

TEST(FunctionalFunctionObjects, OrderedLess)
{
  cxx14::less<int> less;
  EXPECT_TRUE(less(1, 2));
  EXPECT_FALSE(less(2, 1));
  EXPECT_FALSE(less(3, 3));

  EXPECT_TRUE((functional_test::same_type<bool,
               cxx14::less<int>::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::less<int>::first_argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::less<int>::second_argument_type>::value));

  cxx14::less<std::string> string_less;
  const std::string a("a");
  const std::string b("b");
  EXPECT_TRUE(string_less(a, b));
  EXPECT_FALSE(string_less(b, a));
}

TEST(FunctionalFunctionObjects, TransparentLess)
{
  cxx14::less<> less;
  EXPECT_TRUE(less(1, 2.5));
  EXPECT_FALSE(less(2.5, 1));
  const std::string a("a");
  EXPECT_TRUE(less(a, "b"));
  EXPECT_FALSE(less(3, 3));

  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::less<> >::value));
  EXPECT_FALSE((functional_test::has_is_transparent<cxx14::less<int> >::value));
}

TEST(FunctionalFunctionObjects, TransparentComparisons)
{
  EXPECT_TRUE(cxx14::greater<>()(2.5, 1));
  EXPECT_FALSE(cxx14::greater<>()(1, 2.5));
  EXPECT_TRUE(cxx14::equal_to<>()(1, 1.0));
  EXPECT_FALSE(cxx14::equal_to<>()(1, 2.0));
  EXPECT_TRUE(cxx14::not_equal_to<>()(1, 2.0));
  EXPECT_FALSE(cxx14::not_equal_to<>()(1, 1.0));
  EXPECT_TRUE(cxx14::less_equal<>()(1, 2.0));
  EXPECT_FALSE(cxx14::less_equal<>()(2.0, 1));
  EXPECT_TRUE(cxx14::greater_equal<>()(2.0, 1));
  EXPECT_FALSE(cxx14::greater_equal<>()(1, 2.0));

  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::greater<> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::equal_to<> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::not_equal_to<> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::less_equal<> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<
               cxx14::greater_equal<> >::value));
}

TEST(FunctionalFunctionObjects, TransparentLogicalAndShortCircuit)
{
  EXPECT_TRUE(cxx14::logical_and<void>()(1, 2));
  EXPECT_FALSE(cxx14::logical_and<void>()(1, 0));
  EXPECT_FALSE(cxx14::logical_and<void>()(0, 1));
  EXPECT_TRUE(cxx14::logical_or<void>()(0, 2));
  EXPECT_FALSE(cxx14::logical_or<void>()(0, 0));
  EXPECT_TRUE(cxx14::logical_not<void>()(0));
  EXPECT_FALSE(cxx14::logical_not<void>()(5));

  int calls = 0;
  const functional_test::BoolProbe false_probe(&calls, false);
  const functional_test::BoolProbe true_probe(&calls, true);
  EXPECT_FALSE(cxx14::logical_and<void>()(false_probe, true_probe));
  EXPECT_EQ(1, calls);

  calls = 0;
  EXPECT_TRUE(cxx14::logical_or<void>()(true_probe, false_probe));
  EXPECT_EQ(1, calls);

  calls = 0;
  EXPECT_TRUE(cxx14::logical_and<void>()(true_probe, true_probe));
  EXPECT_EQ(2, calls);

  EXPECT_TRUE(cxx14::logical_and<>()(1, 2));
  EXPECT_FALSE(cxx14::logical_and<>()(1, 0));
  EXPECT_TRUE(cxx14::logical_or<>()(0, 2));
  EXPECT_FALSE(cxx14::logical_or<>()(0, 0));
  EXPECT_TRUE(cxx14::logical_not<>()(0));
  EXPECT_FALSE(cxx14::logical_not<>()(5));
  EXPECT_TRUE((functional_test::same_type<cxx14::logical_and<>,
               cxx14::logical_and<void> >::value));
  EXPECT_TRUE((functional_test::same_type<cxx14::logical_or<>,
               cxx14::logical_or<void> >::value));
  EXPECT_TRUE((functional_test::same_type<cxx14::logical_not<>,
               cxx14::logical_not<void> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<
               cxx14::logical_and<> >::value));

  EXPECT_TRUE((functional_test::has_is_transparent<
               cxx14::logical_and<void> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::logical_or<void> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<
               cxx14::logical_not<void> >::value));
}

TEST(FunctionalFunctionObjects, OrdinaryArithmeticAndBitwise)
{
  EXPECT_EQ(7, cxx14::plus<int>()(3, 4));
  EXPECT_EQ(-1, cxx14::minus<int>()(3, 4));
  EXPECT_EQ(12, cxx14::multiplies<int>()(3, 4));
  EXPECT_EQ(2, cxx14::divides<int>()(9, 4));
  EXPECT_EQ(1, cxx14::modulus<int>()(9, 4));
  EXPECT_EQ(5, cxx14::negate<int>()(-5));

  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::plus<int>::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::plus<int>::first_argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::plus<int>::second_argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::negate<int>::argument_type>::value));

  EXPECT_EQ(4, cxx14::bit_and<int>()(6, 12));
  EXPECT_EQ(14, cxx14::bit_or<int>()(6, 12));
  EXPECT_EQ(10, cxx14::bit_xor<int>()(6, 12));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::bit_and<int>::result_type>::value));

  EXPECT_TRUE(cxx14::equal_to<int>()(4, 4));
  EXPECT_FALSE(cxx14::equal_to<int>()(4, 5));
  EXPECT_TRUE(cxx14::greater<int>()(5, 4));
  EXPECT_TRUE(cxx14::less_equal<int>()(4, 4));
  EXPECT_TRUE(cxx14::greater_equal<int>()(4, 4));
  EXPECT_TRUE(cxx14::not_equal_to<int>()(4, 5));
  EXPECT_TRUE((functional_test::same_type<bool,
               cxx14::equal_to<int>::result_type>::value));

  int number = 42;
  cxx14::identity<int> identity_functor;
  const int& identity_result = identity_functor(number);
  EXPECT_EQ(42, identity_result);
  EXPECT_TRUE(&identity_result == &number);
}

TEST(FunctionalFunctionObjects, NonTransparentBitNot)
{
  EXPECT_EQ(~0, cxx14::bit_not<int>()(0));
  EXPECT_EQ(~6, cxx14::bit_not<int>()(6));
  EXPECT_EQ(~static_cast<unsigned long>(0UL),
            cxx14::bit_not<unsigned long>()(0UL));
  EXPECT_EQ(static_cast<unsigned char>(~0x0F),
            cxx14::bit_not<unsigned char>()(0x0F));

  const cxx14::bit_not<int> bit_not_functor = cxx14::bit_not<int>();
  EXPECT_EQ(~42, bit_not_functor(42));

  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::bit_not<int>::argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::bit_not<int>::result_type>::value));

  EXPECT_FALSE((functional_test::has_is_transparent<
                cxx14::bit_not<int> >::value));
}
