// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式（标准版本分支）· 1.1.9 声明与链接 ODR 回归。
//
// 属性族 / 契约：`docs/test-contract/type_traits.md` §1 A30（true_type/false_type）、
// A31（integral_constant::value 的类外定义 / ODR）、A05/A12/A27/A50/A51（判定与
// 数组 trait 的 value）、B01/B13/B30（constructible/assignable/convertible value）、
// B32（aligned_union::alignment_value）、B33（alignment_of）、B39（内部探针 ODR
// 定义边界）。
//
// 口径：C++14 标准模式（`-std=c++14`）下，所有公开静态数据成员在 2-TU 链接后
// 必须各自只有**一个**定义与地址；`const&` 绑定/取址必须可链接；公开 trait 的
// `value` 均落到 `integral_constant<bool|size_t, V>::value`，同一 V 的公开 trait
// 共享同一实体、不同 V 互异；数值与宿主 `std` 的 `::value` 逐项一致（标准强制
// 可观察语义，仅作 oracle）。
//
// 2-TU 约定：本文件（主 TU）+ `type_traits_cxx14_odr_link_test_tu2.cpp`（辅助 TU，
// 由 tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接，不改 CMake）。内部探针的
// 类外定义属实现细节（非公开名，R14 禁止测试引用），只由契约 B39 与报告登记；
// 本文件锁公开 ODR 面。不写任何条件编译分支。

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

} // namespace

namespace tt119_odr
{

// 辅助 TU `type_traits_cxx14_odr_link_test_tu2.cpp` 提供的地址 / 引用 / 读取函数。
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

} // namespace tt119_odr

// 契约 A30 / A31 / B39：C++14 标准模式下，公开静态数据成员取址在 2-TU 链接后
// 必须指向同一实体（ODR-use 链接回归面）；trait value 实体的身份归属自
// integral_constant<bool|size_t, V>。
// CONTRACT: type_traits:A30
// CONTRACT: type_traits:A31
// CONTRACT: type_traits:B39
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

  // 非空检查：地址必须来自真实定义，而非空指针/未解析占位。
  EXPECT_TRUE(true_addr != 0);
  EXPECT_TRUE(align_addr != 0);
  EXPECT_TRUE(union_addr != 0);

  // value 实体身份：bool trait 的 value 就是 true_type/false_type::value。
  EXPECT_EQ(true_addr, (&cxx14::integral_constant<bool, true>::value));
  EXPECT_EQ(false_addr, (&cxx14::integral_constant<bool, false>::value));
  EXPECT_EQ(pointer_addr, true_addr);
  EXPECT_EQ((&cxx14::is_pointer<int>::value), false_addr);
  EXPECT_EQ(same_addr, true_addr);
  EXPECT_EQ((&cxx14::is_same<int, long>::value), false_addr);
  EXPECT_EQ((&cxx14::is_same<odr119_derived, odr119_base>::value), false_addr);
  EXPECT_EQ((&cxx14::is_convertible<odr119_derived, odr119_base>::value),
            true_addr);
  EXPECT_EQ((&cxx14::is_convertible<odr119_base, odr119_derived>::value),
            false_addr);
  EXPECT_EQ(function_addr, true_addr);
  EXPECT_EQ((&cxx14::is_function<int>::value), false_addr);
  EXPECT_EQ(constructible_addr, true_addr);
  EXPECT_EQ((&cxx14::is_constructible<int, int, int>::value), false_addr);
  EXPECT_EQ(assignable_addr, true_addr);
  EXPECT_EQ((&cxx14::is_assignable<const int&, int>::value), false_addr);
  EXPECT_EQ((&cxx14::is_convertible<int, long>::value), true_addr);

  // 数组 trait 的 value 实体身份：integral_constant<::std::size_t, V>。
  EXPECT_EQ(rank_addr, (&cxx14::integral_constant< ::std::size_t, 2>::value));
  EXPECT_EQ(extent_addr, (&cxx14::integral_constant< ::std::size_t, 4>::value));
  EXPECT_EQ((&cxx14::rank<int>::value),
            (&cxx14::integral_constant< ::std::size_t, 0>::value));
}

