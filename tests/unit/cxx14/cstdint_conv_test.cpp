// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <stdint.h>

#include <cxx14/cstdint.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

int pick(bool) { return 1; }
int pick(char) { return 2; }
int pick(signed char) { return 3; }
int pick(unsigned char) { return 4; }
int pick(short) { return 5; }
int pick(unsigned short) { return 6; }
int pick(int) { return 7; }
int pick(unsigned) { return 8; }
int pick(cxx14::int64_t) { return 11; }
int pick(cxx14::uint64_t) { return 12; }
int pick(float) { return 13; }
int pick(double) { return 14; }
int pick(long double) { return 15; }

template <typename T>
int pick(T) { return 16; }

template <typename T>
bool type_is_signed(T)
{
  const T minus_one = T(-1);
  const T one = T(1);
  return minus_one < one;
}

enum unscoped_enum { ENUM_A = 1 };
struct no_conversion { };

template <typename C, typename H>
void check_same_alias()
{
  EXPECT_TRUE(((bool)cxx14::is_same<C, H>::value));
}

template <typename C, typename H>
void check_pick_alias()
{
  EXPECT_EQ(pick(C()), pick(H()));
}

template <typename C, typename H>
void check_conv_from_host_alias()
{
  EXPECT_EQ(((bool)cxx14::is_convertible<int, C>::value),
            ((bool)cxx14::is_convertible<int, H>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<double, C>::value),
            ((bool)cxx14::is_convertible<double, H>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<void*, C>::value),
            ((bool)cxx14::is_convertible<void*, H>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<C, double>::value),
            ((bool)cxx14::is_convertible<H, double>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<C, bool>::value),
            ((bool)cxx14::is_convertible<H, bool>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<C, void*>::value),
            ((bool)cxx14::is_convertible<H, void*>::value));
}

template <typename C, typename H>
void check_bool_alias()
{
  const C zero = C(0);
  const C one = C(1);
  bool bz = zero;
  bool bo = one;
  EXPECT_FALSE(bz);
  EXPECT_TRUE(bo);
  EXPECT_TRUE(!zero);
  EXPECT_FALSE(!one);
  EXPECT_FALSE(zero && one);
  EXPECT_TRUE(zero || one);
  EXPECT_EQ(2, zero ? 1 : 2);
  EXPECT_EQ(1, one ? 1 : 2);
  const H host_minus_one = H(-1);
  const H host_one = H(1);
  EXPECT_EQ(static_cast<int>(type_is_signed(zero)),
            static_cast<int>(host_minus_one < host_one));
}

template <typename C>
void check_scalar_alias()
{
  EXPECT_TRUE(((bool)cxx14::is_copy_constructible<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_copy_assignable<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_move_constructible<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_move_assignable<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_trivially_copyable<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_standard_layout<C>::value));
  EXPECT_FALSE(((bool)cxx14::is_class<C>::value));
  EXPECT_FALSE(((bool)cxx14::is_enum<C>::value));
}

}

