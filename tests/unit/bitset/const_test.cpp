// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

TEST(BitsetConst, ConstObjectObservers)
{
  const cxx14::bitset<0> empty;
  EXPECT_EQ(0u, empty.size());
  EXPECT_EQ(0u, empty.count());
  EXPECT_TRUE(empty.all());
  EXPECT_FALSE(empty.any());
  EXPECT_TRUE(empty.none());

  const cxx14::bitset<8> byte(bstest::u64_t(0xA5UL));
  EXPECT_EQ(8u, byte.size());
  EXPECT_EQ(4u, byte.count());
  EXPECT_FALSE(byte.all());
  EXPECT_TRUE(byte.any());
  EXPECT_FALSE(byte.none());

  const cxx14::bitset<65> wide;
  EXPECT_EQ(65u, wide.size());
  EXPECT_EQ(0u, wide.count());
  EXPECT_TRUE(wide.none());
  EXPECT_FALSE(wide.any());
  EXPECT_FALSE(wide.all());

  const cxx14::bitset<128> full = ~cxx14::bitset<128>();
  EXPECT_EQ(128u, full.size());
  EXPECT_EQ(128u, full.count());
  EXPECT_TRUE(full.all());
}

TEST(BitsetConst, ConstSubscriptReturnsBool)
{
  cxx14::bitset<100> bits;
  bits[0] = true;
  bits[31] = true;
  bits[32] = true;
  bits[63] = true;
  bits[64] = true;
  bits[99] = true;

  const cxx14::bitset<100>& view = bits;
  EXPECT_TRUE(view[0]);
  EXPECT_TRUE(view[31]);
  EXPECT_TRUE(view[32]);
  EXPECT_TRUE(view[63]);
  EXPECT_TRUE(view[64]);
  EXPECT_TRUE(view[99]);
  EXPECT_FALSE(view[1]);
  EXPECT_TRUE(bits.test(0) == view[0]);
  EXPECT_TRUE(bits.test(64) == view[64]);
  EXPECT_TRUE(bits.test(99) == view[99]);
}

TEST(BitsetConst, ConstObjectConversions)
{
  const cxx14::bitset<8> byte(bstest::u64_t(0xA5UL));
  EXPECT_EQ(0xA5UL, byte.to_ulong());
  EXPECT_EQ(bstest::u64_t(0xA5UL), byte.to_ullong());
  EXPECT_EQ(bstest::text("10100101"), byte.to_string());
  EXPECT_EQ(bstest::text("10100101"), byte.to_string('0', '1'));
  EXPECT_EQ(bstest::text("yxyxxyxy"), byte.to_string('x', 'y'));
  EXPECT_EQ(bstest::wtext(L"10100101"), bstest::to_text<wchar_t>(byte));
  EXPECT_EQ(bstest::wtext(L"10100101"), bstest::to_text<wchar_t>(byte));
  EXPECT_EQ(bstest::wtext(L"10100101"),
            bstest::to_text<wchar_t>(byte, L'0', L'1'));

  const cxx14::bitset<0> empty;
  EXPECT_EQ(0UL, empty.to_ulong());
  EXPECT_EQ(bstest::u64_t(0), empty.to_ullong());
  EXPECT_TRUE(empty.to_string().empty());
}

TEST(BitsetConst, ConstObjectExceptions)
{
  const cxx14::bitset<8> byte(bstest::u64_t(0x5AUL));
  EXPECT_THROW(byte.test(8), bstest::out_of_range);
  EXPECT_THROW(byte.test(100), bstest::out_of_range);

  cxx14::bitset<128> wide;
  wide.set(127);
  const cxx14::bitset<128>& view = wide;
  EXPECT_THROW(view.to_ulong(), bstest::overflow_error);
  EXPECT_THROW(view.to_ullong(), bstest::overflow_error);

  const bstest::string text("10101010");
  const cxx14::bitset<8> from_string(text);
  EXPECT_EQ(0xAAUL, from_string.to_ulong());

  const bstest::string bad_text("10101012");
  EXPECT_THROW(static_cast<void>(cxx14::bitset<8>(bad_text)),
               bstest::invalid_argument);
  const bstest::string short_text("101");
  EXPECT_THROW(static_cast<void>(cxx14::bitset<8>(short_text, 4)),
               bstest::out_of_range);

  const char* literal = "1100";
  const cxx14::bitset<8> from_chars(literal);
  EXPECT_EQ(0x0CUL, from_chars.to_ulong());
}

TEST(BitsetConst, ConstObjectBitwiseOperators)
{
  const cxx14::bitset<8> a(bstest::u64_t(0x0FUL));
  const cxx14::bitset<8> b(bstest::u64_t(0xF0UL));

  EXPECT_EQ(bstest::u64_t(0xF0UL), (~a).to_ullong());
  EXPECT_EQ(bstest::u64_t(0x1EUL), (a << 1).to_ullong());
  EXPECT_EQ(bstest::u64_t(0x07UL), (a >> 1).to_ullong());
  EXPECT_EQ(bstest::u64_t(0x00UL), (a & b).to_ullong());
  EXPECT_EQ(bstest::u64_t(0xFFUL), (a | b).to_ullong());
  EXPECT_EQ(bstest::u64_t(0xFFUL), (a ^ b).to_ullong());
  const cxx14::bitset<8> same_a(bstest::u64_t(0x0FUL));
  EXPECT_TRUE(a == same_a);
  EXPECT_TRUE(a != b);
  EXPECT_FALSE(a == b);

}

