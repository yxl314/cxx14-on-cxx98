// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 单元测试：异常规范落地的运行期回归（1.1.5 主题，纯 C++98 档）。
//
// 背景：1.1.5 把 GCC 6.4 的无条件 noexcept 面以 C++98 兼容的 `throw()` 落回
// bitset.hpp（构造/复合与移位赋值/无参 set·reset·flip/operator~/查询比较/
// 成员移位/自由位运算/SGI 扩展/reference 代理/hash）。本文件在 C++98 档锁定
// 两件事：
//   1) 被标 `throw()` 的公开面在正常路径全部可运行且结果正确（若体内意外
//      抛出，C++98 的 throw() 会直接 terminate，用例即崩溃暴露伪 noexcept）；
//   2) 可抛面（按位置 set/reset/flip/test、字符串/指针构造、to_ulong/
//      to_ullong 溢出、bitset<0> 按位置操作）仍按标准抛出，没有被误标
//      throw() 吞掉。
// noexcept 真值的 C++14 精确对拍见 tests/cxx14/bitset/bitset_cxx14_noexcept_test.cpp；
// C++98 单一口径观测不到函数异常规范，故此处只做运行期行为回归。
//
// 只经公开聚合头；无平台/编译器分支；纯 C++98（不使用 long long 字面量）。
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

