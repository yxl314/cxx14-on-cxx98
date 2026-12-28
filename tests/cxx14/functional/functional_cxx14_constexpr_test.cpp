// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace
{

namespace cxx14_std_mode_selfcheck
{
constexpr int selfcheck_value()
{
  return 0;
}
}

template <typename T, typename = void>
struct has_is_transparent : ::std::false_type
{
};

template <typename T>
struct has_is_transparent<T, decltype(void(static_cast<typename T::is_transparent*>(nullptr)))>
    : ::std::true_type
{
};

struct FalseProbe
{
  int* conversions;
  explicit FalseProbe(int* c) : conversions(c) {}
  operator bool() const
  {
    ++*conversions;
    return false;
  }
};

struct TrueProbe
{
  int* conversions;
  explicit TrueProbe(int* c) : conversions(c) {}
  operator bool() const
  {
    ++*conversions;
    return true;
  }
};

const cxx14::plus<int> cxx14_plus_object = cxx14::plus<int>();
const cxx14::minus<int> cxx14_minus_object = cxx14::minus<int>();
const cxx14::multiplies<int> cxx14_multiplies_object =
    cxx14::multiplies<int>();
const cxx14::divides<int> cxx14_divides_object = cxx14::divides<int>();
const cxx14::modulus<int> cxx14_modulus_object = cxx14::modulus<int>();
const cxx14::negate<int> cxx14_negate_object = cxx14::negate<int>();
const cxx14::equal_to<int> cxx14_equal_to_object = cxx14::equal_to<int>();
const cxx14::not_equal_to<int> cxx14_not_equal_to_object =
    cxx14::not_equal_to<int>();
const cxx14::greater<int> cxx14_greater_object = cxx14::greater<int>();
const cxx14::greater_equal<int> cxx14_greater_equal_object =
    cxx14::greater_equal<int>();
const cxx14::less<int> cxx14_less_object = cxx14::less<int>();
const cxx14::less_equal<int> cxx14_less_equal_object =
    cxx14::less_equal<int>();
const cxx14::logical_and<bool> cxx14_logical_and_object =
    cxx14::logical_and<bool>();
const cxx14::logical_or<bool> cxx14_logical_or_object =
    cxx14::logical_or<bool>();
const cxx14::logical_not<bool> cxx14_logical_not_object =
    cxx14::logical_not<bool>();
const cxx14::bit_and<unsigned> cxx14_bit_and_object =
    cxx14::bit_and<unsigned>();
const cxx14::bit_or<unsigned> cxx14_bit_or_object = cxx14::bit_or<unsigned>();
const cxx14::bit_xor<unsigned> cxx14_bit_xor_object =
    cxx14::bit_xor<unsigned>();
const cxx14::bit_not<unsigned> cxx14_bit_not_object =
    cxx14::bit_not<unsigned>();
const cxx14::identity<int> cxx14_identity_object = cxx14::identity<int>();

const cxx14::less<void> cxx14_less_void_object = cxx14::less<void>();
const cxx14::greater<void> cxx14_greater_void_object = cxx14::greater<void>();
const cxx14::equal_to<void> cxx14_equal_to_void_object =
    cxx14::equal_to<void>();
const cxx14::not_equal_to<void> cxx14_not_equal_to_void_object =
    cxx14::not_equal_to<void>();
const cxx14::less_equal<void> cxx14_less_equal_void_object =
    cxx14::less_equal<void>();
const cxx14::greater_equal<void> cxx14_greater_equal_void_object =
    cxx14::greater_equal<void>();
const cxx14::logical_and<void> cxx14_logical_and_void_object =
    cxx14::logical_and<void>();
const cxx14::logical_or<void> cxx14_logical_or_void_object =
    cxx14::logical_or<void>();
const cxx14::logical_not<void> cxx14_logical_not_void_object =
    cxx14::logical_not<void>();

}

