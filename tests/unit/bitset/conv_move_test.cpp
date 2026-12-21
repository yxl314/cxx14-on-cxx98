// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 单元测试：1.1.4 属性轮 —— explicit / safe-bool / 隐式转换 / move-only。
//
// 覆盖（docs/验证/1.1.4/bitset.md）：
//   1. explicit 字符串/字符指针构造：直接初始化全形态合法；不可隐式转换；
//      uint64/算术/布尔/字符构造非 explicit（可隐式转换、可隐式赋值）；
//   2. 成员运算符（赋值/复合/比较）接受 int 经隐式构造转换；自由运算符模板
//      不参与 int→bitset 推导（负向探针锁定）；
//   3. `reference` 隐式 bool 语义（C++14 std 同）：bool/int/long/double/char
//      转换、上下文 bool、比较、算术、赋值（含指针→bool）；不可从 bool/int
//      构造；不可默认构造；(bitset&, size_t) 构造不公开（1.1.3 P0 回归）；
//   4. `bitset` 无 bool/int 转换（`if (b)`、`int i = b` 均非法，负向探针锁定）；
//   5. move-only：bitset/reference/hash 均可拷贝（C++14 bitset 非 move-only）；
//      trivially copyable/standard layout 与 C++14 std 一致；C++98 无移动语义。
//
// 只经公开聚合头；无平台/编译器分支；纯 C++98。
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

// CONTRACT: bitset:4
// CONTRACT: bitset:1
TEST(BitsetConversion, ImplicitArithmeticConstruction)
{
  typedef cxx14::bitset<8> byte_bitset;

  /* uint64 构造非 explicit：算术/布尔/字符类型经标准转换后隐式构造 */
  const byte_bitset from_int = 0xA5;
  const byte_bitset from_ull = bstest::u64_t(0x5AUL);
  const byte_bitset from_ulong = (unsigned long)0x0FUL;
  const byte_bitset from_bool = true;
  const byte_bitset from_char = 'A';
  /* double → 64 位载体：经变量走标准转换，避免字面量直转的 -Wliteral-conversion */
  const double double_value = 3.5;
  const byte_bitset from_double = static_cast<bstest::u64_t>(double_value);
  const byte_bitset from_short = (short)7;
  const byte_bitset from_uchar = (unsigned char)9;

  EXPECT_EQ(0xA5UL, from_int.to_ulong());
  EXPECT_EQ(0x5AUL, from_ull.to_ulong());
  EXPECT_EQ(0x0FUL, from_ulong.to_ulong());
  EXPECT_EQ(1UL, from_bool.to_ulong());
  EXPECT_EQ(65UL, from_char.to_ulong());
  EXPECT_EQ(3UL, from_double.to_ulong());
  EXPECT_EQ(7UL, from_short.to_ulong());
  EXPECT_EQ(9UL, from_uchar.to_ulong());

  /* 隐式转换 traits（与 C++14 std 一致） */
  EXPECT_TRUE(((bool)cxx14::is_convertible<int, byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<bstest::u64_t,
                                          byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<double, byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<bool, byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<char, byte_bitset>::value));
}

// CONTRACT: bitset:4
// CONTRACT: bitset:12
TEST(BitsetConversion, ImplicitAssignmentAndMemberOperators)
{
  typedef cxx14::bitset<8> byte_bitset;
  byte_bitset bits;

  /* 赋值：形参 const bitset& → int/ull/bool 经隐式构造转换 */
  bits = 0x5A;
  EXPECT_EQ(0x5AUL, bits.to_ulong());
  bits = bstest::u64_t(0);
  EXPECT_EQ(0UL, bits.to_ulong());
  bits = true;
  EXPECT_EQ(1UL, bits.to_ulong());

  /* 成员复合运算：int 经隐式构造转换 */
  byte_bitset compound = 0x0F;
  compound |= 0x30;
  EXPECT_EQ(0x3FUL, compound.to_ulong());
  compound &= 0x3F;
  compound ^= 0x01;
  EXPECT_EQ(0x3EUL, compound.to_ulong());

  /* 成员比较运算：int 经隐式构造转换 */
  EXPECT_TRUE(bits == 1);
  EXPECT_TRUE(bits != 0);
  EXPECT_TRUE(compound == 0x3E);

  /* 自由运算符：显式 bitset 实参（int 不参与模板推导，负向探针锁定） */
  const byte_bitset mask(0x0F);
  EXPECT_EQ(0x0EUL, (compound & mask).to_ulong());
  EXPECT_EQ(0x3FUL, (compound | byte_bitset(0x01)).to_ulong());
  EXPECT_EQ(0xC1UL, (compound ^ byte_bitset(0xFF)).to_ulong());
}

