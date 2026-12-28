// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstdint.hpp>
#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <bitset>
#include <cstddef>
#include <istream>
#include <ostream>
#include <string>
#include <type_traits>

namespace
{

typedef ::cxx14::uint64_t u64;

constexpr u64 mk64c(unsigned long hi, unsigned long lo)
{
  return (u64(hi) << 32) | u64(lo);
}

template <std::size_t N>
constexpr bool same_bits(const cxx14::bitset<N>& actual,
                         const ::std::bitset<N>& expected)
{
  for (std::size_t i = 0; i < N; ++i)
    if (actual[i] != expected[i])
      return false;
  return true;
}

constexpr bool bit_at(const cxx14::bitset<8>& b, std::size_t pos)
{
  return b[pos];
}

constexpr bool unchecked_at(const cxx14::bitset<8>& b, std::size_t pos)
{
  return b._Unchecked_test(pos);
}

constexpr cxx14::bitset<8> bits_from_uint(unsigned long v)
{
  return cxx14::bitset<8>(v);
}

constexpr cxx14::bitset<0> c0;
constexpr cxx14::bitset<1> c1;
constexpr cxx14::bitset<8> c8;
constexpr cxx14::bitset<32> c32;
constexpr cxx14::bitset<33> c33;
constexpr cxx14::bitset<63> c63;
constexpr cxx14::bitset<64> c64;
constexpr cxx14::bitset<65> c65;
constexpr cxx14::bitset<100> c100;
constexpr cxx14::bitset<129> c129;

constexpr ::std::bitset<0> s0;
constexpr ::std::bitset<1> s1;
constexpr ::std::bitset<8> s8;
constexpr ::std::bitset<32> s32;
constexpr ::std::bitset<33> s33;
constexpr ::std::bitset<63> s63;
constexpr ::std::bitset<64> s64;
constexpr ::std::bitset<65> s65;
constexpr ::std::bitset<100> s100;
constexpr ::std::bitset<129> s129;

constexpr cxx14::bitset<0> v0(0xFFu);
constexpr cxx14::bitset<1> v1(1u);
constexpr cxx14::bitset<8> v8(0xABu);
constexpr cxx14::bitset<32> v32(0x12345678u);
constexpr cxx14::bitset<33> v33(mk64c(0x1UL, 0xFFFFFFFFUL));
constexpr cxx14::bitset<63> v63(mk64c(0x20000000UL, 0UL));
constexpr cxx14::bitset<64> v64(mk64c(0xFFFFFFFFUL, 0xFFFFFFFFUL));
constexpr cxx14::bitset<65> v65(mk64c(0xFFFFFFFFUL, 0xFFFFFFFFUL));
constexpr cxx14::bitset<100> v100(0xDEADBEEFu);
constexpr cxx14::bitset<129> v129(mk64c(0x12345678UL, 0x9ABCDEF0UL));
constexpr cxx14::bitset<8> v8_sanitized(0x1FFu);
constexpr cxx14::bitset<33> v33_allones(mk64c(0xFFFFFFFFUL, 0xFFFFFFFFUL));
constexpr cxx14::bitset<8> mv8 = bits_from_uint(0xABu);

constexpr ::std::bitset<0> sv0(0xFFu);
constexpr ::std::bitset<1> sv1(1u);
constexpr ::std::bitset<8> sv8(0xABu);
constexpr ::std::bitset<32> sv32(0x12345678u);
constexpr ::std::bitset<33> sv33(mk64c(0x1UL, 0xFFFFFFFFUL));
constexpr ::std::bitset<63> sv63(mk64c(0x20000000UL, 0UL));
constexpr ::std::bitset<64> sv64(mk64c(0xFFFFFFFFUL, 0xFFFFFFFFUL));
constexpr ::std::bitset<65> sv65(mk64c(0xFFFFFFFFUL, 0xFFFFFFFFUL));
constexpr ::std::bitset<100> sv100(0xDEADBEEFu);
constexpr ::std::bitset<129> sv129(mk64c(0x12345678UL, 0x9ABCDEF0UL));
constexpr ::std::bitset<8> sv8_sanitized(0x1FFu);
constexpr ::std::bitset<33> sv33_allones(mk64c(0xFFFFFFFFUL, 0xFFFFFFFFUL));

static_assert(c0.size() == 0 && c1.size() == 1 && c8.size() == 8, "");
static_assert(c32.size() == 32 && c33.size() == 33 && c63.size() == 63, "");
static_assert(c64.size() == 64 && c65.size() == 65, "");
static_assert(c100.size() == 100 && c129.size() == 129, "");
static_assert(same_bits(c0, s0) && same_bits(c1, s1) && same_bits(c8, s8), "");
static_assert(same_bits(c32, s32) && same_bits(c33, s33) && same_bits(c63, s63), "");
static_assert(same_bits(c64, s64) && same_bits(c65, s65), "");
static_assert(same_bits(c100, s100) && same_bits(c129, s129), "");
static_assert(same_bits(v0, sv0) && same_bits(v1, sv1) && same_bits(v8, sv8), "");
static_assert(same_bits(v32, sv32) && same_bits(v33, sv33), "");
static_assert(same_bits(v63, sv63) && same_bits(v64, sv64), "");
static_assert(same_bits(v65, sv65) && same_bits(v100, sv100), "");
static_assert(same_bits(v129, sv129), "");
static_assert(same_bits(v8_sanitized, sv8_sanitized), "");
static_assert(same_bits(v33_allones, sv33_allones), "");
static_assert(same_bits(mv8, sv8), "");

static_assert(v8[0] && v8[1] && !v8[2] && v8[3], "");
static_assert(!v8[4] && v8[5] && !v8[6] && v8[7], "");
static_assert(v8._Unchecked_test(0) && !v8._Unchecked_test(2) && v8._Unchecked_test(7), "");
static_assert(v65[0] && v65[63] && !v65[64], "");
static_assert(v65._Unchecked_test(0) && v65._Unchecked_test(63) && !v65._Unchecked_test(64), "");
static_assert(v100[0] && v100[31] && !v100[32] && !v100[99], "");
static_assert(v8_sanitized[0] && v8_sanitized[7], "");
static_assert(v33_allones[0] && v33_allones[31] && v33_allones[32], "");
static_assert(!v129[0] && v129[4] && v129[7] && v129[31] && !v129[32] && v129[35] && !v129[64] && !v129[67] && !v129[128], "");
static_assert(!v129._Unchecked_test(0) && v129._Unchecked_test(4) && !v129._Unchecked_test(64) && v129._Unchecked_test(35) && !v129._Unchecked_test(128), "");
static_assert(bit_at(v8, 3) && !bit_at(v8, 4) && v32[0] == false && v32[3], "");
static_assert(!unchecked_at(v8, 2) && unchecked_at(v8, 5), "");
static_assert(v129._Unchecked_test(35) == v129[35], "");
static_assert(mv8[0] && mv8[1] && mv8[3] && mv8[5] && mv8[7], "");

typedef cxx14::bitset<8> B8;

static_assert(::std::is_same<decltype(::std::declval<const B8&>()[0]), bool>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>()[0]), B8::reference>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().size()), ::std::size_t>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().count()), ::std::size_t>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().to_ulong()), unsigned long>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().to_ullong()), u64>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().to_string()), ::std::string>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().to_string<wchar_t>()), ::std::wstring>::value, "");
static_assert(::std::is_same<decltype(~::std::declval<const B8&>()), B8>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>() & ::std::declval<const B8&>()), B8>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>() | ::std::declval<const B8&>()), B8>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>() ^ ::std::declval<const B8&>()), B8>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>() << 1), B8>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>() >> 1), B8>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>() == ::std::declval<const B8&>()), bool>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>() != ::std::declval<const B8&>()), bool>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>() &= ::std::declval<const B8&>()), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>() |= ::std::declval<const B8&>()), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>() ^= ::std::declval<const B8&>()), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>() <<= 1), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>() >>= 1), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>().set()), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>().set(0, true)), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>().reset()), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>().reset(0)), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>().flip()), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<B8&>().flip(0)), B8&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>()._Find_first()), ::std::size_t>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>()._Find_next(0)), ::std::size_t>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().all()), bool>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().any()), bool>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().none()), bool>::value, "");
static_assert(::std::is_same<decltype(::std::declval<const B8&>().test(0)), bool>::value, "");
static_assert(::std::is_same<decltype(::cxx14::hash<B8>()(::std::declval<const B8&>())), ::std::size_t>::value, "");
static_assert(::std::is_same<decltype(::std::declval<::std::ostream&>() << ::std::declval<const B8&>()), ::std::ostream&>::value, "");
static_assert(::std::is_same<decltype(::std::declval<::std::istream&>() >> ::std::declval<B8&>()), ::std::istream&>::value, "");

