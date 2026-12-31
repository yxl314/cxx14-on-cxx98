// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <stdint.h>

#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#define CSTDINT_ASSERT_SCALAR(T)                                         \
  CXX14_STATIC_ASSERT((cxx14::is_integral<cxx14::T>::value), cstdint_int_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_scalar<cxx14::T>::value), cstdint_scalar_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_arithmetic<cxx14::T>::value), cstdint_arith_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_fundamental<cxx14::T>::value), cstdint_fund_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_compound<cxx14::T>::value), cstdint_compound_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_class<cxx14::T>::value), cstdint_class_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_enum<cxx14::T>::value), cstdint_enum_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_union<cxx14::T>::value), cstdint_union_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_reference<cxx14::T>::value), cstdint_ref_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_array<cxx14::T>::value), cstdint_arr_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_function<cxx14::T>::value), cstdint_fun_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_pointer<cxx14::T>::value), cstdint_ptr_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_member_pointer<cxx14::T>::value), cstdint_mptr_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_void<cxx14::T>::value), cstdint_void_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_const<cxx14::T>::value), cstdint_const_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_volatile<cxx14::T>::value), cstdint_vol_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_empty<cxx14::T>::value), cstdint_empty_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_polymorphic<cxx14::T>::value), cstdint_poly_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_abstract<cxx14::T>::value), cstdint_abs_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivial<cxx14::T>::value), cstdint_triv_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_copyable<cxx14::T>::value), cstdint_tc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_standard_layout<cxx14::T>::value), cstdint_sl_##T)

#define CSTDINT_ASSERT_SPECIAL_MEMBERS(T)                               \
  CXX14_STATIC_ASSERT((cxx14::is_default_constructible<cxx14::T>::value), sm_dc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_copy_constructible<cxx14::T>::value), sm_cc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_move_constructible<cxx14::T>::value), sm_mc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_copy_assignable<cxx14::T>::value), sm_ca_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_move_assignable<cxx14::T>::value), sm_ma_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_destructible<cxx14::T>::value), sm_dt_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_default_constructible<cxx14::T>::value), sm_tdc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_copy_constructible<cxx14::T>::value), sm_tcc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_copy_assignable<cxx14::T>::value), sm_tca_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_move_constructible<cxx14::T>::value), sm_tmc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_move_assignable<cxx14::T>::value), sm_tma_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_destructible<cxx14::T>::value), sm_tdt_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_default_constructible<cxx14::T>::value), sm_ndc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_copy_constructible<cxx14::T>::value), sm_ncc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_copy_assignable<cxx14::T>::value), sm_nca_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_move_constructible<cxx14::T>::value), sm_nmc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_move_assignable<cxx14::T>::value), sm_nma_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_destructible<cxx14::T>::value), sm_ndt_##T)

#define CSTDINT_ASSERT_ALL(T)                                           \
  CSTDINT_ASSERT_SCALAR(T);                                             \
  CSTDINT_ASSERT_SPECIAL_MEMBERS(T)

CSTDINT_ASSERT_ALL(int8_t);
CSTDINT_ASSERT_ALL(int16_t);
CSTDINT_ASSERT_ALL(int32_t);
CSTDINT_ASSERT_ALL(int64_t);
CSTDINT_ASSERT_ALL(uint8_t);
CSTDINT_ASSERT_ALL(uint16_t);
CSTDINT_ASSERT_ALL(uint32_t);
CSTDINT_ASSERT_ALL(uint64_t);
CSTDINT_ASSERT_ALL(int_least8_t);
CSTDINT_ASSERT_ALL(int_least16_t);
CSTDINT_ASSERT_ALL(int_least32_t);
CSTDINT_ASSERT_ALL(int_least64_t);
CSTDINT_ASSERT_ALL(uint_least8_t);
CSTDINT_ASSERT_ALL(uint_least16_t);
CSTDINT_ASSERT_ALL(uint_least32_t);
CSTDINT_ASSERT_ALL(uint_least64_t);
CSTDINT_ASSERT_ALL(int_fast8_t);
CSTDINT_ASSERT_ALL(int_fast16_t);
CSTDINT_ASSERT_ALL(int_fast32_t);
CSTDINT_ASSERT_ALL(int_fast64_t);
CSTDINT_ASSERT_ALL(uint_fast8_t);
CSTDINT_ASSERT_ALL(uint_fast16_t);
CSTDINT_ASSERT_ALL(uint_fast32_t);
CSTDINT_ASSERT_ALL(uint_fast64_t);
CSTDINT_ASSERT_ALL(intptr_t);
CSTDINT_ASSERT_ALL(uintptr_t);
CSTDINT_ASSERT_ALL(intmax_t);
CSTDINT_ASSERT_ALL(uintmax_t);

TEST(CstdintSpecialMembers, PublicNamesAndScalarValueSemantics)
{
  cxx14::int8_t a8 = 1;
  cxx14::uint64_t u64 = 2;
  cxx14::intmax_t im = 3;
  cxx14::intptr_t ip = 4;
  cxx14::int_fast16_t if16 = 5;
  cxx14::uint_least32_t ul32 = 6;
  {
    using cxx14::int32_t;
    using cxx14::uint64_t;
    int32_t ux = 7;
    uint64_t uy = 8;
    EXPECT_EQ(7, static_cast<int>(ux));
    EXPECT_EQ(8u, static_cast<unsigned>(uy));
  }
  EXPECT_EQ(1, static_cast<int>(a8));
  EXPECT_EQ(2u, static_cast<unsigned>(u64));
  EXPECT_EQ(3, static_cast<int>(im));
  EXPECT_EQ(4, static_cast<int>(ip));
  EXPECT_EQ(5, static_cast<int>(if16));
  EXPECT_EQ(6u, static_cast<unsigned>(ul32));

  cxx14::int64_t x = 42;
  cxx14::int64_t y = x;
  cxx14::int64_t z(x);
  cxx14::int64_t w;
  w = y;
  EXPECT_EQ(42, z);
  EXPECT_EQ(42, w);
  const cxx14::int64_t cx = x;
  EXPECT_EQ(42, cx);
  EXPECT_TRUE((bool)(cxx14::is_same<const cxx14::int64_t,
                                    const ::int64_t>::value));

  EXPECT_FALSE((bool)(cxx14::is_class<cxx14::int64_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_class<cxx14::uintmax_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_union<cxx14::int32_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_enum<cxx14::int32_t>::value));
}
