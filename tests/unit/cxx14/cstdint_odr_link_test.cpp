// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <stdint.h>

namespace cstdint_odr98
{

bool all_aliases_match_host_tu2();

cxx14::int8_t *int8_identity_tu2(cxx14::int8_t *p);
cxx14::uint16_t *uint16_identity_tu2(cxx14::uint16_t *p);
cxx14::int32_t *int32_identity_tu2(cxx14::int32_t *p);
cxx14::uint64_t *uint64_identity_tu2(cxx14::uint64_t *p);
cxx14::int_least8_t *least8_identity_tu2(cxx14::int_least8_t *p);
cxx14::uint_least32_t *uleast32_identity_tu2(cxx14::uint_least32_t *p);
cxx14::int_fast16_t *fast16_identity_tu2(cxx14::int_fast16_t *p);
cxx14::uint_fast64_t *ufast64_identity_tu2(cxx14::uint_fast64_t *p);
cxx14::intptr_t *intptr_identity_tu2(cxx14::intptr_t *p);
cxx14::uintptr_t *uintptr_identity_tu2(cxx14::uintptr_t *p);
cxx14::intmax_t *intmax_identity_tu2(cxx14::intmax_t *p);
cxx14::uintmax_t *uintmax_identity_tu2(cxx14::uintmax_t *p);

long int8_min_tu2();
long int8_max_tu2();
long int16_min_tu2();
long int16_max_tu2();
long int32_min_tu2();
long int32_max_tu2();
long int_least16_max_tu2();
long int_least32_max_tu2();
long int32_c_value_tu2();
unsigned long uint8_max_tu2();
unsigned long uint16_max_tu2();
unsigned long uint32_max_tu2();
unsigned long uint_least16_max_tu2();
unsigned long uint_least32_max_tu2();
unsigned long uint32_c_value_tu2();

unsigned long size_of_int_fast16_tu2();
unsigned long size_of_int_least32_tu2();
unsigned long size_of_int64_tu2();
unsigned long size_of_intptr_tu2();
unsigned long size_of_intmax_tu2();
unsigned long align_of_int64_tu2();
unsigned long align_of_int_fast16_tu2();

}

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

#define CSTDINT_ODR_STRINGIZE_RAW(x) #x
#define CSTDINT_ODR_STRINGIZE(x) CSTDINT_ODR_STRINGIZE_RAW(x)

struct align_probe_int64
{
  char c;
  cxx14::int64_t v;
};

struct align_probe_int_fast16
{
  char c;
  cxx14::int_fast16_t v;
};

}

TEST(CstdintOdrLink, AliasFamiliesMatchHostAndRoundTripAcrossTUs)
{
  EXPECT_TRUE(cstdint_odr98::all_aliases_match_host_tu2());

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

  ::int8_t v_int8 = -5;
  EXPECT_EQ(&v_int8, cstdint_odr98::int8_identity_tu2(&v_int8));
  ::uint16_t v_uint16 = 7;
  EXPECT_EQ(&v_uint16, cstdint_odr98::uint16_identity_tu2(&v_uint16));
  ::int32_t v_int32 = -9;
  EXPECT_EQ(&v_int32, cstdint_odr98::int32_identity_tu2(&v_int32));
  ::uint64_t v_uint64 = 11;
  EXPECT_EQ(&v_uint64, cstdint_odr98::uint64_identity_tu2(&v_uint64));
  ::int_least8_t v_least8 = -3;
  EXPECT_EQ(&v_least8, cstdint_odr98::least8_identity_tu2(&v_least8));
  ::uint_least32_t v_uleast32 = 13;
  EXPECT_EQ(&v_uleast32, cstdint_odr98::uleast32_identity_tu2(&v_uleast32));
  ::int_fast16_t v_fast16 = -15;
  EXPECT_EQ(&v_fast16, cstdint_odr98::fast16_identity_tu2(&v_fast16));
  ::uint_fast64_t v_ufast64 = 17;
  EXPECT_EQ(&v_ufast64, cstdint_odr98::ufast64_identity_tu2(&v_ufast64));
  ::intptr_t v_intptr = -19;
  EXPECT_EQ(&v_intptr, cstdint_odr98::intptr_identity_tu2(&v_intptr));
  ::uintptr_t v_uintptr = 21;
  EXPECT_EQ(&v_uintptr, cstdint_odr98::uintptr_identity_tu2(&v_uintptr));
  ::intmax_t v_intmax = -23;
  EXPECT_EQ(&v_intmax, cstdint_odr98::intmax_identity_tu2(&v_intmax));
  ::uintmax_t v_uintmax = 25;
  EXPECT_EQ(&v_uintmax, cstdint_odr98::uintmax_identity_tu2(&v_uintmax));

  ::int32_t roundtrip = 12345;
  ::int32_t *same = cstdint_odr98::int32_identity_tu2(&roundtrip);
  ASSERT_TRUE(same != 0);
  EXPECT_EQ(12345, *same);
}