static_assert(::std::is_constructible<B8, u64>::value, "");
static_assert(::std::is_convertible<u64, B8>::value, "");
static_assert(::std::is_constructible<B8, const char*>::value, "");
static_assert(!::std::is_convertible<const char*, B8>::value, "");
static_assert(::std::is_constructible<B8, ::std::string>::value, "");
static_assert(!::std::is_convertible<::std::string, B8>::value, "");
static_assert(::std::is_convertible<u64, cxx14::bitset<0> >::value, "");

TEST(BitsetConstexpr, DefaultConstructionInConstantEvaluation)
{
  EXPECT_EQ(static_cast<std::size_t>(0), c0.size());
  EXPECT_EQ(static_cast<std::size_t>(1), c1.size());
  EXPECT_EQ(static_cast<std::size_t>(8), c8.size());
  EXPECT_EQ(static_cast<std::size_t>(32), c32.size());
  EXPECT_EQ(static_cast<std::size_t>(33), c33.size());
  EXPECT_EQ(static_cast<std::size_t>(63), c63.size());
  EXPECT_EQ(static_cast<std::size_t>(64), c64.size());
  EXPECT_EQ(static_cast<std::size_t>(65), c65.size());
  EXPECT_EQ(static_cast<std::size_t>(100), c100.size());
  EXPECT_EQ(static_cast<std::size_t>(129), c129.size());

  EXPECT_TRUE(same_bits(c0, s0));
  EXPECT_TRUE(same_bits(c1, s1));
  EXPECT_TRUE(same_bits(c8, s8));
  EXPECT_TRUE(same_bits(c32, s32));
  EXPECT_TRUE(same_bits(c33, s33));
  EXPECT_TRUE(same_bits(c63, s63));
  EXPECT_TRUE(same_bits(c64, s64));
  EXPECT_TRUE(same_bits(c65, s65));
  EXPECT_TRUE(same_bits(c100, s100));
  EXPECT_TRUE(same_bits(c129, s129));
}

