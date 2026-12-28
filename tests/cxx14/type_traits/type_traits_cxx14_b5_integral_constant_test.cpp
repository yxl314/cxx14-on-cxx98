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

const int b5_conversion = ::cxx14::integral_constant<int, 7>();
const int b5_invocation = ::cxx14::integral_constant<int, 7>()();
const bool b5_true_value = ::cxx14::true_type();
const bool b5_false_value = ::cxx14::false_type();
TEST(TypeTraitsCxx14B5, IntegralConstantIsConstexprCallable) {
  EXPECT_EQ(7, (::cxx14::integral_constant<int, 7>()()));
  EXPECT_EQ(7, (static_cast<int>(::cxx14::integral_constant<int, 7>())));
  EXPECT_TRUE(static_cast<bool>(::cxx14::true_type()));
  EXPECT_FALSE(static_cast<bool>(::cxx14::false_type()));
}
