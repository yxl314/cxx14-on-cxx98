// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace cstdint_odr14
{

bool all_aliases_match_std_tu2();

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

bool constant_macro_types_match_tu2();

int int8_c_value_tu2();
int int16_c_value_tu2();
cxx14::int_least32_t int32_c_value_tu2();
cxx14::uint_least32_t uint32_c_value_tu2();
cxx14::int_least64_t int64_c_value_tu2();
cxx14::uint_least64_t uint64_c_value_tu2();
cxx14::intmax_t intmax_c_value_tu2();
cxx14::uintmax_t uintmax_c_value_tu2();

cxx14::int8_t int8_min_tu2();
cxx14::int8_t int8_max_tu2();
cxx14::uint8_t uint8_max_tu2();
cxx14::int16_t int16_min_tu2();
cxx14::int16_t int16_max_tu2();
cxx14::uint16_t uint16_max_tu2();
cxx14::int32_t int32_min_tu2();
cxx14::int32_t int32_max_tu2();
cxx14::uint32_t uint32_max_tu2();
cxx14::int64_t int64_min_tu2();
cxx14::int64_t int64_max_tu2();
cxx14::uint64_t uint64_max_tu2();
cxx14::int_least16_t int_least16_max_tu2();
cxx14::uint_least16_t uint_least16_max_tu2();
cxx14::int_least32_t int_least32_max_tu2();
cxx14::uint_least32_t uint_least32_max_tu2();
cxx14::int_fast16_t int_fast16_max_tu2();
cxx14::uint_fast16_t uint_fast16_max_tu2();
cxx14::int_fast32_t int_fast32_max_tu2();
cxx14::uint_fast32_t uint_fast32_max_tu2();
cxx14::int_fast64_t int_fast64_max_tu2();
cxx14::uint_fast64_t uint_fast64_max_tu2();
cxx14::intptr_t intptr_min_tu2();
cxx14::intptr_t intptr_max_tu2();
cxx14::uintptr_t uintptr_max_tu2();
cxx14::intmax_t intmax_min_tu2();
cxx14::intmax_t intmax_max_tu2();
cxx14::uintmax_t uintmax_max_tu2();
std::size_t size_max_tu2();
std::ptrdiff_t ptrdiff_min_tu2();
std::ptrdiff_t ptrdiff_max_tu2();

std::size_t size_of_int_fast16_tu2();
std::size_t size_of_int_least32_tu2();
std::size_t size_of_int64_tu2();
std::size_t size_of_intptr_tu2();
std::size_t size_of_intmax_tu2();
std::size_t size_of_uintmax_tu2();
std::size_t align_of_int64_tu2();
std::size_t align_of_int_fast16_tu2();

}

