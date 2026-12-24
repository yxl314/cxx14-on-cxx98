// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式 · 1.1.10 类型/成员/模板属性复核：
// trivially 默认构造族与宿主 std 对拍（BUG-TT-018 回归）。
//
// 属性族 / 契约：`docs/test-contract/type_traits.md` §1 B02（is_trivially_constructible）、
// B05（is_trivially_default_constructible）、B08/B11（trivially copy/move constructible）、
// B14/B17/B20（trivially assignable 族）、B23（is_trivially_destructible）、
// B25（is_trivial）、B26（is_trivially_copyable）、B27（is_standard_layout）、
// B40（C++98 档 0 元内建保守近似边界）；§7 #26。
//
// 口径：
// - C++14 标准模式（-std=c++14）下 GCC 5+ 的 0 元平凡构造内建安全：GCC 6.4 的
//   std::is_trivially_default_constructible 直接由 __is_trivially_constructible(T)
//   给出（third_party/gcc-6.4/include/c++/6/type_traits:1358-1368）。1.1.10 修复
//   前本库在 GCC 标准模式仍把 0 元内建排除在安全档之外，凡「平凡默认构造 +
//   __is_trivial 为 false（用户自定义拷贝/赋值/析构）」的类被误判 false
//   （BUG-TT-018；修复前 GCC C++14 档探针 6 项失配，修复后 1174 项 0 失配）。
// - 本文件用共享夹具（support_property_fixtures.hpp）：先以 STRICT_VALUE_EQ 与
//   宿主 std 逐值对拍（编译期静态断言），再对标准强制可观察值做绝对断言。
// - 实现/内建口径相关的夹具（DeletedDefault 的 __is_trivial、UserDtorOnly /
//   DefaultedDefaultAndUserDtor 的 0 元内建、FinalPoly 的多态平凡性）只做对拍，
//   不写绝对值断言（GCC 与 Clang 的 __is_trivial 对 deleted 默认构造即不同）。
// - 不写条件编译分支/平台宏；std 仅作 C++14 强制语义 oracle。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <type_traits>

#include "support_property_fixtures.hpp"
#include "support_strict_checks.hpp"

namespace
{

/* 13 项平凡/标准布局相关 trait × 共享夹具：cxx14 与宿主 std 逐值一致。 */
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

/* 标准强制可观察值（C++14 [meta.unary.prop] / [class.ctor] / [class.prop]）：
 * 默认构造平凡性、is_trivial、is_trivially_copyable 的绝对断言。 */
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

/* BUG-TT-018 回归核心：__is_trivial 为 false 但默认构造平凡。 */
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

/* 无默认构造 / deleted 默认构造：不满足 is_constructible -> 平凡构造为 false。 */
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

/* SFINAE 分派：以 is_trivially_default_constructible 做 enable_if 重载决议。 */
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

/* SFINAE 分派：1 元形态 is_trivially_constructible<T, T&>（拷贝构造形态）。 */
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

// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B05
// CONTRACT: type_traits:B08
// CONTRACT: type_traits:B11
// CONTRACT: type_traits:B14
// CONTRACT: type_traits:B17
// CONTRACT: type_traits:B20
// CONTRACT: type_traits:B23
// CONTRACT: type_traits:B25
// CONTRACT: type_traits:B26
// CONTRACT: type_traits:B27
// CONTRACT: type_traits:B40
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

// CONTRACT: type_traits:B05
// CONTRACT: type_traits:B25
// CONTRACT: type_traits:B26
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

// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B05
// CONTRACT: type_traits:B40
TEST(TypeTraitsCxx14TriviallyDefaultParity, ZeroArgConstructibleFormsAgree)
{
    typedef tt110_fixtures::DefaultedDefaultWithUserCopy CopyOnly;
    typedef tt110_fixtures::DefaultedDefaultWithUserCopyAssign CopyAssign;
    typedef tt110_fixtures::ImplicitDefaultWithUserCopyAssign ImplicitCopyAssign;

    /* 0 元 is_trivially_constructible<T> 与 is_trivially_default_constructible<T>
     * 在 C++14 标准模式下必须是同一值（同走 __is_trivially_constructible(T)）。 */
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

// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B05
TEST(TypeTraitsCxx14TriviallyDefaultParity, SfinaeDispatchUsesTriviallyDefaultConstructible)
{
    EXPECT_EQ(1, (tt110_trivial_default_dispatch<tt110_fixtures::DefaultedDefaultWithUserCopy>(0)));
    EXPECT_EQ(1, (tt110_trivial_default_dispatch<tt110_fixtures::ImplicitTriv>(0)));
    EXPECT_EQ(0, (tt110_trivial_default_dispatch<tt110_fixtures::DeletedDefault>(0)));
    EXPECT_EQ(0, (tt110_trivial_default_dispatch<tt110_fixtures::UserCopyCtorOnly>(0)));
    EXPECT_EQ(0, (tt110_trivial_copy_dispatch<tt110_fixtures::DefaultedDefaultWithUserCopy>(0)));
    EXPECT_EQ(1, (tt110_trivial_copy_dispatch<tt110_fixtures::ImplicitTriv>(0)));
}

// CONTRACT: type_traits:A29
// CONTRACT: type_traits:A30
// CONTRACT: type_traits:A31
// CONTRACT: type_traits:A26
// CONTRACT: type_traits:B27
// CONTRACT: type_traits:B28
// CONTRACT: type_traits:B29
TEST(TypeTraitsCxx14TriviallyDefaultParity, TypeMembersAndFinalUserTypes)
{
    /* 公开 trait 的类型成员（C++14 类型/成员属性轴）。 */
    ::cxx14::is_trivial<tt110_fixtures::ImplicitTriv>::type t = ::cxx14::integral_constant<bool, true>();
    EXPECT_TRUE((t.value));
    EXPECT_TRUE((::cxx14::true_type::value));
    EXPECT_FALSE((::cxx14::false_type::value));
    EXPECT_TRUE((::cxx14::integral_constant<int, 7>::value == 7));
    EXPECT_EQ(7, (::cxx14::integral_constant<int, 7>::value));
    EXPECT_TRUE((::cxx14::is_same<::cxx14::is_trivial<tt110_fixtures::ImplicitTriv>::value_type,
                                  bool>::value));
    EXPECT_EQ((sizeof(::cxx14::integral_constant<int, 7>::value)), sizeof(int));

    /* final 用户类型：多态/平凡性/虚析构（1.1.10 C 轴 final 类型作实参）。 */
    EXPECT_TRUE((::cxx14::is_polymorphic<tt110_fixtures::FinalPoly>::value));
    EXPECT_TRUE((::cxx14::has_virtual_destructor<tt110_fixtures::FinalPoly>::value));
    EXPECT_FALSE((::cxx14::is_trivially_copyable<tt110_fixtures::FinalPoly>::value));
    EXPECT_FALSE((::cxx14::is_trivial<tt110_fixtures::FinalPoly>::value));
    EXPECT_FALSE((::cxx14::is_polymorphic<tt110_fixtures::FinalTriv>::value));
    EXPECT_FALSE((::cxx14::has_virtual_destructor<tt110_fixtures::FinalTriv>::value));
    EXPECT_TRUE((::cxx14::is_standard_layout<tt110_fixtures::FinalTriv>::value));
}

}  // namespace
