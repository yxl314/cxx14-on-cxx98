// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

namespace
{

struct NoThrowTarget
{
  NoThrowTarget() noexcept {}
  NoThrowTarget(int) noexcept {}
  NoThrowTarget(int, int) noexcept {}
  NoThrowTarget(int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int, int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int, int, int, int, int) noexcept {}
};

struct ThrowTarget
{
  ThrowTarget() { throw 0; }
  ThrowTarget(int) { throw 1; }
  ThrowTarget(int, int) { throw 2; }
  ThrowTarget(int, int, int) { throw 3; }
  ThrowTarget(int, int, int, int) { throw 4; }
  ThrowTarget(int, int, int, int, int) { throw 5; }
  ThrowTarget(int, int, int, int, int, int) { throw 6; }
  ThrowTarget(int, int, int, int, int, int, int) { throw 7; }
  ThrowTarget(int, int, int, int, int, int, int, int) { throw 8; }
};

struct Payload
{
  Payload() : value(0) {}
  int value;
};

struct NoThrowTagConsumer
{
  explicit NoThrowTagConsumer(const cxx14::tag<Payload>&) noexcept {}
};

struct ThrowTagConsumer
{
  explicit ThrowTagConsumer(const cxx14::tag<Payload>&) { throw 7; }
};

typedef cxx14::typelist<cxx14::tag<Payload> > tag_list;
typedef CXX14_TYPELIST_2(int, char) type_list2;
typedef cxx14::variadic::construct<NoThrowTagConsumer, tag_list> nothrow_tag_construct;
typedef cxx14::variadic::construct<ThrowTagConsumer, tag_list> throw_tag_construct;

alignas(16) unsigned char g_storage[64];

#define VARIADIC_CHECK_ROW0(TL)                                                \
  static_assert(                                                               \
    !noexcept(::cxx14::variadic::construct<NoThrowTarget, TL>::apply()),       \
    "apply() 无规范：new 分配可抛 → noexcept 必须为 false");                   \
  static_assert(                                                               \
    !noexcept(::cxx14::variadic::construct<ThrowTarget, TL>::apply()),         \
    "apply() 无规范：new 分配可抛 → noexcept 必须为 false");                   \
  static_assert(                                                               \
    !noexcept(::cxx14::variadic::construct<NoThrowTarget, TL>::in_place(       \
      g_storage)),                                                             \
    "in_place() 保守无规范（B-1）：不抛目标也恒 false");                       \
  static_assert(                                                               \
    !noexcept(::cxx14::variadic::construct<ThrowTarget, TL>::in_place(         \
      g_storage)),                                                             \
    "in_place() 无规范：可抛目标恒 false（与 placement-new 等价）");           \
  static_assert(                                                               \
    ::std::is_nothrow_default_constructible<NoThrowTarget>::value,             \
    "placement-new 条件 noexcept 基准：不抛目标应为 true");                    \
  static_assert(                                                               \
    !::std::is_nothrow_default_constructible<ThrowTarget>::value,              \
    "placement-new 条件 noexcept 基准：可抛目标应为 false")

#define VARIADIC_CHECK_TRAITS0                                                 \
  static_assert(                                                               \
    ::std::is_nothrow_default_constructible<NoThrowTarget>::value,             \
    "条件 noexcept 基准：不抛目标应 nothrow");                                 \
  static_assert(                                                               \
    !::std::is_nothrow_default_constructible<ThrowTarget>::value,              \
    "条件 noexcept 基准：可抛目标应非 nothrow")

#define VARIADIC_CHECK_ROW(TL, ...)                                            \
  static_assert(                                                               \
    !noexcept(::cxx14::variadic::construct<NoThrowTarget, TL>::apply(          \
      __VA_ARGS__)),                                                           \
    "apply 无规范：new 分配可抛 → noexcept 必须为 false");                     \
  static_assert(                                                               \
    !noexcept(::cxx14::variadic::construct<ThrowTarget, TL>::apply(            \
      __VA_ARGS__)),                                                           \
    "apply 无规范：new 分配可抛 → noexcept 必须为 false");                     \
  static_assert(                                                               \
    !noexcept(::cxx14::variadic::construct<NoThrowTarget, TL>::in_place(       \
      g_storage, __VA_ARGS__)),                                                \
    "in_place 保守无规范（B-1）：不抛目标也恒 false");                         \
  static_assert(                                                               \
    !noexcept(::cxx14::variadic::construct<ThrowTarget, TL>::in_place(         \
      g_storage, __VA_ARGS__)),                                                \
    "in_place 无规范：可抛目标恒 false（与 placement-new 等价）")

#define VARIADIC_CHECK_TRAITS(...)                                             \
  static_assert(                                                               \
    ::std::is_nothrow_constructible<NoThrowTarget, __VA_ARGS__>::value,        \
    "条件 noexcept 基准：不抛目标应 nothrow");                                 \
  static_assert(                                                               \
    !::std::is_nothrow_constructible<ThrowTarget, __VA_ARGS__>::value,         \
    "条件 noexcept 基准：可抛目标应非 nothrow")

VARIADIC_CHECK_ROW0(cxx14::null_type);
VARIADIC_CHECK_TRAITS0;

VARIADIC_CHECK_ROW(CXX14_TYPELIST_1(int), 1);
VARIADIC_CHECK_TRAITS(int);

VARIADIC_CHECK_ROW(CXX14_TYPELIST_2(int, int), 1, 2);
VARIADIC_CHECK_TRAITS(int, int);

VARIADIC_CHECK_ROW(CXX14_TYPELIST_3(int, int, int), 1, 2, 3);
VARIADIC_CHECK_TRAITS(int, int, int);

VARIADIC_CHECK_ROW(CXX14_TYPELIST_4(int, int, int, int), 1, 2, 3, 4);
VARIADIC_CHECK_TRAITS(int, int, int, int);

VARIADIC_CHECK_ROW(CXX14_TYPELIST_5(int, int, int, int, int), 1, 2, 3, 4, 5);
VARIADIC_CHECK_TRAITS(int, int, int, int, int);

VARIADIC_CHECK_ROW(CXX14_TYPELIST_6(int, int, int, int, int, int), 1, 2, 3, 4, 5,
                   6);
VARIADIC_CHECK_TRAITS(int, int, int, int, int, int);

VARIADIC_CHECK_ROW(CXX14_TYPELIST_7(int, int, int, int, int, int, int), 1, 2, 3,
                   4, 5, 6, 7);
VARIADIC_CHECK_TRAITS(int, int, int, int, int, int, int);

VARIADIC_CHECK_ROW(CXX14_TYPELIST_8(int, int, int, int, int, int, int, int), 1, 2,
                   3, 4, 5, 6, 7, 8);
VARIADIC_CHECK_TRAITS(int, int, int, int, int, int, int, int);

static_assert(
  !noexcept(::cxx14::variadic::construct<NoThrowTarget,
                                         CXX14_TYPELIST_1(int)>::apply(
    ::std::declval<int&>())),
  "apply 左值族无规范 → noexcept 必须为 false");
static_assert(
  !noexcept(::cxx14::variadic::construct<NoThrowTarget,
                                         CXX14_TYPELIST_1(int)>::in_place(
    g_storage, ::std::declval<int&>())),
  "in_place 左值族保守无规范（B-1）→ noexcept 必须为 false");
static_assert(
  !noexcept(::cxx14::variadic::construct<ThrowTarget,
                                         CXX14_TYPELIST_1(int)>::apply(
    ::std::declval<int&>())),
  "apply 左值族无规范 → noexcept 必须为 false");
static_assert(
  !noexcept(::cxx14::variadic::construct<ThrowTarget,
                                         CXX14_TYPELIST_1(int)>::in_place(
    g_storage, ::std::declval<int&>())),
  "in_place 左值族无规范：可抛目标恒 false");
static_assert(::std::is_nothrow_constructible<NoThrowTarget, int&>::value,
              "条件 noexcept 基准：不抛目标的 int& 构造应 nothrow");
static_assert(!::std::is_nothrow_constructible<ThrowTarget, int&>::value,
              "条件 noexcept 基准：可抛目标的 int& 构造应非 nothrow");

static_assert(
  !noexcept(nothrow_tag_construct::apply(::std::declval<cxx14::tag<Payload> >())),
  "tag apply 无规范 → noexcept 必须为 false");
static_assert(
  !noexcept(nothrow_tag_construct::in_place(g_storage,
                                            ::std::declval<cxx14::tag<Payload> >())),
  "tag in_place 保守无规范（B-1）→ noexcept 必须为 false");
static_assert(
  !noexcept(throw_tag_construct::apply(::std::declval<cxx14::tag<Payload> >())),
  "tag apply 无规范 → noexcept 必须为 false");
static_assert(
  !noexcept(throw_tag_construct::in_place(g_storage,
                                          ::std::declval<cxx14::tag<Payload> >())),
  "tag in_place 无规范：可抛目标恒 false");
static_assert(
  ::std::is_nothrow_constructible<NoThrowTagConsumer, cxx14::tag<Payload> >::value,
  "条件 noexcept 基准：不抛 tag 目标应 nothrow");
static_assert(
  !::std::is_nothrow_constructible<ThrowTagConsumer, cxx14::tag<Payload> >::value,
  "条件 noexcept 基准：可抛 tag 目标应非 nothrow");

static_assert(noexcept(cxx14::tuple_size<type_list2>::value),
              "tuple_size 元常量表达式恒不抛");
static_assert(noexcept(cxx14::contains<type_list2, char>::value),
              "contains 元常量表达式恒不抛");
static_assert(noexcept(cxx14::index_of<type_list2, char>::value),
              "index_of 命中元常量表达式恒不抛");
static_assert(noexcept(cxx14::index_of<type_list2, long>::value),
              "index_of 未命中哨兵元常量表达式恒不抛");
static_assert(::std::is_empty<cxx14::null_type>::value,
              "null_type 为无运行期成员的空类型");
static_assert(::std::is_empty<type_list2>::value,
              "typelist 为无运行期成员的空类型");
static_assert(::std::is_same<CXX14_TYPELIST(int, char), type_list2>::value,
              "CXX14_TYPELIST(...) 仅生成类型表（纯类型层）");

}

