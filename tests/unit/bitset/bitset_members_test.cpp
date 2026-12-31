// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

TEST(BitsetMembers, SizeIsN)
{
  EXPECT_EQ(0u, cxx14::bitset<0>().size());
  EXPECT_EQ(1u, cxx14::bitset<1>().size());
  EXPECT_EQ(8u, cxx14::bitset<8>().size());
  EXPECT_EQ(33u, cxx14::bitset<33>().size());
  EXPECT_EQ(64u, cxx14::bitset<64>().size());
  EXPECT_EQ(65u, cxx14::bitset<65>().size());
  EXPECT_EQ(100u, cxx14::bitset<100>().size());
  EXPECT_EQ(128u, cxx14::bitset<128>().size());
}

TEST(BitsetMembers, Count)
{
  EXPECT_EQ(0u, cxx14::bitset<0>().count());

  cxx14::bitset<1> b1;
  EXPECT_EQ(0u, b1.count());
  b1.set();
  EXPECT_EQ(1u, b1.count());

  cxx14::bitset<8> b8;
  b8.set(0);
  b8.set(3);
  b8.set(7);
  EXPECT_EQ(3u, b8.count());

  cxx14::bitset<33> b33;
  b33.set(0);
  b33.set(31);
  b33.set(32);
  EXPECT_EQ(3u, b33.count());

  cxx14::bitset<64> b64;
  b64.set();
  EXPECT_EQ(64u, b64.count());

  cxx14::bitset<65> b65;
  b65.set();
  EXPECT_EQ(65u, b65.count());

  cxx14::bitset<100> b100;
  b100.set();
  EXPECT_EQ(100u, b100.count());

  cxx14::bitset<128> b128;
  b128.set(0);
  b128.set(127);
  EXPECT_EQ(2u, b128.count());
}

TEST(BitsetMembers, All)
{
  EXPECT_TRUE(cxx14::bitset<0>().all());

  cxx14::bitset<1> b1;
  EXPECT_FALSE(b1.all());
  b1.set(0);
  EXPECT_TRUE(b1.all());

  cxx14::bitset<8> b8;
  EXPECT_FALSE(b8.all());
  b8.set();
  EXPECT_TRUE(b8.all());
  b8.reset(3);
  EXPECT_FALSE(b8.all());
  b8.set(3);
  EXPECT_TRUE(b8.all());

  cxx14::bitset<63> b63;
  b63.set();
  EXPECT_TRUE(b63.all());
  cxx14::bitset<64> b64;
  b64.set();
  EXPECT_TRUE(b64.all());
  cxx14::bitset<65> b65;
  b65.set();
  EXPECT_TRUE(b65.all());
  b65.reset(64);
  EXPECT_FALSE(b65.all());
  cxx14::bitset<100> b100;
  b100.set();
  EXPECT_TRUE(b100.all());
  b100.reset(0);
  EXPECT_FALSE(b100.all());
}

TEST(BitsetMembers, Any)
{
  EXPECT_FALSE(cxx14::bitset<0>().any());
  EXPECT_TRUE(cxx14::bitset<1>().set(0).any());
  EXPECT_FALSE(cxx14::bitset<8>().any());

  cxx14::bitset<65> b;
  EXPECT_FALSE(b.any());
  b.set(64);
  EXPECT_TRUE(b.any());

  cxx14::bitset<100> c;
  c.set(70);
  EXPECT_TRUE(c.any());
}

TEST(BitsetMembers, None)
{
  EXPECT_TRUE(cxx14::bitset<0>().none());
  EXPECT_FALSE(cxx14::bitset<1>().set(0).none());
  EXPECT_TRUE(cxx14::bitset<8>().none());

  cxx14::bitset<65> b;
  EXPECT_TRUE(b.none());
  b.set(0);
  EXPECT_FALSE(b.none());
  EXPECT_EQ(!b.any(), b.none());
  cxx14::bitset<100> c;
  EXPECT_TRUE(c.none());
}

TEST(BitsetMembers, TestAndOutOfRange)
{
  cxx14::bitset<8> b;
  EXPECT_FALSE(b.test(0));
  EXPECT_FALSE(b.test(7));
  b.set(0);
  b.set(7);
  EXPECT_TRUE(b.test(0));
  EXPECT_TRUE(b.test(7));
  EXPECT_FALSE(b.test(1));

  EXPECT_THROW(b.test(8), bstest::out_of_range);
  EXPECT_THROW(b.test(100), bstest::out_of_range);

  cxx14::bitset<0> z;
  EXPECT_THROW(z.test(0), bstest::out_of_range);
  EXPECT_THROW(z.test(100), bstest::out_of_range);

  cxx14::bitset<1> b1;
  EXPECT_THROW(b1.test(1), bstest::out_of_range);
}