TEST(FunctionalCxx14Constexpr, FunctionObjectsConstantEvaluationMatchesStd)
{
  EXPECT_EQ(cxx14::plus<int>()(2, 3), std::plus<int>()(2, 3));
  EXPECT_EQ(cxx14::minus<int>()(5, 2), std::minus<int>()(5, 2));
  EXPECT_EQ(cxx14::multiplies<int>()(3, 4), std::multiplies<int>()(3, 4));
  EXPECT_EQ(cxx14::divides<int>()(7, 2), std::divides<int>()(7, 2));
  EXPECT_EQ(cxx14::modulus<int>()(7, 3), std::modulus<int>()(7, 3));
  EXPECT_EQ(cxx14::negate<int>()(5), std::negate<int>()(5));
  EXPECT_EQ(cxx14::equal_to<int>()(2, 2), std::equal_to<int>()(2, 2));
  EXPECT_EQ(cxx14::not_equal_to<int>()(2, 3), std::not_equal_to<int>()(2, 3));
  EXPECT_EQ(cxx14::greater<int>()(3, 2), std::greater<int>()(3, 2));
  EXPECT_EQ(cxx14::greater_equal<int>()(2, 2),
            std::greater_equal<int>()(2, 2));
  EXPECT_EQ(cxx14::less<int>()(1, 2), std::less<int>()(1, 2));
  EXPECT_EQ(cxx14::less_equal<int>()(2, 2), std::less_equal<int>()(2, 2));
  EXPECT_EQ(cxx14::logical_and<bool>()(true, true),
            std::logical_and<bool>()(true, true));
  EXPECT_EQ(cxx14::logical_and<bool>()(true, false),
            std::logical_and<bool>()(true, false));
  EXPECT_EQ(cxx14::logical_or<bool>()(false, true),
            std::logical_or<bool>()(false, true));
  EXPECT_EQ(cxx14::logical_or<bool>()(false, false),
            std::logical_or<bool>()(false, false));
  EXPECT_EQ(cxx14::logical_not<bool>()(false),
            std::logical_not<bool>()(false));
  EXPECT_EQ(cxx14::bit_and<unsigned>()(6u, 3u),
            std::bit_and<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_or<unsigned>()(6u, 3u),
            std::bit_or<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_xor<unsigned>()(6u, 3u),
            std::bit_xor<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_not<unsigned>()(0u),
            std::bit_not<unsigned>()(0u));
  EXPECT_EQ(cxx14::identity<int>()(42), 42);

  EXPECT_EQ(cxx14::less<void>()(2, 3L), std::less<void>()(2, 3L));
  EXPECT_EQ(cxx14::less<void>()(3L, 2), std::less<void>()(3L, 2));
  EXPECT_EQ(cxx14::greater<void>()(3L, 2), std::greater<void>()(3L, 2));
  EXPECT_EQ(cxx14::equal_to<void>()(2, 2L),
            std::equal_to<void>()(2, 2L));
  EXPECT_EQ(cxx14::not_equal_to<void>()(2, 3L),
            std::not_equal_to<void>()(2, 3L));
  EXPECT_EQ(cxx14::less_equal<void>()(2L, 2),
            std::less_equal<void>()(2L, 2));
  EXPECT_EQ(cxx14::greater_equal<void>()(2L, 2),
            std::greater_equal<void>()(2L, 2));
  EXPECT_EQ(cxx14::logical_and<void>()(true, 1),
            std::logical_and<void>()(true, 1));
  EXPECT_EQ(cxx14::logical_and<void>()(true, 0),
            std::logical_and<void>()(true, 0));
  EXPECT_EQ(cxx14::logical_or<void>()(false, 1),
            std::logical_or<void>()(false, 1));
  EXPECT_EQ(cxx14::logical_or<void>()(false, 0),
            std::logical_or<void>()(false, 0));
  EXPECT_EQ(cxx14::logical_not<void>()(0), std::logical_not<void>()(0));
  EXPECT_EQ(cxx14::logical_not<void>()(1), std::logical_not<void>()(1));

  EXPECT_EQ(cxx14::less<int>()(INT_MIN, INT_MAX),
            std::less<int>()(INT_MIN, INT_MAX));
  EXPECT_EQ(cxx14::greater<int>()(INT_MAX, INT_MIN),
            std::greater<int>()(INT_MAX, INT_MIN));
  EXPECT_EQ(cxx14::less_equal<int>()(INT_MIN, INT_MIN),
            std::less_equal<int>()(INT_MIN, INT_MIN));
  EXPECT_EQ(cxx14::less<void>()(INT_MIN, 0L), std::less<void>()(INT_MIN, 0L));
  EXPECT_EQ(cxx14::equal_to<int>()(INT_MAX, INT_MAX),
            std::equal_to<int>()(INT_MAX, INT_MAX));
  EXPECT_EQ(cxx14::bit_not<unsigned>()(0u), std::bit_not<unsigned>()(0u));
  EXPECT_EQ(cxx14::bit_and<unsigned>()(~0u, 0u),
            std::bit_and<unsigned>()(~0u, 0u));
  EXPECT_EQ(cxx14::bit_or<unsigned>()(0u, 0u),
            std::bit_or<unsigned>()(0u, 0u));
}