TEST(CstdintCxx14OdrLink, AliasFamiliesMatchStdAndRoundTripAcrossTUs)
{
  EXPECT_TRUE(cstdint_odr14::all_aliases_match_std_tu2());

  EXPECT_TRUE((std::is_same<cxx14::int8_t, std::int8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int16_t, std::int16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int32_t, std::int32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int64_t, std::int64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint8_t, std::uint8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint16_t, std::uint16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint32_t, std::uint32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint64_t, std::uint64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_least8_t, std::int_least8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_least16_t, std::int_least16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_least32_t, std::int_least32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_least64_t, std::int_least64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_least8_t, std::uint_least8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_least16_t, std::uint_least16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_least32_t, std::uint_least32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_least64_t, std::uint_least64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_fast8_t, std::int_fast8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_fast16_t, std::int_fast16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_fast32_t, std::int_fast32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_fast64_t, std::int_fast64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_fast8_t, std::uint_fast8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_fast16_t, std::uint_fast16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_fast32_t, std::uint_fast32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_fast64_t, std::uint_fast64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::intptr_t, std::intptr_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uintptr_t, std::uintptr_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::intmax_t, std::intmax_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uintmax_t, std::uintmax_t>::value));

  std::int8_t v_int8 = -5;
  EXPECT_EQ(&v_int8, cstdint_odr14::int8_identity_tu2(&v_int8));
  std::uint16_t v_uint16 = 7;
  EXPECT_EQ(&v_uint16, cstdint_odr14::uint16_identity_tu2(&v_uint16));
  std::int32_t v_int32 = -9;
  EXPECT_EQ(&v_int32, cstdint_odr14::int32_identity_tu2(&v_int32));
  std::uint64_t v_uint64 = 11;
  EXPECT_EQ(&v_uint64, cstdint_odr14::uint64_identity_tu2(&v_uint64));
  std::int_least8_t v_least8 = -3;
  EXPECT_EQ(&v_least8, cstdint_odr14::least8_identity_tu2(&v_least8));
  std::uint_least32_t v_uleast32 = 13;
  EXPECT_EQ(&v_uleast32, cstdint_odr14::uleast32_identity_tu2(&v_uleast32));
  std::int_fast16_t v_fast16 = -15;
  EXPECT_EQ(&v_fast16, cstdint_odr14::fast16_identity_tu2(&v_fast16));
  std::uint_fast64_t v_ufast64 = 17;
  EXPECT_EQ(&v_ufast64, cstdint_odr14::ufast64_identity_tu2(&v_ufast64));
  std::intptr_t v_intptr = -19;
  EXPECT_EQ(&v_intptr, cstdint_odr14::intptr_identity_tu2(&v_intptr));
  std::uintptr_t v_uintptr = 21;
  EXPECT_EQ(&v_uintptr, cstdint_odr14::uintptr_identity_tu2(&v_uintptr));
  std::intmax_t v_intmax = -23;
  EXPECT_EQ(&v_intmax, cstdint_odr14::intmax_identity_tu2(&v_intmax));
  std::uintmax_t v_uintmax = 25;
  EXPECT_EQ(&v_uintmax, cstdint_odr14::uintmax_identity_tu2(&v_uintmax));

  std::int32_t roundtrip = 12345;
  std::int32_t *same = cstdint_odr14::int32_identity_tu2(&roundtrip);
  ASSERT_TRUE(same != 0);
  EXPECT_EQ(12345, *same);
}

TEST(CstdintCxx14OdrLink, ConstantConstructionMacrosAgreeAcrossTUs)
{
  static_assert(std::is_same<decltype(INT32_C(1)), std::int_least32_t>::value,
                "INT32_C literal type must be int_least32_t");
  static_assert(std::is_same<decltype(INT64_C(1)), std::int_least64_t>::value,
                "INT64_C literal type must be int_least64_t");
  static_assert(std::is_same<decltype(INTMAX_C(1)), std::intmax_t>::value,
                "INTMAX_C literal type must be intmax_t");
  static_assert(std::is_same<decltype(UINT32_C(1)), std::uint_least32_t>::value,
                "UINT32_C literal type must be uint_least32_t");
  static_assert(std::is_same<decltype(UINT64_C(1)), std::uint_least64_t>::value,
                "UINT64_C literal type must be uint_least64_t");
  static_assert(std::is_same<decltype(UINTMAX_C(1)), std::uintmax_t>::value,
                "UINTMAX_C literal type must be uintmax_t");

  EXPECT_TRUE(cstdint_odr14::constant_macro_types_match_tu2());

  EXPECT_EQ(INT8_C(42), cstdint_odr14::int8_c_value_tu2());
  EXPECT_EQ(INT16_C(1234), cstdint_odr14::int16_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::int_least32_t>(INT32_C(123456)),
            cstdint_odr14::int32_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::uint_least32_t>(UINT32_C(4000000000)),
            cstdint_odr14::uint32_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::int_least64_t>(INT64_C(1234567890123)),
            cstdint_odr14::int64_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::uint_least64_t>(UINT64_C(12345678901234)),
            cstdint_odr14::uint64_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::intmax_t>(INTMAX_C(1234567890123)),
            cstdint_odr14::intmax_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::uintmax_t>(UINTMAX_C(12345678901234)),
            cstdint_odr14::uintmax_c_value_tu2());

  EXPECT_EQ(42, static_cast<int>(INT8_C(42)));
  EXPECT_EQ(1234, static_cast<int>(INT16_C(1234)));
  EXPECT_EQ(123456, static_cast<int>(INT32_C(123456)));
  EXPECT_EQ(1234567890123LL, INT64_C(1234567890123));
  EXPECT_EQ(4000000000U, UINT32_C(4000000000));
}