TEST(CstdintConversion, AliasesAreHostTypesAndOverloadResolutionMatches)
{
  check_same_alias<cxx14::int8_t, ::int8_t>();
  check_same_alias<cxx14::int16_t, ::int16_t>();
  check_same_alias<cxx14::int32_t, ::int32_t>();
  check_same_alias<cxx14::int64_t, ::int64_t>();
  check_same_alias<cxx14::uint8_t, ::uint8_t>();
  check_same_alias<cxx14::uint16_t, ::uint16_t>();
  check_same_alias<cxx14::uint32_t, ::uint32_t>();
  check_same_alias<cxx14::uint64_t, ::uint64_t>();
  check_same_alias<cxx14::int_least8_t, ::int_least8_t>();
  check_same_alias<cxx14::int_least16_t, ::int_least16_t>();
  check_same_alias<cxx14::int_least32_t, ::int_least32_t>();
  check_same_alias<cxx14::int_least64_t, ::int_least64_t>();
  check_same_alias<cxx14::uint_least8_t, ::uint_least8_t>();
  check_same_alias<cxx14::uint_least16_t, ::uint_least16_t>();
  check_same_alias<cxx14::uint_least32_t, ::uint_least32_t>();
  check_same_alias<cxx14::uint_least64_t, ::uint_least64_t>();
  check_same_alias<cxx14::int_fast8_t, ::int_fast8_t>();
  check_same_alias<cxx14::int_fast16_t, ::int_fast16_t>();
  check_same_alias<cxx14::int_fast32_t, ::int_fast32_t>();
  check_same_alias<cxx14::int_fast64_t, ::int_fast64_t>();
  check_same_alias<cxx14::uint_fast8_t, ::uint_fast8_t>();
  check_same_alias<cxx14::uint_fast16_t, ::uint_fast16_t>();
  check_same_alias<cxx14::uint_fast32_t, ::uint_fast32_t>();
  check_same_alias<cxx14::uint_fast64_t, ::uint_fast64_t>();
  check_same_alias<cxx14::intptr_t, ::intptr_t>();
  check_same_alias<cxx14::uintptr_t, ::uintptr_t>();
  check_same_alias<cxx14::intmax_t, ::intmax_t>();
  check_same_alias<cxx14::uintmax_t, ::uintmax_t>();

  check_pick_alias<cxx14::int8_t, ::int8_t>();
  check_pick_alias<cxx14::int16_t, ::int16_t>();
  check_pick_alias<cxx14::int32_t, ::int32_t>();
  check_pick_alias<cxx14::int64_t, ::int64_t>();
  check_pick_alias<cxx14::uint8_t, ::uint8_t>();
  check_pick_alias<cxx14::uint16_t, ::uint16_t>();
  check_pick_alias<cxx14::uint32_t, ::uint32_t>();
  check_pick_alias<cxx14::uint64_t, ::uint64_t>();
  check_pick_alias<cxx14::int_least8_t, ::int_least8_t>();
  check_pick_alias<cxx14::int_least16_t, ::int_least16_t>();
  check_pick_alias<cxx14::int_least32_t, ::int_least32_t>();
  check_pick_alias<cxx14::int_least64_t, ::int_least64_t>();
  check_pick_alias<cxx14::uint_least8_t, ::uint_least8_t>();
  check_pick_alias<cxx14::uint_least16_t, ::uint_least16_t>();
  check_pick_alias<cxx14::uint_least32_t, ::uint_least32_t>();
  check_pick_alias<cxx14::uint_least64_t, ::uint_least64_t>();
  check_pick_alias<cxx14::int_fast8_t, ::int_fast8_t>();
  check_pick_alias<cxx14::int_fast16_t, ::int_fast16_t>();
  check_pick_alias<cxx14::int_fast32_t, ::int_fast32_t>();
  check_pick_alias<cxx14::int_fast64_t, ::int_fast64_t>();
  check_pick_alias<cxx14::uint_fast8_t, ::uint_fast8_t>();
  check_pick_alias<cxx14::uint_fast16_t, ::uint_fast16_t>();
  check_pick_alias<cxx14::uint_fast32_t, ::uint_fast32_t>();
  check_pick_alias<cxx14::uint_fast64_t, ::uint_fast64_t>();
  check_pick_alias<cxx14::intptr_t, ::intptr_t>();
  check_pick_alias<cxx14::uintptr_t, ::uintptr_t>();
  check_pick_alias<cxx14::intmax_t, ::intmax_t>();
  check_pick_alias<cxx14::uintmax_t, ::uintmax_t>();

  EXPECT_EQ(pick(+cxx14::int8_t(0)), pick(+(::int8_t)0));
  EXPECT_EQ(pick(+cxx14::uint8_t(0)), pick(+(::uint8_t)0));
  EXPECT_EQ(pick(+cxx14::int16_t(0)), pick(+(::int16_t)0));
  EXPECT_EQ(pick(+cxx14::uint16_t(0)), pick(+(::uint16_t)0));
  EXPECT_EQ(pick(+cxx14::int32_t(0)), pick(+(::int32_t)0));
  EXPECT_EQ(pick(+cxx14::uint32_t(0)), pick(+(::uint32_t)0));
  EXPECT_EQ(pick(+cxx14::int64_t(0)), pick(+(::int64_t)0));
  EXPECT_EQ(pick(+cxx14::uint64_t(0)), pick(+(::uint64_t)0));
  EXPECT_EQ(pick(+cxx14::int_fast16_t(0)), pick(+(::int_fast16_t)0));
  EXPECT_EQ(pick(+cxx14::uint_fast32_t(0)), pick(+(::uint_fast32_t)0));

  EXPECT_EQ(1, pick(true));
  EXPECT_EQ(2, pick('a'));
  EXPECT_EQ(11, pick(cxx14::int64_t(1)));
  EXPECT_EQ(12, pick(cxx14::uint64_t(1)));
  EXPECT_EQ(13, pick(1.5f));
  EXPECT_EQ(14, pick(1.5));
  EXPECT_EQ(15, pick(1.5L));
}