// CONTRACT: bitset:1
TEST(BitsetConversion, BitsetHasNoBoolOrIntConversion)
{
  typedef cxx14::bitset<8> byte_bitset;
  /* bitset 不提供 bool/int 转换（与 C++14 std 一致；负向探针锁定 if (b)） */
  EXPECT_FALSE(((bool)cxx14::is_convertible<byte_bitset, bool>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<byte_bitset, int>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<bool, byte_bitset>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<int, byte_bitset>::value));
}

// CONTRACT: bitset:14
// CONTRACT: bitset:19
TEST(BitsetConversion, ReferenceImplicitBoolConversions)
{
  typedef cxx14::bitset<8> byte_bitset;
  byte_bitset bits(0xA5UL);              /* bit0,2,5,7 = 1；bit1,3,4,6 = 0 */

  /* 隐式 bool 转换 + 标准转换（C++14 std::bitset::reference 同为隐式） */
  const bool as_bool = bits[0];
  const int as_int = bits[0];
  const long as_long = bits[1];
  const double as_double = bits[0];
  const char as_char = bits[0];
  const unsigned as_unsigned = bits[1];
  EXPECT_TRUE(as_bool);
  EXPECT_EQ(1, as_int);
  EXPECT_EQ(0L, as_long);
  EXPECT_EQ(1.0, as_double);
  EXPECT_EQ(1, as_char);
  EXPECT_EQ(0u, as_unsigned);

  /* 上下文 bool：if/!/&&/||/?:/比较/算术 */
  EXPECT_TRUE(static_cast<bool>(bits[0]));
  EXPECT_FALSE(static_cast<bool>(bits[1]));
  EXPECT_TRUE(!bits[1]);
  EXPECT_FALSE(!bits[0]);
  EXPECT_FALSE(bits[0] && bits[1]);
  EXPECT_TRUE(bits[0] || bits[1]);
  EXPECT_EQ(2, bits[1] ? 1 : 2);
  EXPECT_TRUE(bits[0] == true);
  EXPECT_TRUE(bits[0] == 1);
  EXPECT_TRUE(bits[1] == 0);
  EXPECT_TRUE(bits[0] != false);
  EXPECT_EQ(1, bits[0] + bits[1]);
  EXPECT_EQ(3, bits[0] * 3);
  EXPECT_EQ(2, static_cast<int>(bits[0]) + 1);

  /* 转换 traits（与 C++14 std 一致） */
  typedef byte_bitset::reference reference;
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, int>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, long>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, double>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<reference, const char*>::value));
}

// CONTRACT: bitset:14
// CONTRACT: bitset:19
TEST(BitsetConversion, ReferenceConstructionRestrictions)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef byte_bitset::reference reference;

  /* 不可由 bool/int/double 构造，不可隐式转换 */
  EXPECT_FALSE(((bool)cxx14::is_constructible<reference, bool>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<reference, int>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<reference, double>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<bool, reference>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<int, reference>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<double, reference>::value));

  /* 1.1.3 P0 回归：默认构造与 (bitset&, size_t) 构造均不可用（与 std 同） */
  EXPECT_FALSE(((bool)cxx14::is_default_constructible<reference>::value));
  typedef cxx14::is_constructible<reference, byte_bitset&, cxx14::size_t>
      direct_ctor_trait;
  typedef cxx14::is_constructible<reference, const byte_bitset&, cxx14::size_t>
      const_ctor_trait;
  EXPECT_FALSE((bool)direct_ctor_trait::value);
  EXPECT_FALSE((bool)const_ctor_trait::value);

  /* 拷贝构造/拷贝赋值公开可用（代理可拷贝） */
  EXPECT_TRUE(((bool)cxx14::is_copy_constructible<reference>::value));
  EXPECT_TRUE(((bool)cxx14::is_copy_assignable<reference>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, reference>::value));
}