namespace
{

typedef cxx14::bitset<8> B8;
typedef cxx14::bitset<0> B0;
typedef cxx14::bitset<100> B100;

TEST(BitsetThrowContract, AnnotatedNoexceptOpsRunCorrectly)
{
  // 构造（默认 / 整数）：throw() 面正常返回。
  B8 a(0xA5UL);
  B8 b(0x0FUL);
  B0 z;
  EXPECT_EQ(8u, a.size());
  EXPECT_EQ(0u, z.size());

  // 复合赋值 / 移位赋值。
  B8 c = a;
  c &= b;
  EXPECT_EQ(0x05UL, c.to_ulong());
  c = a;
  c |= b;
  EXPECT_EQ(0xAFUL, c.to_ulong());
  c = a;
  c ^= b;
  EXPECT_EQ(0xAAUL, c.to_ulong());
  c = a;
  c <<= 1;
  EXPECT_EQ(0x4AUL, c.to_ulong());
  c >>= 1;
  EXPECT_EQ(0x25UL, c.to_ulong());

  // 无参 set/reset/flip 与 operator~。
  B8 all;
  all.set();
  EXPECT_EQ(0xFFUL, all.to_ulong());
  all.flip();
  EXPECT_EQ(0x00UL, all.to_ulong());
  all.flip();
  all.reset();
  EXPECT_EQ(0x00UL, all.to_ulong());
  EXPECT_EQ(0xFFUL, (~B8()).to_ulong());
  EXPECT_EQ(0x00UL, (~B8().set()).to_ulong());

  // 查询与比较。
  EXPECT_EQ(4u, a.count());
  EXPECT_EQ(8u, a.size());
  EXPECT_FALSE(a.all());
  EXPECT_TRUE(a.any());
  EXPECT_FALSE(a.none());
  EXPECT_TRUE(a == B8(0xA5UL));
  EXPECT_TRUE(a != b);
  EXPECT_TRUE(B0().all());
  EXPECT_FALSE(B0().any());
  EXPECT_TRUE(B0().none());

  // 成员移位与自由位运算。
  EXPECT_EQ(0x4AUL, (a << 1).to_ulong());
  EXPECT_EQ(0x52UL, (a >> 1).to_ulong());
  EXPECT_EQ(0x05UL, (a & b).to_ulong());
  EXPECT_EQ(0xAFUL, (a | b).to_ulong());
  EXPECT_EQ(0xAAUL, (a ^ b).to_ulong());
}

TEST(BitsetThrowContract, ReferenceProxyAnnotatedOps)
{
  B8 b;
  b[0] = true;
  b[2] = b[0];
  b[1].flip();
  EXPECT_TRUE(static_cast<bool>(b[0]));
  EXPECT_TRUE(static_cast<bool>(b[2]));
  EXPECT_TRUE(static_cast<bool>(b[1])); // 初始 false，flip 后为 true
  EXPECT_FALSE(static_cast<bool>(~b[1]));
  b[3] = b[1];
  EXPECT_TRUE(static_cast<bool>(b[3]));
  EXPECT_TRUE(b[0] == b[2]);

  // 逐位写读（全部经 reference 代理的 throw() 成员）。
  for (cxx14::size_t i = 0; i < 8; ++i)
    b[i] = (i % 2 == 0);
  EXPECT_EQ(0x55UL, b.to_ulong());

  // bitset<0> 的 reference 不可经 operator[] 触碰（越界属前置条件违反，
  // noexcept reference 构造在 GCC 6.4/13 与 cxx14 1.1.5 后同样 terminate），
  // 此处只锁 bitset<0> 的 noexcept 观察面。
  EXPECT_EQ(0u, B0().count());
  EXPECT_EQ(0u, B0()._Find_first());
  EXPECT_EQ(0u, B0()._Find_next(0));
  EXPECT_FALSE(B0()._Unchecked_test(0));
}

TEST(BitsetThrowContract, SgiExtensionsAnnotatedOps)
{
  B8 b;
  b.set(5);
  EXPECT_EQ(5u, b._Find_first());
  EXPECT_EQ(5u, b._Find_next(2));
  EXPECT_EQ(8u, b._Find_next(5));
  b.set(0);
  EXPECT_EQ(0u, b._Find_first());
  b.reset(0);
  EXPECT_EQ(5u, b._Find_first());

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
  EXPECT_EQ(0x00UL, u.to_ulong());

  // 跨字（>64 位）SGI 扩展与成员移位。
  B100 big;
  big._Unchecked_set(99);
  EXPECT_EQ(99u, big._Find_first());
  EXPECT_EQ(100u, big._Find_next(99));
  big._Unchecked_flip(99);
  EXPECT_EQ(100u, big._Find_first());
  EXPECT_EQ(0u, big.count());
}

TEST(BitsetThrowContract, IndexedThrowPathsStillPropagate)
{
  B8 b;
  EXPECT_THROW(b.set(8), bstest::out_of_range);
  EXPECT_THROW(b.set(8, true), bstest::out_of_range);
  EXPECT_THROW(b.reset(8), bstest::out_of_range);
  EXPECT_THROW(b.flip(8), bstest::out_of_range);
  EXPECT_THROW(b.test(8), bstest::out_of_range);
  EXPECT_THROW(b.set(100, false), bstest::out_of_range);

  // N=0：任何位置都越界。
  B0 z;
  EXPECT_THROW(z.set(0), bstest::out_of_range);
  EXPECT_THROW(z.set(100), bstest::out_of_range);
  EXPECT_THROW(z.reset(0), bstest::out_of_range);
  EXPECT_THROW(z.flip(0), bstest::out_of_range);
  EXPECT_THROW(z.test(0), bstest::out_of_range);
  EXPECT_THROW(z.test(100), bstest::out_of_range);

  // 跨字对象：边界外仍抛。
  B100 big;
  EXPECT_THROW(big.set(100), bstest::out_of_range);
  EXPECT_THROW(big.reset(100), bstest::out_of_range);
  EXPECT_THROW(big.flip(100), bstest::out_of_range);
  EXPECT_THROW(big.test(100), bstest::out_of_range);
}

TEST(BitsetThrowContract, StringPointerCtorThrowPaths)
{
  // 非法字符 → invalid_argument。
  EXPECT_THROW(B8(bstest::text("012")), bstest::invalid_argument);
  EXPECT_THROW(B8("012"), bstest::invalid_argument);

  // pos 越界 → out_of_range。
  EXPECT_THROW(B8(bstest::text("01"), 5), bstest::out_of_range);
  EXPECT_THROW((B8(bstest::text("01"), 3, 1)), bstest::out_of_range);

  // C 字符串空指针 → logic_error。
  const char* null_ptr = 0;
  EXPECT_THROW(B8 b(null_ptr), bstest::logic_error);

  // 正常字符串构造不受影响。
  EXPECT_EQ(0x05UL, B8(bstest::text("101")).to_ulong());
  EXPECT_EQ(0x05UL, B8("101").to_ulong());
}

TEST(BitsetThrowContract, ToIntegralOverflowStillPropagates)
{
  // 100 位全 1 超出 unsigned long / uint64 位宽 → overflow_error。
  B100 all;
  all.set();
  EXPECT_THROW(all.to_ulong(), bstest::overflow_error);
  EXPECT_THROW(all.to_ullong(), bstest::overflow_error);

  // 边界内不抛：低 64 位置位时 to_ulong/to_ullong 正常（按平台字宽取安全值）。
  B100 low;
  low._Unchecked_set(0);
  low._Unchecked_set(7);
  EXPECT_EQ(0x81UL, low.to_ulong());
  EXPECT_EQ(0x81UL, low.to_ullong());

  // bitset<0>：转换恒 0。
  EXPECT_EQ(0ul, B0().to_ulong());
  B8 b8(0x81UL);
  EXPECT_EQ(0x81UL, b8.to_ulong());
}

} // namespace
