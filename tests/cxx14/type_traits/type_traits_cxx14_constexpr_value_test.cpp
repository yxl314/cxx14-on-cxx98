// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <cstring>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

static int g_target = 7;
static const int g_const_target = 7;
static int g_array[2] = {11, 22};
static const char g_text[] = "cxx14";
static int g_calls = 0;

static void g_function()
{
  ++g_calls;
}

struct g_record
{
  int member;
  static int shared;
};

int g_record::shared = 42;

enum g_color
{
  g_red = 1,
  g_green = 2,
  g_blue = 4
};

enum class g_mode : unsigned short
{
  first = 3,
  second = 9
};

typedef ::cxx14::integral_constant<g_color, g_green> enum_value;
typedef ::cxx14::integral_constant<g_mode, g_mode::second> scoped_enum_value;
typedef ::cxx14::integral_constant<char, 'A'> char_value;
typedef ::cxx14::integral_constant<bool, true> bool_value;
typedef ::cxx14::integral_constant<long long, -9223372036854775807LL - 1>
    min_long_long_value;
typedef ::cxx14::integral_constant<unsigned long long, 18446744073709551615ULL>
    max_unsigned_long_long_value;
typedef ::cxx14::integral_constant<int, 7> int_value;

template <int N>
struct value_holder
{
  enum
  {
    value = N
  };
};

template <typename T, T V>
struct value_carrier
{
  typedef T value_type;
  static constexpr T value = V;
};

const int k_value_bound[::cxx14::integral_constant<int, 3>::value] = {0, 1, 2};
constexpr int sum_one_to(int n)
{
  int total = 0;
  for (int i = 1; i <= n; ++i)
  {
    total += i;
  }
  return total;
}

constexpr int classify_value(int n)
{
  return n < 0 ? -1 : (n == 0 ? 0 : 1);
}


auto k_auto_value = ::cxx14::integral_constant<int, 7>::value;
}

TEST(TypeTraitsCxx14ConstexprValue, IntegralValuesUsableAtRuntimeAndCompileTime)
{
  const ::cxx14::integral_constant<int, -7> neg{};
  EXPECT_EQ(-7, neg());
  EXPECT_EQ(-7, static_cast<int>(neg));
const ::cxx14::true_type yes{};
  const ::cxx14::false_type no{};
  EXPECT_TRUE(static_cast<bool>(yes));
  EXPECT_FALSE(static_cast<bool>(no));
  EXPECT_EQ(true, yes());
  EXPECT_EQ(false, no());

  EXPECT_EQ('A', char_value()());
  EXPECT_EQ(static_cast<int>(g_green), static_cast<int>(enum_value()()));
  EXPECT_TRUE(scoped_enum_value()() == g_mode::second);
  EXPECT_EQ(static_cast<unsigned short>(g_mode::second),
            static_cast<unsigned short>(scoped_enum_value()()));
  EXPECT_EQ((-9223372036854775807LL - 1), min_long_long_value()());
  EXPECT_EQ(18446744073709551615ULL, max_unsigned_long_long_value()());
  EXPECT_EQ(7, (::cxx14::integral_constant<int, 7>()()));
  EXPECT_EQ(7, (static_cast<int>(::cxx14::integral_constant<int, 7>())));
}


TEST(TypeTraitsCxx14ConstexprValue, ValueAddressIsOdrUsable)
{
  const int *int_value_address = &::cxx14::integral_constant<int, 5>::value;
  EXPECT_EQ(5, *int_value_address);

  const int &int_value_reference = ::cxx14::integral_constant<int, 8>::value;
  EXPECT_EQ(8, int_value_reference);

  const g_color *enum_value_address = &enum_value::value;
  EXPECT_TRUE(*enum_value_address == g_green);
}

TEST(TypeTraitsCxx14ConstexprValue, ReturnTypesAndAutoDeductionMatchStd)
{
  const auto &auto_value_reference = int_value::value;
EXPECT_EQ(7, auto_value_reference);
}
