// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式 · 1.1.10 模板参数默认实参/偏特化/实例化与 ODR：
// TU1（显式实例化定义 + 跨 TU 交换静态成员地址/值/默认实参实例地址）。
//
// 属性族 / 契约：`docs/test-contract/type_traits.md` §1 A29/A30/A31（integral_constant
// 类型成员与 value 类外定义 ODR）、A49（common_type<T1,T2>）、B25/B27（trivial/
// standard-layout 对 final 与显式实例化类型）、§7 #26；1.1.10 §7.2 C 轴（默认实参
// 0–8 元、偏特化 8 元/8 类上限、实例化与 ODR）。
//
// 口径：
// - 模板参数默认实参（0–8 元）与偏特化在 TU1/TU2 各自定义/使用，二者 ODR 同名同义。
// - TU1 给出显式实例化定义（integral_constant<bool,true>、integral_constant<int,7>、
//   is_same<int,int>、is_trivially_default_constructible<DefaultedDefaultWithUserCopyAssign>、
//   common_type<int,long>、aligned_storage<16,8>、aligned_union<8,int,double>）；
//   TU2 对相同特化做 extern template 声明与成员使用。若重复实例化/ODR 违规则链接失败
//   或 -Wodr 告警（本仓库严格档 -Werror 下不可接受）。
// - 静态成员 ODR：跨 TU 取 `integral_constant::value` 地址必须一致（类外定义存在，
//   即 BUG-TT-014 修复面）；静态断言 sizeof(&value)==sizeof(const T*) 证明可寻址。
// - 默认实参实例地址：TU1 与 TU2 各自取 4 元函数模板实例地址，链接后应相同（ODR
//   合并，弱符号）；若 0 元内建在 GCC 标准模式被错误回退，则 is_trivially_default_constructible
//   在 TU1 显式实例化定义与 TU2 extern 使用间将出现值/符号分歧（BUG-TT-018 回归面）。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <type_traits>

#include "support_property_fixtures.hpp"
#include "support_property_templates.hpp"
#include "support_strict_checks.hpp"

/* ---- 显式实例化定义（TU1，须在全局命名空间，不能位于匿名命名空间） ---- */
template struct ::cxx14::integral_constant<bool, true>;
template struct ::cxx14::integral_constant<int, 7>;
template struct ::cxx14::is_same<int, int>;
template struct ::cxx14::is_trivially_default_constructible<
    tt110_fixtures::DefaultedDefaultWithUserCopyAssign>;
template struct ::cxx14::common_type<int, long>;
template struct ::cxx14::aligned_storage<16, 8>;
template struct ::cxx14::aligned_union<8, int, double>;
template struct ::cxx14::remove_cv<const volatile int>;

/* TU2 提供的 ODR/一致性探针。 */
extern bool tt110_tu2_user_trait_value();
extern bool tt110_tu2_implicit_trait_value();
extern const void* tt110_tu2_value_address();
extern const void* tt110_tu2_value_type_check();
extern int (*tt110_tu2_da4_address())();
extern int tt110_tu2_da8_sum();
extern int tt110_tu2_ps_ids();
extern bool tt110_tu2_final_properties();
extern bool tt110_tu2_explicit_instantiation_usable();

// CONTRACT: type_traits:A29
// CONTRACT: type_traits:A30
// CONTRACT: type_traits:A31
// CONTRACT: type_traits:B05
TEST(TypeTraitsCxx14Instantiation, ExplicitInstantiationAndCrossTuOdr)
{
    /* 显式实例化后的类型可用且值正确。 */
    EXPECT_TRUE((::cxx14::true_type::value));
    EXPECT_FALSE((::cxx14::false_type::value));
    EXPECT_TRUE((::cxx14::integral_constant<int, 7>::value == 7));
    EXPECT_TRUE((::cxx14::is_same<int, int>::value));
    EXPECT_FALSE((::cxx14::is_same<int, long>::value));
    EXPECT_TRUE((::cxx14::is_trivially_default_constructible<
                    tt110_fixtures::DefaultedDefaultWithUserCopyAssign>::value));
    EXPECT_TRUE((::std::is_same<::cxx14::common_type<int, long>::type, long>::value));

    /* 跨 TU：同一偏特化判定与值一致。 */
    EXPECT_TRUE(tt110_tu2_user_trait_value());
    EXPECT_TRUE(tt110_tu2_implicit_trait_value());

    /* 静态成员 value 的地址跨 TU 一致（类外定义 ODR，BUG-TT-014 回归面）。 */
    const void* p1 = static_cast<const void*>(&::cxx14::integral_constant<bool, true>::value);
    const void* p2 = static_cast<const void*>(&::cxx14::integral_constant<bool, true>::value);
    EXPECT_EQ(p1, p2);
    EXPECT_EQ(p1, tt110_tu2_value_address());
    static_assert(sizeof(&::cxx14::integral_constant<bool, true>::value)
                      == sizeof(const bool*),
                  "integral_constant::value 必须可寻址（类外定义存在）");
    /* value_type 与 type 成员跨 TU 同名同义。 */
    static_assert(::std::is_same<::cxx14::true_type::value_type, bool>::value,
                  "true_type::value_type 必须为 bool");
    static_assert(::std::is_same<::cxx14::is_same<int, int>::type,
                                 ::cxx14::true_type>::value,
                  "is_same::type 必须为 true_type 别名");
    EXPECT_EQ(p1, tt110_tu2_value_type_check());
    EXPECT_TRUE(tt110_tu2_explicit_instantiation_usable());
}

// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B05
TEST(TypeTraitsCxx14Instantiation, DefaultArgumentsAcrossTus)
{
    /* 0–8 元默认实参逐位计算。 */
    EXPECT_EQ(123, (tt110_da3<1>::value));
    EXPECT_EQ(123, (tt110_da3<1, 2>::value));
    EXPECT_EQ(123, (tt110_da3<1, 2, 3>::value));

    static_assert(::std::is_same<tt110_da4<double>::first, double>::value,
                  "第 1 元显式指定");
    static_assert(::std::is_same<tt110_da4<double>::last, short>::value,
                  "默认实参递补 short");
    static_assert(::std::is_same<tt110_da4<double, char, long, int>::last, int>::value,
                  "全部显式指定");

    /* 8 元默认实参：第 4–8 元默认值 40/50/60/70/80。 */
    EXPECT_EQ(10 + 20 + 30 + 40 + 50 + 60 + 70 + 80, (tt110_da8<10, 20, 30>::sum));
    EXPECT_EQ(10 + 20 + 30 + 1 + 2 + 3 + 4 + 5, (tt110_da8<10, 20, 30, 1, 2, 3, 4, 5>::sum));

    /* 默认实参实例的地址跨 TU 一致（ODR 合并，且对 GCC 标准模式 0 元内建已修复）。 */
    int (*local_da4)() = &tt110_da4_fn<int, char, long, short>;
    EXPECT_EQ(local_da4, tt110_tu2_da4_address());
    EXPECT_EQ(10 + 20 + 30 + 40 + 50 + 60 + 70 + 80, tt110_tu2_da8_sum());
    EXPECT_EQ(10 + 20 + 30 + 40 + 50 + 60 + 70 + 80, (tt110_da8<10, 20, 30>::sum));
}

// CONTRACT: type_traits:B25
// CONTRACT: type_traits:B27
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

// CONTRACT: type_traits:A26
// CONTRACT: type_traits:B26
// CONTRACT: type_traits:B27
// CONTRACT: type_traits:B28
// CONTRACT: type_traits:B29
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
