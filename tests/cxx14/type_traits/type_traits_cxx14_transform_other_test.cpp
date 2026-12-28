// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <type_traits>

namespace
{

template <typename A, typename B>
struct std14_same_type : ::std::false_type
{
};

template <typename A>
struct std14_same_type<A, A> : ::std::true_type
{
};

}

namespace
{

}

TEST(TypeTraitsCxx14Transform, IntegralConstantCarrier)
{
EXPECT_EQ(3, static_cast<int>(cxx14::integral_constant<int, 3>()()));
}
