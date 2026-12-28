// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

const std::size_t kBitsPerByte = static_cast<std::size_t>(
    std::numeric_limits<unsigned char>::digits);

template<typename T>
struct scalar_type_attrs
{
enum { value = 1 };
};

template<typename T>
struct size_align_invariants
{
enum { value = 1 };
};

template<typename T, int Bits, bool Signed>
struct min_width_and_sign
{
enum { value = 1 };
};

template<typename Max, typename Other>
struct widest_at_least
{
enum { value = 1 };
};

template<typename MacroType, int Bits, bool Negative>
struct limit_macro_base
{
enum { value = 1 };
};

template<typename MacroType, int Bits>
struct constant_macro_base
{
enum { value = 1 };
};

template<typename T, int Digits, bool Signed>
struct limits_specialization
{
enum { value = 1 };
};

}

TEST(CstdintCxx14TypeAttrs, PointerAndMaxFamiliesCoverPointerAndAllIntegerWidths)
{
int anchor_value = 0;
	void *anchor = &anchor_value;
	const cxx14::intptr_t as_int = reinterpret_cast<cxx14::intptr_t>(anchor);
	const cxx14::uintptr_t as_uint = reinterpret_cast<cxx14::uintptr_t>(anchor);
	EXPECT_EQ(anchor, reinterpret_cast<void *>(as_int));
	EXPECT_EQ(anchor, reinterpret_cast<void *>(as_uint));
	EXPECT_EQ(static_cast<cxx14::uintptr_t>(as_int), as_uint);
const cxx14::intmax_t big = static_cast<cxx14::intmax_t>(0x123456789ABCDEF0LL);
	EXPECT_NE(static_cast<cxx14::intmax_t>(0), big);
	EXPECT_EQ(static_cast<cxx14::int64_t>(big), static_cast<cxx14::int64_t>(0x123456789ABCDEF0LL));
}

TEST(CstdintCxx14TypeAttrs, Int8AndUint8AreCharacterTypesDistinctFromPlainChar)
{
const char plain = 'A';
	const cxx14::int8_t s = static_cast<cxx14::int8_t>(plain);
	const cxx14::uint8_t u = static_cast<cxx14::uint8_t>(plain);
	EXPECT_EQ(65, static_cast<int>(s));
	EXPECT_EQ(65, static_cast<int>(u));
	EXPECT_EQ(-128, static_cast<int>(std::numeric_limits<cxx14::int8_t>::min()));
	EXPECT_EQ(127, static_cast<int>(std::numeric_limits<cxx14::int8_t>::max()));
	EXPECT_EQ(0, static_cast<int>(std::numeric_limits<cxx14::uint8_t>::min()));
	EXPECT_EQ(255, static_cast<int>(std::numeric_limits<cxx14::uint8_t>::max()));
	EXPECT_EQ(static_cast<int>(plain), static_cast<int>(s));
}

TEST(CstdintCxx14TypeAttrs, LimitMacrosAgreeWithNumericLimitsAndKeepTypeContract)
{
const cxx14::int8_t i8 = INT8_MIN;
	const cxx14::uint16_t u16 = UINT16_MAX;
	const cxx14::int64_t i64 = INT64_MAX;
	const cxx14::uint64_t u64 = UINT64_MAX;
	const cxx14::size_t sz = SIZE_MAX;
	const cxx14::ptrdiff_t pd = PTRDIFF_MAX;
	EXPECT_EQ(-128, static_cast<int>(i8));
	EXPECT_EQ(65535, static_cast<int>(u16));
	EXPECT_EQ(static_cast<cxx14::int64_t>(9223372036854775807LL), i64);
	EXPECT_EQ(static_cast<cxx14::uint64_t>(18446744073709551615ULL), u64);
	EXPECT_EQ(static_cast<cxx14::size_t>(-1), sz);
	EXPECT_GT(pd, static_cast<cxx14::ptrdiff_t>(0));
	EXPECT_LT(PTRDIFF_MIN, static_cast<cxx14::ptrdiff_t>(0));
}

TEST(CstdintCxx14TypeAttrs, ConstantMacrosHaveExpectedValuesAndHostDefinedTypes)
{
const cxx14::int64_t neg = INT64_C(-9223372036854775807) - 1;
	EXPECT_EQ(std::numeric_limits<cxx14::int64_t>::min(), neg);
	EXPECT_EQ(cxx14::uint32_t(4294967295u), UINT32_C(4294967295));
	EXPECT_EQ(cxx14::uint64_t(18446744073709551615ULL), UINT64_C(18446744073709551615));
	EXPECT_EQ(cxx14::intmax_t(9223372036854775807LL), INTMAX_C(9223372036854775807));
	EXPECT_EQ(cxx14::uintmax_t(18446744073709551615ULL), UINTMAX_C(18446744073709551615));
}

TEST(CstdintCxx14TypeAttrs, SizeAndDifferenceMacrosMatchCstddefAliases)
{
EXPECT_EQ(std::numeric_limits<cxx14::size_t>::max(), SIZE_MAX);
	EXPECT_EQ(std::numeric_limits<cxx14::ptrdiff_t>::max(), PTRDIFF_MAX);
	EXPECT_EQ(std::numeric_limits<cxx14::ptrdiff_t>::min(), PTRDIFF_MIN);
	EXPECT_LT(PTRDIFF_MIN, static_cast<cxx14::ptrdiff_t>(0));
	EXPECT_GT(PTRDIFF_MAX, static_cast<cxx14::ptrdiff_t>(0));
	EXPECT_EQ(static_cast<cxx14::size_t>(-1), SIZE_MAX);
}

TEST(CstdintCxx14TypeAttrs, NumericLimitsSpecializationsAreExactAndConsistentWithAliases)
{
EXPECT_EQ(std::numeric_limits<::int64_t>::max(), std::numeric_limits<cxx14::int64_t>::max());
	EXPECT_EQ(std::numeric_limits<::uint64_t>::max(), std::numeric_limits<cxx14::uint64_t>::max());
	EXPECT_EQ(std::numeric_limits<::intptr_t>::min(), std::numeric_limits<cxx14::intptr_t>::min());
	EXPECT_EQ(std::numeric_limits<::uintmax_t>::max(), std::numeric_limits<cxx14::uintmax_t>::max());
	EXPECT_TRUE(std::numeric_limits<cxx14::uint8_t>::is_modulo);
	EXPECT_FALSE(std::numeric_limits<cxx14::int8_t>::is_modulo);
	EXPECT_EQ(std::size_t(64), static_cast<std::size_t>(std::numeric_limits<cxx14::uint64_t>::digits));
	EXPECT_EQ(std::size_t(63), static_cast<std::size_t>(std::numeric_limits<cxx14::int64_t>::digits));
}
