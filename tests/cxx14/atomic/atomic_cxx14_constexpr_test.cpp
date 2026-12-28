// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/atomic/atomic.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

template <typename C, typename S, typename A>
struct value_ctor_noexcept_match
{
	static const bool value =
	    noexcept(C(std::declval<A>())) == noexcept(S(std::declval<A>()));
};

template <typename C, typename S, typename A>
struct value_ctor_implicit_match
{
	static const bool value =
	    std::is_convertible<A, C>::value == std::is_convertible<A, S>::value;
};

constexpr cxx14::atomic<char>               g_cxx_char(1);
constexpr cxx14::atomic<signed char>        g_cxx_schar(-2);
constexpr cxx14::atomic<unsigned char>      g_cxx_uchar(3);
constexpr cxx14::atomic<short>              g_cxx_short(-4);
constexpr cxx14::atomic<unsigned short>     g_cxx_ushort(5);
constexpr cxx14::atomic<int>                g_cxx_int(42);
constexpr cxx14::atomic<unsigned int>       g_cxx_uint(7u);
constexpr cxx14::atomic<long>               g_cxx_long(-8L);
constexpr cxx14::atomic<unsigned long>      g_cxx_ulong(9UL);
constexpr cxx14::atomic<long long>          g_cxx_llong(-10LL);
constexpr cxx14::atomic<unsigned long long> g_cxx_ullong(11ULL);
constexpr cxx14::atomic<wchar_t>            g_cxx_wchar(12);

constexpr ::std::atomic<char>               g_std_char(1);
constexpr ::std::atomic<signed char>        g_std_schar(-2);
constexpr ::std::atomic<unsigned char>      g_std_uchar(3);
constexpr ::std::atomic<short>              g_std_short(-4);
constexpr ::std::atomic<unsigned short>     g_std_ushort(5);
constexpr ::std::atomic<int>                g_std_int(42);
constexpr ::std::atomic<unsigned int>       g_std_uint(7u);
constexpr ::std::atomic<long>               g_std_long(-8L);
constexpr ::std::atomic<unsigned long>      g_std_ulong(9UL);
constexpr ::std::atomic<long long>          g_std_llong(-10LL);
constexpr ::std::atomic<unsigned long long> g_std_ullong(11ULL);
constexpr ::std::atomic<wchar_t>            g_std_wchar(12);

constexpr cxx14::atomic<bool>               g_cxx_bool(true);
constexpr ::std::atomic<bool>               g_std_bool(true);

constexpr cxx14::atomic<int *>              g_cxx_ptr(0);
constexpr ::std::atomic<int *>              g_std_ptr(0);
constexpr cxx14::atomic<const int *>        g_cxx_cptr(0);
constexpr ::std::atomic<const int *>        g_std_cptr(0);
constexpr cxx14::atomic<long *>             g_cxx_lptr(0);
constexpr ::std::atomic<long *>             g_std_lptr(0);

constexpr cxx14::atomic_int                 g_cxx_alias_int(13);
constexpr ::std::atomic_int                 g_std_alias_int(13);
constexpr cxx14::atomic_llong               g_cxx_alias_llong(-14LL);
constexpr ::std::atomic_llong               g_std_alias_llong(-14LL);

