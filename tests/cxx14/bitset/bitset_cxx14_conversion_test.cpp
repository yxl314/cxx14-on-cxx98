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

TEST(BitsetConversion, ExplicitStringAndCharPtrConstruction)
{
  typedef cxx14::bitset<8> byte_bitset;
  const bstest::string text("10101010");

  const byte_bitset from_string(text);
  const byte_bitset from_string_pos(text, 2);
  const byte_bitset from_string_range(text, 2, 4);
  const byte_bitset from_string_zero_one(text, 2, 4, '0', '1');
  const byte_bitset from_cstr("11110000");
  const byte_bitset from_cstr_n("11110000", 8);
  const byte_bitset from_cast = static_cast<byte_bitset>(text);

  EXPECT_EQ(0xAAUL, from_string.to_ulong());
  EXPECT_EQ(0x2AUL, from_string_pos.to_ulong());
  EXPECT_EQ(0x0AUL, from_string_range.to_ulong());
  EXPECT_EQ(0x0AUL, from_string_zero_one.to_ulong());
  EXPECT_EQ(0xF0UL, from_cstr.to_ulong());
  EXPECT_EQ(0xF0UL, from_cstr_n.to_ulong());
  EXPECT_EQ(0xAAUL, from_cast.to_ulong());

  EXPECT_TRUE(((bool)cxx14::is_constructible<byte_bitset,
                                            const char*>::value));
  EXPECT_TRUE(((bool)cxx14::is_constructible<byte_bitset,
                                            const bstest::string&>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<const char*,
                                           byte_bitset>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<const bstest::string&,
                                           byte_bitset>::value));
  EXPECT_FALSE(((bool)cxx14::is_assignable<byte_bitset&,
                                          const char*>::value));
  EXPECT_FALSE(((bool)cxx14::is_assignable<byte_bitset&,
                                          const bstest::string&>::value));
}

TEST(BitsetConversion, ReferenceAssignmentConversions)
{
  typedef cxx14::bitset<8> byte_bitset;
  byte_bitset bits;
  bool flag = true;
  bool* flag_ptr = &flag;
  const char letter = 'x';

  bits[1] = 1;
  bits[2] = 0;
  bits[3] = true;
  bits[4] = letter;
  const double half = 0.5;
  bits[5] = half;
  bits[6] = (const char*)0;
  bits[7] = flag_ptr;
  EXPECT_TRUE(bits.test(1));
  EXPECT_FALSE(bits.test(2));
  EXPECT_TRUE(bits.test(3));
  EXPECT_TRUE(bits.test(4));
  EXPECT_TRUE(bits.test(5));
  EXPECT_FALSE(bits.test(6));
  EXPECT_TRUE(bits.test(7));

  byte_bitset other;
  other[0] = bits[3];
  (other[1] = true) = false;
  other[2] = other[0];
  int from_ref = 0;
  from_ref = other[0];
  EXPECT_TRUE(other.test(0));
  EXPECT_FALSE(other.test(1));
  EXPECT_TRUE(other.test(2));
  EXPECT_EQ(1, from_ref);

  typedef byte_bitset::reference reference;
  EXPECT_TRUE(((bool)cxx14::is_assignable<reference&, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_assignable<reference&, int>::value));
  EXPECT_TRUE(((bool)cxx14::is_assignable<reference&, double>::value));
  EXPECT_TRUE(((bool)cxx14::is_assignable<reference&, const char*>::value));
  EXPECT_TRUE(((bool)cxx14::is_assignable<int&, reference>::value));
}

TEST(BitsetConversion, CopyAndMoveSpecialMembers)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef cxx14::bitset<8>::reference reference;

  byte_bitset source(0xA5UL);
  byte_bitset copied(source);
  byte_bitset assigned;
  assigned = source;
  EXPECT_EQ(source, copied);
  EXPECT_EQ(source, assigned);
  copied.reset(0);
  EXPECT_NE(source, copied);
  cxx14::bitset<8>& self_alias = assigned;
  assigned = self_alias;
  EXPECT_EQ(source, assigned);

  EXPECT_TRUE(((bool)cxx14::is_copy_constructible<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_copy_assignable<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_move_constructible<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_move_assignable<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_trivially_copyable<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_standard_layout<byte_bitset>::value));

  reference first = source[0];
  reference second = source[0];
  EXPECT_TRUE(((bool)cxx14::is_copy_constructible<reference>::value));
  EXPECT_FALSE(((bool)cxx14::is_trivially_copyable<reference>::value));
  EXPECT_TRUE(((bool)cxx14::is_standard_layout<reference>::value));
  second = false;
  EXPECT_FALSE(source.test(0));
  EXPECT_FALSE(static_cast<bool>(first));

  cxx14::hash<byte_bitset> hasher;
  cxx14::hash<byte_bitset> copied_hash(hasher);
  cxx14::hash<byte_bitset> assigned_hash;
  assigned_hash = hasher;
  const byte_bitset value(0x5AUL);
  EXPECT_EQ(hasher(value), copied_hash(value));
  EXPECT_EQ(hasher(value), assigned_hash(value));
}