TEST(CstdintCxx14OdrLink, LimitMacrosAgreeWithStdLimitsAcrossTUs)
{
  EXPECT_EQ(INT8_MIN, cstdint_odr14::int8_min_tu2());
  EXPECT_EQ(INT8_MIN, std::numeric_limits<std::int8_t>::min());
  EXPECT_EQ(INT8_MAX, cstdint_odr14::int8_max_tu2());
  EXPECT_EQ(INT8_MAX, std::numeric_limits<std::int8_t>::max());
  EXPECT_EQ(UINT8_MAX, cstdint_odr14::uint8_max_tu2());
  EXPECT_EQ(UINT8_MAX, std::numeric_limits<std::uint8_t>::max());
  EXPECT_EQ(INT16_MIN, cstdint_odr14::int16_min_tu2());
  EXPECT_EQ(INT16_MIN, std::numeric_limits<std::int16_t>::min());
  EXPECT_EQ(INT16_MAX, cstdint_odr14::int16_max_tu2());
  EXPECT_EQ(INT16_MAX, std::numeric_limits<std::int16_t>::max());
  EXPECT_EQ(UINT16_MAX, cstdint_odr14::uint16_max_tu2());
  EXPECT_EQ(UINT16_MAX, std::numeric_limits<std::uint16_t>::max());
  EXPECT_EQ(INT32_MIN, cstdint_odr14::int32_min_tu2());
  EXPECT_EQ(INT32_MIN, std::numeric_limits<std::int32_t>::min());
  EXPECT_EQ(INT32_MAX, cstdint_odr14::int32_max_tu2());
  EXPECT_EQ(INT32_MAX, std::numeric_limits<std::int32_t>::max());
  EXPECT_EQ(UINT32_MAX, cstdint_odr14::uint32_max_tu2());
  EXPECT_EQ(UINT32_MAX, std::numeric_limits<std::uint32_t>::max());
  EXPECT_EQ(INT64_MIN, cstdint_odr14::int64_min_tu2());
  EXPECT_EQ(INT64_MIN, std::numeric_limits<std::int64_t>::min());
  EXPECT_EQ(INT64_MAX, cstdint_odr14::int64_max_tu2());
  EXPECT_EQ(INT64_MAX, std::numeric_limits<std::int64_t>::max());
  EXPECT_EQ(UINT64_MAX, cstdint_odr14::uint64_max_tu2());
  EXPECT_EQ(UINT64_MAX, std::numeric_limits<std::uint64_t>::max());

  EXPECT_EQ(INT_LEAST16_MAX, cstdint_odr14::int_least16_max_tu2());
  EXPECT_EQ(INT_LEAST16_MAX, std::numeric_limits<std::int_least16_t>::max());
  EXPECT_EQ(UINT_LEAST16_MAX, cstdint_odr14::uint_least16_max_tu2());
  EXPECT_EQ(UINT_LEAST16_MAX,
            std::numeric_limits<std::uint_least16_t>::max());
  EXPECT_EQ(INT_LEAST32_MAX, cstdint_odr14::int_least32_max_tu2());
  EXPECT_EQ(INT_LEAST32_MAX, std::numeric_limits<std::int_least32_t>::max());
  EXPECT_EQ(UINT_LEAST32_MAX, cstdint_odr14::uint_least32_max_tu2());
  EXPECT_EQ(UINT_LEAST32_MAX,
            std::numeric_limits<std::uint_least32_t>::max());
  EXPECT_EQ(INT_FAST16_MAX, cstdint_odr14::int_fast16_max_tu2());
  EXPECT_EQ(INT_FAST16_MAX, std::numeric_limits<std::int_fast16_t>::max());
  EXPECT_EQ(UINT_FAST16_MAX, cstdint_odr14::uint_fast16_max_tu2());
  EXPECT_EQ(UINT_FAST16_MAX, std::numeric_limits<std::uint_fast16_t>::max());
  EXPECT_EQ(INT_FAST32_MAX, cstdint_odr14::int_fast32_max_tu2());
  EXPECT_EQ(INT_FAST32_MAX, std::numeric_limits<std::int_fast32_t>::max());
  EXPECT_EQ(UINT_FAST32_MAX, cstdint_odr14::uint_fast32_max_tu2());
  EXPECT_EQ(UINT_FAST32_MAX, std::numeric_limits<std::uint_fast32_t>::max());
  EXPECT_EQ(INT_FAST64_MAX, cstdint_odr14::int_fast64_max_tu2());
  EXPECT_EQ(INT_FAST64_MAX, std::numeric_limits<std::int_fast64_t>::max());
  EXPECT_EQ(UINT_FAST64_MAX, cstdint_odr14::uint_fast64_max_tu2());
  EXPECT_EQ(UINT_FAST64_MAX, std::numeric_limits<std::uint_fast64_t>::max());

  EXPECT_EQ(INTPTR_MIN, cstdint_odr14::intptr_min_tu2());
  EXPECT_EQ(INTPTR_MIN, std::numeric_limits<std::intptr_t>::min());
  EXPECT_EQ(INTPTR_MAX, cstdint_odr14::intptr_max_tu2());
  EXPECT_EQ(INTPTR_MAX, std::numeric_limits<std::intptr_t>::max());
  EXPECT_EQ(UINTPTR_MAX, cstdint_odr14::uintptr_max_tu2());
  EXPECT_EQ(UINTPTR_MAX, std::numeric_limits<std::uintptr_t>::max());
  EXPECT_EQ(INTMAX_MIN, cstdint_odr14::intmax_min_tu2());
  EXPECT_EQ(INTMAX_MIN, std::numeric_limits<std::intmax_t>::min());
  EXPECT_EQ(INTMAX_MAX, cstdint_odr14::intmax_max_tu2());
  EXPECT_EQ(INTMAX_MAX, std::numeric_limits<std::intmax_t>::max());
  EXPECT_EQ(UINTMAX_MAX, cstdint_odr14::uintmax_max_tu2());
  EXPECT_EQ(UINTMAX_MAX, std::numeric_limits<std::uintmax_t>::max());
  EXPECT_EQ(SIZE_MAX, cstdint_odr14::size_max_tu2());
  EXPECT_EQ(SIZE_MAX, std::numeric_limits<std::size_t>::max());
  EXPECT_EQ(PTRDIFF_MIN, cstdint_odr14::ptrdiff_min_tu2());
  EXPECT_EQ(PTRDIFF_MIN, std::numeric_limits<std::ptrdiff_t>::min());
  EXPECT_EQ(PTRDIFF_MAX, cstdint_odr14::ptrdiff_max_tu2());
  EXPECT_EQ(PTRDIFF_MAX, std::numeric_limits<std::ptrdiff_t>::max());
}

