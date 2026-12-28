// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

template <typename A, typename B>
struct a5_same_type : std::false_type
{
};

template <typename A>
struct a5_same_type<A, A> : std::true_type
{
};

using a5_max_align = cxx14::max_align_t;
using a5_fn_ptr = void (*)();

static_assert(
    ::cxx14::is_trivial<a5_max_align>::value == ::std::is_trivial<a5_max_align>::value,
    "is_trivial 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_standard_layout<a5_max_align>::value == ::std::is_standard_layout<a5_max_align>::value,
    "is_standard_layout 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_trivially_copyable<a5_max_align>::value == ::std::is_trivially_copyable<a5_max_align>::value,
    "is_trivially_copyable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_default_constructible<a5_max_align>::value == ::std::is_default_constructible<a5_max_align>::value,
    "is_default_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_copy_constructible<a5_max_align>::value == ::std::is_copy_constructible<a5_max_align>::value,
    "is_copy_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_move_constructible<a5_max_align>::value == ::std::is_move_constructible<a5_max_align>::value,
    "is_move_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_copy_assignable<a5_max_align>::value == ::std::is_copy_assignable<a5_max_align>::value,
    "is_copy_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_move_assignable<a5_max_align>::value == ::std::is_move_assignable<a5_max_align>::value,
    "is_move_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_destructible<a5_max_align>::value == ::std::is_destructible<a5_max_align>::value,
    "is_destructible 在 C++14 标准模式下与 std 不一致");


static_assert(
    ::cxx14::is_nothrow_default_constructible<a5_max_align>::value == ::std::is_nothrow_default_constructible<a5_max_align>::value,
    "is_nothrow_default_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_constructible<a5_max_align>::value == ::std::is_nothrow_copy_constructible<a5_max_align>::value,
    "is_nothrow_copy_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_move_constructible<a5_max_align>::value == ::std::is_nothrow_move_constructible<a5_max_align>::value,
    "is_nothrow_move_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_assignable<a5_max_align>::value == ::std::is_nothrow_copy_assignable<a5_max_align>::value,
    "is_nothrow_copy_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_move_assignable<a5_max_align>::value == ::std::is_nothrow_move_assignable<a5_max_align>::value,
    "is_nothrow_move_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<a5_max_align>::value == ::std::is_nothrow_destructible<a5_max_align>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");


static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align>::value == ::std::is_nothrow_constructible<a5_max_align>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, const a5_max_align &>::value == ::std::is_nothrow_constructible<a5_max_align, const a5_max_align &>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, a5_max_align>::value == ::std::is_nothrow_constructible<a5_max_align, a5_max_align>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, a5_max_align &>::value == ::std::is_nothrow_constructible<a5_max_align, a5_max_align &>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, int>::value == ::std::is_nothrow_constructible<a5_max_align, int>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, long double>::value == ::std::is_nothrow_constructible<a5_max_align, long double>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, const a5_max_align &, int>::value == ::std::is_nothrow_constructible<a5_max_align, const a5_max_align &, int>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, long double, long long, void *, a5_fn_ptr>::value == ::std::is_nothrow_constructible<a5_max_align, long double, long long, void *, a5_fn_ptr>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");


static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align &, const a5_max_align &>::value == ::std::is_nothrow_assignable<a5_max_align &, const a5_max_align &>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align &, a5_max_align &>::value == ::std::is_nothrow_assignable<a5_max_align &, a5_max_align &>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align &, a5_max_align>::value == ::std::is_nothrow_assignable<a5_max_align &, a5_max_align>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align &, int>::value == ::std::is_nothrow_assignable<a5_max_align &, int>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align, const a5_max_align &>::value == ::std::is_nothrow_assignable<a5_max_align, const a5_max_align &>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");


