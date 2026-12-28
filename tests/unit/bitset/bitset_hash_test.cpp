// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "unit/bitset/support_bitset_types.hpp"
#include "unit/bitset/support_bitset_macro_probe.hpp"

TEST(BitsetHash, HashOfBitset)
{
  cxx14::hash< cxx14::bitset<8> > h;
  const cxx14::bitset<8> a(bstest::u64_t(0xA5UL));
  const cxx14::bitset<8> b(bstest::u64_t(0xA5UL));
  const cxx14::bitset<8> c(bstest::u64_t(0x5AUL));

  EXPECT_EQ(h(a), h(b));
  (void)h(c);

  const cxx14::hash< cxx14::bitset<8> >& ch = h;
  EXPECT_EQ(h(a), ch(b));
  cxx14::hash< cxx14::bitset<8> > h_copy(h);
  EXPECT_EQ(h(a), h_copy(b));

  EXPECT_EQ(sizeof(cxx14::size_t), sizeof(h(a)));

  cxx14::hash< cxx14::bitset<65> > h65;
  cxx14::bitset<65> g1;
  g1.set(0);
  g1.set(64);
  const cxx14::bitset<65> g2(g1);
  EXPECT_EQ(h65(g1), h65(g2));

  cxx14::hash< cxx14::bitset<100> > h100;
  cxx14::bitset<100> d1;
  d1.set(0);
  d1.set(70);
  cxx14::bitset<100> d2(d1);
  EXPECT_EQ(h100(d1), h100(d2));

  cxx14::hash< cxx14::bitset<128> > h128;
  const cxx14::bitset<128> e1(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL));
  const cxx14::bitset<128> e2(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL));
  EXPECT_EQ(h128(e1), h128(e2));

  cxx14::hash< cxx14::bitset<0> > h0;
  EXPECT_EQ(0u, h0(cxx14::bitset<0>()));
}

TEST(BitsetHash, HashEqualityAcrossConstructionHistories)
{
  typedef cxx14::bitset<5> B5;
  cxx14::hash<B5> h5;
  B5 direct;
  direct.set(0);
  direct.set(4);
  B5 byFlip;
  byFlip.flip(0);
  byFlip.flip(4);
  B5 bySetReset;
  bySetReset.set();
  bySetReset.reset(1);
  bySetReset.reset(2);
  bySetReset.reset(3);
  EXPECT_TRUE(direct == byFlip);
  EXPECT_TRUE(direct == bySetReset);
  EXPECT_EQ(h5(direct), h5(byFlip));
  EXPECT_EQ(h5(direct), h5(bySetReset));

  typedef cxx14::bitset<65> B65;
  cxx14::hash<B65> h65;
  B65 x;
  x.set(0);
  x.set(64);
  B65 y(x);
  y.flip(64);
  y.flip(64);
  B65 z;
  z.set(64);
  z.set(0);
  EXPECT_TRUE(x == y);
  EXPECT_TRUE(x == z);
  EXPECT_EQ(h65(x), h65(y));
  EXPECT_EQ(h65(x), h65(z));

  EXPECT_EQ(h5(direct), h5(direct));

  EXPECT_EQ(0u, cxx14::hash<cxx14::bitset<0> >()(cxx14::bitset<0>()));
}

TEST(BitsetHash, HeaderInternalMacrosDoNotLeak)
{
  EXPECT_EQ(1, bitset_macro_probe::CXX14_BITSET_BITS_PER_WORD);
  EXPECT_EQ(2, bitset_macro_probe::CXX14_BITSET_BITS_PER_ULL);

  EXPECT_EQ(0u, cxx14::hash< cxx14::bitset<0> >()(cxx14::bitset<0>()));
}