TEST(VariadicCxx14Noexcept, ConstructEntryPointsArePotentiallyThrowing)
{
  typedef cxx14::variadic::construct<NoThrowTarget, CXX14_TYPELIST_1(int)>
    no_throw_construct;
  typedef cxx14::variadic::construct<ThrowTarget, CXX14_TYPELIST_1(int)>
    throw_construct;

  EXPECT_FALSE(noexcept(no_throw_construct::apply(1)));
  EXPECT_FALSE(noexcept(no_throw_construct::in_place(g_storage, 1)));
  EXPECT_TRUE(noexcept(NoThrowTarget(1)));
  EXPECT_FALSE(noexcept(ThrowTarget(1)));
  EXPECT_TRUE((::std::is_nothrow_constructible<NoThrowTarget, int>::value));
  EXPECT_FALSE((::std::is_nothrow_constructible<ThrowTarget, int>::value));

  EXPECT_THROW(throw_construct::apply(1), int);
  EXPECT_THROW(throw_construct::in_place(g_storage, 1), int);

  Payload payload;
  EXPECT_FALSE(
    noexcept(throw_tag_construct::apply(cxx14::move(payload))));
  EXPECT_THROW(throw_tag_construct::apply(cxx14::move(payload)), int);
  EXPECT_THROW(throw_tag_construct::in_place(g_storage, cxx14::move(payload)), int);
}
