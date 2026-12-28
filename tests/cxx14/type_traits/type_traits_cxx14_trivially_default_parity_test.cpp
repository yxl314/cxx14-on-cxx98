// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <type_traits>

#include "support_property_fixtures.hpp"
#include "support_strict_checks.hpp"

namespace
{

#define TT110_PARITY_13(FIXTURE)                                               \
    STRICT_VALUE_EQ(is_trivially_default_constructible, FIXTURE);              \
    STRICT_VALUE_EQ(is_trivially_constructible, FIXTURE);                      \
    STRICT_VALUE_EQ(is_trivially_copy_constructible, FIXTURE);                 \
    STRICT_VALUE_EQ(is_trivially_move_constructible, FIXTURE);                 \
    STRICT_VALUE_EQ(is_trivially_copy_assignable, FIXTURE);                    \
    STRICT_VALUE_EQ(is_trivially_move_assignable, FIXTURE);                    \
    STRICT_VALUE_EQ(is_trivially_destructible, FIXTURE);                       \
    STRICT_VALUE_EQ(is_trivial, FIXTURE);                                      \
    STRICT_VALUE_EQ(is_trivially_copyable, FIXTURE);                           \
    STRICT_VALUE_EQ(is_standard_layout, FIXTURE);                              \
    STRICT_VALUE_EQ(is_default_constructible, FIXTURE);                        \
    STRICT_VALUE_EQ(is_constructible, FIXTURE);                                \
    STRICT_VALUE_EQ(is_destructible, FIXTURE)

TT110_PARITY_13(tt110_fixtures::ImplicitTriv);
TT110_PARITY_13(tt110_fixtures::DefaultedDefault);
TT110_PARITY_13(tt110_fixtures::Aggregate2);
TT110_PARITY_13(tt110_fixtures::DefaultedDefaultWithUserCopy);
TT110_PARITY_13(tt110_fixtures::DefaultedDefaultWithUserCopyAssign);
TT110_PARITY_13(tt110_fixtures::ImplicitDefaultWithUserCopyAssign);
TT110_PARITY_13(tt110_fixtures::UserCopyCtorOnly);
TT110_PARITY_13(tt110_fixtures::DeletedDefault);
TT110_PARITY_13(tt110_fixtures::UserDtorOnly);
TT110_PARITY_13(tt110_fixtures::DefaultedDefaultAndUserDtor);
TT110_PARITY_13(tt110_fixtures::FinalTriv);
TT110_PARITY_13(tt110_fixtures::FinalPoly);

#undef TT110_PARITY_13

static_assert(::cxx14::is_trivial<tt110_fixtures::ImplicitTriv>::value,
              "空类必须 is_trivial");
static_assert(::cxx14::is_trivially_default_constructible<tt110_fixtures::ImplicitTriv>::value,
              "空类必须平凡默认构造");
static_assert(::cxx14::is_trivially_default_constructible<tt110_fixtures::DefaultedDefault>::value,
              "显式 defaulted 默认构造类必须平凡默认构造");
static_assert(::cxx14::is_trivial<tt110_fixtures::Aggregate2>::value,
              "聚合体必须 is_trivial");
static_assert(::cxx14::is_trivially_default_constructible<tt110_fixtures::Aggregate2>::value,
              "聚合体必须平凡默认构造");
static_assert(::cxx14::is_trivially_default_constructible<tt110_fixtures::FinalTriv>::value,
              "final 平凡类必须平凡默认构造");
static_assert(::cxx14::is_trivially_copyable<tt110_fixtures::FinalTriv>::value,
              "final 平凡类必须可平凡拷贝");

static_assert(::cxx14::is_trivially_default_constructible<
                  tt110_fixtures::DefaultedDefaultWithUserCopy>::value,
              "defaulted 默认构造 + 用户拷贝构造必须平凡默认构造");
static_assert(::cxx14::is_trivially_constructible<
                  tt110_fixtures::DefaultedDefaultWithUserCopy>::value,
              "0 元 is_trivially_constructible 必须与 default 形态一致");
static_assert(!::cxx14::is_trivial<tt110_fixtures::DefaultedDefaultWithUserCopy>::value,
              "用户拷贝构造使 is_trivial 为 false");
static_assert(!::cxx14::is_trivially_copyable<
                  tt110_fixtures::DefaultedDefaultWithUserCopy>::value,
              "用户拷贝构造使 is_trivially_copyable 为 false");
static_assert(::cxx14::is_trivially_default_constructible<
                  tt110_fixtures::DefaultedDefaultWithUserCopyAssign>::value,
              "defaulted 默认构造 + 用户拷贝赋值必须平凡默认构造");
static_assert(!::cxx14::is_trivial<
                  tt110_fixtures::DefaultedDefaultWithUserCopyAssign>::value,
              "用户拷贝赋值使 is_trivial 为 false");
static_assert(!::cxx14::is_trivially_copyable<
                  tt110_fixtures::DefaultedDefaultWithUserCopyAssign>::value,
              "用户拷贝赋值使 is_trivially_copyable 为 false");
static_assert(::cxx14::is_trivially_default_constructible<
                  tt110_fixtures::ImplicitDefaultWithUserCopyAssign>::value,
              "隐式平凡默认构造 + 用户拷贝赋值必须平凡默认构造");
static_assert(!::cxx14::is_trivial<
                  tt110_fixtures::ImplicitDefaultWithUserCopyAssign>::value,
              "用户拷贝赋值使 is_trivial 为 false");
static_assert(!::cxx14::is_trivially_copyable<
                  tt110_fixtures::ImplicitDefaultWithUserCopyAssign>::value,
              "用户拷贝赋值使 is_trivially_copyable 为 false");

static_assert(!::cxx14::is_default_constructible<tt110_fixtures::DeletedDefault>::value,
              "deleted 默认构造不可默认构造");
static_assert(!::cxx14::is_trivially_default_constructible<
                  tt110_fixtures::DeletedDefault>::value,
              "deleted 默认构造不平凡默认构造");
static_assert(!::cxx14::is_default_constructible<tt110_fixtures::UserCopyCtorOnly>::value,
              "用户拷贝构造抑制隐式默认构造");
static_assert(!::cxx14::is_trivially_default_constructible<
                  tt110_fixtures::UserCopyCtorOnly>::value,
              "无默认构造 -> 不平凡默认构造");
static_assert(!::cxx14::is_trivially_copyable<tt110_fixtures::UserCopyCtorOnly>::value,
              "用户拷贝构造使 is_trivially_copyable 为 false");

template <typename T>
typename ::std::enable_if<::cxx14::is_trivially_default_constructible<T>::value, int>::type
tt110_trivial_default_dispatch(int)
{
    return 1;
}

template <typename T>
typename ::std::enable_if<!::cxx14::is_trivially_default_constructible<T>::value, int>::type
tt110_trivial_default_dispatch(int)
{
    return 0;
}

template <typename T>
typename ::std::enable_if<::cxx14::is_trivially_constructible<T, T&>::value, int>::type
tt110_trivial_copy_dispatch(int)
{
    return 1;
}

template <typename T>
typename ::std::enable_if<!::cxx14::is_trivially_constructible<T, T&>::value, int>::type
tt110_trivial_copy_dispatch(int)
{
    return 0;
}

TEST(TypeTraitsCxx14TriviallyDefaultParity, FixturesMatchHostStd)
{
    EXPECT_TRUE((::cxx14::is_trivially_default_constructible<
                    tt110_fixtures::DefaultedDefaultWithUserCopy>::value));
    EXPECT_TRUE((::cxx14::is_trivially_default_constructible<
                    tt110_fixtures::DefaultedDefaultWithUserCopyAssign>::value));
    EXPECT_TRUE((::cxx14::is_trivially_default_constructible<
                    tt110_fixtures::ImplicitDefaultWithUserCopyAssign>::value));
    EXPECT_TRUE((::cxx14::is_trivially_constructible<
                    tt110_fixtures::DefaultedDefaultWithUserCopy>::value));
    EXPECT_TRUE((::cxx14::is_trivially_constructible<
                    tt110_fixtures::ImplicitDefaultWithUserCopyAssign>::value));
    EXPECT_FALSE((::cxx14::is_trivially_default_constructible<
                     tt110_fixtures::DeletedDefault>::value));
    EXPECT_FALSE((::cxx14::is_trivial<
                     tt110_fixtures::DefaultedDefaultWithUserCopy>::value));
    EXPECT_TRUE((::cxx14::is_trivially_copyable<tt110_fixtures::Aggregate2>::value));
}

TEST(TypeTraitsCxx14TriviallyDefaultParity, StandardForcedValuesForDefaultedFixtures)
{
    EXPECT_TRUE((::cxx14::is_trivial<tt110_fixtures::ImplicitTriv>::value));
    EXPECT_TRUE((::cxx14::is_trivially_copyable<tt110_fixtures::Aggregate2>::value));
    EXPECT_TRUE((::cxx14::is_trivially_copyable<tt110_fixtures::FinalTriv>::value));
    EXPECT_TRUE((::cxx14::is_trivially_default_constructible<
                    tt110_fixtures::DefaultedDefault>::value));
    EXPECT_FALSE((::cxx14::is_trivial<
                     tt110_fixtures::DefaultedDefaultWithUserCopyAssign>::value));
    EXPECT_FALSE((::cxx14::is_trivially_copyable<
                     tt110_fixtures::ImplicitDefaultWithUserCopyAssign>::value));
    EXPECT_FALSE((::cxx14::is_default_constructible<tt110_fixtures::UserCopyCtorOnly>::value));
    EXPECT_FALSE((::cxx14::is_trivially_default_constructible<
                     tt110_fixtures::UserCopyCtorOnly>::value));
}

TEST(TypeTraitsCxx14TriviallyDefaultParity, ZeroArgConstructibleFormsAgree)
{
    typedef tt110_fixtures::DefaultedDefaultWithUserCopy CopyOnly;
    typedef tt110_fixtures::DefaultedDefaultWithUserCopyAssign CopyAssign;
    typedef tt110_fixtures::ImplicitDefaultWithUserCopyAssign ImplicitCopyAssign;

    EXPECT_EQ((::cxx14::is_trivially_constructible<CopyOnly>::value),
              (::cxx14::is_trivially_default_constructible<CopyOnly>::value));
    EXPECT_EQ((::cxx14::is_trivially_constructible<CopyAssign>::value),
              (::cxx14::is_trivially_default_constructible<CopyAssign>::value));
    EXPECT_EQ((::cxx14::is_trivially_constructible<ImplicitCopyAssign>::value),
              (::cxx14::is_trivially_default_constructible<ImplicitCopyAssign>::value));
    EXPECT_TRUE((::cxx14::is_trivially_constructible<CopyOnly>::value));
    EXPECT_TRUE((::cxx14::is_trivially_constructible<CopyAssign>::value));
    EXPECT_TRUE((::cxx14::is_trivially_constructible<ImplicitCopyAssign>::value));
}

TEST(TypeTraitsCxx14TriviallyDefaultParity, SfinaeDispatchUsesTriviallyDefaultConstructible)
{
    EXPECT_EQ(1, (tt110_trivial_default_dispatch<tt110_fixtures::DefaultedDefaultWithUserCopy>(0)));
    EXPECT_EQ(1, (tt110_trivial_default_dispatch<tt110_fixtures::ImplicitTriv>(0)));
    EXPECT_EQ(0, (tt110_trivial_default_dispatch<tt110_fixtures::DeletedDefault>(0)));
    EXPECT_EQ(0, (tt110_trivial_default_dispatch<tt110_fixtures::UserCopyCtorOnly>(0)));
    EXPECT_EQ(0, (tt110_trivial_copy_dispatch<tt110_fixtures::DefaultedDefaultWithUserCopy>(0)));
    EXPECT_EQ(1, (tt110_trivial_copy_dispatch<tt110_fixtures::ImplicitTriv>(0)));
}

TEST(TypeTraitsCxx14TriviallyDefaultParity, TypeMembersAndFinalUserTypes)
{
    ::cxx14::is_trivial<tt110_fixtures::ImplicitTriv>::type t = ::cxx14::integral_constant<bool, true>();
    EXPECT_TRUE((t.value));
    EXPECT_TRUE((::cxx14::true_type::value));
    EXPECT_FALSE((::cxx14::false_type::value));
    EXPECT_TRUE((::cxx14::integral_constant<int, 7>::value == 7));
    EXPECT_EQ(7, (::cxx14::integral_constant<int, 7>::value));
    EXPECT_TRUE((::cxx14::is_same<::cxx14::is_trivial<tt110_fixtures::ImplicitTriv>::value_type,
                                  bool>::value));
    EXPECT_EQ((sizeof(::cxx14::integral_constant<int, 7>::value)), sizeof(int));

    EXPECT_TRUE((::cxx14::is_polymorphic<tt110_fixtures::FinalPoly>::value));
    EXPECT_TRUE((::cxx14::has_virtual_destructor<tt110_fixtures::FinalPoly>::value));
    EXPECT_FALSE((::cxx14::is_trivially_copyable<tt110_fixtures::FinalPoly>::value));
    EXPECT_FALSE((::cxx14::is_trivial<tt110_fixtures::FinalPoly>::value));
    EXPECT_FALSE((::cxx14::is_polymorphic<tt110_fixtures::FinalTriv>::value));
    EXPECT_FALSE((::cxx14::has_virtual_destructor<tt110_fixtures::FinalTriv>::value));
    EXPECT_TRUE((::cxx14::is_standard_layout<tt110_fixtures::FinalTriv>::value));
}

}
