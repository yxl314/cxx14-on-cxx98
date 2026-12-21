// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 位运算/移位/比较契约（[bitset.members] / [bitset.operators]）：
//   #25 flip() 全体取反（按 N 截断）；#27 operator~；
//   #38–#40 复合位运算 &= |= ^=（返回 *this、跨字、N=0）；
//   #41/#42 移位赋值 <<= >>=（pos=0/整字/跨字/N-1/N/超界，N=1/33/63/64/65/100/128）；
//   #43/#44 相等/不等；#45–#47 自由 & | ^（不改操作数）；
//   #48/#49 成员 operator<<(size_t) / operator>>(size_t) 返回新值、不改原对象。
// 只经公开聚合头；无平台/编译器分支。期望值一律按"逐位定义"在测试内独立计算，
// 不依赖实现内部布局。
//
// 注意：std::bitset 的移位只有成员形态（[bitset.operators] 仅含 &/|/^ 与流 I/O），
// 本库同样不提供自由移位运算符（契约 #48/#49 的更正说明）。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "unit/bitset/support_bitset_types.hpp"

namespace
{

// 逐位计算左移期望值：result bit i+pos = src bit i（i+pos < Nb）。
template <cxx14::size_t Nb>
void check_left_shift_for(const cxx14::bitset<Nb>& src)
{
  const cxx14::size_t positions[] = { 0, 1, 2, 31, 32, 33, 63, 64, 65,
                                    127, 128, 129 };
  const cxx14::size_t npos = sizeof(positions) / sizeof(positions[0]);

  for (cxx14::size_t k = 0; k < npos; ++k)
    {
      const cxx14::size_t pos = positions[k];

      cxx14::bitset<Nb> expected;
      for (cxx14::size_t i = 0; i < Nb; ++i)
        if (src.test(i) && i + pos < Nb)
          expected.set(i + pos);

      // 成员 operator<<(size_t) const：返回新值，不改原对象
      EXPECT_EQ(expected, src << pos)
          << "left shift: N=" << Nb << " pos=" << pos;

      // operator<<=(size_t)：原地移位
      cxx14::bitset<Nb> compound(src);
      cxx14::bitset<Nb>& ret = (compound <<= pos);
      EXPECT_EQ(&compound, &ret);
      EXPECT_EQ(expected, compound)
          << "left shift assign: N=" << Nb << " pos=" << pos;
    }

  // 原对象保持不变
  const cxx14::bitset<Nb> copy(src);
  (void)(src << 3);
  EXPECT_EQ(copy, src);
}

// 逐位计算右移期望值：result bit i-pos = src bit i（i >= pos）。
template <cxx14::size_t Nb>
void check_right_shift_for(const cxx14::bitset<Nb>& src)
{
  const cxx14::size_t positions[] = { 0, 1, 2, 31, 32, 33, 63, 64, 65,
                                    127, 128, 129 };
  const cxx14::size_t npos = sizeof(positions) / sizeof(positions[0]);

  for (cxx14::size_t k = 0; k < npos; ++k)
    {
      const cxx14::size_t pos = positions[k];

      cxx14::bitset<Nb> expected;
      for (cxx14::size_t i = 0; i < Nb; ++i)
        if (src.test(i) && i >= pos)
          expected.set(i - pos);

      EXPECT_EQ(expected, src >> pos)
          << "right shift: N=" << Nb << " pos=" << pos;

      cxx14::bitset<Nb> compound(src);
      cxx14::bitset<Nb>& ret = (compound >>= pos);
      EXPECT_EQ(&compound, &ret);
      EXPECT_EQ(expected, compound)
          << "right shift assign: N=" << Nb << " pos=" << pos;
    }

  const cxx14::bitset<Nb> copy(src);
  (void)(src >> 3);
  EXPECT_EQ(copy, src);
}

// 逐位核对 & | ^ 的自由/复合形态。
template <cxx14::size_t Nb>
void check_bitwise_for(const cxx14::bitset<Nb>& x,
                       const cxx14::bitset<Nb>& y)
{
  cxx14::bitset<Nb> e_and;
  cxx14::bitset<Nb> e_or;
  cxx14::bitset<Nb> e_xor;
  for (cxx14::size_t i = 0; i < Nb; ++i)
    {
      const bool xi = x.test(i);
      const bool yi = y.test(i);
      if (xi && yi)
        e_and.set(i);
      if (xi || yi)
        e_or.set(i);
      if (xi != yi)
        e_xor.set(i);
    }

  EXPECT_EQ(e_and, x & y);
  EXPECT_EQ(e_or, x | y);
  EXPECT_EQ(e_xor, x ^ y);

  cxx14::bitset<Nb> a(x);
  cxx14::bitset<Nb>& ra = (a &= y);
  EXPECT_EQ(&a, &ra);
  EXPECT_EQ(e_and, a);

  cxx14::bitset<Nb> o(x);
  cxx14::bitset<Nb>& ro = (o |= y);
  EXPECT_EQ(&o, &ro);
  EXPECT_EQ(e_or, o);

  cxx14::bitset<Nb> z(x);
  cxx14::bitset<Nb>& rz = (z ^= y);
  EXPECT_EQ(&z, &rz);
  EXPECT_EQ(e_xor, z);

  // 自由运算符不改操作数
  const cxx14::bitset<Nb> x_copy(x);
  const cxx14::bitset<Nb> y_copy(y);
  (void)(x & y);
  (void)(x | y);
  (void)(x ^ y);
  EXPECT_EQ(x_copy, x);
  EXPECT_EQ(y_copy, y);
}

} // namespace