TEST(FunctionalCxx14Constexpr, TransparentLogicalShortCircuitMatchesStd)
{
  int cxx_and_conversions = 0;
  EXPECT_FALSE(cxx14::logical_and<void>()(
      FalseProbe(&cxx_and_conversions), TrueProbe(&cxx_and_conversions)));
  EXPECT_EQ(1, cxx_and_conversions);

  int std_and_conversions = 0;
  EXPECT_FALSE(std::logical_and<void>()(
      FalseProbe(&std_and_conversions), TrueProbe(&std_and_conversions)));
  EXPECT_EQ(1, std_and_conversions);

  int cxx_or_conversions = 0;
  EXPECT_TRUE(cxx14::logical_or<void>()(
      TrueProbe(&cxx_or_conversions), FalseProbe(&cxx_or_conversions)));
  EXPECT_EQ(1, cxx_or_conversions);

  int std_or_conversions = 0;
  EXPECT_TRUE(std::logical_or<void>()(
      TrueProbe(&std_or_conversions), FalseProbe(&std_or_conversions)));
  EXPECT_EQ(1, std_or_conversions);

  int both_conversions = 0;
  EXPECT_TRUE(cxx14::logical_and<void>()(
      TrueProbe(&both_conversions), TrueProbe(&both_conversions)));
  EXPECT_EQ(2, both_conversions);
}

TEST(FunctionalCxx14Constexpr, ConstexprObjectsUsableAtRuntime)
{
  EXPECT_EQ(5, cxx14_plus_object(2, 3));
  EXPECT_TRUE(cxx14_less_object(1, 2));
  EXPECT_TRUE(cxx14_less_void_object(2, 3L));
  EXPECT_TRUE(cxx14_greater_void_object(3L, 2));
  EXPECT_TRUE(cxx14_equal_to_void_object(2, 2L));
  EXPECT_TRUE(cxx14_not_equal_to_void_object(2, 3L));
  EXPECT_TRUE(cxx14_less_equal_void_object(2L, 2));
  EXPECT_TRUE(cxx14_greater_equal_void_object(2L, 2));
  EXPECT_TRUE(cxx14_logical_and_void_object(true, 1));
  EXPECT_FALSE(cxx14_logical_and_void_object(true, 0));
  EXPECT_TRUE(cxx14_logical_or_void_object(false, 1));
  EXPECT_FALSE(cxx14_logical_or_void_object(false, 0));
  EXPECT_TRUE(cxx14_logical_not_void_object(0));
  EXPECT_FALSE(cxx14_logical_not_void_object(1));
  EXPECT_EQ(~0u, cxx14_bit_not_object(0u));
  EXPECT_EQ(42, cxx14_identity_object(42));

}
