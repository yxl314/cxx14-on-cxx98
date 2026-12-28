// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace tt_odr
{

const bool* true_value_address_tu2();
const bool* false_value_address_tu2();
const int* integral_value_address_tu2();
const ::std::size_t* alignment_of_double_address_tu2();
const ::std::size_t* aligned_union_alignment_address_tu2();
const bool* is_same_address_tu2();
const bool* is_pointer_address_tu2();
const bool* is_convertible_address_tu2();
const ::std::size_t* rank_address_tu2();
const ::std::size_t* extent_address_tu2();

const bool& true_value_ref_tu2();
const bool& is_convertible_ref_tu2();
const int& integral_value_ref_tu2();
const ::std::size_t& alignment_of_double_ref_tu2();
const ::std::size_t& aligned_union_alignment_ref_tu2();

bool tu2_is_same_int_int();
bool tu2_is_same_int_long();
bool tu2_is_pointer_int_ptr();
bool tu2_is_convertible_int_long();
::std::size_t tu2_rank_int2_3();
::std::size_t tu2_extent_int2_3_1();

}

TEST(TypeTraitsOdrLink, StaticMembersHaveSingleAddressAcrossTUs)
{
  ttfix::static_check<sizeof(&cxx14::true_type::value) == sizeof(const bool*)>();

  const bool* true_addr = &cxx14::true_type::value;
  const bool* false_addr = &cxx14::false_type::value;
  const int* integral_addr = &cxx14::integral_constant<int, 7>::value;
  const ::std::size_t* align_addr = &cxx14::alignment_of<double>::value;
  const ::std::size_t* union_addr =
      &cxx14::aligned_union<0, char, long double>::alignment_value;
  const bool* same_addr = &cxx14::is_same<int, int>::value;
  const bool* pointer_addr = &cxx14::is_pointer<int*>::value;
  const bool* convertible_addr = &cxx14::is_convertible<int, long>::value;
  const ::std::size_t* rank_addr = &cxx14::rank<int[2][3]>::value;
  const ::std::size_t* extent_addr = &cxx14::extent<int[2][3], 1>::value;

  EXPECT_TRUE(true_addr != 0);
  EXPECT_TRUE(false_addr != 0);
  EXPECT_TRUE(integral_addr != 0);
  EXPECT_TRUE(align_addr != 0);
  EXPECT_TRUE(union_addr != 0);
  EXPECT_TRUE(same_addr != 0);
  EXPECT_TRUE(pointer_addr != 0);
  EXPECT_TRUE(convertible_addr != 0);
  EXPECT_TRUE(rank_addr != 0);
  EXPECT_TRUE(extent_addr != 0);

  EXPECT_EQ(true_addr, tt_odr::true_value_address_tu2());
  EXPECT_EQ(false_addr, tt_odr::false_value_address_tu2());
  EXPECT_EQ(integral_addr, tt_odr::integral_value_address_tu2());
  EXPECT_EQ(align_addr, tt_odr::alignment_of_double_address_tu2());
  EXPECT_EQ(union_addr, tt_odr::aligned_union_alignment_address_tu2());
  EXPECT_EQ(same_addr, tt_odr::is_same_address_tu2());
  EXPECT_EQ(pointer_addr, tt_odr::is_pointer_address_tu2());
  EXPECT_EQ(convertible_addr, tt_odr::is_convertible_address_tu2());
  EXPECT_EQ(rank_addr, tt_odr::rank_address_tu2());
  EXPECT_EQ(extent_addr, tt_odr::extent_address_tu2());
}

TEST(TypeTraitsOdrLink, PublicTraitValuesShareIntegralConstantEntity)
{
  const bool* true_addr = &cxx14::true_type::value;
  const bool* false_addr = &cxx14::false_type::value;
  const bool* true_ic_addr = &cxx14::integral_constant<bool, true>::value;
  const bool* false_ic_addr = &cxx14::integral_constant<bool, false>::value;

  EXPECT_EQ(true_addr, true_ic_addr);
  EXPECT_EQ(false_addr, false_ic_addr);

  EXPECT_EQ((&cxx14::is_same<int, int>::value), true_addr);
  EXPECT_EQ((&cxx14::is_same<int, long>::value), false_addr);
  EXPECT_EQ((&cxx14::is_pointer<int*>::value), true_addr);
  EXPECT_EQ((&cxx14::is_pointer<int>::value), false_addr);
  EXPECT_EQ((&cxx14::is_convertible<int, long>::value), true_addr);
  EXPECT_EQ((&cxx14::is_convertible<long, int>::value), true_addr);

  EXPECT_EQ((&cxx14::rank<int[2][3]>::value),
            (&cxx14::integral_constant< ::std::size_t, 2>::value));
  EXPECT_EQ((&cxx14::extent<int[2][3], 1>::value),
            (&cxx14::integral_constant< ::std::size_t, 3>::value));

  EXPECT_TRUE(true_addr != false_addr);
  EXPECT_TRUE((&cxx14::integral_constant<int, 1>::value)
              != (&cxx14::integral_constant<int, 2>::value));
  EXPECT_TRUE((&cxx14::rank<int[2][3]>::value)
              != (&cxx14::rank<int[3]>::value));
}