TEST(CstdintOdrLink, WidthAndConstantMacrosAgreeAcrossTUs)
{
  EXPECT_EQ(static_cast<long>(INT8_MIN), cstdint_odr98::int8_min_tu2());
  EXPECT_EQ(-128L, cstdint_odr98::int8_min_tu2());
  EXPECT_EQ(static_cast<long>(INT8_MAX), cstdint_odr98::int8_max_tu2());
  EXPECT_EQ(127L, cstdint_odr98::int8_max_tu2());
  EXPECT_EQ(static_cast<long>(INT16_MIN), cstdint_odr98::int16_min_tu2());
  EXPECT_EQ(-32768L, cstdint_odr98::int16_min_tu2());
  EXPECT_EQ(static_cast<long>(INT16_MAX), cstdint_odr98::int16_max_tu2());
  EXPECT_EQ(32767L, cstdint_odr98::int16_max_tu2());
  EXPECT_EQ(static_cast<long>(INT32_MIN), cstdint_odr98::int32_min_tu2());
  EXPECT_EQ(-2147483647L - 1L, cstdint_odr98::int32_min_tu2());
  EXPECT_EQ(static_cast<long>(INT32_MAX), cstdint_odr98::int32_max_tu2());
  EXPECT_EQ(2147483647L, cstdint_odr98::int32_max_tu2());

  EXPECT_EQ(static_cast<unsigned long>(UINT8_MAX),
            cstdint_odr98::uint8_max_tu2());
  EXPECT_EQ(255UL, cstdint_odr98::uint8_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT16_MAX),
            cstdint_odr98::uint16_max_tu2());
  EXPECT_EQ(65535UL, cstdint_odr98::uint16_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT32_MAX),
            cstdint_odr98::uint32_max_tu2());
  EXPECT_EQ(4294967295UL, cstdint_odr98::uint32_max_tu2());

  EXPECT_EQ(static_cast<long>(INT_LEAST16_MAX),
            cstdint_odr98::int_least16_max_tu2());
  EXPECT_EQ(static_cast<long>(INT16_MAX),
            cstdint_odr98::int_least16_max_tu2());
  EXPECT_EQ(static_cast<long>(INT_LEAST32_MAX),
            cstdint_odr98::int_least32_max_tu2());
  EXPECT_EQ(static_cast<long>(INT32_MAX),
            cstdint_odr98::int_least32_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT_LEAST16_MAX),
            cstdint_odr98::uint_least16_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT16_MAX),
            cstdint_odr98::uint_least16_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT_LEAST32_MAX),
            cstdint_odr98::uint_least32_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT32_MAX),
            cstdint_odr98::uint_least32_max_tu2());

  EXPECT_EQ(static_cast<long>(INT32_C(123456)),
            cstdint_odr98::int32_c_value_tu2());
  EXPECT_EQ(123456L, cstdint_odr98::int32_c_value_tu2());

  EXPECT_STRNE("(INT64_MIN)", CSTDINT_ODR_STRINGIZE((INT64_MIN)));
  EXPECT_STRNE("(INT64_MAX)", CSTDINT_ODR_STRINGIZE((INT64_MAX)));
  EXPECT_STRNE("(UINT64_MAX)", CSTDINT_ODR_STRINGIZE((UINT64_MAX)));
  EXPECT_STRNE("(INTMAX_MIN)", CSTDINT_ODR_STRINGIZE((INTMAX_MIN)));
  EXPECT_STRNE("(INTMAX_MAX)", CSTDINT_ODR_STRINGIZE((INTMAX_MAX)));
  EXPECT_STRNE("(UINTMAX_MAX)", CSTDINT_ODR_STRINGIZE((UINTMAX_MAX)));
  EXPECT_STRNE("(INTPTR_MIN)", CSTDINT_ODR_STRINGIZE((INTPTR_MIN)));
  EXPECT_STRNE("(INTPTR_MAX)", CSTDINT_ODR_STRINGIZE((INTPTR_MAX)));
  EXPECT_STRNE("(UINTPTR_MAX)", CSTDINT_ODR_STRINGIZE((UINTPTR_MAX)));
  EXPECT_STRNE("(PTRDIFF_MIN)", CSTDINT_ODR_STRINGIZE((PTRDIFF_MIN)));
  EXPECT_STRNE("(PTRDIFF_MAX)", CSTDINT_ODR_STRINGIZE((PTRDIFF_MAX)));
  EXPECT_STRNE("(SIZE_MAX)", CSTDINT_ODR_STRINGIZE((SIZE_MAX)));
  EXPECT_STRNE("INT64_C(42)", CSTDINT_ODR_STRINGIZE(INT64_C(42)));
  EXPECT_STRNE("UINT64_C(42)", CSTDINT_ODR_STRINGIZE(UINT64_C(42)));
  EXPECT_STRNE("INTMAX_C(42)", CSTDINT_ODR_STRINGIZE(INTMAX_C(42)));
  EXPECT_STRNE("UINTMAX_C(42)", CSTDINT_ODR_STRINGIZE(UINTMAX_C(42)));
}

TEST(CstdintOdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)
{
  EXPECT_TRUE(cstdint_odr98::all_aliases_match_host_tu2());

  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::int_fast16_t)),
            cstdint_odr98::size_of_int_fast16_tu2());
  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::int_least32_t)),
            cstdint_odr98::size_of_int_least32_tu2());
  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::int64_t)),
            cstdint_odr98::size_of_int64_tu2());
  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::intptr_t)),
            cstdint_odr98::size_of_intptr_tu2());
  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::intmax_t)),
            cstdint_odr98::size_of_intmax_tu2());
  EXPECT_EQ(static_cast<unsigned long>(offsetof(align_probe_int64, v)),
            cstdint_odr98::align_of_int64_tu2());
  EXPECT_EQ(static_cast<unsigned long>(offsetof(align_probe_int_fast16, v)),
            cstdint_odr98::align_of_int_fast16_tu2());

  EXPECT_EQ(static_cast<long>(INT32_MIN),
            cstdint_odr98::int32_min_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT32_MAX),
            cstdint_odr98::uint32_max_tu2());
  EXPECT_EQ(static_cast<long>(INT_LEAST16_MAX),
            cstdint_odr98::int_least16_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT_LEAST32_MAX),
            cstdint_odr98::uint_least32_max_tu2());

  ::int32_t roundtrip = -77;
  EXPECT_EQ(&roundtrip, cstdint_odr98::int32_identity_tu2(&roundtrip));
  EXPECT_EQ(-77, roundtrip);
}