// CONTRACT: bitset:25
TEST(BitsetOps, FlipAll)
{
  // N=0：保持空集
  cxx14::bitset<0> z;
  z.flip();
  EXPECT_EQ(0u, z.count());
  EXPECT_TRUE(z.all());

  cxx14::bitset<1> b1;
  b1.flip();
  EXPECT_TRUE(b1.all());
  b1.flip();
  EXPECT_TRUE(b1.none());

  cxx14::bitset<63> b63;
  b63.flip();
  EXPECT_EQ(63u, b63.count());
  EXPECT_TRUE(b63.all());
  b63.flip();
  EXPECT_TRUE(b63.none());

  // 跨字 + sanitize：N=65 / N=100
  cxx14::bitset<65> b65;
  b65.set(0);
  b65.flip();
  EXPECT_EQ(64u, b65.count());
  EXPECT_FALSE(b65.test(0));
  EXPECT_TRUE(b65.test(1));
  EXPECT_TRUE(b65.test(64));

  cxx14::bitset<100> b100;
  b100.flip();
  EXPECT_TRUE(b100.all());
  EXPECT_EQ(100u, b100.count());
  b100.flip();
  EXPECT_TRUE(b100.none());
}

// CONTRACT: bitset:27
TEST(BitsetOps, Complement)
{
  // N=0：空集的补集仍是空集
  EXPECT_TRUE((~cxx14::bitset<0>()).none());
  EXPECT_EQ(0u, (~cxx14::bitset<0>()).count());

  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));
  EXPECT_EQ(bstest::u64_t(0xCAUL), (~b).to_ullong());
  EXPECT_EQ(bstest::u64_t(0x35UL), b.to_ullong()); // 原对象不变

  cxx14::bitset<65> g;
  g.set(64);
  const cxx14::bitset<65> c = ~g;
  EXPECT_TRUE(c.test(0));
  EXPECT_FALSE(c.test(64));
  EXPECT_EQ(64u, c.count());

  cxx14::bitset<100> h;
  h.set();
  EXPECT_TRUE((~h).none());
}

// CONTRACT: bitset:38
TEST(BitsetOps, AndAssign)
{
  cxx14::bitset<0> z;
  EXPECT_TRUE((z &= z) == z);

  cxx14::bitset<8> a(bstest::u64_t(0xF0UL));
  const cxx14::bitset<8> b(bstest::u64_t(0xCCUL));
  cxx14::bitset<8>& r = (a &= b);
  EXPECT_EQ(&a, &r);
  EXPECT_EQ(bstest::u64_t(0xC0UL), a.to_ullong());

  cxx14::bitset<65> g;
  g.set();
  cxx14::bitset<65> h;
  h.set(64);
  g &= h;
  EXPECT_EQ(1u, g.count());
  EXPECT_TRUE(g.test(64));

  cxx14::bitset<100> x;
  x.set();
  cxx14::bitset<100> y;
  y.set(0);
  y.set(99);
  x &= y;
  EXPECT_EQ(2u, x.count());
}

