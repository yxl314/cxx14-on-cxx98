// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#define HUNT_B13_STRINGIZE_RAW(x) #x
#define HUNT_B13_STRINGIZE(x) HUNT_B13_STRINGIZE_RAW(x)

#include <cxx14/cxx14.hpp>

#include <stddef.h>
#include <stdint.h>

namespace
{

template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

#define HUNT_B13_EXPECT_MACRO_DEFINED(expr) \
  EXPECT_STRNE(#expr, HUNT_B13_STRINGIZE(expr))

}

TEST(Cxx14Regression, HuntExB13FixedWidthTypesArePublic)
{
  EXPECT_TRUE((bool)(same_type<cxx14::int8_t, ::int8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int16_t, ::int16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int32_t, ::int32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int64_t, ::int64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint8_t, ::uint8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint16_t, ::uint16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint32_t, ::uint32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint64_t, ::uint64_t>::value));

  EXPECT_TRUE((bool)(same_type<cxx14::int_least8_t, ::int_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least16_t, ::int_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least32_t, ::int_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least64_t, ::int_least64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least8_t, ::uint_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least16_t, ::uint_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least32_t, ::uint_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least64_t, ::uint_least64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast8_t, ::int_fast8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast16_t, ::int_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast32_t, ::int_fast32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast64_t, ::int_fast64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast8_t, ::uint_fast8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast16_t, ::uint_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast32_t, ::uint_fast32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast64_t, ::uint_fast64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::intptr_t, ::intptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintptr_t, ::uintptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::intmax_t, ::intmax_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintmax_t, ::uintmax_t>::value));
}

TEST(Cxx14Regression, HuntExB13MacroSourceAndTempMacroRestore)
{
  HUNT_B13_EXPECT_MACRO_DEFINED((INT8_MIN));
  HUNT_B13_EXPECT_MACRO_DEFINED((UINT64_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED((INT_LEAST8_MIN));
  HUNT_B13_EXPECT_MACRO_DEFINED((UINT_LEAST64_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED((INT_FAST8_MIN));
  HUNT_B13_EXPECT_MACRO_DEFINED((INT_FAST16_MIN));
  HUNT_B13_EXPECT_MACRO_DEFINED((UINT_FAST16_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED((INTPTR_MIN));
  HUNT_B13_EXPECT_MACRO_DEFINED((UINTPTR_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED((INTMAX_MIN));
  HUNT_B13_EXPECT_MACRO_DEFINED((UINTMAX_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED((PTRDIFF_MIN));
  HUNT_B13_EXPECT_MACRO_DEFINED((PTRDIFF_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED((SIZE_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED(INT8_C(1));
  HUNT_B13_EXPECT_MACRO_DEFINED(INT64_C(1));
  HUNT_B13_EXPECT_MACRO_DEFINED(UINT64_C(1));
  HUNT_B13_EXPECT_MACRO_DEFINED(INTMAX_C(1));
  HUNT_B13_EXPECT_MACRO_DEFINED(UINTMAX_C(1));
}

TEST(Cxx14Regression, HuntExB13SizeAndAlignTypesArePublic)
{
  EXPECT_TRUE((bool)(same_type<cxx14::size_t, ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::ptrdiff_t, ::ptrdiff_t>::value));

  struct probe
  {
    char prefix;
    cxx14::max_align_t value;
  };
  struct double_probe
  {
    char prefix;
    long double value;
  };
  EXPECT_GE(offsetof(probe, value), offsetof(double_probe, value));
  EXPECT_GE(sizeof(cxx14::max_align_t), sizeof(long double));
}

TEST(Cxx14Regression, HuntExB13MinMaxMacrosUsableUnderUmbrella)
{
  EXPECT_EQ(INT8_MIN, -128);
  EXPECT_EQ(INT16_MIN, -32768);
  EXPECT_EQ(INT32_MAX, 2147483647);
  EXPECT_EQ(UINT32_MAX, 4294967295u);

  HUNT_B13_EXPECT_MACRO_DEFINED((INT64_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED((INT64_MIN));
  HUNT_B13_EXPECT_MACRO_DEFINED((UINT64_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED((INTMAX_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED((INTMAX_MIN));
  HUNT_B13_EXPECT_MACRO_DEFINED((UINTMAX_MAX));
  HUNT_B13_EXPECT_MACRO_DEFINED(INT64_C(7));
  HUNT_B13_EXPECT_MACRO_DEFINED(UINT64_C(7));
  HUNT_B13_EXPECT_MACRO_DEFINED(INTMAX_C(7));
  HUNT_B13_EXPECT_MACRO_DEFINED(UINTMAX_C(7));
}
