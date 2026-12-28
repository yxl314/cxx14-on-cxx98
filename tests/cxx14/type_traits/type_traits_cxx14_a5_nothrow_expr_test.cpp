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

struct a5_plain
{
};

struct a5_nothrow_default
{
  a5_nothrow_default() noexcept {}
};

struct a5_throw_default
{
  a5_throw_default() noexcept(false) {}
};

struct a5_nothrow_copy
{
  a5_nothrow_copy() noexcept {}
  a5_nothrow_copy(const a5_nothrow_copy&) noexcept {}
  a5_nothrow_copy& operator=(const a5_nothrow_copy&) noexcept
  {
    return *this;
  }
};

struct a5_throw_copy
{
  a5_throw_copy() noexcept {}
  a5_throw_copy(const a5_throw_copy&) noexcept(false) {}
  a5_throw_copy& operator=(const a5_throw_copy&) noexcept(false)
  {
    return *this;
  }
};

struct a5_noexcept_move_only
{
  a5_noexcept_move_only() noexcept {}
  a5_noexcept_move_only(a5_noexcept_move_only&&) noexcept {}
  a5_noexcept_move_only& operator=(a5_noexcept_move_only&&) noexcept
  {
    return *this;
  }
  a5_noexcept_move_only(const a5_noexcept_move_only&) = delete;
  a5_noexcept_move_only& operator=(const a5_noexcept_move_only&) = delete;
};

struct a5_throw_move_only
{
  a5_throw_move_only() noexcept {}
  a5_throw_move_only(a5_throw_move_only&&) noexcept(false) {}
  a5_throw_move_only& operator=(a5_throw_move_only&&) noexcept(false)
  {
    return *this;
  }
  a5_throw_move_only(const a5_throw_move_only&) = delete;
  a5_throw_move_only& operator=(const a5_throw_move_only&) = delete;
};

struct a5_explicit_noexcept
{
  explicit a5_explicit_noexcept(int) noexcept {}
};

struct a5_explicit_throw
{
  explicit a5_explicit_throw(int) noexcept(false) {}
};

struct a5_multi_noexcept
{
  a5_multi_noexcept(int, int, int, int, int, int, int, int) noexcept {}
};

struct a5_multi_throw
{
  a5_multi_throw(int, int) noexcept(false) {}
};

struct a5_throw_dtor
{
  ~a5_throw_dtor() noexcept(false) {}
};

struct a5_nothrow_dtor
{
  ~a5_nothrow_dtor() noexcept {}
};

struct a5_deleted_default
{
  a5_deleted_default() = delete;
};

class a5_private_copy
{
public:
  a5_private_copy() noexcept {}

private:
  a5_private_copy(const a5_private_copy&) noexcept {}
};

struct a5_abstract
{
  virtual ~a5_abstract() {}
  virtual void f() = 0;
};

struct a5_incomplete;

struct a5_agg
{
  int a;
  double b;
};

enum a5_enum
{
  a5_e0,
  a5_e1
};

enum class a5_scoped_enum
{
  x
};

}

static_assert(cxx14::is_nothrow_default_constructible<a5_nothrow_default>::value
                  == cxx14::is_nothrow_constructible<a5_nothrow_default>::value,
              "is_nothrow_default_constructible 定义等价");
static_assert(cxx14::is_nothrow_copy_constructible<a5_nothrow_copy>::value
                  == cxx14::is_nothrow_constructible<a5_nothrow_copy,
                                                     const a5_nothrow_copy&>::value,
              "is_nothrow_copy_constructible 定义等价");
static_assert(
    cxx14::is_nothrow_move_constructible<a5_noexcept_move_only>::value
        == cxx14::is_nothrow_constructible<a5_noexcept_move_only,
                                           a5_noexcept_move_only&&>::value,
    "is_nothrow_move_constructible 定义等价");