TEST(BitsetMembers, SubscriptReferenceAndConstBool)
{
  cxx14::bitset<100> b;

  b[0] = true;
  b[31] = true;
  b[32] = true;
  b[63] = true;
  b[64] = true;
  b[99] = true;
  EXPECT_EQ(6u, b.count());
  EXPECT_TRUE(b.test(31));
  EXPECT_TRUE(b.test(32));
  EXPECT_TRUE(b.test(63));
  EXPECT_TRUE(b.test(64));
  EXPECT_TRUE(b.test(99));

  b[31] = false;
  EXPECT_FALSE(b.test(31));
  EXPECT_EQ(5u, b.count());

  const cxx14::bitset<100>& cb = b;
  EXPECT_TRUE(cb[0]);
  EXPECT_FALSE(cb[31]);
  EXPECT_TRUE(cb[64]);
  EXPECT_EQ(b.test(64), cb[64]);
  EXPECT_EQ(b.test(31), cb[31]);
}

TEST(BitsetMembers, ReferenceAssignBoolChains)
{
  cxx14::bitset<8> b;

  (b[2] = true) = false;
  EXPECT_FALSE(b.test(2));

  (b[1] = false) = true;
  EXPECT_TRUE(b.test(1));

  b[0] = true;
  EXPECT_TRUE(b.test(0));
  b[0] = false;
  EXPECT_FALSE(b.test(0));
}

TEST(BitsetMembers, ReferenceAssignCopiesBitValue)
{
  cxx14::bitset<8> b;
  b.set(3);

  b[0] = b[3];
  b[1] = b[2];
  EXPECT_TRUE(b.test(0));
  EXPECT_FALSE(b.test(1));

  b[4] = b[0];
  EXPECT_TRUE(b.test(4));
  cxx14::bitset<8> other;
  other[5] = b[3];
  EXPECT_TRUE(other.test(5));
}

TEST(BitsetMembers, ReferenceLogicalNot)
{
  cxx14::bitset<8> b;
  b.set(1);
  EXPECT_TRUE(~b[0]);
  EXPECT_FALSE(~b[1]);
  EXPECT_TRUE(!(~b[1]));
}

TEST(BitsetMembers, ReferenceConvertsToBool)
{
  cxx14::bitset<8> b;
  b.set(2);
  EXPECT_TRUE(static_cast<bool>(b[2]));
  EXPECT_FALSE(static_cast<bool>(b[3]));

  const bool v = b[2];
  EXPECT_TRUE(v);
  const cxx14::bitset<8>& cb = b;
  EXPECT_EQ(cb[2], static_cast<bool>(b[2]));
}

TEST(BitsetMembers, ReferenceFlipReturnsProxy)
{
  cxx14::bitset<8> b;
  b[0].flip();
  EXPECT_TRUE(b.test(0));
  b[0].flip();
  EXPECT_FALSE(b.test(0));

  (b[1].flip()).flip();
  EXPECT_FALSE(b.test(1));
}

TEST(BitsetMembers, SetAll)
{
  cxx14::bitset<8> b;
  b.set();
  EXPECT_EQ(8u, b.count());
  EXPECT_TRUE(b.all());
  EXPECT_EQ(bstest::text("11111111"), b.to_string());

  cxx14::bitset<0> z;
  z.set();
  EXPECT_EQ(0u, z.count());
  EXPECT_TRUE(z.all());

  cxx14::bitset<65> b65;
  b65.set();
  EXPECT_EQ(65u, b65.count());
  EXPECT_TRUE(b65.all());
  cxx14::bitset<100> b100;
  b100.set();
  EXPECT_EQ(100u, b100.count());
  EXPECT_TRUE(b100.all());
}

TEST(BitsetMembers, SetPositionAndValue)
{
  cxx14::bitset<8> b;
  cxx14::bitset<8>& r = b.set(0);
  EXPECT_EQ(&b, &r);
  EXPECT_TRUE(b.test(0));

  b.set(1, false);
  EXPECT_FALSE(b.test(1));
  b.set(1, true);
  EXPECT_TRUE(b.test(1));
  b.set(2);
  EXPECT_TRUE(b.test(2));

  b.set(3).set(5, false).reset(3);
  EXPECT_FALSE(b.test(3));
  EXPECT_FALSE(b.test(5));

  EXPECT_THROW(b.set(8), bstest::out_of_range);
  EXPECT_THROW(b.set(8, false), bstest::out_of_range);

  cxx14::bitset<0> z;
  EXPECT_THROW(z.set(0), bstest::out_of_range);
}

