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
#include "support_strict_checks.hpp"

template struct ::cxx14::integral_constant<bool, true>;
template struct ::cxx14::integral_constant<int, 7>;
template struct ::cxx14::is_same<int, int>;
template struct ::cxx14::is_trivially_default_constructible<
    tt110_fixtures::DefaultedDefaultWithUserCopyAssign>;
template struct ::cxx14::common_type<int, long>;
template struct ::cxx14::aligned_storage<16, 8>;
template struct ::cxx14::aligned_union<8, int, double>;
template struct ::cxx14::remove_cv<const volatile int>;

extern bool tt110_tu2_user_trait_value();
extern bool tt110_tu2_implicit_trait_value();
extern const void* tt110_tu2_value_address();
extern const void* tt110_tu2_value_type_check();
extern int (*tt110_tu2_da4_address())();
extern int tt110_tu2_da8_sum();
extern int tt110_tu2_ps_ids();
extern bool tt110_tu2_final_properties();
extern bool tt110_tu2_explicit_instantiation_usable();

TEST(TypeTraitsCxx14Instantiation, ExplicitInstantiationAndCrossTuOdr)
{
    EXPECT_TRUE((::cxx14::true_type::value));
    EXPECT_FALSE((::cxx14::false_type::value));
    EXPECT_TRUE((::cxx14::integral_constant<int, 7>::value == 7));
    EXPECT_TRUE((::cxx14::is_same<int, int>::value));
    EXPECT_FALSE((::cxx14::is_same<int, long>::value));
    EXPECT_TRUE((::cxx14::is_trivially_default_constructible<
                    tt110_fixtures::DefaultedDefaultWithUserCopyAssign>::value));
    EXPECT_TRUE((::std::is_same<::cxx14::common_type<int, long>::type, long>::value));

    EXPECT_TRUE(tt110_tu2_user_trait_value());
    EXPECT_TRUE(tt110_tu2_implicit_trait_value());

    const void* p1 = static_cast<const void*>(&::cxx14::integral_constant<bool, true>::value);
    const void* p2 = static_cast<const void*>(&::cxx14::integral_constant<bool, true>::value);
    EXPECT_EQ(p1, p2);
    EXPECT_EQ(p1, tt110_tu2_value_address());
    static_assert(sizeof(&::cxx14::integral_constant<bool, true>::value)
                      == sizeof(const bool*),
                  "integral_constant::value 必须可寻址（类外定义存在）");
    static_assert(::std::is_same<::cxx14::true_type::value_type, bool>::value,
                  "true_type::value_type 必须为 bool");
    static_assert(::std::is_same<::cxx14::is_same<int, int>::type,
                                 ::cxx14::true_type>::value,
                  "is_same::type 必须为 true_type 别名");
    EXPECT_EQ(p1, tt110_tu2_value_type_check());
    EXPECT_TRUE(tt110_tu2_explicit_instantiation_usable());
}

TEST(TypeTraitsCxx14Instantiation, DefaultArgumentsAcrossTus)
{
    EXPECT_EQ(123, (tt110_da3<1>::value));
    EXPECT_EQ(123, (tt110_da3<1, 2>::value));
    EXPECT_EQ(123, (tt110_da3<1, 2, 3>::value));

    static_assert(::std::is_same<tt110_da4<double>::first, double>::value,
                  "第 1 元显式指定");
    static_assert(::std::is_same<tt110_da4<double>::last, short>::value,
                  "默认实参递补 short");
    static_assert(::std::is_same<tt110_da4<double, char, long, int>::last, int>::value,
                  "全部显式指定");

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
    EXPECT_TRUE((::cxx14::is_class<tt110_fixtures::FinalPoly>::value));
    EXPECT_TRUE((::cxx14::is_polymorphic<tt110_fixtures::FinalPoly>::value));
    EXPECT_TRUE((::cxx14::has_virtual_destructor<tt110_fixtures::FinalPoly>::value));
    EXPECT_FALSE((::cxx14::is_trivially_copyable<tt110_fixtures::FinalPoly>::value));
    EXPECT_TRUE((::cxx14::is_standard_layout<tt110_fixtures::FinalTriv>::value));
    EXPECT_FALSE((::cxx14::is_abstract<tt110_fixtures::PolyBase>::value));
    EXPECT_EQ((sizeof(::cxx14::aligned_storage<16, 8>::type)), 16u);
    EXPECT_EQ((::cxx14::alignment_of<::cxx14::aligned_storage<16, 8>::type>::value), 8);
    EXPECT_TRUE((sizeof(::cxx14::aligned_union<8, int, double>::type) >= 8u));
    EXPECT_TRUE((::cxx14::is_same<::cxx14::remove_cv<const volatile int>::type, int>::value));
    EXPECT_TRUE(tt110_tu2_final_properties());
}