// CONTRACT: bitset:39
TEST(BitsetOps, OrAssign)
{
  cxx14::bitset<0> z;
  EXPECT_TRUE((z |= z) == z);

  cxx14::bitset<8> a(bstest::u64_t(0xF0UL));
  const cxx14::bitset<8> b(bstest::u64_t(0x0FUL));
  cxx14::bitset<8>& r = (a |= b);
  EXPECT_EQ(&a, &r);
  EXPECT_EQ(bstest::u64_t(0xFFUL), a.to_ullong());

  cxx14::bitset<65> g;
  g.set(0);
  cxx14::bitset<65> h;
  h.set(64);
  g |= h;
  EXPECT_EQ(2u, g.count());
  EXPECT_TRUE(g.test(64));

  cxx14::bitset<100> x;
  x.set(70);
  cxx14::bitset<100> y;
  y.set(99);
  x |= y;
  EXPECT_EQ(2u, x.count());
}

// CONTRACT: bitset:40
TEST(BitsetOps, XorAssign)
{
  cxx14::bitset<0> z;
  EXPECT_TRUE((z ^= z) == z);

  cxx14::bitset<8> a(bstest::u64_t(0xFFUL));
  const cxx14::bitset<8> b(bstest::u64_t(0x0FUL));
  cxx14::bitset<8>& r = (a ^= b);
  EXPECT_EQ(&a, &r);
  EXPECT_EQ(bstest::u64_t(0xF0UL), a.to_ullong());

  cxx14::bitset<65> g;
  g.set();
  cxx14::bitset<65> h;
  h.set(64);
  g ^= h;
  EXPECT_EQ(64u, g.count());
  EXPECT_FALSE(g.test(64));

  cxx14::bitset<100> x;
  x.set();
  cxx14::bitset<100> y;
  y.set(70);
  x ^= y;
  EXPECT_EQ(99u, x.count());
  EXPECT_FALSE(x.test(70));
}

// CONTRACT: bitset:41
TEST(BitsetOps, LeftShiftAssign)
{
  // N=0：任何移位量都走 reset 分支，保持空集
  cxx14::bitset<0> z;
  z <<= 0;
  z <<= 1;
  z <<= 100;
  EXPECT_EQ(0u, z.count());
  EXPECT_TRUE(z.all());

  // N=1：pos>=N → 全清
  cxx14::bitset<1> b1;
  b1.set(0);
  b1 <<= 1;
  EXPECT_TRUE(b1.none());
  b1.set(0);
  b1 <<= 0;
  EXPECT_TRUE(b1.test(0));

  // 单字 / 跨字 / 整字倍数 / N-1 / N / 超界
  cxx14::bitset<33> src33;
  src33.set(0);
  src33.set(32);
  check_left_shift_for(src33);

  cxx14::bitset<63> src63;
  src63.set();
  check_left_shift_for(src63);

  cxx14::bitset<64> src64;
  src64.set(0);
  src64.set(1);
  src64.set(63);
  check_left_shift_for(src64);

  cxx14::bitset<65> src65;
  src65.set(0);
  src65.set(31);
  src65.set(32);
  src65.set(63);
  src65.set(64);
  check_left_shift_for(src65);

  cxx14::bitset<100> src100;
  src100.set();
  check_left_shift_for(src100);

  cxx14::bitset<128> src128;
  src128.set(0);
  src128.set(1);
  src128.set(31);
  src128.set(32);
  src128.set(63);
  src128.set(64);
  src128.set(65);
  src128.set(127);
  check_left_shift_for(src128);
}

// CONTRACT: bitset:42
TEST(BitsetOps, RightShiftAssign)
{
  // N=0：任何移位量都走 reset 分支，保持空集
  cxx14::bitset<0> z;
  z >>= 0;
  z >>= 1;
  z >>= 100;
  EXPECT_EQ(0u, z.count());
  EXPECT_TRUE(z.all());

  // N=1：pos>=N → 全清
  cxx14::bitset<1> b1;
  b1.set(0);
  b1 >>= 1;
  EXPECT_TRUE(b1.none());
  b1.set(0);
  b1 >>= 0;
  EXPECT_TRUE(b1.test(0));

  // 单字 / 跨字 / 整字倍数 / N-1 / N / 超界
  cxx14::bitset<33> src33;
  src33.set(0);
  src33.set(31);
  src33.set(32);
  check_right_shift_for(src33);

  cxx14::bitset<63> src63;
  src63.set();
  check_right_shift_for(src63);

  cxx14::bitset<64> src64;
  src64.set(0);
  src64.set(1);
  src64.set(63);
  check_right_shift_for(src64);

  cxx14::bitset<65> src65;
  src65.set(0);
  src65.set(31);
  src65.set(32);
  src65.set(63);
  src65.set(64);
  check_right_shift_for(src65);

  cxx14::bitset<100> src100;
  src100.set();
  check_right_shift_for(src100);

  cxx14::bitset<128> src128;
  src128.set(0);
  src128.set(1);
  src128.set(31);
  src128.set(32);
  src128.set(63);
  src128.set(64);
  src128.set(65);
  src128.set(127);
  check_right_shift_for(src128);
}