TEST(BitsetMembers, ResetAll)
{
  cxx14::bitset<8> b;
  b.set();
  b.reset();
  EXPECT_EQ(0u, b.count());
  EXPECT_TRUE(b.none());

  cxx14::bitset<0> z;
  z.set();
  z.reset();
  EXPECT_EQ(0u, z.count());

  cxx14::bitset<100> b100;
  b100.set();
  b100.reset();
  EXPECT_TRUE(b100.none());
}

TEST(BitsetMembers, ResetPosition)
{
  cxx14::bitset<8> b;
  b.set();
  b.reset(3);
  EXPECT_FALSE(b.test(3));
  EXPECT_EQ(7u, b.count());

  EXPECT_THROW(b.reset(8), bstest::out_of_range);
  EXPECT_THROW(b.reset(100), bstest::out_of_range);

  cxx14::bitset<0> z;
  EXPECT_THROW(z.reset(0), bstest::out_of_range);
}

TEST(BitsetMembers, FlipPosition)
{
  cxx14::bitset<8> b;
  b.flip(3);
  EXPECT_TRUE(b.test(3));
  b.flip(3);
  EXPECT_FALSE(b.test(3));

  b.flip(0).flip(1);
  EXPECT_TRUE(b.test(0));
  EXPECT_TRUE(b.test(1));

  EXPECT_THROW(b.flip(8), bstest::out_of_range);
  EXPECT_THROW(b.flip(100), bstest::out_of_range);

  cxx14::bitset<0> z;
  EXPECT_THROW(z.flip(0), bstest::out_of_range);
}

TEST(BitsetMembers, FindFirst)
{
  EXPECT_EQ(0u, cxx14::bitset<0>()._Find_first());

  EXPECT_EQ(8u, cxx14::bitset<8>()._Find_first());
  EXPECT_EQ(65u, cxx14::bitset<65>()._Find_first());
  EXPECT_EQ(100u, cxx14::bitset<100>()._Find_first());

  cxx14::bitset<8> b;
  b.set(5);
  EXPECT_EQ(5u, b._Find_first());
  b.set(3);
  EXPECT_EQ(3u, b._Find_first());
  b.set(0);
  EXPECT_EQ(0u, b._Find_first());

  cxx14::bitset<65> g;
  g.set(64);
  EXPECT_EQ(64u, g._Find_first());
  g.set(63);
  EXPECT_EQ(63u, g._Find_first());
  g.set(0);
  EXPECT_EQ(0u, g._Find_first());

  cxx14::bitset<100> h;
  h.set(70);
  EXPECT_EQ(70u, h._Find_first());

  cxx14::bitset<128> k;
  k.set(127);
  EXPECT_EQ(127u, k._Find_first());
}

TEST(BitsetMembers, FindNext)
{
  EXPECT_EQ(0u, cxx14::bitset<0>()._Find_next(0));

  cxx14::bitset<8> b;
  EXPECT_EQ(8u, b._Find_next(0));
  b.set(0);
  b.set(3);
  b.set(7);
  EXPECT_EQ(3u, b._Find_next(0));
  EXPECT_EQ(7u, b._Find_next(3));
  EXPECT_EQ(8u, b._Find_next(7));
  EXPECT_EQ(8u, b._Find_next(8));
  EXPECT_EQ(8u, b._Find_next(100));
  EXPECT_EQ(8u, b._Find_next(63));

  cxx14::bitset<65> g;
  g.set(0);
  g.set(32);
  g.set(64);
  EXPECT_EQ(32u, g._Find_next(0));
  EXPECT_EQ(32u, g._Find_next(31));
  EXPECT_EQ(64u, g._Find_next(32));
  EXPECT_EQ(64u, g._Find_next(63));
  EXPECT_EQ(65u, g._Find_next(64));
  EXPECT_EQ(65u, g._Find_next(65));
  EXPECT_EQ(65u, g._Find_next(127));

  cxx14::bitset<100> h;
  h.set(70);
  EXPECT_EQ(70u, h._Find_first());
  EXPECT_EQ(100u, h._Find_next(70));

  cxx14::bitset<100> tail;
  tail.set(0);
  EXPECT_EQ(100u, tail._Find_next(0));
}