static_assert(
    ::cxx14::is_nothrow_destructible<a5_max_align[2]>::value == ::std::is_nothrow_destructible<a5_max_align[2]>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<const a5_max_align>::value == ::std::is_nothrow_destructible<const a5_max_align>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<volatile a5_max_align>::value == ::std::is_nothrow_destructible<volatile a5_max_align>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<a5_max_align &>::value == ::std::is_nothrow_destructible<a5_max_align &>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<a5_max_align *>::value == ::std::is_nothrow_destructible<a5_max_align *>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<a5_fn_ptr>::value == ::std::is_nothrow_destructible<a5_fn_ptr>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");


static_assert(
    ::cxx14::is_nothrow_default_constructible<cxx14::size_t>::value == ::std::is_nothrow_default_constructible<cxx14::size_t>::value,
    "is_nothrow_default_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_constructible<cxx14::size_t>::value == ::std::is_nothrow_copy_constructible<cxx14::size_t>::value,
    "is_nothrow_copy_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_move_constructible<cxx14::size_t>::value == ::std::is_nothrow_move_constructible<cxx14::size_t>::value,
    "is_nothrow_move_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_assignable<cxx14::size_t>::value == ::std::is_nothrow_copy_assignable<cxx14::size_t>::value,
    "is_nothrow_copy_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_move_assignable<cxx14::size_t>::value == ::std::is_nothrow_move_assignable<cxx14::size_t>::value,
    "is_nothrow_move_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<cxx14::size_t>::value == ::std::is_nothrow_destructible<cxx14::size_t>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_default_constructible<cxx14::ptrdiff_t>::value == ::std::is_nothrow_default_constructible<cxx14::ptrdiff_t>::value,
    "is_nothrow_default_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_constructible<cxx14::ptrdiff_t>::value == ::std::is_nothrow_copy_constructible<cxx14::ptrdiff_t>::value,
    "is_nothrow_copy_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<cxx14::ptrdiff_t>::value == ::std::is_nothrow_destructible<cxx14::ptrdiff_t>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");


static_assert(
    a5_same_type<::cxx14::remove_cv<cxx14::size_t>::type, ::std::remove_cv<cxx14::size_t>::type>::value,
    "remove_cv::type 在 C++14 标准模式下与 std 不一致");

static_assert(
    a5_same_type<::cxx14::remove_cv<cxx14::ptrdiff_t>::type, ::std::remove_cv<cxx14::ptrdiff_t>::type>::value,
    "remove_cv::type 在 C++14 标准模式下与 std 不一致");

static_assert(a5_same_type<cxx14::size_t, std::size_t>::value,
              "cxx14::size_t 必须与 std::size_t 同型");
static_assert(a5_same_type<cxx14::ptrdiff_t, std::ptrdiff_t>::value,
              "cxx14::ptrdiff_t 必须与 std::ptrdiff_t 同型");
static_assert(a5_same_type<const cxx14::size_t, const std::size_t>::value,
              "const cxx14::size_t 必须与 const std::size_t 同型");
static_assert(a5_same_type<volatile cxx14::size_t, volatile std::size_t>::value,
              "volatile cxx14::size_t 必须与 volatile std::size_t 同型");
static_assert(a5_same_type<const volatile cxx14::size_t,
                           const volatile std::size_t>::value,
              "const volatile cxx14::size_t 必须与 const volatile std::size_t 同型");
static_assert(a5_same_type<const cxx14::ptrdiff_t,
                           const std::ptrdiff_t>::value,
              "const cxx14::ptrdiff_t 必须与 const std::ptrdiff_t 同型");

static_assert(noexcept(a5_max_align {}), "max_align_t{} 必须 noexcept");
static_assert(noexcept(a5_max_align ()), "max_align_t() 必须 noexcept");
static_assert(noexcept(a5_max_align {1.0L, 2LL, nullptr, nullptr}),
              "max_align_t 满参聚合初始化必须 noexcept");
static_assert(noexcept(a5_max_align(std::declval<const a5_max_align &>())),
              "max_align_t 拷贝构造表达式必须 noexcept");
static_assert(noexcept(a5_max_align(std::declval<a5_max_align &>())),
              "max_align_t 同型直接初始化表达式必须 noexcept");
static_assert(noexcept(std::declval<a5_max_align &>() =
                           std::declval<const a5_max_align &>()),
              "max_align_t 拷贝赋值表达式必须 noexcept");
static_assert(noexcept(std::declval<a5_max_align &>() =
                           std::declval<a5_max_align &>()),
              "max_align_t 同型赋值表达式必须 noexcept");
static_assert(noexcept(std::declval<a5_max_align &>().~a5_max_align()),
              "max_align_t 析构表达式必须 noexcept");

static_assert(std::is_nothrow_default_constructible<cxx14::max_align_t>::value
                  == std::is_nothrow_default_constructible<std::max_align_t>::value,
              "max_align_t 默认构造异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_copy_constructible<cxx14::max_align_t>::value
                  == std::is_nothrow_copy_constructible<std::max_align_t>::value,
              "max_align_t 拷贝构造异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_move_constructible<cxx14::max_align_t>::value
                  == std::is_nothrow_move_constructible<std::max_align_t>::value,
              "max_align_t 移动构造异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_copy_assignable<cxx14::max_align_t>::value
                  == std::is_nothrow_copy_assignable<std::max_align_t>::value,
              "max_align_t 拷贝赋值异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_move_assignable<cxx14::max_align_t>::value
                  == std::is_nothrow_move_assignable<std::max_align_t>::value,
              "max_align_t 移动赋值异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_destructible<cxx14::max_align_t>::value
                  == std::is_nothrow_destructible<std::max_align_t>::value,
              "max_align_t 析构异常规范必须与 std::max_align_t 一致");

constexpr a5_max_align a5_constexpr_empty = {};
constexpr a5_max_align a5_constexpr_full = {1.0L, 2LL, nullptr, nullptr};

static_assert(alignof(a5_max_align) >= alignof(long double), "对齐载体语义");
static_assert(alignof(a5_max_align) >= alignof(long long), "对齐载体语义");
static_assert(alignof(a5_max_align) >= alignof(void *), "对齐载体语义");
static_assert(alignof(a5_max_align) >= alignof(a5_fn_ptr), "对齐载体语义");
static_assert(alignof(a5_max_align) >= alignof(std::max_align_t), "对齐载体语义");

}

