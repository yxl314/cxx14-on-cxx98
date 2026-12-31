// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

template <typename T>
struct has_member_value
{
  template <typename U>
  static CXX14_TYPEOF((cxx14::declval<U>().value, 0)) test(int);

  template <typename U>
  static char test(...);

  enum { value = sizeof(test<T>(0)) == sizeof(int) };
};

}

namespace tt_probe
{

struct one_byte
{
  char c;
};

struct two_bytes
{
  char c[2];
};

one_byte declval_lvalue_probe(int&)
{
  one_byte result = {0};
  return result;
}

two_bytes declval_lvalue_probe(const int&)
{
  two_bytes result = {{0, 0}};
  return result;
}

}

TEST(TypeTraitsConstant, IntegralConstantMembers)
{
  typedef cxx14::integral_constant<int, 5> five_type;

  ttfix::static_check<cxx14::is_same<five_type::value_type, int>::value>();
  ttfix::static_check<
      cxx14::is_same<five_type::type, cxx14::integral_constant<int, 5> >::value>();
  ttfix::static_check<cxx14::is_same<cxx14::true_type::value_type, bool>::value>();

  const five_type five = five_type();
  const int converted = five;
  EXPECT_EQ(5, converted);
  EXPECT_EQ(5, five());
  EXPECT_EQ(5, five_type::value);

  typedef cxx14::integral_constant<bool, true> yes_type;
  const yes_type yes = yes_type();
  const bool yes_value = yes;
  EXPECT_TRUE(yes_value);
  EXPECT_TRUE(yes());

  typedef cxx14::integral_constant<bool, false> no_type;
  const no_type no = no_type();
  const bool no_value = no;
  EXPECT_FALSE(no_value);
  EXPECT_FALSE(no());
}

TEST(TypeTraitsConstant, TrueFalseTypeAliases)
{
  ttfix::static_check<
      cxx14::is_same<cxx14::true_type,
                     cxx14::integral_constant<bool, true> >::value>();
  ttfix::static_check<
      cxx14::is_same<cxx14::false_type,
                     cxx14::integral_constant<bool, false> >::value>();
  ttfix::static_check<cxx14::true_type::value>();
  ttfix::static_check<!cxx14::false_type::value>();

  EXPECT_TRUE(cxx14::true_type::value);
  EXPECT_FALSE(cxx14::false_type::value);
  EXPECT_EQ(1, static_cast<int>(cxx14::true_type()));
  EXPECT_EQ(0, static_cast<int>(cxx14::false_type()));
}

TEST(TypeTraitsConstant, IntegralConstantValueHasExternalDefinition)
{
  ttfix::static_check<cxx14::integral_constant<int, 7>::value == 7>();
  ttfix::static_check<cxx14::integral_constant<bool, true>::value>();

  const int* const address = &cxx14::integral_constant<int, 7>::value;
  const int& reference = cxx14::integral_constant<int, 7>::value;

  EXPECT_EQ(7, *address);
  EXPECT_EQ(7, reference);
  EXPECT_EQ(address, ttfix::integral_constant_odr_address_tu1());
}

TEST(TypeTraitsConstant, Rank)
{
  ttfix::static_check<cxx14::rank<int>::value == 0>();
  ttfix::static_check<cxx14::rank<int[3]>::value == 1>();
  ttfix::static_check<cxx14::rank<int[2][3]>::value == 2>();
  ttfix::static_check<cxx14::rank<int[][3]>::value == 2>();
  ttfix::static_check<cxx14::rank<int[2][3][4]>::value == 3>();
  ttfix::static_check<cxx14::rank<void>::value == 0>();
  ttfix::static_check<cxx14::rank<int*>::value == 0>();
  ttfix::static_check<
      cxx14::is_same<cxx14::rank<int[2]>::value_type, ::std::size_t>::value>();

  EXPECT_EQ(0u, static_cast<unsigned>(cxx14::rank<int>::value));
  EXPECT_EQ(1u, static_cast<unsigned>(cxx14::rank<int[3]>::value));
  EXPECT_EQ(2u, static_cast<unsigned>(cxx14::rank<int[2][3]>::value));
  EXPECT_EQ(3u, static_cast<unsigned>(cxx14::rank<int[2][3][4]>::value));
  EXPECT_EQ(2u, static_cast<unsigned>(cxx14::rank<int[][3]>::value));
}

TEST(TypeTraitsConstant, Extent)
{
  ttfix::static_check<cxx14::extent<int>::value == 0>();
  ttfix::static_check<cxx14::extent<int[3]>::value == 3>();
  ttfix::static_check<cxx14::extent<int[3][4]>::value == 3>();
  ttfix::static_check<cxx14::extent<int[3][4], 1>::value == 4>();
  ttfix::static_check<cxx14::extent<int[3][4], 2>::value == 0>();
  ttfix::static_check<cxx14::extent<int[]>::value == 0>();
  ttfix::static_check<cxx14::extent<int[][4]>::value == 0>();
  ttfix::static_check<cxx14::extent<int[][4], 1>::value == 4>();
  ttfix::static_check<cxx14::extent<const int[2]>::value == 2>();

  EXPECT_EQ(3u, static_cast<unsigned>(cxx14::extent<int[3]>::value));
  EXPECT_EQ(4u, static_cast<unsigned>(cxx14::extent<int[3][4], 1>::value));
  EXPECT_EQ(0u, static_cast<unsigned>(cxx14::extent<int[3][4], 2>::value));
  EXPECT_EQ(0u, static_cast<unsigned>(cxx14::extent<int[]>::value));
  EXPECT_EQ(4u, static_cast<unsigned>(cxx14::extent<int[][4], 1>::value));
}

TEST(TypeTraitsConstant, DeclvalUsableInUnevaluatedContext)
{
  ttfix::static_check<(sizeof(cxx14::declval<int>()) == sizeof(int))>();
  ttfix::static_check<(sizeof(cxx14::declval<double>()) == sizeof(double))>();
  ttfix::static_check<
      (sizeof(cxx14::declval<int*>()) == sizeof(int*))>();

  ttfix::static_check<has_member_value<ttfix::NonEmpty>::value>();
  ttfix::static_check<!has_member_value<int>::value>();

  EXPECT_EQ(1u, static_cast<unsigned>(
                    sizeof(tt_probe::declval_lvalue_probe(cxx14::declval<int>()))));
  EXPECT_TRUE(static_cast<bool>(has_member_value<ttfix::NonEmpty>::value));
  EXPECT_FALSE(static_cast<bool>(has_member_value<int>::value));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::declval<int>()));
}

TEST(TypeTraitsConstant, ArraySwapSwapsElementwise)
{
  int left[3] = {1, 2, 3};
  int right[3] = {4, 5, 6};

  cxx14::swap(left, right);

  EXPECT_EQ(4, left[0]);
  EXPECT_EQ(5, left[1]);
  EXPECT_EQ(6, left[2]);
  EXPECT_EQ(1, right[0]);
  EXPECT_EQ(2, right[1]);
  EXPECT_EQ(3, right[2]);

  int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int other[2][3] = {{7, 8, 9}, {10, 11, 12}};

  cxx14::swap(grid, other);

  EXPECT_EQ(7, grid[0][0]);
  EXPECT_EQ(9, grid[0][2]);
  EXPECT_EQ(12, grid[1][2]);
  EXPECT_EQ(1, other[0][0]);
  EXPECT_EQ(6, other[1][2]);
}
