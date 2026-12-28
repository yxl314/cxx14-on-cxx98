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

template <typename T>
char probe_lvalue(T &);

char (&probe_lvalue(...))[2];

template <typename T>
char probe_lref(T &);

char (&probe_lref(...))[2];

namespace
{

template <typename A, typename B>
struct same_type
{
	enum result { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
	enum result { value = 1 };
};

template <typename T>
T echo_value(T value)
{
	return value;
}

}

#define CSTDINT_IS_LVALUE(expr) (sizeof(probe_lvalue(expr)) == 1)
#define CSTDINT_BINDS_LREF(expr) (sizeof(probe_lref(expr)) == 1)

TEST(CstdintRef, AliasesAreValueTypesNotReferences)
{
	EXPECT_FALSE((cxx14::is_reference<cxx14::int8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_least8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_least16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_least32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_least64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_least8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_least16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_least32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_least64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_fast8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_fast16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_fast32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_fast64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_fast8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_fast16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_fast32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_fast64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::intptr_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uintptr_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::intmax_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uintmax_t>::value));

	EXPECT_TRUE((cxx14::is_integral<cxx14::int64_t>::value));
	EXPECT_TRUE((cxx14::is_integral<cxx14::uintmax_t>::value));
	EXPECT_FALSE((cxx14::is_pointer<cxx14::intptr_t>::value));
	EXPECT_FALSE((cxx14::is_pointer<cxx14::uintptr_t>::value));
	EXPECT_FALSE((cxx14::is_array<cxx14::int32_t>::value));
	EXPECT_FALSE((cxx14::is_array<cxx14::intmax_t>::value));
	EXPECT_FALSE((cxx14::is_member_pointer<cxx14::int8_t>::value));
	EXPECT_FALSE((cxx14::is_member_pointer<cxx14::uint64_t>::value));
	EXPECT_FALSE((cxx14::is_function<cxx14::int64_t>::value));
	EXPECT_FALSE((cxx14::is_const<cxx14::int64_t>::value));
	EXPECT_FALSE((cxx14::is_volatile<cxx14::uint64_t>::value));

	EXPECT_TRUE((same_type<cxx14::int8_t, ::int8_t>::value));
	EXPECT_TRUE((same_type<cxx14::int16_t, ::int16_t>::value));
	EXPECT_TRUE((same_type<cxx14::int32_t, ::int32_t>::value));
	EXPECT_TRUE((same_type<cxx14::int64_t, ::int64_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint8_t, ::uint8_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint16_t, ::uint16_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint32_t, ::uint32_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint64_t, ::uint64_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_least8_t, ::int_least8_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_least16_t, ::int_least16_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_least32_t, ::int_least32_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_least64_t, ::int_least64_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_least8_t, ::uint_least8_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_least16_t, ::uint_least16_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_least32_t, ::uint_least32_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_least64_t, ::uint_least64_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_fast8_t, ::int_fast8_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_fast16_t, ::int_fast16_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_fast32_t, ::int_fast32_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_fast64_t, ::int_fast64_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_fast8_t, ::uint_fast8_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_fast16_t, ::uint_fast16_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_fast32_t, ::uint_fast32_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_fast64_t, ::uint_fast64_t>::value));
	EXPECT_TRUE((same_type<cxx14::intptr_t, ::intptr_t>::value));
	EXPECT_TRUE((same_type<cxx14::uintptr_t, ::uintptr_t>::value));
	EXPECT_TRUE((same_type<cxx14::intmax_t, ::intmax_t>::value));
	EXPECT_TRUE((same_type<cxx14::uintmax_t, ::uintmax_t>::value));

	EXPECT_TRUE((cxx14::is_signed<cxx14::intptr_t>::value));
	EXPECT_TRUE((cxx14::is_signed<cxx14::intmax_t>::value));
	EXPECT_TRUE((cxx14::is_unsigned<cxx14::uintptr_t>::value));
	EXPECT_TRUE((cxx14::is_unsigned<cxx14::uintmax_t>::value));
}

TEST(CstdintRef, MacroExpansionsArePrvalues)
{
	cxx14::int32_t lvalue_variable = 1;
	const cxx14::int32_t const_lvalue_variable = 2;
	EXPECT_TRUE(CSTDINT_IS_LVALUE(lvalue_variable));
	EXPECT_TRUE(CSTDINT_IS_LVALUE(const_lvalue_variable));
	EXPECT_TRUE(CSTDINT_BINDS_LREF(lvalue_variable));

	EXPECT_FALSE(CSTDINT_IS_LVALUE(INT8_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(INT16_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(INT32_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT8_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT16_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT32_C(1)));
	EXPECT_FALSE(CSTDINT_BINDS_LREF(INT32_C(1)));

	const cxx14::int32_t &r1 = INT32_C(1);
	EXPECT_EQ(1, r1);
	EXPECT_EQ((cxx14::int32_t)1, echo_value(INT32_C(1)));
	EXPECT_EQ((cxx14::uint32_t)1, echo_value(UINT32_C(1)));
}

TEST(CstdintRef, PointerWidthAliasesRoundTripWithoutReferences)
{
	int object = 7;
	void *p = &object;

	cxx14::intptr_t ip = (cxx14::intptr_t)p;
	void *q = (void *)ip;
	EXPECT_EQ(p, q);
	EXPECT_TRUE(ip != 0);

	cxx14::uintptr_t up = (cxx14::uintptr_t)p;
	void *r = (void *)up;
	EXPECT_EQ(p, r);

	cxx14::intptr_t copy = ip;
	cxx14::intptr_t *addr = &copy;
	EXPECT_EQ(ip, *addr);
	EXPECT_TRUE((cxx14::is_pointer<cxx14::intptr_t *>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::intptr_t>::value));
	EXPECT_TRUE((same_type<cxx14::intptr_t, ::intptr_t>::value));
}
