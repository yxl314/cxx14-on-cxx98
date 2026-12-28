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

TEST(BitsetSpecialMembers, BitsetSpecialMemberTraits)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef cxx14::bitset<0> empty_bitset;

  EXPECT_TRUE((bool)cxx14::is_default_constructible<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_constructible<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_move_constructible<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_assignable<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_move_assignable<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_trivially_copyable<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_standard_layout<byte_bitset>::value);

  EXPECT_TRUE((bool)cxx14::is_default_constructible<empty_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_constructible<empty_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_trivially_copyable<empty_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_standard_layout<empty_bitset>::value);
}

TEST(BitsetSpecialMembers, ReferenceSpecialMemberTraits)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef cxx14::bitset<8>::reference reference;

  EXPECT_FALSE((bool)cxx14::is_default_constructible<reference>::value);

  EXPECT_TRUE((bool)cxx14::is_copy_constructible<reference>::value);
  EXPECT_TRUE((bool)cxx14::is_move_constructible<reference>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_assignable<reference>::value);
  EXPECT_TRUE((bool)cxx14::is_move_assignable<reference>::value);

  EXPECT_FALSE((bool)cxx14::is_trivially_copyable<reference>::value);
  EXPECT_TRUE((bool)cxx14::is_standard_layout<reference>::value);

  typedef cxx14::is_constructible<reference, byte_bitset&, cxx14::size_t>
      ctor_lvalue_ref;
  typedef cxx14::is_constructible<reference, const byte_bitset&, cxx14::size_t>
      ctor_const_ref;
  EXPECT_FALSE((bool)ctor_lvalue_ref::value);
  EXPECT_FALSE((bool)ctor_const_ref::value);

  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, bool>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<bool, reference>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<reference, bool>::value));
}

TEST(BitsetSpecialMembers, ExplicitConstructionBoundary)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef cxx14::is_constructible<byte_bitset, const char*> ctor_from_cstr;
  typedef cxx14::is_constructible<byte_bitset, const bstest::string&>
      ctor_from_string;
  typedef cxx14::is_convertible<const char*, byte_bitset> conv_from_cstr;
  typedef cxx14::is_convertible<const bstest::string&, byte_bitset>
      conv_from_string;
  typedef cxx14::is_convertible<bstest::u64_t, byte_bitset> conv_from_u64;
  EXPECT_TRUE((bool)ctor_from_cstr::value);
  EXPECT_TRUE((bool)ctor_from_string::value);
  EXPECT_FALSE((bool)conv_from_cstr::value);
  EXPECT_FALSE((bool)conv_from_string::value);
  EXPECT_TRUE((bool)conv_from_u64::value);
  const char* literal = "10101010";
  const byte_bitset from_literal(literal);
  EXPECT_EQ(0xAAUL, from_literal.to_ulong());
}
