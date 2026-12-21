// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 容器哈希设施 + 头内宏卫生契约：
//   #52 hash<bitset<N>>（[unord.hash]，A 类：只承诺"相等对象 hash 相同"与返回
//       size_t；具体数值标准未规定，本测试不比数值/不比 libstdc++ 数值）与
//       hash<bitset<0>> 恒 0；相等→同值跨构造历史/位宽（1.0.5 B→A 复核）；
//   #55 头内宏 CXX14_BITSET_WORDS / CXX14_BITSET_BITS_PER_WORD /
//       CXX14_BITSET_BITS_PER_ULL 在 include 后不得泄漏（BUG-BITSET-003）。
// 只经公开聚合头；无平台/编译器分支。宏卫生用"把宏名当普通标识符声明"的编译期
// 探针实现（support_bitset_macro_probe.hpp），不使用 #ifdef/#error。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "unit/bitset/support_bitset_types.hpp"
#include "unit/bitset/support_bitset_macro_probe.hpp"

// CONTRACT: bitset:52
TEST(BitsetHash, HashOfBitset)
{
  cxx14::hash< cxx14::bitset<8> > h;
  const cxx14::bitset<8> a(bstest::u64_t(0xA5UL));
  const cxx14::bitset<8> b(bstest::u64_t(0xA5UL));
  const cxx14::bitset<8> c(bstest::u64_t(0x5AUL));

  // 相等对象 → 相同 hash
  EXPECT_EQ(h(a), h(b));
  // 不同对象只要求"可计算"（标准不保证不同对象 hash 不同；边界见契约 §7.4）
  (void)h(c);

  // const 调用与拷贝/赋值后的调用
  const cxx14::hash< cxx14::bitset<8> >& ch = h;
  EXPECT_EQ(h(a), ch(b));
  cxx14::hash< cxx14::bitset<8> > h_copy(h);
  EXPECT_EQ(h(a), h_copy(b));

  // 返回 size_t
  EXPECT_EQ(sizeof(cxx14::size_t), sizeof(h(a)));

  // 跨字 N=65 / N=100 / N=128：相等对象同值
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

  // bitset<0> 特化：恒 0
  cxx14::hash< cxx14::bitset<0> > h0;
  EXPECT_EQ(0u, h0(cxx14::bitset<0>()));
}

// CONTRACT: bitset:52
TEST(BitsetHash, HashEqualityAcrossConstructionHistories)
{
  // 1.0.5 升级 A 的核心语义：hash 只由逻辑位值决定（[unord.hash] 要求相等对象
  // 同值）。用不同操作历史构造"逻辑相等但内部写路径不同"的 bitset，锁定
  // 未用位（padding）不泄漏进 hash 载体 FNV-1a 的字节视图。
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

  // 跨字位宽：不同构造路径 + 复制/移位后相等对象同值。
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

  // 同一对象重复求值稳定（程序期内稳定）。
  EXPECT_EQ(h5(direct), h5(direct));

  // hash<bitset<0>> 恒 0（与参考实现同值）。
  EXPECT_EQ(0u, cxx14::hash<cxx14::bitset<0> >()(cxx14::bitset<0>()));
}

// CONTRACT: bitset:55
TEST(BitsetHash, HeaderInternalMacrosDoNotLeak)
{
  // 编译期探针（support_bitset_macro_probe.hpp）：三个头内宏名被当作普通
  // C++ 标识符声明。任一宏泄漏都会在包含本头时被展开成非法声明 → 本 TU 编译
  // 失败，因此本用例"能编译并通过"即等价于 #55 的宏卫生承诺成立。
  EXPECT_EQ(1, bitset_macro_probe::CXX14_BITSET_BITS_PER_WORD);
  EXPECT_EQ(2, bitset_macro_probe::CXX14_BITSET_BITS_PER_ULL);

  // 同时锁定一个真实的公开可观察量（非空用例）：hash<bitset<0>> 恒 0。
  EXPECT_EQ(0u, cxx14::hash< cxx14::bitset<0> >()(cxx14::bitset<0>()));
}
