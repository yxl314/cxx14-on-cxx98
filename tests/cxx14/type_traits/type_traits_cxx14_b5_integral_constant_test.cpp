// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

namespace
{

template <int N>
struct b5_non_type_holder
{
  enum
  {
    value = N
  };
};

}

static_assert(::cxx14::integral_constant<int, 7>()() == 7,
              "integral_constant::operator() 必须是 constexpr");
static_assert(static_cast<int>(::cxx14::integral_constant<int, 7>()) == 7,
              "integral_constant 转换运算符必须是 constexpr");
constexpr int b5_conversion = ::cxx14::integral_constant<int, 7>();
constexpr int b5_invocation = ::cxx14::integral_constant<int, 7>()();
static_assert(b5_conversion == 7 && b5_invocation == 7,
              "integral_constant 的 constexpr 值可用于常量初始化");

static_assert(b5_non_type_holder<
                  ::cxx14::integral_constant<int, 5>::value>::value == 5,
              "integral_constant::value 必须可用于非类型模板实参");
static_assert(::cxx14::integral_constant<int, 3>::value
                  == ::std::integral_constant<int, 3>::value,
              "integral_constant::value 与 std 逐值一致");

constexpr bool b5_true_value = ::cxx14::true_type();
constexpr bool b5_false_value = ::cxx14::false_type();
static_assert(b5_true_value && !b5_false_value,
              "true_type/false_type 转换运算符必须 constexpr");
static_assert(::cxx14::true_type()() == true,
              "true_type::operator() 必须是 constexpr");
static_assert(::cxx14::false_type()() == false,
              "false_type::operator() 必须是 constexpr");

static_assert(::std::is_same<decltype(::cxx14::integral_constant<int, 3>()()),
                             int>::value,
              "operator() 返回 value_type");
static_assert(::std::is_same<
                  decltype(static_cast<int>(
                      ::cxx14::integral_constant<int, 3>())),
                  int>::value,
              "转换运算符返回 value_type");
static_assert(::std::is_same<::cxx14::integral_constant<int, 3>::value_type,
                             int>::value,
              "value_type 承诺不变");

TEST(TypeTraitsCxx14B5, IntegralConstantIsConstexprCallable) {
  EXPECT_EQ(7, (::cxx14::integral_constant<int, 7>()()));
  EXPECT_EQ(7, (static_cast<int>(::cxx14::integral_constant<int, 7>())));
  EXPECT_TRUE(static_cast<bool>(::cxx14::true_type()));
  EXPECT_FALSE(static_cast<bool>(::cxx14::false_type()));
}

TEST(TypeTraitsCxx14B5, ConstexprResultsAreCompileTimeConstants) {
  const int b5_array[::cxx14::integral_constant<int, 3>()()] = {0, 0, 0};
  EXPECT_EQ(3u, sizeof(b5_array) / sizeof(b5_array[0]));
  EXPECT_EQ(4, static_cast<int>(b5_non_type_holder<static_cast<int>(
                    ::cxx14::integral_constant<int, 4>())>::value));
}