TEST(CstdintConversion, ImplicitConversionBoundaries)
{
  EXPECT_TRUE(((bool)cxx14::is_convertible<int, cxx14::int8_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<int, cxx14::uint64_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<double, cxx14::int64_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::int64_t, double>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::uint64_t,
                                          cxx14::int32_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<bool, cxx14::uint8_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<char, cxx14::int32_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::int32_t, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::uint64_t, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<double, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<unscoped_enum,
                                          cxx14::int32_t>::value));

  EXPECT_FALSE(((bool)cxx14::is_convertible<void*, cxx14::intptr_t>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<void*, cxx14::uintptr_t>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::intptr_t, void*>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::uintptr_t, void*>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::intptr_t,
                                          cxx14::uintptr_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<void*, bool>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::intptr_t, int*>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<int, int*>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<no_conversion,
                                           cxx14::int32_t>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::int32_t,
                                           no_conversion>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::int32_t,
                                           unscoped_enum>::value));

  check_conv_from_host_alias<cxx14::int8_t, ::int8_t>();
  check_conv_from_host_alias<cxx14::int16_t, ::int16_t>();
  check_conv_from_host_alias<cxx14::int32_t, ::int32_t>();
  check_conv_from_host_alias<cxx14::int64_t, ::int64_t>();
  check_conv_from_host_alias<cxx14::uint8_t, ::uint8_t>();
  check_conv_from_host_alias<cxx14::uint16_t, ::uint16_t>();
  check_conv_from_host_alias<cxx14::uint32_t, ::uint32_t>();
  check_conv_from_host_alias<cxx14::uint64_t, ::uint64_t>();
  check_conv_from_host_alias<cxx14::int_least8_t, ::int_least8_t>();
  check_conv_from_host_alias<cxx14::int_least16_t, ::int_least16_t>();
  check_conv_from_host_alias<cxx14::int_least32_t, ::int_least32_t>();
  check_conv_from_host_alias<cxx14::int_least64_t, ::int_least64_t>();
  check_conv_from_host_alias<cxx14::uint_least8_t, ::uint_least8_t>();
  check_conv_from_host_alias<cxx14::uint_least16_t, ::uint_least16_t>();
  check_conv_from_host_alias<cxx14::uint_least32_t, ::uint_least32_t>();
  check_conv_from_host_alias<cxx14::uint_least64_t, ::uint_least64_t>();
  check_conv_from_host_alias<cxx14::int_fast8_t, ::int_fast8_t>();
  check_conv_from_host_alias<cxx14::int_fast16_t, ::int_fast16_t>();
  check_conv_from_host_alias<cxx14::int_fast32_t, ::int_fast32_t>();
  check_conv_from_host_alias<cxx14::int_fast64_t, ::int_fast64_t>();
  check_conv_from_host_alias<cxx14::uint_fast8_t, ::uint_fast8_t>();
  check_conv_from_host_alias<cxx14::uint_fast16_t, ::uint_fast16_t>();
  check_conv_from_host_alias<cxx14::uint_fast32_t, ::uint_fast32_t>();
  check_conv_from_host_alias<cxx14::uint_fast64_t, ::uint_fast64_t>();
  check_conv_from_host_alias<cxx14::intptr_t, ::intptr_t>();
  check_conv_from_host_alias<cxx14::uintptr_t, ::uintptr_t>();
  check_conv_from_host_alias<cxx14::intmax_t, ::intmax_t>();
  check_conv_from_host_alias<cxx14::uintmax_t, ::uintmax_t>();
}

