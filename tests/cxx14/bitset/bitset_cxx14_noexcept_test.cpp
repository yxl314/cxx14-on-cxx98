// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <bitset>
#include <cstddef>
#include <functional>
#include <ostream>
#include <istream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace
{

typedef cxx14::bitset<8> B8;
typedef cxx14::bitset<0> B0;
typedef cxx14::bitset<100> B100;
typedef std::bitset<8> SB8;
typedef std::bitset<0> SB0;
typedef std::bitset<100> SB100;

TEST(BitsetNoexcept, AnnotatedNoexceptOpsRunAndMatchStd)
{
  const unsigned long long seed_a = 0xA5ULL;
  const unsigned long long seed_b = 0x3CULL;
  B8 a(seed_a);
  B8 b(seed_b);
  SB8 sa(seed_a);
  SB8 sb(seed_b);

  EXPECT_EQ((a & b).to_string(), (sa & sb).to_string());
  EXPECT_EQ((a | b).to_string(), (sa | sb).to_string());
  EXPECT_EQ((a ^ b).to_string(), (sa ^ sb).to_string());
  EXPECT_EQ((a << 3).to_string(), (sa << 3).to_string());
  EXPECT_EQ((a >> 2).to_string(), (sa >> 2).to_string());
  EXPECT_EQ((~a).to_string(), (~sa).to_string());
  EXPECT_EQ(a.count(), sa.count());
  EXPECT_EQ(a.size(), sa.size());
  EXPECT_EQ(a.all(), sa.all());
  EXPECT_EQ(a.any(), sa.any());
  EXPECT_EQ(a.none(), sa.none());
  EXPECT_EQ(a == b, sa == sb);
  EXPECT_EQ(a != b, sa != sb);

  B8 c = a;
  c &= b;
  EXPECT_EQ(c.to_string(), ((sa & sb).to_string()));
  c = a;
  c |= b;
  EXPECT_EQ(c.to_string(), ((sa | sb).to_string()));
  c = a;
  c ^= b;
  EXPECT_EQ(c.to_string(), ((sa ^ sb).to_string()));
  c = a;
  c <<= 1;
  EXPECT_EQ(c.to_string(), ((sa << 1).to_string()));
  c >>= 1;
  EXPECT_EQ(c.to_string(), (((sa << 1) >> 1).to_string()));

  B8 all;
  all.set();
  EXPECT_EQ(all.to_string(), SB8().set().to_string());
  all.reset();
  EXPECT_EQ(all.to_string(), SB8().reset().to_string());
  all.flip();
  EXPECT_EQ(all.to_string(), SB8().flip().to_string());
  EXPECT_EQ(B8(0x0FULL).to_string(), SB8(0x0FULL).to_string());
  EXPECT_EQ(B0(0x0FULL).to_string(), SB0(0x0FULL).to_string());
}

TEST(BitsetNoexcept, ReferenceProxyAnnotatedOps)
{
  B8 b;
  SB8 sb;
  b[0] = true;
  sb[0] = true;
  b[2] = b[0];
  sb[2] = sb[0];
  b[1].flip();
  sb[1].flip();
  EXPECT_EQ(b.to_string(), sb.to_string());
  EXPECT_TRUE(static_cast<bool>(b[2]));
  EXPECT_EQ(static_cast<bool>(~b[1]), static_cast<bool>(~sb[1]));
  b[3] = b[1];
  sb[3] = sb[1];
  EXPECT_EQ(b.to_string(), sb.to_string());
  EXPECT_TRUE(b[0] == b[2]);
  EXPECT_EQ(b[3], b[1]);

  for (std::size_t i = 0; i < 8; ++i)
  {
    b[i] = (i % 2 == 0);
    sb[i] = (i % 2 == 0);
  }
  EXPECT_EQ(b.to_string(), sb.to_string());
}

TEST(BitsetNoexcept, SgiExtensionsAndHash)
{
  B8 b;
  b.set(5);
  EXPECT_EQ(5u, b._Find_first());
  EXPECT_EQ(5u, b._Find_next(2));
  EXPECT_EQ(8u, b._Find_next(5));
  EXPECT_EQ(0u, B0()._Find_first());
  EXPECT_EQ(0u, B0()._Find_next(0));

  b.set(0);
  EXPECT_EQ(0u, b._Find_first());

  B8 u;
  u._Unchecked_set(3);
  EXPECT_TRUE(u._Unchecked_test(3));
  u._Unchecked_set(4, 0);
  EXPECT_FALSE(u._Unchecked_test(4));
  u._Unchecked_set(4, 1);
  EXPECT_TRUE(u._Unchecked_test(4));
  u._Unchecked_flip(4);
  EXPECT_FALSE(u._Unchecked_test(4));
  u._Unchecked_reset(3);
  EXPECT_FALSE(u._Unchecked_test(3));
  EXPECT_FALSE(B0()._Unchecked_test(0));

  cxx14::hash<B8> h;
  B8 x(0x5AULL);
  B8 y(0x5AULL);
  B8 z(0x5BULL);
  EXPECT_EQ(h(x), h(y));
  EXPECT_NE(h(x), h(z));
  EXPECT_EQ(0u, cxx14::hash<B0>()(B0()));
}

TEST(BitsetNoexcept, ThrowingPathsStillPropagate)
{
  B8 b;
  EXPECT_THROW(b.set(8), std::out_of_range);
  EXPECT_THROW(b.set(8, true), std::out_of_range);
  EXPECT_THROW(b.reset(8), std::out_of_range);
  EXPECT_THROW(b.flip(8), std::out_of_range);
  EXPECT_THROW(b.test(8), std::out_of_range);

  B0 z;
  EXPECT_THROW(z.set(0), std::out_of_range);
  EXPECT_THROW(z.reset(0), std::out_of_range);
  EXPECT_THROW(z.flip(0), std::out_of_range);
  EXPECT_THROW(z.test(0), std::out_of_range);

  EXPECT_THROW(B8(std::string("012")), std::invalid_argument);
  EXPECT_THROW(B8(std::string("01"), 5), std::out_of_range);
  EXPECT_THROW(B8("012"), std::invalid_argument);
  const char* null_ptr = 0;
  EXPECT_THROW(B8 b2(null_ptr), std::logic_error);

  B100 all;
  all.set();
  EXPECT_THROW(all.to_ulong(), std::overflow_error);
  EXPECT_THROW(all.to_ullong(), std::overflow_error);
}

TEST(BitsetNoexcept, ZeroWidthAndMultiwordBasics)
{
  B0 z;
  EXPECT_EQ(0u, z.size());
  EXPECT_EQ(0u, z.count());
  EXPECT_TRUE(z.all());
  EXPECT_FALSE(z.any());
  EXPECT_TRUE(z.none());
  EXPECT_EQ(0ul, z.to_ulong());
  EXPECT_EQ(0ULL, z.to_ullong());
  EXPECT_EQ(std::string(), z.to_string());

  B100 big;
  big.set(64);
  big.set(99);
  SB100 sbig;
  sbig.set(64);
  sbig.set(99);
  EXPECT_EQ(big.to_string(), sbig.to_string());
  EXPECT_EQ(big.count(), sbig.count());
  EXPECT_EQ(64u, big._Find_first());
  EXPECT_EQ(99u, big._Find_next(64));
}

}