TEST(BitsetConst, ConstObjectCopyAndHash)
{
  const cxx14::bitset<8> source(bstest::u64_t(0xA5UL));
  cxx14::bitset<8> copied(source);
  cxx14::bitset<8> assigned;
  assigned = source;
  EXPECT_EQ(source, copied);
  EXPECT_EQ(source, assigned);

  cxx14::hash< cxx14::bitset<8> > hasher;
  const cxx14::hash< cxx14::bitset<8> > const_hasher = cxx14::hash< cxx14::bitset<8> >();
  EXPECT_EQ(hasher(source), hasher(copied));
  EXPECT_EQ(const_hasher(source), const_hasher(copied));
  EXPECT_EQ(hasher(source), const_hasher(source));

  const cxx14::bitset<0> empty;
  cxx14::hash< cxx14::bitset<0> > empty_hasher;
  const cxx14::hash< cxx14::bitset<0> > const_empty_hasher = cxx14::hash< cxx14::bitset<0> >();
  EXPECT_EQ(0u, empty_hasher(empty));
  EXPECT_EQ(0u, const_empty_hasher(empty));
}

TEST(BitsetConst, ConstObjectStreamOutput)
{
  const cxx14::bitset<8> byte(bstest::u64_t(0xA5UL));
  std::ostringstream out;
  out << byte;
  EXPECT_EQ(byte.to_string(), out.str());

  const cxx14::bitset<0> empty;
  std::ostringstream empty_out;
  empty_out << empty;
  EXPECT_TRUE(empty_out.str().empty());
}

TEST(BitsetConst, ConstReferenceProxyReads)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  const cxx14::bitset<8>::reference proxy = bits[1];
  const cxx14::bitset<8>::reference copied(proxy);
  EXPECT_TRUE(static_cast<bool>(proxy));
  EXPECT_TRUE(static_cast<bool>(copied));
  EXPECT_FALSE(~proxy);
  EXPECT_TRUE(~bits[0]);
  EXPECT_TRUE(!(~proxy));
}

TEST(BitsetConst, ConstReferenceAssignCopiesValue)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  const cxx14::bitset<8>::reference source = bits[1];
  cxx14::bitset<8>::reference target5 = bits[5];
  target5 = source;
  EXPECT_TRUE(bits.test(5));

  cxx14::bitset<8>::reference target0 = bits[0];
  target0 = source;
  EXPECT_TRUE(bits.test(0));

  bits.reset(1);
  EXPECT_TRUE(bits.test(5));
  EXPECT_TRUE(bits.test(0));
  EXPECT_FALSE(bits.test(1));
}

namespace
{

struct reference_selection
{
  static int kind(cxx14::bitset<8>::reference) { return 1; }
  static int kind(bool) { return 2; }
};

}

TEST(BitsetConst, ConstOverloadSelection)
{

  cxx14::bitset<8> bits;
  const cxx14::bitset<8>& view = bits;
  EXPECT_EQ(1, reference_selection::kind(bits[0]));
  EXPECT_EQ(2, reference_selection::kind(view[0]));

  bits[3] = true;
  EXPECT_TRUE(view[3]);
  bits[3] = false;
  EXPECT_FALSE(view[3]);

  cxx14::bitset<8>::reference writable = bits[4];
  writable = true;
  EXPECT_TRUE(view[4]);
  writable.flip();
  EXPECT_FALSE(view[4]);
}

TEST(BitsetConst, ConstZeroWidthAndFindExtensions)
{
  const cxx14::bitset<0> empty;
  EXPECT_EQ(0u, empty.size());
  EXPECT_EQ(0u, empty.to_ulong());
  EXPECT_EQ(bstest::u64_t(0), empty.to_ullong());
  EXPECT_TRUE(empty.to_string().empty());
  EXPECT_TRUE(empty.all());
  EXPECT_FALSE(empty.any());
  EXPECT_TRUE(empty.none());
  EXPECT_EQ(0u, empty._Find_first());
  EXPECT_EQ(0u, empty._Find_next(0));

  cxx14::bitset<100> bits;
  bits.set(3);
  bits.set(64);
  bits.set(99);
  const cxx14::bitset<100>& view = bits;
  EXPECT_EQ(3u, view._Find_first());
  EXPECT_EQ(64u, view._Find_next(3));
  EXPECT_EQ(99u, view._Find_next(64));
  EXPECT_EQ(100u, view._Find_next(99));
}

TEST(BitsetConst, ConstStringConstruction)
{
  const bstest::string text("10101010");
  const bstest::string wide_text("11110000");
  const cxx14::bitset<8> a(text);
  const cxx14::bitset<8> b(text, 2);
  const cxx14::bitset<8> c(text, 2, 4);
  const cxx14::bitset<8> d(text, 2, 4, '0', '1');
  EXPECT_EQ(0xAAUL, a.to_ulong());
  EXPECT_EQ(0x2AUL, b.to_ulong());
  EXPECT_EQ(0x0AUL, c.to_ulong());
  EXPECT_EQ(0x0AUL, d.to_ulong());

  const char* literal = "11001100";
  const cxx14::bitset<8> from_chars(literal);
  EXPECT_EQ(0xCCUL, from_chars.to_ulong());
  const cxx14::bitset<8> sliced(wide_text.c_str(), 8);
  EXPECT_EQ(0xF0UL, sliced.to_ulong());
}
