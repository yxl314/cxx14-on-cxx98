// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <type_traits>

#include "support_property_fixtures.hpp"
#include "support_property_templates.hpp"

template struct ::cxx14::integral_constant<bool, true>;
template struct ::cxx14::integral_constant<int, 7>;
template struct ::cxx14::is_same<int, int>;
template struct ::cxx14::common_type<int, long>;
template struct ::cxx14::aligned_storage<16, 8>;
template struct ::cxx14::aligned_union<8, int, double>;
template struct ::cxx14::remove_cv<const volatile int>;

extern int (*tt110_tu2_da4_address())();
extern int tt110_tu2_da8_sum();
extern int tt110_tu2_ps_ids();
extern bool tt110_tu2_final_properties();

TEST(TypeTraitsCxx14Instantiation, DefaultArgumentsAcrossTus)
{
EXPECT_EQ(10 + 20 + 30 + 40 + 50 + 60 + 70 + 80, (tt110_da8<10, 20, 30>::sum));
    EXPECT_EQ(10 + 20 + 30 + 1 + 2 + 3 + 4 + 5, (tt110_da8<10, 20, 30, 1, 2, 3, 4, 5>::sum));

    int (*local_da4)() = &tt110_da4_fn<int, char, long, short>;
    EXPECT_EQ(local_da4, tt110_tu2_da4_address());
    EXPECT_EQ(10 + 20 + 30 + 40 + 50 + 60 + 70 + 80, tt110_tu2_da8_sum());
    EXPECT_EQ(10 + 20 + 30 + 40 + 50 + 60 + 70 + 80, (tt110_da8<10, 20, 30>::sum));
}

TEST(TypeTraitsCxx14Instantiation, PartialSpecializationSelection)
{
    EXPECT_EQ(0, (tt110_ps<int, long>::id));
    EXPECT_EQ(1, (tt110_ps<int, int>::id));
    EXPECT_EQ(2, (tt110_ps<int*, long>::id));
    EXPECT_EQ(3, (tt110_ps<const int, long>::id));
    EXPECT_EQ(3, (tt110_ps<const int, int>::id));
    EXPECT_EQ(2, (tt110_ps<int*, int>::id));
    EXPECT_EQ(0, (tt110_ps<int, int*>::id));
    EXPECT_EQ((tt110_ps<int, long>::id), tt110_tu2_ps_ids());
}

TEST(TypeTraitsCxx14Instantiation, FinalUserTypesAndInstantiatedTraits)
{
EXPECT_TRUE(tt110_tu2_final_properties());
}