TEST(CstdintCxx14OdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)
{
  EXPECT_TRUE(cstdint_odr14::all_aliases_match_std_tu2());
  EXPECT_TRUE(cstdint_odr14::constant_macro_types_match_tu2());

  EXPECT_EQ(sizeof(cxx14::int_fast16_t),
            cstdint_odr14::size_of_int_fast16_tu2());
  EXPECT_EQ(sizeof(cxx14::int_least32_t),
            cstdint_odr14::size_of_int_least32_tu2());
  EXPECT_EQ(sizeof(cxx14::int64_t), cstdint_odr14::size_of_int64_tu2());
  EXPECT_EQ(sizeof(cxx14::intptr_t), cstdint_odr14::size_of_intptr_tu2());
  EXPECT_EQ(sizeof(cxx14::intmax_t), cstdint_odr14::size_of_intmax_tu2());
  EXPECT_EQ(sizeof(cxx14::uintmax_t), cstdint_odr14::size_of_uintmax_tu2());
  EXPECT_EQ(alignof(cxx14::int64_t),
            cstdint_odr14::align_of_int64_tu2());
  EXPECT_EQ(alignof(cxx14::int_fast16_t),
            cstdint_odr14::align_of_int_fast16_tu2());

  EXPECT_EQ(INT_FAST16_MAX, cstdint_odr14::int_fast16_max_tu2());
  EXPECT_EQ(UINT_FAST32_MAX, cstdint_odr14::uint_fast32_max_tu2());
  EXPECT_EQ(INTPTR_MAX, cstdint_odr14::intptr_max_tu2());
  EXPECT_EQ(SIZE_MAX, cstdint_odr14::size_max_tu2());
  EXPECT_EQ(PTRDIFF_MAX, cstdint_odr14::ptrdiff_max_tu2());
  EXPECT_EQ(static_cast<cxx14::int_least64_t>(INT64_C(1234567890123)),
            cstdint_odr14::int64_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::uintmax_t>(UINTMAX_C(12345678901234)),
            cstdint_odr14::uintmax_c_value_tu2());

  std::int32_t roundtrip = -77;
  EXPECT_EQ(&roundtrip, cstdint_odr14::int32_identity_tu2(&roundtrip));
  EXPECT_EQ(static_cast<std::int32_t>(-77), roundtrip);
}
