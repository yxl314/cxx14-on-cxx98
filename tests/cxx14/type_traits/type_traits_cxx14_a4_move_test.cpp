// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support_strict_checks.hpp"

namespace
{

struct a4_move_only
{
  a4_move_only() {}
  a4_move_only(a4_move_only&&) {}
  a4_move_only& operator=(a4_move_only&&) { return *this; }
  a4_move_only(const a4_move_only&) = delete;
  a4_move_only& operator=(const a4_move_only&) = delete;
};

struct a4_noexcept_move_only
{
  a4_noexcept_move_only() {}
  a4_noexcept_move_only(a4_noexcept_move_only&&) noexcept {}
  a4_noexcept_move_only& operator=(a4_noexcept_move_only&&) noexcept
  {
    return *this;
  }
  a4_noexcept_move_only(const a4_noexcept_move_only&) = delete;
  a4_noexcept_move_only& operator=(const a4_noexcept_move_only&) = delete;
};

struct a4_throw_move_only
{
  a4_throw_move_only() {}
  a4_throw_move_only(a4_throw_move_only&&) noexcept(false) {}
  a4_throw_move_only& operator=(a4_throw_move_only&&) noexcept(false)
  {
    return *this;
  }
  a4_throw_move_only(const a4_throw_move_only&) = delete;
  a4_throw_move_only& operator=(const a4_throw_move_only&) = delete;
};

struct a4_copy_only
{
  a4_copy_only() {}
  a4_copy_only(const a4_copy_only&) {}
  a4_copy_only& operator=(const a4_copy_only&) { return *this; }
};

struct a4_noexcept_copy
{
  a4_noexcept_copy() {}
  a4_noexcept_copy(const a4_noexcept_copy&) noexcept {}
  a4_noexcept_copy& operator=(const a4_noexcept_copy&) noexcept
  {
    return *this;
  }
};

}

static_assert(
    ::cxx14::is_move_constructible<a4_move_only>::value
        == ::cxx14::is_constructible<a4_move_only, a4_move_only&&>::value,
    "is_move_constructible 必须按 is_constructible<T, T&&> 定义");
static_assert(
    ::cxx14::is_move_constructible<a4_noexcept_move_only>::value
        == ::cxx14::is_constructible<a4_noexcept_move_only,
                                     a4_noexcept_move_only&&>::value,
    "is_move_constructible 定义等价（noexcept move）");
static_assert(
    ::cxx14::is_move_assignable<a4_move_only>::value
        == ::cxx14::is_assignable<a4_move_only&, a4_move_only&&>::value,
    "is_move_assignable 必须按 is_assignable<T&, T&&> 定义");
static_assert(
    ::cxx14::is_nothrow_move_constructible<a4_noexcept_move_only>::value
        == ::cxx14::is_nothrow_constructible<a4_noexcept_move_only,
                                             a4_noexcept_move_only&&>::value,
    "is_nothrow_move_constructible 定义等价");
static_assert(
    ::cxx14::is_nothrow_move_assignable<a4_noexcept_move_only>::value
        == ::cxx14::is_nothrow_assignable<a4_noexcept_move_only&,
                                          a4_noexcept_move_only&&>::value,
    "is_nothrow_move_assignable 定义等价");

STRICT_VALUE_EQ(is_move_constructible,
                        a4_move_only);
STRICT_VALUE_EQ(is_move_constructible,
                        a4_noexcept_move_only);
STRICT_VALUE_EQ(is_move_constructible,
                        a4_throw_move_only);
STRICT_VALUE_EQ(is_move_constructible,
                        a4_copy_only);
STRICT_VALUE_EQ(is_move_assignable,
                        a4_move_only);
STRICT_VALUE_EQ(is_move_assignable,
                        a4_noexcept_move_only);
STRICT_VALUE_EQ(is_move_assignable,
                        a4_copy_only);
STRICT_VALUE_EQ(is_move_constructible,
                        int);

STRICT_VALUE_EQ(is_copy_constructible,
                        int&&);
STRICT_VALUE_EQ(is_copy_constructible,
                        const int&);
STRICT_VALUE_EQ(is_copy_constructible,
                        int&);
STRICT_VALUE_EQ(is_copy_constructible,
                        const int&&);
STRICT_VALUE_EQ(is_copy_constructible,
                        volatile int&);
STRICT_VALUE_EQ(is_copy_assignable,
                        int&&);
STRICT_VALUE_EQ(is_copy_assignable,
                        const int&);
STRICT_VALUE_EQ(is_copy_assignable,
                        int&);
STRICT_VALUE_EQ(is_copy_assignable,
                        const int&&);
STRICT_VALUE_EQ(is_copy_assignable,
                        volatile int&);
STRICT_VALUE_EQ(is_assignable,
                        a4_move_only&, a4_move_only&&);

STRICT_VALUE_EQ(is_nothrow_move_constructible, a4_move_only);
STRICT_VALUE_EQ(is_nothrow_move_constructible, a4_noexcept_move_only);
STRICT_VALUE_EQ(is_nothrow_move_constructible, a4_throw_move_only);
STRICT_VALUE_EQ(is_nothrow_move_assignable, a4_noexcept_move_only);
STRICT_VALUE_EQ(is_nothrow_move_assignable, a4_throw_move_only);
STRICT_VALUE_EQ(is_nothrow_move_constructible, a4_noexcept_copy);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a4_noexcept_move_only, a4_noexcept_move_only&&);
STRICT_VALUE_EQ(is_nothrow_assignable,
                        a4_noexcept_move_only&, a4_noexcept_move_only&&);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a4_throw_move_only, a4_throw_move_only&&);

TEST(TypeTraitsCxx14A4, MoveOnlyTypesAreMovable)
{
  EXPECT_TRUE(cxx14::is_move_constructible<a4_move_only>::value);
  EXPECT_TRUE(cxx14::is_move_assignable<a4_move_only>::value);
  EXPECT_TRUE((cxx14::is_constructible<a4_move_only, a4_move_only&&>::value));
}

TEST(TypeTraitsCxx14A4, NoexceptMoveFamily)
{
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<
              a4_noexcept_move_only>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_assignable<a4_noexcept_move_only>::value);
  EXPECT_FALSE(cxx14::is_nothrow_move_constructible<a4_throw_move_only>::value);
  EXPECT_FALSE(cxx14::is_nothrow_move_assignable<a4_throw_move_only>::value);
}

TEST(TypeTraitsCxx14A4, CopyOnlyTypesRemainMovableViaCopy)
{
  EXPECT_TRUE(cxx14::is_move_constructible<a4_copy_only>::value);
  EXPECT_TRUE(cxx14::is_move_assignable<a4_copy_only>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<a4_noexcept_copy>::value);
}
