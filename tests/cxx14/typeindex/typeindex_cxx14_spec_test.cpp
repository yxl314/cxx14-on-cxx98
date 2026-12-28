// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>

namespace
{

namespace cxx14_std_mode_selfcheck
{
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
}

typedef ::cxx14::type_index cxx14_ti;
typedef ::std::type_index std_ti;
typedef ::cxx14::hash< ::cxx14::type_index> cxx14_ti_hash;
typedef ::std::hash< ::std::type_index> std_ti_hash;

static_assert(
    noexcept(cxx14_ti(::std::declval<const ::std::type_info &>()))
        == noexcept(std_ti(::std::declval<const ::std::type_info &>())),
    "type_index(const type_info&) 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() == ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() == ::std::declval<const std_ti &>()),
    "operator== 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() != ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() != ::std::declval<const std_ti &>()),
    "operator!= 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() < ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() < ::std::declval<const std_ti &>()),
    "operator< 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() <= ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() <= ::std::declval<const std_ti &>()),
    "operator<= 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() > ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() > ::std::declval<const std_ti &>()),
    "operator> 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() >= ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() >= ::std::declval<const std_ti &>()),
    "operator>= 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>().hash_code())
        == noexcept(::std::declval<const std_ti &>().hash_code()),
    "hash_code() 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>().name())
        == noexcept(::std::declval<const std_ti &>().name()),
    "name() 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti_hash &>()(::std::declval<const cxx14_ti &>()))
        == noexcept(::std::declval<const std_ti_hash &>()(::std::declval<const std_ti &>())),
    "hash<type_index>::operator() 的异常规范必须与 std 一致（C++98 throw()）");

static_assert(
    ::cxx14::is_nothrow_constructible<cxx14_ti, const ::std::type_info &>::value
        == ::std::is_nothrow_constructible<std_ti, const ::std::type_info &>::value,
    "is_nothrow_constructible<type_index, const type_info&> 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_constructible<cxx14_ti, ::std::type_info &>::value
        == ::std::is_nothrow_constructible<std_ti, ::std::type_info &>::value,
    "is_nothrow_constructible<type_index, type_info&> 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_assignable<cxx14_ti &, const ::std::type_info &>::value
        == ::std::is_nothrow_assignable<std_ti &, const ::std::type_info &>::value,
    "is_nothrow_assignable<type_index&, const type_info&> 必须与 std 一致");

static_assert(
    ::cxx14::is_nothrow_default_constructible<cxx14_ti>::value
        == ::std::is_nothrow_default_constructible<std_ti>::value,
    "type_index 的默认构造 trait 必须与 std 一致（两侧均不可默认构造）");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<cxx14_ti>::value
        == ::std::is_nothrow_copy_constructible<std_ti>::value,
    "type_index 的拷贝构造 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_move_constructible<cxx14_ti>::value
        == ::std::is_nothrow_move_constructible<std_ti>::value,
    "type_index 的移动构造 trait 必须与 std 一致（平凡可拷贝）");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<cxx14_ti>::value
        == ::std::is_nothrow_copy_assignable<std_ti>::value,
    "type_index 的拷贝赋值 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_move_assignable<cxx14_ti>::value
        == ::std::is_nothrow_move_assignable<std_ti>::value,
    "type_index 的移动赋值 trait 必须与 std 一致（平凡可拷贝）");
static_assert(
    ::cxx14::is_nothrow_destructible<cxx14_ti>::value
        == ::std::is_nothrow_destructible<std_ti>::value,
    "type_index 的析构 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<cxx14_ti_hash>::value
        == ::std::is_nothrow_default_constructible<std_ti_hash>::value,
    "hash<type_index> 的默认构造 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<cxx14_ti_hash>::value
        == ::std::is_nothrow_copy_constructible<std_ti_hash>::value,
    "hash<type_index> 的拷贝构造 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_move_constructible<cxx14_ti_hash>::value
        == ::std::is_nothrow_move_constructible<std_ti_hash>::value,
    "hash<type_index> 的移动构造 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<cxx14_ti_hash>::value
        == ::std::is_nothrow_copy_assignable<std_ti_hash>::value,
    "hash<type_index> 的拷贝赋值 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_move_assignable<cxx14_ti_hash>::value
        == ::std::is_nothrow_move_assignable<std_ti_hash>::value,
    "hash<type_index> 的移动赋值 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_destructible<cxx14_ti_hash>::value
        == ::std::is_nothrow_destructible<std_ti_hash>::value,
    "hash<type_index> 的析构 trait 必须与 std 一致");

}