static_assert(std::is_literal_type<cxx14::atomic<char> >::value, "cxx14::atomic<char> literal");
static_assert(std::is_literal_type<cxx14::atomic<signed char> >::value, "cxx14::atomic<signed char> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned char> >::value, "cxx14::atomic<unsigned char> literal");
static_assert(std::is_literal_type<cxx14::atomic<short> >::value, "cxx14::atomic<short> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned short> >::value, "cxx14::atomic<unsigned short> literal");
static_assert(std::is_literal_type<cxx14::atomic<int> >::value, "cxx14::atomic<int> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned int> >::value, "cxx14::atomic<unsigned int> literal");
static_assert(std::is_literal_type<cxx14::atomic<long> >::value, "cxx14::atomic<long> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned long> >::value, "cxx14::atomic<unsigned long> literal");
static_assert(std::is_literal_type<cxx14::atomic<long long> >::value, "cxx14::atomic<long long> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned long long> >::value, "cxx14::atomic<unsigned long long> literal");
static_assert(std::is_literal_type<cxx14::atomic<wchar_t> >::value, "cxx14::atomic<wchar_t> literal");
static_assert(std::is_literal_type<cxx14::atomic<bool> >::value, "cxx14::atomic<bool> literal");
static_assert(std::is_literal_type<cxx14::atomic<int *> >::value, "cxx14::atomic<int*> literal");
static_assert(std::is_literal_type<cxx14::atomic<const int *> >::value, "cxx14::atomic<const int*> literal");
static_assert(std::is_literal_type<cxx14::atomic<long *> >::value, "cxx14::atomic<long*> literal");

static_assert(std::is_literal_type<cxx14::atomic<int> >::value ==
              std::is_literal_type<::std::atomic<int> >::value, "literal parity: int");
static_assert(std::is_literal_type<cxx14::atomic<unsigned char> >::value ==
              std::is_literal_type<::std::atomic<unsigned char> >::value, "literal parity: unsigned char");
static_assert(std::is_literal_type<cxx14::atomic<long long> >::value ==
              std::is_literal_type<::std::atomic<long long> >::value, "literal parity: long long");
static_assert(std::is_literal_type<cxx14::atomic<bool> >::value ==
              std::is_literal_type<::std::atomic<bool> >::value, "literal parity: bool");
static_assert(std::is_literal_type<cxx14::atomic<int *> >::value ==
              std::is_literal_type<::std::atomic<int *> >::value, "literal parity: pointer");

static_assert((cxx14::atomic<int>(42), true), "cxx14::atomic<int> value ctor in constant expression");
static_assert((cxx14::atomic<bool>(true), true), "cxx14::atomic<bool> value ctor in constant expression");
static_assert((cxx14::atomic<int *>(0), true), "cxx14::atomic<int*> value ctor in constant expression");

static_assert(noexcept(cxx14::atomic<int>(0)), "cxx14::atomic<int> value ctor noexcept");
static_assert(noexcept(cxx14::atomic<bool>(true)), "cxx14::atomic<bool> value ctor noexcept");
static_assert(noexcept(cxx14::atomic<int *>(0)), "cxx14::atomic<int*> value ctor noexcept");
static_assert(value_ctor_noexcept_match<cxx14::atomic<int>, ::std::atomic<int>, int>::value,
              "int value ctor noexcept parity");
static_assert(value_ctor_noexcept_match<cxx14::atomic<unsigned char>, ::std::atomic<unsigned char>, unsigned char>::value,
              "unsigned char value ctor noexcept parity");
static_assert(value_ctor_noexcept_match<cxx14::atomic<long long>, ::std::atomic<long long>, long long>::value,
              "long long value ctor noexcept parity");
static_assert(value_ctor_noexcept_match<cxx14::atomic<bool>, ::std::atomic<bool>, bool>::value,
              "bool value ctor noexcept parity");
static_assert(value_ctor_noexcept_match<cxx14::atomic<int *>, ::std::atomic<int *>, int *>::value,
              "pointer value ctor noexcept parity");

static_assert(std::is_constructible<cxx14::atomic<int>, int>::value, "int value ctor constructible");
static_assert(std::is_constructible<cxx14::atomic<bool>, bool>::value, "bool value ctor constructible");
static_assert(std::is_constructible<cxx14::atomic<int *>, int *>::value, "pointer value ctor constructible");
static_assert(value_ctor_implicit_match<cxx14::atomic<int>, ::std::atomic<int>, int>::value,
              "int value ctor implicit parity");
static_assert(value_ctor_implicit_match<cxx14::atomic<long long>, ::std::atomic<long long>, long long>::value,
              "long long value ctor implicit parity");
static_assert(value_ctor_implicit_match<cxx14::atomic<bool>, ::std::atomic<bool>, bool>::value,
              "bool value ctor implicit parity");
static_assert(value_ctor_implicit_match<cxx14::atomic<int *>, ::std::atomic<int *>, int *>::value,
              "pointer value ctor implicit parity");

TEST(AtomicCxx14Constexpr, ConstexprObjectsLoadExpectedValues)
{
	EXPECT_EQ(g_cxx_char.load(), g_std_char.load());
	EXPECT_EQ(g_cxx_char.load(), static_cast<char>(1));
	EXPECT_EQ(g_cxx_schar.load(), g_std_schar.load());
	EXPECT_EQ(g_cxx_uchar.load(), g_std_uchar.load());
	EXPECT_EQ(g_cxx_short.load(), g_std_short.load());
	EXPECT_EQ(g_cxx_ushort.load(), g_std_ushort.load());
	EXPECT_EQ(g_cxx_int.load(), g_std_int.load());
	EXPECT_EQ(g_cxx_int.load(), 42);
	EXPECT_EQ(g_cxx_uint.load(), g_std_uint.load());
	EXPECT_EQ(g_cxx_long.load(), g_std_long.load());
	EXPECT_EQ(g_cxx_ulong.load(), g_std_ulong.load());
	EXPECT_EQ(g_cxx_llong.load(), g_std_llong.load());
	EXPECT_EQ(g_cxx_ullong.load(), g_std_ullong.load());
	EXPECT_EQ(g_cxx_wchar.load(), g_std_wchar.load());
	EXPECT_EQ(g_cxx_bool.load(), g_std_bool.load());
	EXPECT_TRUE(g_cxx_bool.load());
	EXPECT_EQ(g_cxx_ptr.load(), g_std_ptr.load());
	EXPECT_EQ(g_cxx_ptr.load(), static_cast<int *>(0));
	EXPECT_EQ(g_cxx_cptr.load(), g_std_cptr.load());
	EXPECT_EQ(g_cxx_lptr.load(), g_std_lptr.load());
	EXPECT_EQ(g_cxx_alias_int.load(), g_std_alias_int.load());
	EXPECT_EQ(g_cxx_alias_llong.load(), g_std_alias_llong.load());
}

TEST(AtomicCxx14Constexpr, ValueConstructionAgreesWithStdAtRuntime)
{
	cxx14::atomic<int> c_int(42);
	::std::atomic<int> s_int(42);
	EXPECT_EQ(c_int.load(), s_int.load());
	EXPECT_EQ(c_int.load(), g_cxx_int.load());
	EXPECT_EQ(c_int.is_lock_free(), s_int.is_lock_free());
	EXPECT_EQ(g_cxx_int.is_lock_free(), g_std_int.is_lock_free());

	cxx14::atomic<int> c_int_direct(7);
	::std::atomic<int> s_int_direct(7);
	EXPECT_EQ(c_int_direct.load(), s_int_direct.load());
	EXPECT_EQ(static_cast<int>(c_int_direct), static_cast<int>(s_int_direct));

	cxx14::atomic<bool> c_bool(false);
	::std::atomic<bool> s_bool(false);
	EXPECT_EQ(c_bool.load(), s_bool.load());
	EXPECT_EQ(c_bool.is_lock_free(), s_bool.is_lock_free());

	int value = 0;
	cxx14::atomic<int *> c_ptr(&value);
	::std::atomic<int *> s_ptr(&value);
	EXPECT_EQ(c_ptr.load(), s_ptr.load());
	EXPECT_EQ(c_ptr.load(), &value);
	EXPECT_EQ(c_ptr.is_lock_free(), s_ptr.is_lock_free());
	EXPECT_EQ(g_cxx_ptr.is_lock_free(), g_std_ptr.is_lock_free());
}

}
