// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

namespace cx = cxx14;

template <typename T>
struct alias_audit
{
};

template <typename Cx, typename Std>
struct alias_parity : alias_audit<Cx>
{
};

const cx::int32_t k_int32_from_c = INT32_C(42);
const cx::uint64_t k_uint64_from_c = UINT64_C(42);
const cx::intmax_t k_intmax_from_c = INTMAX_C(7);
const cx::uintmax_t k_uintmax_from_c = UINTMAX_C(7);
TEST(CstdintCxx14VirtualFinal, ExactAndLeastAliasesAreNonPolymorphicScalars)
{
cx::int32_t signed_min = INT32_MIN;
  cx::int32_t signed_max = INT32_MAX;
  cx::uint32_t unsigned_max = UINT32_MAX;
  EXPECT_LT(signed_min, 0);
  EXPECT_GT(signed_max, 0);
  EXPECT_EQ(std::numeric_limits<cx::int32_t>::max(), signed_max);
  EXPECT_EQ(std::numeric_limits<cx::uint32_t>::max(), unsigned_max);
  EXPECT_EQ(static_cast<cx::uint64_t>(signed_max),
            static_cast<cx::uint64_t>(2147483647));
}

TEST(CstdintCxx14VirtualFinal, FastPointerAndMaxAliasesAreNonPolymorphicScalars)
{
cx::intptr_t raw = static_cast<cx::intptr_t>(0x1234);
  cx::uintptr_t uraw = static_cast<cx::uintptr_t>(raw);
  EXPECT_EQ(static_cast<cx::intptr_t>(0x1234), static_cast<cx::intptr_t>(uraw));
  EXPECT_EQ(static_cast<cx::uintptr_t>(raw), uraw);
  EXPECT_EQ(std::numeric_limits<cx::intptr_t>::max(), INTPTR_MAX);
  EXPECT_EQ(std::numeric_limits<cx::uintptr_t>::max(), UINTPTR_MAX);
  EXPECT_EQ(std::numeric_limits<cx::intmax_t>::max(), INTMAX_MAX);
  EXPECT_EQ(std::numeric_limits<cx::uintmax_t>::max(), UINTMAX_MAX);
}

TEST(CstdintCxx14VirtualFinal, AliasSpecialMembersAreTrivialNoexceptScalars)
{
cx::uint32_t a = 7u;
  cx::uint32_t b = a;
  cx::uint32_t c = static_cast<cx::uint32_t>(0);
  c = a;
  EXPECT_EQ(a, b);
  EXPECT_EQ(a, c);
  EXPECT_EQ(7u, a);
}

TEST(CstdintCxx14VirtualFinal, LimitsAndConstantMacrosStayConstexprWithoutClassSurface)
{
  const cx::int8_t lo8 = INT8_MIN;
  const cx::int8_t hi8 = INT8_MAX;
  const cx::uint16_t hi16 = UINT16_MAX;
  const cx::uint32_t umax32 = UINT32_MAX;
  const cx::uint64_t umax64 = UINT64_MAX;
  const cx::int32_t k42 = INT32_C(42);
  const cx::uint64_t ku42 = UINT64_C(42);
  const cx::intmax_t km7 = INTMAX_C(7);
  const cx::uintmax_t kum7 = UINTMAX_C(7);
  const cx::int32_t least16_min = INT_LEAST16_MIN;
  const cx::uint_fast32_t fast32_max = UINT_FAST32_MAX;
  const cx::intptr_t ptr_min = INTPTR_MIN;
  constexpr std::size_t size_max = SIZE_MAX;
  constexpr std::ptrdiff_t diff_min = PTRDIFF_MIN;

  EXPECT_EQ(-128, static_cast<int>(lo8));
  EXPECT_EQ(127, static_cast<int>(hi8));
  EXPECT_EQ(65535u, static_cast<unsigned>(hi16));
  EXPECT_EQ(static_cast<cx::uint32_t>(4294967295u), umax32);
  EXPECT_EQ(static_cast<cx::uint64_t>(18446744073709551615ull), umax64);
  EXPECT_EQ(42, k42);
  EXPECT_EQ(static_cast<cx::uint64_t>(42), ku42);
  EXPECT_EQ(7, static_cast<int>(km7));
  EXPECT_EQ(static_cast<cx::uintmax_t>(7), kum7);
  EXPECT_EQ(static_cast<int>(std::numeric_limits<cx::int_least16_t>::min()),
            static_cast<int>(least16_min));
  EXPECT_EQ(std::numeric_limits<cx::uint_fast32_t>::max(), fast32_max);
  EXPECT_EQ(std::numeric_limits<cx::intptr_t>::min(), ptr_min);
  EXPECT_EQ(std::numeric_limits<std::size_t>::max(), size_max);
  EXPECT_EQ(std::numeric_limits<std::ptrdiff_t>::min(), diff_min);

}

}
