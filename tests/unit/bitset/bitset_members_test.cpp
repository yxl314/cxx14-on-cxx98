// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 成员契约（[bitset.members] / [bitset.reference]）：
//   #8–#12 查询（size/count/all/any/none，含 N=0 vacuous 边界）；
//   #13 test(pos) 与越界 out_of_range；
//   #14/#15 operator[] 的 reference 代理 / const bool；
//   #16–#20 reference 的赋值/逻辑非/bool 转换/flip；
//   #21–#24、#26 set/reset/flip 的无参、带位、带值形态与越界；
//   #53/#54 SGI 扩展 _Find_first/_Find_next（单字与跨字两条实现路径）。
// 只经公开聚合头；无平台/编译器分支。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

// CONTRACT: bitset:8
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

// CONTRACT: bitset:9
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

// CONTRACT: bitset:10
TEST(BitsetMembers, All)
{
  // N=0：vacuous true（DR 693）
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

  // 高位字（N 非字宽整数倍）的掩码判定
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

// CONTRACT: bitset:11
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

// CONTRACT: bitset:12
TEST(BitsetMembers, None)
{
  EXPECT_TRUE(cxx14::bitset<0>().none());
  EXPECT_FALSE(cxx14::bitset<1>().set(0).none());
  EXPECT_TRUE(cxx14::bitset<8>().none());

  // none() == !any()
  cxx14::bitset<65> b;
  EXPECT_TRUE(b.none());
  b.set(0);
  EXPECT_FALSE(b.none());
  EXPECT_EQ(!b.any(), b.none());
  cxx14::bitset<100> c;
  EXPECT_TRUE(c.none());
}

// CONTRACT: bitset:13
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

  // N=0：任何位置都越界
  cxx14::bitset<0> z;
  EXPECT_THROW(z.test(0), bstest::out_of_range);
  EXPECT_THROW(z.test(100), bstest::out_of_range);

  cxx14::bitset<1> b1;
  EXPECT_THROW(b1.test(1), bstest::out_of_range);
}

// CONTRACT: bitset:14
// CONTRACT: bitset:15
TEST(BitsetMembers, SubscriptReferenceAndConstBool)
{
  cxx14::bitset<100> b;

  // reference 代理写穿原 bitset（跨字位置 31/32/63/64/99）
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

  // const 对象 operator[] 返回 bool，值与 test() 一致
  const cxx14::bitset<100>& cb = b;
  EXPECT_TRUE(cb[0]);
  EXPECT_FALSE(cb[31]);
  EXPECT_TRUE(cb[64]);
  EXPECT_EQ(b.test(64), cb[64]);
  EXPECT_EQ(b.test(31), cb[31]);
}

// CONTRACT: bitset:16
TEST(BitsetMembers, ReferenceAssignBoolChains)
{
  cxx14::bitset<8> b;

  // 写 1/写 0，且返回值支持链式赋值（operator=(bool) 返回 *this）
  (b[2] = true) = false;
  EXPECT_FALSE(b.test(2));

  (b[1] = false) = true;
  EXPECT_TRUE(b.test(1));

  b[0] = true;
  EXPECT_TRUE(b.test(0));
  b[0] = false;
  EXPECT_FALSE(b.test(0));
}

// CONTRACT: bitset:17
TEST(BitsetMembers, ReferenceAssignCopiesBitValue)
{
  cxx14::bitset<8> b;
  b.set(3);

  b[0] = b[3]; // 源位为 1 → 目标置 1
  b[1] = b[2]; // 源位为 0 → 目标清 0
  EXPECT_TRUE(b.test(0));
  EXPECT_FALSE(b.test(1));

  // 同一 bitset 内不同位、以及不同 bitset 的代理
  b[4] = b[0];
  EXPECT_TRUE(b.test(4));
  cxx14::bitset<8> other;
  other[5] = b[3];
  EXPECT_TRUE(other.test(5));
}

// CONTRACT: bitset:18
TEST(BitsetMembers, ReferenceLogicalNot)
{
  cxx14::bitset<8> b;
  b.set(1);
  EXPECT_TRUE(~b[0]);
  EXPECT_FALSE(~b[1]);
  EXPECT_TRUE(!(~b[1]));
}

// CONTRACT: bitset:19
TEST(BitsetMembers, ReferenceConvertsToBool)
{
  cxx14::bitset<8> b;
  b.set(2);
  EXPECT_TRUE(static_cast<bool>(b[2]));
  EXPECT_FALSE(static_cast<bool>(b[3]));

  const bool v = b[2];
  EXPECT_TRUE(v);
  // const bitset 的 operator[] 与代理混用
  const cxx14::bitset<8>& cb = b;
  EXPECT_EQ(cb[2], static_cast<bool>(b[2]));
}

