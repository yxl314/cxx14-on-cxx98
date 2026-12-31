// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>

namespace
{

struct odr119_base
{
};

struct odr119_derived : odr119_base
{
};

}

namespace tt119_odr
{

const bool* true_value_address_tu2();
const bool* false_value_address_tu2();
const int* integral_value_address_tu2();
const ::std::size_t* alignment_of_double_address_tu2();
const ::std::size_t* aligned_union_alignment_address_tu2();
const bool* is_pointer_address_tu2();
const bool* is_convertible_address_tu2();
const bool* is_function_address_tu2();
const bool* is_constructible_address_tu2();
const bool* is_assignable_address_tu2();
const bool* is_same_address_tu2();
const ::std::size_t* rank_address_tu2();
const ::std::size_t* extent_address_tu2();

const bool& true_value_ref_tu2();
const bool& is_convertible_ref_tu2();
const int& integral_value_ref_tu2();
const ::std::size_t& aligned_union_alignment_ref_tu2();

bool tu2_is_pointer_int_ptr();
::std::size_t tu2_rank_int3_4();
::std::size_t tu2_extent_int3_4_1();
bool tu2_is_convertible_int_long();

}

TEST(TypeTraitsCxx14OdrLink, PublicStaticMembersHaveSingleAddressAcrossTUs)
{
  const bool* true_addr = &cxx14::true_type::value;
  const bool* false_addr = &cxx14::false_type::value;
  const int* integral_addr = &cxx14::integral_constant<int, 42>::value;
  const ::std::size_t* align_addr = &cxx14::alignment_of<double>::value;
  const ::std::size_t* union_addr =
      &cxx14::aligned_union<0, char, long double>::alignment_value;
  const bool* pointer_addr = &cxx14::is_pointer<int*>::value;
  const bool* convertible_addr = &cxx14::is_convertible<int, long>::value;
  const bool* function_addr = &cxx14::is_function<int()>::value;
  const bool* constructible_addr = &cxx14::is_constructible<int, long>::value;
  const bool* assignable_addr = &cxx14::is_assignable<int&, int>::value;
  const bool* same_addr = &cxx14::is_same<int, int>::value;
  const ::std::size_t* rank_addr = &cxx14::rank<int[3][4]>::value;
  const ::std::size_t* extent_addr = &cxx14::extent<int[3][4], 1>::value;

  EXPECT_EQ(true_addr, tt119_odr::true_value_address_tu2());
  EXPECT_EQ(false_addr, tt119_odr::false_value_address_tu2());
  EXPECT_EQ(integral_addr, tt119_odr::integral_value_address_tu2());
  EXPECT_EQ(align_addr, tt119_odr::alignment_of_double_address_tu2());
  EXPECT_EQ(union_addr, tt119_odr::aligned_union_alignment_address_tu2());
  EXPECT_EQ(pointer_addr, tt119_odr::is_pointer_address_tu2());
  EXPECT_EQ(convertible_addr, tt119_odr::is_convertible_address_tu2());
  EXPECT_EQ(function_addr, tt119_odr::is_function_address_tu2());
  EXPECT_EQ(constructible_addr, tt119_odr::is_constructible_address_tu2());
  EXPECT_EQ(assignable_addr, tt119_odr::is_assignable_address_tu2());
  EXPECT_EQ(same_addr, tt119_odr::is_same_address_tu2());
  EXPECT_EQ(rank_addr, tt119_odr::rank_address_tu2());
  EXPECT_EQ(extent_addr, tt119_odr::extent_address_tu2());

  EXPECT_TRUE(true_addr != 0);
  EXPECT_TRUE(align_addr != 0);
  EXPECT_TRUE(union_addr != 0);

EXPECT_EQ(pointer_addr, true_addr);
EXPECT_EQ(same_addr, true_addr);
EXPECT_EQ(function_addr, true_addr);
EXPECT_EQ(constructible_addr, true_addr);
EXPECT_EQ(assignable_addr, true_addr);
}

TEST(TypeTraitsCxx14OdrLink, StaticMemberValuesMatchStdOracle)
{
EXPECT_TRUE(tt119_odr::tu2_is_pointer_int_ptr());
  EXPECT_TRUE(tt119_odr::tu2_is_convertible_int_long());
  EXPECT_EQ(static_cast< ::std::size_t>(2), tt119_odr::tu2_rank_int3_4());
  EXPECT_EQ(static_cast< ::std::size_t>(4), tt119_odr::tu2_extent_int3_4_1());
}

TEST(TypeTraitsCxx14OdrLink, ConstReferenceBindingsLinkToSingleDefinition)
{
  const bool& true_ref = cxx14::true_type::value;
  EXPECT_TRUE(true_ref);
  EXPECT_EQ((&true_ref), tt119_odr::true_value_address_tu2());
  EXPECT_EQ((&true_ref), (&tt119_odr::true_value_ref_tu2()));

  const bool& false_ref = cxx14::false_type::value;
  EXPECT_FALSE(false_ref);
  EXPECT_EQ((&false_ref), tt119_odr::false_value_address_tu2());

  const bool& convertible_ref = cxx14::is_convertible<int, long>::value;
  EXPECT_TRUE(convertible_ref);
  EXPECT_EQ((&convertible_ref), tt119_odr::is_convertible_address_tu2());
  EXPECT_EQ((&convertible_ref), (&tt119_odr::is_convertible_ref_tu2()));

  const int& integral_ref = cxx14::integral_constant<int, 42>::value;
  EXPECT_EQ(42, integral_ref);
  EXPECT_EQ((&integral_ref), tt119_odr::integral_value_address_tu2());
  EXPECT_EQ((&integral_ref), (&tt119_odr::integral_value_ref_tu2()));

  const ::std::size_t& union_ref =
      cxx14::aligned_union<0, char, long double>::alignment_value;
EXPECT_EQ((&union_ref), tt119_odr::aligned_union_alignment_address_tu2());
  EXPECT_EQ((&union_ref), (&tt119_odr::aligned_union_alignment_ref_tu2()));

  const ::std::size_t& align_ref = cxx14::alignment_of<double>::value;
EXPECT_EQ((&align_ref), tt119_odr::alignment_of_double_address_tu2());

  const bool& pointer_ref = cxx14::is_pointer<int*>::value;
  EXPECT_TRUE(pointer_ref);
  EXPECT_EQ((&pointer_ref), tt119_odr::is_pointer_address_tu2());
}