TEST(BitsetConstexpr, ValueConstructionMatchesStdInConstantEvaluation)
{
  EXPECT_TRUE(same_bits(v0, sv0));
  EXPECT_TRUE(same_bits(v1, sv1));
  EXPECT_TRUE(same_bits(v8, sv8));
  EXPECT_TRUE(same_bits(v32, sv32));
  EXPECT_TRUE(same_bits(v33, sv33));
  EXPECT_TRUE(same_bits(v63, sv63));
  EXPECT_TRUE(same_bits(v64, sv64));
  EXPECT_TRUE(same_bits(v65, sv65));
  EXPECT_TRUE(same_bits(v100, sv100));
  EXPECT_TRUE(same_bits(v129, sv129));
  EXPECT_TRUE(same_bits(v8_sanitized, sv8_sanitized));
  EXPECT_TRUE(same_bits(v33_allones, sv33_allones));
  EXPECT_TRUE(same_bits(mv8, sv8));

  EXPECT_TRUE(v129[4] && v129[7] && v129[31] && v129[35]);
  EXPECT_FALSE(v129[0]);
  EXPECT_FALSE(v129[32]);
  EXPECT_FALSE(v129[64]);
  EXPECT_FALSE(v129[67]);
  EXPECT_FALSE(v129[128]);
  EXPECT_TRUE(v65[63]);
  EXPECT_FALSE(v65[64]);
  EXPECT_TRUE(v65[0] && v65[31]);
  EXPECT_TRUE(v8_sanitized[0] && v8_sanitized[7]);
  EXPECT_TRUE(v33_allones[32]);
}

