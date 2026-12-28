// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

namespace cx = cxx14;
namespace std_tuple = ::std;

struct no_default
{
  no_default() = delete;
  explicit no_default(int) { }
};

struct explicit_default
{
  int value;
  explicit explicit_default() : value(7) { }
};

struct implicit_default
{
  int value;
  implicit_default() : value(3) { }
};

struct move_only_default
{
  int value;
  move_only_default() : value(11) { }
  move_only_default(const move_only_default &) = delete;
  move_only_default(move_only_default &&) = default;
};

struct empty_element
{
};

template <typename T>
void expect_default_constructible_parity()
{
  static_assert(std::is_default_constructible<cx::tuple<T> >::value ==
                    std_tuple::is_default_constructible<std_tuple::tuple<T> >::value,
                "tuple<T> default-constructibility must match std");
  static_assert(std::is_constructible<cx::tuple<T> >::value ==
                    std_tuple::is_constructible<std_tuple::tuple<T> >::value,
                "tuple<T> constructibility must match std");
}

}

bool tuple_attr_ctor_tu2_probe();

TEST(TupleCxx14AttrCtor, DefaultConstructibilityConstraintsMatchStd)
{
  expect_default_constructible_parity<int>();
  expect_default_constructible_parity<implicit_default>();
  expect_default_constructible_parity<explicit_default>();
  expect_default_constructible_parity<no_default>();
  expect_default_constructible_parity<int &>();
  expect_default_constructible_parity<const int &>();
  expect_default_constructible_parity<move_only_default>();
  expect_default_constructible_parity<empty_element>();

  static_assert(std::is_default_constructible<cx::tuple<int, implicit_default> >::value,
                "all implicitly default constructible");
  static_assert(std::is_default_constructible<cx::tuple<int, explicit_default> >::value,
                "all default constructible (one explicit)");
  static_assert(!std::is_default_constructible<cx::tuple<no_default> >::value,
                "no_default must be rejected");
  static_assert(!std::is_default_constructible<cx::tuple<no_default, int> >::value,
                "no_default,int must be rejected");
  static_assert(!std::is_default_constructible<cx::tuple<explicit_default, no_default> >::value,
                "explicit_default,no_default must be rejected");
  static_assert(!std::is_default_constructible<cx::tuple<int &> >::value,
                "int& tuple must not be default constructible");
  static_assert(!std::is_default_constructible<cx::tuple<const int &> >::value,
                "const int& tuple must not be default constructible");
  static_assert(std::is_default_constructible<cx::tuple<> >::value,
                "empty tuple is default constructible");
  static_assert(std::is_trivially_default_constructible<cx::tuple<> >::value,
                "empty tuple default ctor stays trivial (= default)");

  static_assert(!std::is_trivially_default_constructible<cx::tuple<int> >::value,
                "tuple<int> default ctor is user-provided (GCC 6.4)");
}

TEST(TupleCxx14AttrCtor, ExplicitDefaultCtorIsDirectInitOnly)
{
  cx::tuple<explicit_default> direct;
  cx::tuple<explicit_default> direct_brace{};
  cx::tuple<implicit_default> implicit_copy_list = {};
  cx::tuple<int, implicit_default> mixed;
  cx::tuple<int> zero_value;

  EXPECT_EQ(cx::get<0>(direct).value, 7);
  EXPECT_EQ(cx::get<0>(direct_brace).value, 7);
  EXPECT_EQ(cx::get<0>(implicit_copy_list).value, 3);
  EXPECT_EQ(cx::get<0>(mixed), 0);
  EXPECT_EQ(cx::get<1>(mixed).value, 3);
  EXPECT_EQ(cx::get<0>(zero_value), 0);

  static_assert(std::is_default_constructible<cx::tuple<explicit_default> >::value,
                "explicit default ctor is still default-constructible");
}

TEST(TupleCxx14AttrCtor, TrailingCtorPassStillAcceptsStandardCalls)
{
  cx::tuple<int> one(1);
  cx::tuple<int> implicit_one = 1;
  cx::tuple<int, long> two(2, 3L);
  cx::tuple<int, int, int, int, int, int, int, int> eight(1, 2, 3, 4, 5, 6, 7, 8);
  cx::tuple<int, long> three(3, 4L);

  EXPECT_EQ(cx::get<0>(one), 1);
  EXPECT_EQ(cx::get<0>(implicit_one), 1);
  EXPECT_EQ(cx::get<0>(two), 2);
  EXPECT_EQ(cx::get<1>(two), 3L);
  EXPECT_EQ(cx::get<7>(eight), 8);
  EXPECT_EQ(cx::get<0>(three), 3);
  EXPECT_EQ(cx::get<1>(three), 4L);

  const cx::tuple<> empty;
  const cx::tuple<int> t1(9);
  const cx::tuple<long> t2(10L);
  const cx::tuple<> cat0 = cx::tuple_cat();
  const cx::tuple<int> cat1 = cx::tuple_cat(t1);
  const cx::tuple<int, long> cat2 = cx::tuple_cat(t1, t2);
  EXPECT_EQ(sizeof(cat0), sizeof(cx::tuple<>));
  EXPECT_EQ(cx::get<0>(cat1), 9);
  EXPECT_EQ(cx::get<0>(cat2), 9);
  EXPECT_EQ(cx::get<1>(cat2), 10L);
  EXPECT_EQ(sizeof(empty), sizeof(cx::tuple<>));

  const cx::tuple<int> cat_empty_brace = cx::tuple_cat(t1, {});
  EXPECT_EQ(cx::get<0>(cat_empty_brace), 9);
}

TEST(TupleCxx14AttrCtor, DefaultCtorNoexceptAndTrivialityLockGcc64)
{
  static_assert(!std::is_nothrow_default_constructible<cx::tuple<int> >::value,
                "GCC 6.4 tuple<int> default ctor is not noexcept");
  static_assert(!std::is_nothrow_default_constructible<cx::tuple<explicit_default> >::value,
                "GCC 6.4 tuple default ctor is not noexcept");
  static_assert(!std::is_nothrow_default_constructible<cx::tuple<implicit_default> >::value,
                "GCC 6.4 tuple default ctor is not noexcept");
  static_assert(!std::is_trivially_default_constructible<cx::tuple<implicit_default> >::value,
                "user-provided default ctor");

  static_assert(std::is_empty<cx::tuple<empty_element> >::value,
                "non-cv empty element keeps EBO");
  static_assert(sizeof(cx::tuple<empty_element>) == 1,
                "EBO tuple<empty_element> size 1");
  static_assert(sizeof(cx::tuple<empty_element, int>) == sizeof(int),
                "EBO tuple<empty_element,int> size of int");
}

TEST(TupleCxx14AttrCtor, DefaultCtorConstraintsAndImplicitConversionAcrossTUs)
{
  EXPECT_TRUE(tuple_attr_ctor_tu2_probe());

  const cx::tuple<explicit_default> a{};
  const cx::tuple<implicit_default> b = {};
  EXPECT_EQ(cx::get<0>(a).value, 7);
  EXPECT_EQ(cx::get<0>(b).value, 3);
}