TEST(CstdintConversion, ImplicitValuesMatchHost)
{
  const double one_point_nine = 1.9;
  const cxx14::int32_t i_from_double =
      static_cast<cxx14::int32_t>(one_point_nine);
  const ::int32_t host_i = static_cast< ::int32_t>(one_point_nine);
  EXPECT_EQ(host_i, i_from_double);
  EXPECT_EQ(1, i_from_double);

  const cxx14::int64_t l_from_int = 5;
  EXPECT_EQ(5, static_cast<int>(l_from_int));
  const cxx14::int32_t c_from_char = 'A';
  EXPECT_EQ(65, c_from_char);
  const cxx14::int32_t b_from_bool = true;
  EXPECT_EQ(1, b_from_bool);
  const cxx14::uint8_t u_from_int = 7;
  EXPECT_EQ(7u, static_cast<unsigned>(u_from_int));
  const double d_from_i64 = cxx14::int64_t(5);
  EXPECT_EQ(5.0, d_from_i64);

  const cxx14::int8_t a8 = -5;
  const cxx14::uint8_t b8 = 250;
  const ::int8_t host_a8 = -5;
  const ::uint8_t host_b8 = 250;
  EXPECT_EQ(static_cast<int>(host_a8 + host_b8),
            static_cast<int>(a8 + b8));
  EXPECT_EQ(245, static_cast<int>(a8 + b8));

  const cxx14::int32_t e = ENUM_A;
  EXPECT_EQ(1, e);

  int object = 42;
  const cxx14::intptr_t ip = reinterpret_cast<cxx14::intptr_t>(&object);
  const cxx14::uintptr_t up = reinterpret_cast<cxx14::uintptr_t>(&object);
  int* from_ip = reinterpret_cast<int*>(ip);
  int* from_up = reinterpret_cast<int*>(up);
  EXPECT_EQ(&object, from_ip);
  EXPECT_EQ(&object, from_up);
  EXPECT_EQ(42, *from_ip);
  EXPECT_EQ(static_cast<cxx14::uintptr_t>(ip), up);
}

TEST(CstdintConversion, BoolConversionsAreStandardImplicit)
{
  check_bool_alias<cxx14::int8_t, ::int8_t>();
  check_bool_alias<cxx14::int16_t, ::int16_t>();
  check_bool_alias<cxx14::int32_t, ::int32_t>();
  check_bool_alias<cxx14::int64_t, ::int64_t>();
  check_bool_alias<cxx14::uint8_t, ::uint8_t>();
  check_bool_alias<cxx14::uint16_t, ::uint16_t>();
  check_bool_alias<cxx14::uint32_t, ::uint32_t>();
  check_bool_alias<cxx14::uint64_t, ::uint64_t>();
  check_bool_alias<cxx14::int_least8_t, ::int_least8_t>();
  check_bool_alias<cxx14::int_least16_t, ::int_least16_t>();
  check_bool_alias<cxx14::int_least32_t, ::int_least32_t>();
  check_bool_alias<cxx14::int_least64_t, ::int_least64_t>();
  check_bool_alias<cxx14::uint_least8_t, ::uint_least8_t>();
  check_bool_alias<cxx14::uint_least16_t, ::uint_least16_t>();
  check_bool_alias<cxx14::uint_least32_t, ::uint_least32_t>();
  check_bool_alias<cxx14::uint_least64_t, ::uint_least64_t>();
  check_bool_alias<cxx14::int_fast8_t, ::int_fast8_t>();
  check_bool_alias<cxx14::int_fast16_t, ::int_fast16_t>();
  check_bool_alias<cxx14::int_fast32_t, ::int_fast32_t>();
  check_bool_alias<cxx14::int_fast64_t, ::int_fast64_t>();
  check_bool_alias<cxx14::uint_fast8_t, ::uint_fast8_t>();
  check_bool_alias<cxx14::uint_fast16_t, ::uint_fast16_t>();
  check_bool_alias<cxx14::uint_fast32_t, ::uint_fast32_t>();
  check_bool_alias<cxx14::uint_fast64_t, ::uint_fast64_t>();
  check_bool_alias<cxx14::intptr_t, ::intptr_t>();
  check_bool_alias<cxx14::uintptr_t, ::uintptr_t>();
  check_bool_alias<cxx14::intmax_t, ::intmax_t>();
  check_bool_alias<cxx14::uintmax_t, ::uintmax_t>();

  int object = 1;
  int* non_null = &object;
  int* null_ptr = 0;
  const bool bp = non_null;
  const bool bn = null_ptr;
  EXPECT_TRUE(bp);
  EXPECT_FALSE(bn);
}

TEST(CstdintConversion, PointerIntegerAndMacroWidths)
{
  EXPECT_EQ(sizeof(void*), sizeof(cxx14::intptr_t));
  EXPECT_EQ(sizeof(void*), sizeof(cxx14::uintptr_t));
  EXPECT_TRUE(sizeof(cxx14::intmax_t) >= 8);
  EXPECT_TRUE(sizeof(cxx14::uintmax_t) >= 8);
}