// CONTRACT: bitset:20
TEST(BitsetMembers, ReferenceFlipReturnsProxy)
{
  cxx14::bitset<8> b;
  b[0].flip();
  EXPECT_TRUE(b.test(0));
  b[0].flip();
  EXPECT_FALSE(b.test(0));

  // 链式：两次翻转回到原值
  (b[1].flip()).flip();
  EXPECT_FALSE(b.test(1));
}

// CONTRACT: bitset:21
TEST(BitsetMembers, SetAll)
{
  cxx14::bitset<8> b;
  b.set();
  EXPECT_EQ(8u, b.count());
  EXPECT_TRUE(b.all());
  EXPECT_EQ(bstest::text("11111111"), b.to_string());

  // N=0：保持空集
  cxx14::bitset<0> z;
  z.set();
  EXPECT_EQ(0u, z.count());
  EXPECT_TRUE(z.all());

  // 跨字 sanitize：N=65 / N=100 置全 1 后高位不越界
  cxx14::bitset<65> b65;
  b65.set();
  EXPECT_EQ(65u, b65.count());
  EXPECT_TRUE(b65.all());
  cxx14::bitset<100> b100;
  b100.set();
  EXPECT_EQ(100u, b100.count());
  EXPECT_TRUE(b100.all());
}

// CONTRACT: bitset:22
TEST(BitsetMembers, SetPositionAndValue)
{
  cxx14::bitset<8> b;
  cxx14::bitset<8>& r = b.set(0);
  EXPECT_EQ(&b, &r); // 返回 *this
  EXPECT_TRUE(b.test(0));

  b.set(1, false);
  EXPECT_FALSE(b.test(1));
  b.set(1, true);
  EXPECT_TRUE(b.test(1));
  b.set(2); // 默认 val=true
  EXPECT_TRUE(b.test(2));

  // 链式
  b.set(3).set(5, false).reset(3);
  EXPECT_FALSE(b.test(3));
  EXPECT_FALSE(b.test(5));

  EXPECT_THROW(b.set(8), bstest::out_of_range);
  EXPECT_THROW(b.set(8, false), bstest::out_of_range);

  cxx14::bitset<0> z;
  EXPECT_THROW(z.set(0), bstest::out_of_range);
}

// CONTRACT: bitset:23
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

// CONTRACT: bitset:24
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

// CONTRACT: bitset:26
TEST(BitsetMembers, FlipPosition)
{
  cxx14::bitset<8> b;
  b.flip(3);
  EXPECT_TRUE(b.test(3));
  b.flip(3);
  EXPECT_FALSE(b.test(3));

  // 链式：返回 *this
  b.flip(0).flip(1);
  EXPECT_TRUE(b.test(0));
  EXPECT_TRUE(b.test(1));

  EXPECT_THROW(b.flip(8), bstest::out_of_range);
  EXPECT_THROW(b.flip(100), bstest::out_of_range);

  cxx14::bitset<0> z;
  EXPECT_THROW(z.flip(0), bstest::out_of_range);
}

// CONTRACT: bitset:53
TEST(BitsetMembers, FindFirst)
{
  // N=0：返回 0
  EXPECT_EQ(0u, cxx14::bitset<0>()._Find_first());

  // 无置位：返回 N
  EXPECT_EQ(8u, cxx14::bitset<8>()._Find_first());
  EXPECT_EQ(65u, cxx14::bitset<65>()._Find_first());
  EXPECT_EQ(100u, cxx14::bitset<100>()._Find_first());

  // 单字实现路径（N<=字宽）
  cxx14::bitset<8> b;
  b.set(5);
  EXPECT_EQ(5u, b._Find_first());
  b.set(3);
  EXPECT_EQ(3u, b._Find_first());
  b.set(0);
  EXPECT_EQ(0u, b._Find_first());

  // 泛型实现路径（N>字宽）：首个置位在后续字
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

// CONTRACT: bitset:54
TEST(BitsetMembers, FindNext)
{
  // N=0：返回 0
  EXPECT_EQ(0u, cxx14::bitset<0>()._Find_next(0));

  // 单字实现路径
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
  // 越过整字边界（单字特化对 >= 字宽 的 prev 提前返回 N）
  EXPECT_EQ(8u, b._Find_next(63));

  // 泛型实现路径（N>字宽）：同字命中的掩码、后续字命中、未命中、越过界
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
  EXPECT_EQ(65u, g._Find_next(127)); // prev 越过 Nw*字宽

  cxx14::bitset<100> h;
  h.set(70);
  EXPECT_EQ(70u, h._Find_first());
  EXPECT_EQ(100u, h._Find_next(70));

  // 后续字全零：首字掩码后无位，逐字扫描到末尾仍未命中 → 返回 N
  cxx14::bitset<100> tail;
  tail.set(0);
  EXPECT_EQ(100u, tail._Find_next(0));
}
