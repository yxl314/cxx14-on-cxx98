// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/cstdint.hpp>

#include "unit/cxx14/support_cstdint.hpp"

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

#define CSTDINT_TEST_STRINGIZE_RAW(x) #x
#define CSTDINT_TEST_STRINGIZE(x) CSTDINT_TEST_STRINGIZE_RAW(x)

}

TEST(Cstdint, ExactWidthTypesArePublicAndCorrectSize)
{
  EXPECT_EQ(1u, (unsigned)sizeof(cxx14::int8_t));
  EXPECT_EQ(2u, (unsigned)sizeof(cxx14::int16_t));
  EXPECT_EQ(4u, (unsigned)sizeof(cxx14::int32_t));
  EXPECT_EQ(8u, (unsigned)sizeof(cxx14::int64_t));
  EXPECT_EQ(1u, (unsigned)sizeof(cxx14::uint8_t));
  EXPECT_EQ(2u, (unsigned)sizeof(cxx14::uint16_t));
  EXPECT_EQ(4u, (unsigned)sizeof(cxx14::uint32_t));
  EXPECT_EQ(8u, (unsigned)sizeof(cxx14::uint64_t));

  EXPECT_TRUE(static_cast<cxx14::int8_t>(-1) < 0);
  EXPECT_TRUE(static_cast<cxx14::int64_t>(-1) < 0);
  EXPECT_TRUE(static_cast<cxx14::uint8_t>(-1) > 0);
  EXPECT_TRUE(static_cast<cxx14::uint64_t>(-1) > 0);

  EXPECT_TRUE((bool)(same_type<cxx14::int8_t, signed char>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint8_t, unsigned char>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int16_t, short>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int32_t, int>::value));
}

TEST(Cstdint, LeastFastPointerAndMaxWidthFamilies)
{
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_least8_t) >= 1u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_least16_t) >= 2u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_least32_t) >= 4u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_least64_t) >= 8u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::uint_least64_t) >= 8u);

  EXPECT_TRUE((unsigned)sizeof(cxx14::int_fast8_t) >= 1u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_fast16_t) >= 2u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_fast32_t) >= 4u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_fast64_t) >= 8u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::uint_fast64_t) >= 8u);

  EXPECT_EQ(sizeof(void *), sizeof(cxx14::intptr_t));
  EXPECT_EQ(sizeof(void *), sizeof(cxx14::uintptr_t));
  EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(cxx14::uintmax_t));
  EXPECT_TRUE((unsigned)sizeof(cxx14::intmax_t) >= 8u);
  EXPECT_TRUE(static_cast<cxx14::intptr_t>(-1) < 0);
  EXPECT_TRUE(static_cast<cxx14::uintptr_t>(-1) > 0);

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

TEST(Cstdint, MinMaxMacrosHaveStandardValues)
{
  EXPECT_EQ(127, INT8_MAX);
  EXPECT_EQ(-128, INT8_MIN);
  EXPECT_EQ(32767, INT16_MAX);
  EXPECT_EQ(-32768, INT16_MIN);
  EXPECT_EQ(2147483647, INT32_MAX);
  EXPECT_EQ(255u, (unsigned)UINT8_MAX);
  EXPECT_EQ(65535u, (unsigned)UINT16_MAX);
  EXPECT_EQ(4294967295u, (unsigned)UINT32_MAX);

    EXPECT_STRNE("(INT64_MAX)", CSTDINT_TEST_STRINGIZE((INT64_MAX)));

    EXPECT_STRNE("(INT64_MIN)", CSTDINT_TEST_STRINGIZE((INT64_MIN)));

    EXPECT_STRNE("(UINT64_MAX)", CSTDINT_TEST_STRINGIZE((UINT64_MAX)));

    EXPECT_STRNE("(INTMAX_MAX)", CSTDINT_TEST_STRINGIZE((INTMAX_MAX)));

    EXPECT_STRNE("(INTMAX_MIN)", CSTDINT_TEST_STRINGIZE((INTMAX_MIN)));

    EXPECT_STRNE("(UINTMAX_MAX)", CSTDINT_TEST_STRINGIZE((UINTMAX_MAX)));

    EXPECT_STRNE("(INT_LEAST64_MIN)", CSTDINT_TEST_STRINGIZE((INT_LEAST64_MIN)));

    EXPECT_STRNE("(UINT_LEAST64_MAX)", CSTDINT_TEST_STRINGIZE((UINT_LEAST64_MAX)));

    EXPECT_STRNE("(INT_FAST64_MIN)", CSTDINT_TEST_STRINGIZE((INT_FAST64_MIN)));

    EXPECT_STRNE("(UINT_FAST64_MAX)", CSTDINT_TEST_STRINGIZE((UINT_FAST64_MAX)));


  EXPECT_GE(INT_LEAST8_MAX, INT8_MAX);
  EXPECT_GE(INT_FAST8_MAX, INT8_MAX);
  EXPECT_GE(UINT_LEAST8_MAX, UINT8_MAX);
  EXPECT_GE(UINT_FAST8_MAX, UINT8_MAX);
}

TEST(Cstdint, PointerSizeAndConstantMacros)
{
  EXPECT_EQ(sizeof(void*), sizeof(cxx14::intptr_t));
  EXPECT_EQ(sizeof(void*), sizeof(cxx14::uintptr_t));

  EXPECT_EQ(42, INT8_C(42));
  EXPECT_EQ(42, INT16_C(42));
  EXPECT_EQ(42, INT32_C(42));
  EXPECT_EQ(42u, (unsigned)UINT8_C(42));
  EXPECT_EQ(42u, (unsigned)UINT16_C(42));
  EXPECT_EQ(42u, (unsigned)UINT32_C(42));
    EXPECT_STRNE("INT64_C(42)", CSTDINT_TEST_STRINGIZE(INT64_C(42)));

    EXPECT_STRNE("UINT64_C(42)", CSTDINT_TEST_STRINGIZE(UINT64_C(42)));

    EXPECT_STRNE("INTMAX_C(42)", CSTDINT_TEST_STRINGIZE(INTMAX_C(42)));

    EXPECT_STRNE("UINTMAX_C(42)", CSTDINT_TEST_STRINGIZE(UINTMAX_C(42)));

}

TEST(Cstdint, CoexistsWithHostStdintHeaderInBothOrders)
{
  EXPECT_EQ(1, cxx14_test_cstdint::host_header_first_probe());
  EXPECT_EQ(1, cxx14_test_cstdint::lib_header_first_probe());
}
