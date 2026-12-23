// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 1.1.9 声明与链接 ODR 回归（纯 C++98 主交付档）。
//
// 契约行：`docs/test-contract/type_traits.md` §1 A30（true_type/false_type）、
// A31（integral_constant::value 类外定义 / ODR）、A05（is_pointer）、
// A27（is_same）、A50（rank）、A51（extent）、B30（is_convertible）、
// B32（aligned_union::alignment_value）、B33（alignment_of）、B39（内部探针 ODR
// 定义边界）。
//
// 口径：C++98 档下公开静态数据成员取址 / const& 绑定必须链接到唯一类外定义；
// 2-TU 链接后同一实体的地址一致，同值公开 trait 的 value 共享
// integral_constant<bool|size_t, V>::value 实体，不同实体地址互异。
//
// 2-TU 约定：本文件（主 TU）+ `odr_link_test_tu2.cpp`（辅助 TU，由
// tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接，不改 CMake）。只使用公开
// 聚合头，不引用实现细节名（铁面测试规范 R14），不做条件编译分支。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace tt_odr
{

// 辅助 TU `odr_link_test_tu2.cpp` 提供的地址 / 引用 / 读取函数。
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

} // namespace tt_odr

// 契约 A30 / A31 / B39：C++98 档 2-TU 链接后，公开静态数据成员取址必须指向
// 同一实体且非空（类外定义 ODR 回归面）。
// CONTRACT: type_traits:A30
// CONTRACT: type_traits:A31
// CONTRACT: type_traits:B39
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

// 契约 A05 / A27 / A50 / A51 / B30：公开 trait 的 value 实体身份归属
// integral_constant<bool|size_t, V>::value；同值同实体、不同实体互异。
// CONTRACT: type_traits:A05
// CONTRACT: type_traits:A27
// CONTRACT: type_traits:A50
// CONTRACT: type_traits:A51
// CONTRACT: type_traits:B30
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

  // 不同实体地址互异（防误合并/误引用）。
  EXPECT_TRUE(true_addr != false_addr);
  EXPECT_TRUE((&cxx14::integral_constant<int, 1>::value)
              != (&cxx14::integral_constant<int, 2>::value));
  EXPECT_TRUE((&cxx14::rank<int[2][3]>::value)
              != (&cxx14::rank<int[3]>::value));
}

// 契约 A31 / B32 / B33：常量对象绑定到 const 引用（合法 odr-use）必须链接到
// 头内唯一类外定义；跨 TU 引用与地址一致。
// CONTRACT: type_traits:A31
// CONTRACT: type_traits:B32
// CONTRACT: type_traits:B33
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

  // 数组/对齐的关联性（C++98 无可移植的 alignof，按库内既有口径比较）。
  EXPECT_EQ(union_ref, cxx14::alignment_of<long double>::value);
  EXPECT_TRUE(align_ref > 0);
  EXPECT_EQ(static_cast< ::std::size_t>(2),
            static_cast< ::std::size_t>(cxx14::rank<int[2][3]>::value));
}

// 契约 A30 / A31 / B30：两 TU 读到的静态成员数值一致且等于编译期常量。
// CONTRACT: type_traits:A30
// CONTRACT: type_traits:A31
// CONTRACT: type_traits:B30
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