// CONTRACT: bitset:43
// CONTRACT: bitset:44
TEST(BitsetOps, Equality)
{
  const cxx14::bitset<0> z1;
  const cxx14::bitset<0> z2;
  EXPECT_TRUE(z1 == z2);
  EXPECT_FALSE(z1 != z2);

  cxx14::bitset<65> a;
  cxx14::bitset<65> b;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
  a.set(0);
  EXPECT_FALSE(a == b);
  EXPECT_TRUE(a != b);
  b.set(0);
  EXPECT_TRUE(a == b);

  // 跨字差异：高位同一值/不同值
  a.set(64);
  EXPECT_FALSE(a == b);
  EXPECT_TRUE(a != b);
  b.set(64);
  EXPECT_TRUE(a == b);

  cxx14::bitset<100> c;
  c.set(70);
  const cxx14::bitset<100> d;
  EXPECT_FALSE(c == d);
  c.reset(70);
  EXPECT_TRUE(c == d);
}

// CONTRACT: bitset:45
// CONTRACT: bitset:46
// CONTRACT: bitset:47
TEST(BitsetOps, FreeBitwiseOperators)
{
  // N=0：空集参与运算仍为空集
  const cxx14::bitset<0> z;
  EXPECT_TRUE((z & z) == z);
  EXPECT_TRUE((z | z) == z);
  EXPECT_TRUE((z ^ z) == z);

  cxx14::bitset<8> a(bstest::u64_t(0xF0UL));
  const cxx14::bitset<8> b(bstest::u64_t(0xCCUL));
  EXPECT_EQ(bstest::u64_t(0xC0UL), (a & b).to_ullong());
  EXPECT_EQ(bstest::u64_t(0xFCUL), (a | b).to_ullong());
  EXPECT_EQ(bstest::u64_t(0x3CUL), (a ^ b).to_ullong());

  cxx14::bitset<65> x;
  x.set();
  cxx14::bitset<65> y;
  y.set(64);
  check_bitwise_for(x, y);

  cxx14::bitset<100> u;
  u.set();
  cxx14::bitset<100> v;
  v.set(0);
  v.set(70);
  check_bitwise_for(u, v);
}

// CONTRACT: bitset:48
TEST(BitsetOps, LeftShiftMember)
{
  // 0 / 跨字 / 超界；返回新值且不改原对象
  const cxx14::bitset<8> b(bstest::u64_t(0x0FUL));
  EXPECT_EQ(bstest::u64_t(0xF0UL), (b << 4).to_ullong());
  EXPECT_EQ(bstest::u64_t(0x0FUL), b.to_ullong());
  EXPECT_EQ(b, b << 0);
  EXPECT_TRUE((b << 8).none());

  cxx14::bitset<65> g;
  g.set(0);
  g.set(64);
  const cxx14::bitset<65> s = g << 1;
  EXPECT_TRUE(s.test(1));
  EXPECT_FALSE(s.test(64)); // bit64 左移后越界（N=65）被截断
  EXPECT_EQ(1u, s.count());
  EXPECT_EQ(2u, g.count()); // 原对象不变

  cxx14::bitset<100> h;
  h.set(99);
  EXPECT_EQ(99u, h._Find_first());
  EXPECT_TRUE((h << 1).none());
}

// CONTRACT: bitset:49
TEST(BitsetOps, RightShiftMember)
{
  // 0 / 跨字 / 超界；返回新值且不改原对象
  const cxx14::bitset<8> b(bstest::u64_t(0xF0UL));
  EXPECT_EQ(bstest::u64_t(0x0FUL), (b >> 4).to_ullong());
  EXPECT_EQ(bstest::u64_t(0xF0UL), b.to_ullong());
  EXPECT_EQ(b, b >> 0);
  EXPECT_TRUE((b >> 8).none());

  cxx14::bitset<65> g;
  g.set(0);
  g.set(64);
  const cxx14::bitset<65> s = g >> 1;
  EXPECT_TRUE(s.test(63)); // bit64 → bit63
  EXPECT_FALSE(s.test(0));
  EXPECT_EQ(2u, g.count()); // 原对象不变

  cxx14::bitset<100> h;
  h.set(99);
  EXPECT_TRUE((h >> 1).test(98));
  EXPECT_FALSE((h >> 1).test(99));
}