TEST(TypeIndexCxx14Spec, TenNoexceptExpressionsMatchStd)
{
  const ::std::type_info &int_info = typeid(int);
  const ::std::type_info &long_info = typeid(long);
  const cxx14_ti a(int_info);
  const cxx14_ti b(int_info);
  const cxx14_ti c(long_info);
  const std_ti sa(int_info);
  const std_ti sb(int_info);
  const std_ti sc(long_info);
  const cxx14_ti_hash h;
  const std_ti_hash sh;

  EXPECT_TRUE(noexcept(cxx14_ti(int_info)));
  EXPECT_TRUE(noexcept(std_ti(int_info)));
  EXPECT_EQ(noexcept(cxx14_ti(int_info)), noexcept(std_ti(int_info)));
  EXPECT_EQ(noexcept(a == b), noexcept(sa == sb));
  EXPECT_EQ(noexcept(a != b), noexcept(sa != sb));
  EXPECT_EQ(noexcept(a < c), noexcept(sa < sc));
  EXPECT_EQ(noexcept(a <= c), noexcept(sa <= sc));
  EXPECT_EQ(noexcept(a > c), noexcept(sa > sc));
  EXPECT_EQ(noexcept(a >= c), noexcept(sa >= sc));
  EXPECT_EQ(noexcept(a.hash_code()), noexcept(sa.hash_code()));
  EXPECT_EQ(noexcept(a.name()), noexcept(sa.name()));
  EXPECT_EQ(noexcept(h(a)), noexcept(sh(sa)));

  EXPECT_EQ(a == b, sa == sb);
  EXPECT_EQ(a != c, sa != sc);
  EXPECT_EQ(a < c, sa < sc);
  EXPECT_EQ(a <= c, sa <= sc);
  EXPECT_EQ(a > c, sa > sc);
  EXPECT_EQ(a >= c, sa >= sc);
  EXPECT_EQ(h(a), a.hash_code());
  EXPECT_TRUE(a.name() != 0);
}

TEST(TypeIndexCxx14Spec, DerivedNothrowTraitsMatchStd)
{
  EXPECT_TRUE((
      ::cxx14::is_nothrow_constructible<cxx14_ti, const ::std::type_info &>::value));
  EXPECT_TRUE((
      ::std::is_nothrow_constructible<std_ti, const ::std::type_info &>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_constructible<cxx14_ti, ::std::type_info &>::value),
      (::std::is_nothrow_constructible<std_ti, ::std::type_info &>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_assignable<cxx14_ti &, const ::std::type_info &>::value),
      (::std::is_nothrow_assignable<std_ti &, const ::std::type_info &>::value));
  EXPECT_FALSE((::std::is_nothrow_default_constructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_default_constructible<cxx14_ti>::value),
      (::std::is_nothrow_default_constructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_copy_constructible<cxx14_ti>::value),
      (::std::is_nothrow_copy_constructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_move_constructible<cxx14_ti>::value),
      (::std::is_nothrow_move_constructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_copy_assignable<cxx14_ti>::value),
      (::std::is_nothrow_copy_assignable<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_move_assignable<cxx14_ti>::value),
      (::std::is_nothrow_move_assignable<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_destructible<cxx14_ti>::value),
      (::std::is_nothrow_destructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_default_constructible<cxx14_ti_hash>::value),
      (::std::is_nothrow_default_constructible<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_copy_constructible<cxx14_ti_hash>::value),
      (::std::is_nothrow_copy_constructible<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_move_constructible<cxx14_ti_hash>::value),
      (::std::is_nothrow_move_constructible<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_copy_assignable<cxx14_ti_hash>::value),
      (::std::is_nothrow_copy_assignable<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_move_assignable<cxx14_ti_hash>::value),
      (::std::is_nothrow_move_assignable<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_destructible<cxx14_ti_hash>::value),
      (::std::is_nothrow_destructible<std_ti_hash>::value));
}

TEST(TypeIndexCxx14Spec, ThrowSpecMemberPointersBindAndCall)
{
  bool (cxx14_ti::*eq)(const cxx14_ti &) const throw() = &cxx14_ti::operator==;
  bool (cxx14_ti::*ne)(const cxx14_ti &) const throw() = &cxx14_ti::operator!=;
  bool (cxx14_ti::*lt)(const cxx14_ti &) const throw() = &cxx14_ti::operator<;
  bool (cxx14_ti::*le)(const cxx14_ti &) const throw() = &cxx14_ti::operator<=;
  bool (cxx14_ti::*gt)(const cxx14_ti &) const throw() = &cxx14_ti::operator>;
  bool (cxx14_ti::*ge)(const cxx14_ti &) const throw() = &cxx14_ti::operator>=;
  ::std::size_t (cxx14_ti::*hc)() const throw() = &cxx14_ti::hash_code;
  const char *(cxx14_ti::*nm)() const throw() = &cxx14_ti::name;
  ::std::size_t (cxx14_ti_hash::*fn)(const cxx14_ti &) const throw() =
      &cxx14_ti_hash::operator();

  const cxx14_ti a(typeid(int));
  const cxx14_ti b(typeid(int));
  const cxx14_ti c(typeid(double));
  const cxx14_ti_hash h;

  EXPECT_TRUE((a.*eq)(b));
  EXPECT_FALSE((a.*ne)(b));
  EXPECT_TRUE((a.*lt)(c) || (c.*lt)(a));
  EXPECT_EQ((a.*lt)(c), !(c.*lt)(a));
  EXPECT_TRUE((a.*le)(b));
  EXPECT_TRUE((a.*ge)(b));
  EXPECT_EQ((b.*gt)(a), (a.*lt)(b));
  EXPECT_EQ((a.*hc)(), (b.*hc)());
  EXPECT_EQ((a.*hc)(), (h.*fn)(a));
  EXPECT_TRUE((a.*nm)() != 0);
}
