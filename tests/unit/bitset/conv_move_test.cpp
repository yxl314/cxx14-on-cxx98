// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

TEST(BitsetConversion, ImplicitArithmeticConstruction)
{
  typedef cxx14::bitset<8> byte_bitset;

  const byte_bitset from_int = 0xA5;
  const byte_bitset from_ull = bstest::u64_t(0x5AUL);
  const byte_bitset from_ulong = (unsigned long)0x0FUL;
  const byte_bitset from_bool = true;
  const byte_bitset from_char = 'A';
  const double double_value = 3.5;
  const byte_bitset from_double = static_cast<bstest::u64_t>(double_value);
  const byte_bitset from_short = (short)7;
  const byte_bitset from_uchar = (unsigned char)9;

  EXPECT_EQ(0xA5UL, from_int.to_ulong());
  EXPECT_EQ(0x5AUL, from_ull.to_ulong());
  EXPECT_EQ(0x0FUL, from_ulong.to_ulong());
  EXPECT_EQ(1UL, from_bool.to_ulong());
  EXPECT_EQ(65UL, from_char.to_ulong());
  EXPECT_EQ(3UL, from_double.to_ulong());
  EXPECT_EQ(7UL, from_short.to_ulong());
  EXPECT_EQ(9UL, from_uchar.to_ulong());

  EXPECT_TRUE(((bool)cxx14::is_convertible<int, byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<bstest::u64_t,
                                          byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<double, byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<bool, byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<char, byte_bitset>::value));
}

TEST(BitsetConversion, ImplicitAssignmentAndMemberOperators)
{
  typedef cxx14::bitset<8> byte_bitset;
  byte_bitset bits;

  bits = 0x5A;
  EXPECT_EQ(0x5AUL, bits.to_ulong());
  bits = bstest::u64_t(0);
  EXPECT_EQ(0UL, bits.to_ulong());
  bits = true;
  EXPECT_EQ(1UL, bits.to_ulong());

  byte_bitset compound = 0x0F;
  compound |= 0x30;
  EXPECT_EQ(0x3FUL, compound.to_ulong());
  compound &= 0x3F;
  compound ^= 0x01;
  EXPECT_EQ(0x3EUL, compound.to_ulong());

  EXPECT_TRUE(bits == 1);
  EXPECT_TRUE(bits != 0);
  EXPECT_TRUE(compound == 0x3E);

  const byte_bitset mask(0x0F);
  EXPECT_EQ(0x0EUL, (compound & mask).to_ulong());
  EXPECT_EQ(0x3FUL, (compound | byte_bitset(0x01)).to_ulong());
  EXPECT_EQ(0xC1UL, (compound ^ byte_bitset(0xFF)).to_ulong());
}

TEST(BitsetConversion, BitsetHasNoBoolOrIntConversion)
{
  typedef cxx14::bitset<8> byte_bitset;
  EXPECT_FALSE(((bool)cxx14::is_convertible<byte_bitset, bool>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<byte_bitset, int>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<bool, byte_bitset>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<int, byte_bitset>::value));
}

TEST(BitsetConversion, ReferenceImplicitBoolConversions)
{
  typedef cxx14::bitset<8> byte_bitset;
  byte_bitset bits(0xA5UL);

  const bool as_bool = bits[0];
  const int as_int = bits[0];
  const long as_long = bits[1];
  const double as_double = bits[0];
  const char as_char = bits[0];
  const unsigned as_unsigned = bits[1];
  EXPECT_TRUE(as_bool);
  EXPECT_EQ(1, as_int);
  EXPECT_EQ(0L, as_long);
  EXPECT_EQ(1.0, as_double);
  EXPECT_EQ(1, as_char);
  EXPECT_EQ(0u, as_unsigned);

  EXPECT_TRUE(static_cast<bool>(bits[0]));
  EXPECT_FALSE(static_cast<bool>(bits[1]));
  EXPECT_TRUE(!bits[1]);
  EXPECT_FALSE(!bits[0]);
  EXPECT_FALSE(bits[0] && bits[1]);
  EXPECT_TRUE(bits[0] || bits[1]);
  EXPECT_EQ(2, bits[1] ? 1 : 2);
  EXPECT_TRUE(bits[0] == true);
  EXPECT_TRUE(bits[0] == 1);
  EXPECT_TRUE(bits[1] == 0);
  EXPECT_TRUE(bits[0] != false);
  EXPECT_EQ(1, bits[0] + bits[1]);
  EXPECT_EQ(3, bits[0] * 3);
  EXPECT_EQ(2, static_cast<int>(bits[0]) + 1);

  typedef byte_bitset::reference reference;
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, int>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, long>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, double>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<reference, const char*>::value));
}

TEST(BitsetConversion, ReferenceConstructionRestrictions)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef byte_bitset::reference reference;

  EXPECT_FALSE(((bool)cxx14::is_constructible<reference, bool>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<reference, int>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<reference, double>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<bool, reference>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<int, reference>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<double, reference>::value));

  EXPECT_FALSE(((bool)cxx14::is_default_constructible<reference>::value));
  typedef cxx14::is_constructible<reference, byte_bitset&, cxx14::size_t>
      direct_ctor_trait;
  typedef cxx14::is_constructible<reference, const byte_bitset&, cxx14::size_t>
      const_ctor_trait;
  EXPECT_FALSE((bool)direct_ctor_trait::value);
  EXPECT_FALSE((bool)const_ctor_trait::value);

  EXPECT_TRUE(((bool)cxx14::is_copy_constructible<reference>::value));
  EXPECT_TRUE(((bool)cxx14::is_copy_assignable<reference>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, reference>::value));
}