// 契约 B30 / B32 / B33：静态数据成员的数值与标准强制可观察语义一致（宿主 std
// 仅作 oracle）；并从辅助 TU 读取，确认两 TU 观察到同一实体。
// CONTRACT: type_traits:B30
// CONTRACT: type_traits:B32
// CONTRACT: type_traits:B33
TEST(TypeTraitsCxx14OdrLink, StaticMemberValuesMatchStdOracle)
{
  EXPECT_EQ(cxx14::true_type::value, ::std::true_type::value);
  EXPECT_EQ(cxx14::false_type::value, ::std::false_type::value);
  EXPECT_EQ((cxx14::integral_constant<int, 42>::value),
            (::std::integral_constant<int, 42>::value));
  EXPECT_EQ(cxx14::alignment_of<double>::value,
            ::std::alignment_of<double>::value);
  EXPECT_EQ(cxx14::alignment_of<long double>::value,
            ::std::alignment_of<long double>::value);
  EXPECT_EQ((cxx14::aligned_union<0, char, long double>::alignment_value),
            ::std::alignment_of<long double>::value);
  EXPECT_EQ(cxx14::is_pointer<int*>::value, ::std::is_pointer<int*>::value);
  EXPECT_EQ(cxx14::is_pointer<int>::value, ::std::is_pointer<int>::value);
  EXPECT_EQ(cxx14::is_function<int()>::value, ::std::is_function<int()>::value);
  EXPECT_EQ(cxx14::is_function<int>::value, ::std::is_function<int>::value);
  EXPECT_EQ((cxx14::is_constructible<int, long>::value),
            (::std::is_constructible<int, long>::value));
  EXPECT_EQ((cxx14::is_assignable<int&, int>::value),
            (::std::is_assignable<int&, int>::value));
  EXPECT_EQ((cxx14::is_convertible<int, long>::value),
            (::std::is_convertible<int, long>::value));
  EXPECT_EQ((cxx14::is_convertible<odr119_derived, odr119_base>::value),
            (::std::is_convertible<odr119_derived, odr119_base>::value));
  EXPECT_EQ((cxx14::is_same<int, int>::value),
            (::std::is_same<int, int>::value));
  EXPECT_EQ((cxx14::is_same<int, long>::value),
            (::std::is_same<int, long>::value));
  EXPECT_EQ(cxx14::rank<int[3][4]>::value, ::std::rank<int[3][4]>::value);
  EXPECT_EQ((cxx14::extent<int[3][4], 1>::value),
            (::std::extent<int[3][4], 1>::value));

  // 边界数值用 alignof 直查（C++14 标准语义；x86_64/i386/arm64 通用）。
  EXPECT_EQ(cxx14::alignment_of<double>::value,
            static_cast< ::std::size_t>(alignof(double)));
  EXPECT_EQ((cxx14::aligned_union<0, char, long double>::alignment_value),
            static_cast< ::std::size_t>(alignof(long double)));

  // 辅助 TU 读取的数值与主 TU / std oracle 一致（同一实体、同一结果）。
  EXPECT_TRUE(tt119_odr::tu2_is_pointer_int_ptr());
  EXPECT_TRUE(tt119_odr::tu2_is_convertible_int_long());
  EXPECT_EQ(static_cast< ::std::size_t>(2), tt119_odr::tu2_rank_int3_4());
  EXPECT_EQ(static_cast< ::std::size_t>(4), tt119_odr::tu2_extent_int3_4_1());
  EXPECT_EQ(*tt119_odr::rank_address_tu2(),
            static_cast< ::std::size_t>(::std::rank<int[3][4]>::value));
  EXPECT_EQ(*tt119_odr::extent_address_tu2(),
            static_cast< ::std::size_t>(::std::extent<int[3][4], 1>::value));
  EXPECT_EQ(*tt119_odr::alignment_of_double_address_tu2(),
            static_cast< ::std::size_t>(::std::alignment_of<double>::value));
  EXPECT_EQ(*tt119_odr::aligned_union_alignment_address_tu2(),
            static_cast< ::std::size_t>(::std::alignment_of<long double>::value));
}

// 契约 A31 / B32 / B33：常量对象绑定到 const 引用（合法 odr-use）必须链接到
// 头内唯一类外定义；跨 TU 的引用与地址一致。
// CONTRACT: type_traits:A31
// CONTRACT: type_traits:B33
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
  EXPECT_EQ(union_ref, static_cast< ::std::size_t>(alignof(long double)));
  EXPECT_EQ((&union_ref), tt119_odr::aligned_union_alignment_address_tu2());
  EXPECT_EQ((&union_ref), (&tt119_odr::aligned_union_alignment_ref_tu2()));

  const ::std::size_t& align_ref = cxx14::alignment_of<double>::value;
  EXPECT_EQ(align_ref, static_cast< ::std::size_t>(alignof(double)));
  EXPECT_EQ((&align_ref), tt119_odr::alignment_of_double_address_tu2());

  const bool& pointer_ref = cxx14::is_pointer<int*>::value;
  EXPECT_TRUE(pointer_ref);
  EXPECT_EQ((&pointer_ref), tt119_odr::is_pointer_address_tu2());
}

// 契约 A30 / A31 / B39：不同实体地址互异（防误合并/误引用），同值同实体的
// 公开 trait 共享同一地址；对比验证实体唯一性。
// CONTRACT: type_traits:B39
TEST(TypeTraitsCxx14OdrLink, StaticMemberAddressesRemainDistinctPerEntity)
{
  EXPECT_NE(&cxx14::true_type::value, &cxx14::false_type::value);
  EXPECT_NE((&cxx14::integral_constant<int, 1>::value),
            (&cxx14::integral_constant<int, 2>::value));
  EXPECT_NE(static_cast<const void*>(&cxx14::integral_constant<int, 42>::value),
            static_cast<const void*>(&cxx14::alignment_of<double>::value));
  EXPECT_NE(static_cast<const void*>(&cxx14::is_pointer<int>::value),
            static_cast<const void*>(&cxx14::is_pointer<int*>::value));

  // 同值同实体：不同公开 trait 的同值 value 必须指向同一地址。
  EXPECT_EQ((&cxx14::is_pointer<int*>::value),
            (&cxx14::is_same<int*, int*>::value));
  EXPECT_EQ((&cxx14::is_function<int()>::value),
            (&cxx14::is_constructible<int, long>::value));
  EXPECT_EQ((&cxx14::is_same<int, long>::value),
            (&cxx14::is_pointer<int>::value));
}
