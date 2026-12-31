// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>

#include <new>
#include <string>

#include "unit/bitset/string_failure_test_support.hpp"

TEST(BitsetStringFailure, AllocationFailurePropagatesFromToStringOverloads)
{
  const cxx14::bitset<65> bits(0x123456789ABCDEF0ULL);
  bitset_test_failure::enabled() = true;
  EXPECT_THROW(bits.to_string(), std::bad_alloc);
  EXPECT_THROW(bits.to_string('0', '1'), std::bad_alloc);
  EXPECT_THROW(bits.to_string<char>(), std::bad_alloc);
  EXPECT_THROW(bits.to_string<char>('0', '1'), std::bad_alloc);
  EXPECT_THROW(
      (bits.to_string<char, std::char_traits<char> >()),
      std::bad_alloc);
  EXPECT_THROW(
      (bits.to_string<char, std::char_traits<char> >('0', '1')),
      std::bad_alloc);
  bitset_test_failure::enabled() = false;
  EXPECT_EQ(static_cast<cxx14::size_t>(65), bits.to_string().size());
}
