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
const char* literal = "10101010";
  const byte_bitset from_literal(literal);
  EXPECT_EQ(0xAAUL, from_literal.to_ulong());
}
