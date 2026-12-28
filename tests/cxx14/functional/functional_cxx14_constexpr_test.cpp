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
static_assert(selfcheck_value() == 0, "必须以 C++14 标准模式编译");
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

constexpr cxx14::plus<int> cxx14_plus_object = cxx14::plus<int>();
constexpr cxx14::minus<int> cxx14_minus_object = cxx14::minus<int>();
constexpr cxx14::multiplies<int> cxx14_multiplies_object =
    cxx14::multiplies<int>();
constexpr cxx14::divides<int> cxx14_divides_object = cxx14::divides<int>();
constexpr cxx14::modulus<int> cxx14_modulus_object = cxx14::modulus<int>();
constexpr cxx14::negate<int> cxx14_negate_object = cxx14::negate<int>();
constexpr cxx14::equal_to<int> cxx14_equal_to_object = cxx14::equal_to<int>();
constexpr cxx14::not_equal_to<int> cxx14_not_equal_to_object =
    cxx14::not_equal_to<int>();
constexpr cxx14::greater<int> cxx14_greater_object = cxx14::greater<int>();
constexpr cxx14::greater_equal<int> cxx14_greater_equal_object =
    cxx14::greater_equal<int>();
constexpr cxx14::less<int> cxx14_less_object = cxx14::less<int>();
constexpr cxx14::less_equal<int> cxx14_less_equal_object =
    cxx14::less_equal<int>();
constexpr cxx14::logical_and<bool> cxx14_logical_and_object =
    cxx14::logical_and<bool>();
constexpr cxx14::logical_or<bool> cxx14_logical_or_object =
    cxx14::logical_or<bool>();
constexpr cxx14::logical_not<bool> cxx14_logical_not_object =
    cxx14::logical_not<bool>();
constexpr cxx14::bit_and<unsigned> cxx14_bit_and_object =
    cxx14::bit_and<unsigned>();
constexpr cxx14::bit_or<unsigned> cxx14_bit_or_object = cxx14::bit_or<unsigned>();
constexpr cxx14::bit_xor<unsigned> cxx14_bit_xor_object =
    cxx14::bit_xor<unsigned>();
constexpr cxx14::bit_not<unsigned> cxx14_bit_not_object =
    cxx14::bit_not<unsigned>();
constexpr cxx14::identity<int> cxx14_identity_object = cxx14::identity<int>();

constexpr cxx14::less<void> cxx14_less_void_object = cxx14::less<void>();
constexpr cxx14::greater<void> cxx14_greater_void_object = cxx14::greater<void>();
constexpr cxx14::equal_to<void> cxx14_equal_to_void_object =
    cxx14::equal_to<void>();
constexpr cxx14::not_equal_to<void> cxx14_not_equal_to_void_object =
    cxx14::not_equal_to<void>();
constexpr cxx14::less_equal<void> cxx14_less_equal_void_object =
    cxx14::less_equal<void>();
constexpr cxx14::greater_equal<void> cxx14_greater_equal_void_object =
    cxx14::greater_equal<void>();
constexpr cxx14::logical_and<void> cxx14_logical_and_void_object =
    cxx14::logical_and<void>();
constexpr cxx14::logical_or<void> cxx14_logical_or_void_object =
    cxx14::logical_or<void>();
constexpr cxx14::logical_not<void> cxx14_logical_not_void_object =
    cxx14::logical_not<void>();

static_assert(std::plus<int>()(2, 3) == 5, "std baseline");
static_assert(std::less<int>()(1, 2), "std baseline");
static_assert(std::less<void>()(1, 2L), "std baseline");
static_assert(std::logical_and<void>()(true, 1), "std baseline");
static_assert(std::bit_not<unsigned>()(0u) == ~0u, "std baseline");

static_assert(cxx14_plus_object(2, 3) == 5, "plus<int> constexpr");
static_assert(cxx14_minus_object(5, 2) == 3, "minus<int> constexpr");
static_assert(cxx14_multiplies_object(3, 4) == 12, "multiplies<int> constexpr");
static_assert(cxx14_divides_object(7, 2) == 3, "divides<int> constexpr");
static_assert(cxx14_modulus_object(7, 3) == 1, "modulus<int> constexpr");
static_assert(cxx14_negate_object(5) == -5, "negate<int> constexpr");
static_assert(cxx14_equal_to_object(2, 2), "equal_to<int> constexpr");
static_assert(cxx14_not_equal_to_object(2, 3), "not_equal_to<int> constexpr");
static_assert(cxx14_greater_object(3, 2), "greater<int> constexpr");
static_assert(cxx14_greater_equal_object(2, 2), "greater_equal<int> constexpr");
static_assert(cxx14_less_object(1, 2), "less<int> constexpr");
static_assert(cxx14_less_equal_object(2, 2), "less_equal<int> constexpr");
static_assert(cxx14_logical_and_object(true, true), "logical_and<bool> constexpr");
static_assert(!cxx14_logical_and_object(true, false), "logical_and<bool> constexpr");
static_assert(cxx14_logical_or_object(false, true), "logical_or<bool> constexpr");
static_assert(!cxx14_logical_or_object(false, false), "logical_or<bool> constexpr");
static_assert(cxx14_logical_not_object(false), "logical_not<bool> constexpr");
static_assert(!cxx14_logical_not_object(true), "logical_not<bool> constexpr");
static_assert(cxx14_bit_and_object(6u, 3u) == 2u, "bit_and<unsigned> constexpr");
static_assert(cxx14_bit_or_object(6u, 3u) == 7u, "bit_or<unsigned> constexpr");
static_assert(cxx14_bit_xor_object(6u, 3u) == 5u, "bit_xor<unsigned> constexpr");
static_assert(cxx14_bit_not_object(0u) == ~0u, "bit_not<unsigned> constexpr");