TEST(BitsetConstexpr, ConstElementAccessAndSize)
{
  EXPECT_TRUE(v8[0]);
  EXPECT_TRUE(v8[1]);
  EXPECT_FALSE(v8[2]);
  EXPECT_TRUE(v8[3]);
  EXPECT_FALSE(v8[4]);
  EXPECT_TRUE(v8[5]);
  EXPECT_FALSE(v8[6]);
  EXPECT_TRUE(v8[7]);

  EXPECT_TRUE(v32[0] == false);
  EXPECT_TRUE(v32[3] == true);
  EXPECT_TRUE(v32[31] == false);

  EXPECT_TRUE(v100[0]);
  EXPECT_TRUE(v100[31]);
  EXPECT_FALSE(v100[32]);
  EXPECT_FALSE(v100[99]);

  EXPECT_TRUE(bit_at(v8, 5));
  EXPECT_FALSE(bit_at(v8, 6));
  EXPECT_EQ(v129.size(), static_cast<std::size_t>(129));
}

TEST(BitsetConstexpr, UncheckedTestInConstantEvaluation)
{
  EXPECT_TRUE(v8._Unchecked_test(0));
  EXPECT_TRUE(v8._Unchecked_test(1));
  EXPECT_FALSE(v8._Unchecked_test(2));
  EXPECT_TRUE(v8._Unchecked_test(7));

  EXPECT_TRUE(v65._Unchecked_test(0));
  EXPECT_TRUE(v65._Unchecked_test(63));
  EXPECT_FALSE(v65._Unchecked_test(64));

  EXPECT_TRUE(v129._Unchecked_test(4));
  EXPECT_TRUE(v129._Unchecked_test(35));
  EXPECT_FALSE(v129._Unchecked_test(64));
  EXPECT_FALSE(v129._Unchecked_test(67));
  EXPECT_FALSE(v129._Unchecked_test(128));

  EXPECT_TRUE(unchecked_at(v8, 3));
  EXPECT_FALSE(unchecked_at(v8, 4));
  for (std::size_t i = 0; i < 129; ++i)
    EXPECT_EQ(v129._Unchecked_test(i), v129[i]);
}

TEST(BitsetConstexpr, ReturnTypeParity)
{
  B8 b(static_cast<u64>(0xABu));
  const B8& cb = b;
  EXPECT_EQ(cb.size(), static_cast<std::size_t>(8));
  EXPECT_EQ(cb.count(), static_cast<std::size_t>(5));
  EXPECT_EQ(cb.to_ulong(), 0xABUL);
  EXPECT_EQ(cb.to_ullong(), static_cast<u64>(0xABu));
  EXPECT_EQ(cb.to_string(), "10101011");
  EXPECT_EQ(cb.to_string<wchar_t>(), L"10101011");
  EXPECT_EQ(cb._Find_first(), static_cast<std::size_t>(0));
  EXPECT_EQ(cb._Find_next(0), static_cast<std::size_t>(1));
  EXPECT_EQ((~b).to_ulong(), 0x54UL);
  EXPECT_EQ((b & B8(0x0Fu)).to_ulong(), 0x0BUL);
  EXPECT_EQ((b | B8(0xF0u)).to_ulong(), 0xFBUL);
  EXPECT_EQ((b ^ B8(0xFFu)).to_ulong(), 0x54UL);
  EXPECT_EQ((cb << 1).to_ulong(), 0x56UL);
  EXPECT_EQ((cb >> 1).to_ulong(), 0x55UL);
  EXPECT_TRUE(cb == B8(0xABu));
  EXPECT_FALSE(cb != B8(0xABu));
  EXPECT_EQ(cxx14::hash<B8>()(b), cxx14::hash<B8>()(B8(0xABu)));
  EXPECT_TRUE(cb.all() == false);
  EXPECT_TRUE(cb.any() == true);
  EXPECT_TRUE(cb.none() == false);
  EXPECT_TRUE(cb.test(7) == true);
  EXPECT_FALSE(cb.test(2));
}

}