TEST(CstdintConversion, ConstantMacroTypesAndValues)
{
  EXPECT_EQ(1, static_cast<int>(INT8_C(1)));
  EXPECT_EQ(1, static_cast<int>(INT16_C(1)));
  EXPECT_EQ(1, static_cast<int>(INT32_C(1)));
  EXPECT_EQ(1u, static_cast<unsigned>(UINT8_C(1)));
  EXPECT_EQ(1u, static_cast<unsigned>(UINT16_C(1)));
  EXPECT_EQ(1u, static_cast<unsigned>(UINT32_C(1)));

  EXPECT_TRUE(sizeof(INT8_C(1)) >= sizeof(cxx14::int_least8_t));
  EXPECT_TRUE(sizeof(INT16_C(1)) >= sizeof(cxx14::int_least16_t));
  EXPECT_TRUE(sizeof(UINT8_C(1)) >= sizeof(cxx14::uint_least8_t));
  EXPECT_TRUE(sizeof(UINT16_C(1)) >= sizeof(cxx14::uint_least16_t));
  EXPECT_EQ(sizeof(cxx14::int_least32_t), sizeof(INT32_C(1)));
  EXPECT_EQ(sizeof(cxx14::uint_least32_t), sizeof(UINT32_C(1)));

  EXPECT_TRUE(type_is_signed(INT32_C(1)));
  EXPECT_FALSE(type_is_signed(UINT32_C(1)));

  EXPECT_EQ(-128, static_cast<int>(INT8_MIN));
  EXPECT_EQ(127, static_cast<int>(INT8_MAX));
  EXPECT_EQ(255u, static_cast<unsigned>(UINT8_MAX));
  EXPECT_EQ(32767, static_cast<int>(INT16_MAX));
  EXPECT_EQ(65535u, static_cast<unsigned>(UINT16_MAX));
  EXPECT_EQ(2147483647, INT32_MAX);
  EXPECT_EQ(4294967295u, UINT32_MAX);
}

TEST(CstdintConversion, MoveOnlyNotApplicableToScalarAliases)
{
  check_scalar_alias<cxx14::int8_t>();
  check_scalar_alias<cxx14::int16_t>();
  check_scalar_alias<cxx14::int32_t>();
  check_scalar_alias<cxx14::int64_t>();
  check_scalar_alias<cxx14::uint8_t>();
  check_scalar_alias<cxx14::uint16_t>();
  check_scalar_alias<cxx14::uint32_t>();
  check_scalar_alias<cxx14::uint64_t>();
  check_scalar_alias<cxx14::int_least8_t>();
  check_scalar_alias<cxx14::int_least16_t>();
  check_scalar_alias<cxx14::int_least32_t>();
  check_scalar_alias<cxx14::int_least64_t>();
  check_scalar_alias<cxx14::uint_least8_t>();
  check_scalar_alias<cxx14::uint_least16_t>();
  check_scalar_alias<cxx14::uint_least32_t>();
  check_scalar_alias<cxx14::uint_least64_t>();
  check_scalar_alias<cxx14::int_fast8_t>();
  check_scalar_alias<cxx14::int_fast16_t>();
  check_scalar_alias<cxx14::int_fast32_t>();
  check_scalar_alias<cxx14::int_fast64_t>();
  check_scalar_alias<cxx14::uint_fast8_t>();
  check_scalar_alias<cxx14::uint_fast16_t>();
  check_scalar_alias<cxx14::uint_fast32_t>();
  check_scalar_alias<cxx14::uint_fast64_t>();
  check_scalar_alias<cxx14::intptr_t>();
  check_scalar_alias<cxx14::uintptr_t>();
  check_scalar_alias<cxx14::intmax_t>();
  check_scalar_alias<cxx14::uintmax_t>();

  cxx14::int64_t original = 123;
  cxx14::int64_t copied(original);
  cxx14::int64_t assigned = 0;
  assigned = original;
  copied = 456;
  EXPECT_EQ(123, static_cast<int>(original));
  EXPECT_EQ(456, static_cast<int>(copied));
  EXPECT_EQ(123, static_cast<int>(assigned));

  cxx14::int32_t array[3] = { 1, 2, 3 };
  cxx14::int32_t array_copy[3] = { 0, 0, 0 };
  for (int i = 0; i < 3; ++i) array_copy[i] = array[i];
  EXPECT_EQ(2, array_copy[1]);
}
