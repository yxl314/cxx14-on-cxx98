// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

namespace
{

template <typename T>
constexpr T std14_probe_value = T(3);

}

TEST(TypeTraitsCxx14Infra, StandardModeIsCxx14)
{
  auto identity = [](auto value) { return value; };
  EXPECT_EQ(3, identity(std14_probe_value<int>));
}

TEST(TypeTraitsCxx14Infra, PublicAggregateHeaderIsUsable)
{
  EXPECT_EQ(3, static_cast<int>(cxx14::integral_constant<int, 3>::value));
  EXPECT_TRUE(cxx14::true_type::value);
  EXPECT_FALSE(cxx14::false_type::value);
}