static_assert(cxx14_less_void_object(2, 3L), "less<void> constexpr");
static_assert(!cxx14_less_void_object(3L, 2), "less<void> constexpr");
static_assert(cxx14_greater_void_object(3L, 2), "greater<void> constexpr");
static_assert(cxx14_equal_to_void_object(2, 2L), "equal_to<void> constexpr");
static_assert(cxx14_not_equal_to_void_object(2, 3L),
              "not_equal_to<void> constexpr");
static_assert(cxx14_less_equal_void_object(2L, 2), "less_equal<void> constexpr");
static_assert(cxx14_greater_equal_void_object(2L, 2),
              "greater_equal<void> constexpr");
static_assert(cxx14_logical_and_void_object(true, 1),
              "logical_and<void> constexpr");
static_assert(!cxx14_logical_and_void_object(true, 0),
              "logical_and<void> constexpr");
static_assert(cxx14_logical_or_void_object(false, 1),
              "logical_or<void> constexpr");
static_assert(!cxx14_logical_or_void_object(false, 0),
              "logical_or<void> constexpr");
static_assert(cxx14_logical_not_void_object(0), "logical_not<void> constexpr");
static_assert(!cxx14_logical_not_void_object(1),
              "logical_not<void> constexpr");

static_assert(cxx14_identity_object(42) == 42, "identity<int> constexpr");
static_assert(
    ::std::is_same<decltype(cxx14_identity_object(::std::declval<int&>())),
                   const int&>::value,
    "identity<int> returns const T&");

static_assert(::std::is_same<decltype(cxx14_plus_object(2, 3)), int>::value,
              "plus<int> returns int");
static_assert(::std::is_same<decltype(cxx14_less_object(1, 2)), bool>::value,
              "less<int> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_less_void_object(1, 2L)), bool>::value,
    "less<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_greater_void_object(2L, 1)), bool>::value,
    "greater<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_equal_to_void_object(1, 1L)), bool>::value,
    "equal_to<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_not_equal_to_void_object(1, 2L)), bool>::value,
    "not_equal_to<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_less_equal_void_object(1L, 1)), bool>::value,
    "less_equal<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_greater_equal_void_object(1L, 1)), bool>::value,
    "greater_equal<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_logical_and_void_object(true, 1)), bool>::value,
    "logical_and<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_logical_or_void_object(false, 1)), bool>::value,
    "logical_or<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_logical_not_void_object(0)), bool>::value,
    "logical_not<void> returns bool");

static_assert(
    has_is_transparent<cxx14::less<void>>::value ==
        has_is_transparent<std::less<void>>::value,
    "less<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::greater<void>>::value ==
        has_is_transparent<std::greater<void>>::value,
    "greater<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::equal_to<void>>::value ==
        has_is_transparent<std::equal_to<void>>::value,
    "equal_to<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::not_equal_to<void>>::value ==
        has_is_transparent<std::not_equal_to<void>>::value,
    "not_equal_to<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::less_equal<void>>::value ==
        has_is_transparent<std::less_equal<void>>::value,
    "less_equal<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::greater_equal<void>>::value ==
        has_is_transparent<std::greater_equal<void>>::value,
    "greater_equal<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::logical_and<void>>::value ==
        has_is_transparent<std::logical_and<void>>::value,
    "logical_and<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::logical_or<void>>::value ==
        has_is_transparent<std::logical_or<void>>::value,
    "logical_or<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::logical_not<void>>::value ==
        has_is_transparent<std::logical_not<void>>::value,
    "logical_not<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::plus<int>>::value ==
        has_is_transparent<std::plus<int>>::value,
    "non-transparent function objects have no is_transparent");
static_assert(
    has_is_transparent<cxx14::less<int>>::value ==
        has_is_transparent<std::less<int>>::value,
    "less<int> has no is_transparent");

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

  EXPECT_TRUE((::std::is_same<decltype(cxx14_less_object(1, 2)), bool>::value));
  EXPECT_TRUE(
      (::std::is_same<decltype(cxx14_less_void_object(1, 2L)), bool>::value));
  EXPECT_TRUE((::std::is_same<decltype(cxx14_plus_object(2, 3)), int>::value));
  EXPECT_TRUE(
      (::std::is_same<decltype(cxx14_identity_object(42)), const int&>::value));
}