TEST(CstddefCxx14A5, NothrowSpecsOfMaxAlignMatchStd)
{
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_constructible<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_assignable<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<a5_max_align>::value));
  EXPECT_TRUE(
      (std::is_nothrow_default_constructible<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_copy_constructible<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_move_constructible<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_copy_assignable<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_move_assignable<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_destructible<cxx14::max_align_t>::value));

  EXPECT_FALSE((cxx14::is_constructible<a5_max_align, long double>::value));
  EXPECT_FALSE((cxx14::is_constructible<a5_max_align, long double, long long,
                                        void *, a5_fn_ptr>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<a5_max_align, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<a5_max_align, long double>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<a5_max_align,
                                               long double, long long, void *,
                                               a5_fn_ptr>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_assignable<a5_max_align &, int>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_constructible<const a5_max_align, int>::value));

  EXPECT_TRUE((cxx14::is_nothrow_assignable<
                      a5_max_align, const a5_max_align &>::value));
  EXPECT_TRUE((std::is_nothrow_assignable<cxx14::max_align_t,
                                          const cxx14::max_align_t &>::value));
}

TEST(CstddefCxx14A5, AggregateConstructionAssignmentAndDestroyAreNoexcept)
{
  a5_max_align empty_initialized = {};
  a5_max_align full_initialized = {1.0L, 2LL, nullptr, nullptr};
  a5_max_align value_initialized = a5_max_align();
  a5_max_align copied(full_initialized);
  a5_max_align assigned = {};
  assigned = copied;

  EXPECT_NO_THROW((void)a5_max_align {});
  EXPECT_NO_THROW((void)a5_max_align(empty_initialized));
  EXPECT_NO_THROW(assigned = full_initialized);
  EXPECT_NO_THROW((void)(empty_initialized = value_initialized));
  EXPECT_TRUE(noexcept(a5_max_align {1.0L, 2LL, nullptr, nullptr}));
  EXPECT_TRUE(noexcept(a5_max_align {}));

  (void)a5_constexpr_empty;
  (void)a5_constexpr_full;
}

TEST(CstddefCxx14A5, CvArrayReferencePointerFormsFollowStd)
{
  static_assert(cxx14::is_nothrow_destructible<a5_max_align[2]>::value
                           == std::is_nothrow_destructible<
                                  a5_max_align[2]>::value,
                "max_align_t[2] 析构异常规范必须与 std 一致");
  static_assert(cxx14::is_nothrow_destructible<
                           const a5_max_align>::value
                           == std::is_nothrow_destructible<
                                  const a5_max_align>::value,
                "const max_align_t 析构异常规范必须与 std 一致");
  static_assert(cxx14::is_nothrow_destructible<
                           volatile a5_max_align>::value
                           == std::is_nothrow_destructible<
                                  volatile a5_max_align>::value,
                "volatile max_align_t 析构异常规范必须与 std 一致");
  static_assert(cxx14::is_nothrow_destructible<a5_max_align &>::value
                           == std::is_nothrow_destructible<
                                  a5_max_align &>::value,
                "max_align_t& 析构异常规范必须与 std 一致");
  static_assert(cxx14::is_nothrow_destructible<a5_max_align *>::value
                           == std::is_nothrow_destructible<
                                  a5_max_align *>::value,
                "max_align_t* 析构异常规范必须与 std 一致");

  a5_max_align array[2] = {};
  a5_max_align &ref = array[0];
  a5_max_align *ptr = &ref;
  const a5_max_align *cptr = ptr;
  EXPECT_EQ(ptr, &array[0]);
  EXPECT_EQ(cptr, &array[0]);
}

TEST(CstddefCxx14A5, SizeAndPtrdiffAliasesAreScalarNothrow)
{
  static_assert(std::is_same<cxx14::size_t, std::size_t>::value,
                "cxx14::size_t 必须是宿主 std::size_t 的别名");
  static_assert(std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value,
                "cxx14::ptrdiff_t 必须是宿主 std::ptrdiff_t 的别名");
  static_assert(cxx14::is_nothrow_default_constructible<cxx14::size_t>::value,
                "size_t 默认构造不抛");
  static_assert(cxx14::is_nothrow_copy_constructible<cxx14::size_t>::value,
                "size_t 拷贝构造不抛");
  static_assert(cxx14::is_nothrow_move_constructible<cxx14::size_t>::value,
                "size_t 移动构造不抛");
  static_assert(cxx14::is_nothrow_copy_assignable<cxx14::size_t>::value,
                "size_t 拷贝赋值不抛");
  static_assert(cxx14::is_nothrow_move_assignable<cxx14::size_t>::value,
                "size_t 移动赋值不抛");
  static_assert(cxx14::is_nothrow_destructible<cxx14::size_t>::value,
                "size_t 析构不抛");
  static_assert(cxx14::is_nothrow_destructible<cxx14::ptrdiff_t>::value,
                "ptrdiff_t 析构不抛");

  cxx14::size_t sz = 0;
  cxx14::ptrdiff_t diff = 0;
  sz += 1;
  diff -= 1;
  EXPECT_EQ(sz, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(diff, static_cast<cxx14::ptrdiff_t>(-1));
}