static_assert(
    cxx14::is_nothrow_move_assignable<a5_noexcept_move_only>::value
        == cxx14::is_nothrow_assignable<a5_noexcept_move_only&,
                                        a5_noexcept_move_only&&>::value,
    "is_nothrow_move_assignable 定义等价");
static_assert(
    !cxx14::is_nothrow_constructible<a5_multi_throw, int, int>::value
        || cxx14::is_constructible<a5_multi_throw, int, int>::value,
    "不抛构造 ⇒ 可构造");
static_assert(
    !cxx14::is_nothrow_assignable<a5_throw_copy&, const a5_throw_copy&>::value
        || cxx14::is_assignable<a5_throw_copy&, const a5_throw_copy&>::value,
    "不抛赋值 ⇒ 可赋值");
static_assert(
    !cxx14::is_nothrow_destructible<a5_throw_dtor>::value
        || cxx14::is_destructible<a5_throw_dtor>::value,
    "不抛析构 ⇒ 可析构");

STRICT_VALUE_EQ(is_nothrow_default_constructible, int);
STRICT_VALUE_EQ(is_nothrow_default_constructible, const int);
STRICT_VALUE_EQ(is_nothrow_default_constructible, a5_plain);
STRICT_VALUE_EQ(is_nothrow_default_constructible,
                        a5_nothrow_default);
STRICT_VALUE_EQ(is_nothrow_default_constructible,
                        a5_throw_default);
STRICT_VALUE_EQ(is_nothrow_constructible, a5_nothrow_default);
STRICT_VALUE_EQ(is_nothrow_constructible, a5_throw_default);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_explicit_noexcept, int);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_explicit_throw, int);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_deleted_default);
STRICT_VALUE_EQ(is_nothrow_constructible, a5_agg);
STRICT_VALUE_EQ(is_nothrow_default_constructible, a5_enum);
STRICT_VALUE_EQ(is_nothrow_default_constructible,
                        a5_scoped_enum);

STRICT_VALUE_EQ(is_nothrow_copy_constructible,
                        a5_nothrow_copy);
STRICT_VALUE_EQ(is_nothrow_copy_constructible,
                        a5_throw_copy);
STRICT_VALUE_EQ(is_nothrow_constructible, a5_nothrow_copy,
                        const a5_nothrow_copy&);
STRICT_VALUE_EQ(is_nothrow_constructible, a5_throw_copy,
                        const a5_throw_copy&);
STRICT_VALUE_EQ(is_nothrow_move_constructible,
                        a5_noexcept_move_only);
STRICT_VALUE_EQ(is_nothrow_move_constructible,
                        a5_throw_move_only);
STRICT_VALUE_EQ(is_nothrow_move_constructible,
                        a5_nothrow_copy);
STRICT_VALUE_EQ(is_nothrow_move_constructible,
                        a5_throw_copy);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_noexcept_move_only, a5_noexcept_move_only&&);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_throw_move_only, a5_throw_move_only&&);

STRICT_VALUE_EQ(is_nothrow_copy_assignable, a5_nothrow_copy);
STRICT_VALUE_EQ(is_nothrow_copy_assignable, a5_throw_copy);
STRICT_VALUE_EQ(is_nothrow_assignable, a5_nothrow_copy&,
                        const a5_nothrow_copy&);
STRICT_VALUE_EQ(is_nothrow_assignable, a5_throw_copy&,
                        const a5_throw_copy&);
STRICT_VALUE_EQ(is_nothrow_move_assignable,
                        a5_noexcept_move_only);
STRICT_VALUE_EQ(is_nothrow_move_assignable,
                        a5_throw_move_only);
STRICT_VALUE_EQ(is_nothrow_assignable,
                        a5_noexcept_move_only&, a5_noexcept_move_only&&);
STRICT_VALUE_EQ(is_nothrow_assignable, int&, int);
STRICT_VALUE_EQ(is_nothrow_assignable, int&, int&&);
STRICT_VALUE_EQ(is_nothrow_assignable, int&, const int&);
STRICT_VALUE_EQ(is_nothrow_assignable, const int&, int);
STRICT_VALUE_EQ(is_nothrow_assignable, int, int);
STRICT_VALUE_EQ(is_nothrow_assignable, int&, void*);
STRICT_VALUE_EQ(is_nothrow_assignable, int(&)[3], int);
STRICT_VALUE_EQ(is_nothrow_assignable, const a5_plain&,
                        a5_plain);

STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_multi_noexcept, int, int);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_multi_noexcept, int, int, int, int, int, int, int,
                        int);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_multi_throw, int, int);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_multi_noexcept, int, int, int, int, int, int, int,
                        short);

STRICT_VALUE_EQ(is_nothrow_destructible, int);
STRICT_VALUE_EQ(is_nothrow_destructible, int*);
STRICT_VALUE_EQ(is_nothrow_destructible, int[3]);
STRICT_VALUE_EQ(is_nothrow_destructible, const int&);
STRICT_VALUE_EQ(is_destructible, a5_throw_dtor);
STRICT_VALUE_EQ(is_nothrow_destructible, a5_throw_dtor);
STRICT_VALUE_EQ(is_nothrow_destructible, a5_throw_dtor[2]);
STRICT_VALUE_EQ(is_nothrow_destructible, a5_nothrow_dtor);
STRICT_VALUE_EQ(is_nothrow_destructible, a5_abstract);
STRICT_VALUE_EQ(is_nothrow_destructible, void);
STRICT_VALUE_EQ(is_nothrow_destructible, void());
STRICT_VALUE_EQ(is_nothrow_destructible, a5_private_copy);

STRICT_VALUE_EQ(is_nothrow_default_constructible,
                        int a5_agg::*);
STRICT_VALUE_EQ(is_nothrow_copy_constructible,
                        int a5_agg::*);
STRICT_VALUE_EQ(is_nothrow_assignable, int a5_agg::*&,
                        int a5_agg::*);
STRICT_VALUE_EQ(is_nothrow_constructible, int a5_agg::*,
                        int a5_agg::*);
STRICT_VALUE_EQ(is_nothrow_default_constructible, int[3]);
STRICT_VALUE_EQ(is_nothrow_constructible, int[3]);
STRICT_VALUE_EQ(is_nothrow_default_constructible,
                        a5_nothrow_default[2]);
STRICT_VALUE_EQ(is_nothrow_default_constructible,
                        a5_throw_default[2]);
STRICT_VALUE_EQ(is_nothrow_constructible, int[]);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_nothrow_default[]);
STRICT_VALUE_EQ(is_nothrow_constructible, void);
STRICT_VALUE_EQ(is_nothrow_constructible, void());
STRICT_VALUE_EQ(is_nothrow_constructible, int&);
STRICT_VALUE_EQ(is_nothrow_constructible, int&&);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a5_private_copy, const a5_private_copy&);

TEST(TypeTraitsCxx14A5, NoexceptSpecMatrix)
{
  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<
              a5_nothrow_default>::value);
  EXPECT_FALSE(cxx14::is_nothrow_default_constructible<
               a5_throw_default>::value);
  EXPECT_FALSE(cxx14::is_nothrow_destructible<a5_throw_dtor>::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<
              a5_noexcept_move_only>::value);
  EXPECT_FALSE(cxx14::is_nothrow_move_constructible<
               a5_throw_move_only>::value);
  EXPECT_TRUE(!cxx14::is_nothrow_copy_constructible<a5_nothrow_copy>::value
              || cxx14::is_copy_constructible<a5_nothrow_copy>::value);
  EXPECT_TRUE(!cxx14::is_nothrow_copy_assignable<a5_nothrow_copy>::value
              || cxx14::is_copy_assignable<a5_nothrow_copy>::value);
  EXPECT_TRUE((!cxx14::is_nothrow_constructible<
                   a5_multi_noexcept, int, int, int, int, int, int, int,
                   int>::value
               || cxx14::is_constructible<a5_multi_noexcept, int, int, int,
                                          int, int, int, int, int>::value));
}