TEST(TypeTraitsOdrLink, ConstReferenceBindingsAreLinkable)
{
  const bool& true_ref = cxx14::true_type::value;
  const bool& false_ref = cxx14::false_type::value;
  const bool& convertible_ref = cxx14::is_convertible<int, long>::value;
  const int& integral_ref = cxx14::integral_constant<int, 7>::value;
  const ::std::size_t& align_ref = cxx14::alignment_of<double>::value;
  const ::std::size_t& union_ref =
      cxx14::aligned_union<0, char, long double>::alignment_value;
  const bool& pointer_ref = cxx14::is_pointer<int*>::value;

  EXPECT_TRUE(true_ref);
  EXPECT_FALSE(false_ref);
  EXPECT_TRUE(convertible_ref);
  EXPECT_EQ(7, integral_ref);
  EXPECT_TRUE(pointer_ref);

  EXPECT_EQ((&true_ref), tt_odr::true_value_address_tu2());
  EXPECT_EQ((&true_ref), (&tt_odr::true_value_ref_tu2()));
  EXPECT_EQ((&false_ref), tt_odr::false_value_address_tu2());
  EXPECT_EQ((&convertible_ref), tt_odr::is_convertible_address_tu2());
  EXPECT_EQ((&convertible_ref), (&tt_odr::is_convertible_ref_tu2()));
  EXPECT_EQ((&integral_ref), tt_odr::integral_value_address_tu2());
  EXPECT_EQ((&integral_ref), (&tt_odr::integral_value_ref_tu2()));
  EXPECT_EQ((&align_ref), tt_odr::alignment_of_double_address_tu2());
  EXPECT_EQ((&align_ref), (&tt_odr::alignment_of_double_ref_tu2()));
  EXPECT_EQ((&union_ref), tt_odr::aligned_union_alignment_address_tu2());
  EXPECT_EQ((&union_ref), (&tt_odr::aligned_union_alignment_ref_tu2()));
  EXPECT_EQ((&pointer_ref), tt_odr::is_pointer_address_tu2());

  EXPECT_EQ(union_ref, cxx14::alignment_of<long double>::value);
  EXPECT_TRUE(align_ref > 0);
  EXPECT_EQ(static_cast< ::std::size_t>(2),
            static_cast< ::std::size_t>(cxx14::rank<int[2][3]>::value));
}

TEST(TypeTraitsOdrLink, StaticMemberValuesAgreeAcrossTUs)
{
  EXPECT_TRUE(tt_odr::tu2_is_same_int_int());
  EXPECT_FALSE(tt_odr::tu2_is_same_int_long());
  EXPECT_TRUE(tt_odr::tu2_is_pointer_int_ptr());
  EXPECT_TRUE(tt_odr::tu2_is_convertible_int_long());

  EXPECT_EQ(static_cast< ::std::size_t>(2), tt_odr::tu2_rank_int2_3());
  EXPECT_EQ(static_cast< ::std::size_t>(3), tt_odr::tu2_extent_int2_3_1());

  EXPECT_TRUE(tt_odr::true_value_ref_tu2());
  EXPECT_EQ(7, tt_odr::integral_value_ref_tu2());
  EXPECT_TRUE(tt_odr::is_convertible_ref_tu2());

  EXPECT_EQ(2u, static_cast<unsigned>(cxx14::rank<int[2][3]>::value));
  EXPECT_EQ(3u, static_cast<unsigned>(cxx14::extent<int[2][3], 1>::value));
  EXPECT_EQ(7, *tt_odr::integral_value_address_tu2());
  EXPECT_EQ(static_cast< ::std::size_t>(2), *tt_odr::rank_address_tu2());
  EXPECT_EQ(static_cast< ::std::size_t>(3), *tt_odr::extent_address_tu2());
}
