// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [C++14 迁移] 自 tests/unit/bitset/conv_move_test.cpp 迁出的 C++14 精确类类型 trait / 特殊成员测试；
// 仅在现代 C++14 标准模式下构建运行（旧 C++98 编译器不注册）。
//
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
// CONTRACT: bitset:7
TEST(BitsetConversion, ExplicitStringAndCharPtrConstruction)
{
  typedef cxx14::bitset<8> byte_bitset;
  const bstest::string text("10101010");

  /* 直接初始化：字符串四形态 + 字符指针两形态 */
  const byte_bitset from_string(text);
  const byte_bitset from_string_pos(text, 2);
  const byte_bitset from_string_range(text, 2, 4);
  const byte_bitset from_string_zero_one(text, 2, 4, '0', '1');
  const byte_bitset from_cstr("11110000");
  const byte_bitset from_cstr_n("11110000", 8);
  const byte_bitset from_cast = static_cast<byte_bitset>(text);

  EXPECT_EQ(0xAAUL, from_string.to_ulong());
  EXPECT_EQ(0x2AUL, from_string_pos.to_ulong());     /* "101010" = 42 */
  EXPECT_EQ(0x0AUL, from_string_range.to_ulong());   /* "1010" = 10 */
  EXPECT_EQ(0x0AUL, from_string_zero_one.to_ulong());
  EXPECT_EQ(0xF0UL, from_cstr.to_ulong());
  EXPECT_EQ(0xF0UL, from_cstr_n.to_ulong());
  EXPECT_EQ(0xAAUL, from_cast.to_ulong());

  /* 显式构造：可构造、不可隐式转换（与 C++14 std 一致） */
  EXPECT_TRUE(((bool)cxx14::is_constructible<byte_bitset,
                                            const char*>::value));
  EXPECT_TRUE(((bool)cxx14::is_constructible<byte_bitset,
                                            const bstest::string&>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<const char*,
                                           byte_bitset>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<const bstest::string&,
                                           byte_bitset>::value));
  EXPECT_FALSE(((bool)cxx14::is_assignable<byte_bitset&,
                                          const char*>::value));
  EXPECT_FALSE(((bool)cxx14::is_assignable<byte_bitset&,
                                          const bstest::string&>::value));
}

// CONTRACT: bitset:16
// CONTRACT: bitset:17
// CONTRACT: bitset:18
TEST(BitsetConversion, ReferenceAssignmentConversions)
{
  typedef cxx14::bitset<8> byte_bitset;
  byte_bitset bits;
  bool flag = true;
  bool* flag_ptr = &flag;
  const char letter = 'x';

  /* operator=(bool)：bool/int/char/double/指针（标准转换到 bool）/代理 */
  bits[1] = 1;              /* int -> bool */
  bits[2] = 0;
  bits[3] = true;
  bits[4] = letter;         /* char -> bool（变量避免 MSVC C4305 字面量截断告警） */
  const double half = 0.5;  /* 经变量走标准转换，避免字面量直转的 -Wliteral-conversion */
  bits[5] = half;           /* double -> bool */
  bits[6] = (const char*)0; /* 空指针 -> bool=false */
  bits[7] = flag_ptr;       /* 非空指针 -> bool=true */
  EXPECT_TRUE(bits.test(1));
  EXPECT_FALSE(bits.test(2));
  EXPECT_TRUE(bits.test(3));
  EXPECT_TRUE(bits.test(4));
  EXPECT_TRUE(bits.test(5));
  EXPECT_FALSE(bits.test(6));
  EXPECT_TRUE(bits.test(7));

  /* 代理间赋值是位值拷贝；链式赋值；int 可由代理赋值 */
  byte_bitset other;
  other[0] = bits[3];
  (other[1] = true) = false;
  other[2] = other[0];
  int from_ref = 0;
  from_ref = other[0];
  EXPECT_TRUE(other.test(0));
  EXPECT_FALSE(other.test(1));
  EXPECT_TRUE(other.test(2));
  EXPECT_EQ(1, from_ref);

  /* 赋值 traits */
  typedef byte_bitset::reference reference;
  EXPECT_TRUE(((bool)cxx14::is_assignable<reference&, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_assignable<reference&, int>::value));
  EXPECT_TRUE(((bool)cxx14::is_assignable<reference&, double>::value));
  EXPECT_TRUE(((bool)cxx14::is_assignable<reference&, const char*>::value));
  EXPECT_TRUE(((bool)cxx14::is_assignable<int&, reference>::value));
}

// CONTRACT: bitset:1
// CONTRACT: bitset:2
TEST(BitsetConversion, CopyAndMoveSpecialMembers)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef cxx14::bitset<8>::reference reference;

  /* bitset 可拷贝（C++14 bitset 非 move-only）；拷贝独立 */
  byte_bitset source(0xA5UL);
  byte_bitset copied(source);
  byte_bitset assigned;
  assigned = source;
  EXPECT_EQ(source, copied);
  EXPECT_EQ(source, assigned);
  copied.reset(0);
  EXPECT_NE(source, copied);
  cxx14::bitset<8>& self_alias = assigned;
  assigned = self_alias;
  EXPECT_EQ(source, assigned);

  /* C++98 无移动语义：is_move_* 由拷贝近似；C++14 档隐式移动与 std 一致 */
  EXPECT_TRUE(((bool)cxx14::is_copy_constructible<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_copy_assignable<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_move_constructible<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_move_assignable<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_trivially_copyable<byte_bitset>::value));
  EXPECT_TRUE(((bool)cxx14::is_standard_layout<byte_bitset>::value));

  /* reference 可拷贝（代理视图），非 trivially copyable；两份代理共享同一 bit */
  reference first = source[0];
  reference second = source[0];
  EXPECT_TRUE(((bool)cxx14::is_copy_constructible<reference>::value));
  EXPECT_FALSE(((bool)cxx14::is_trivially_copyable<reference>::value));
  EXPECT_TRUE(((bool)cxx14::is_standard_layout<reference>::value));
  second = false;
  EXPECT_FALSE(source.test(0));
  EXPECT_FALSE(static_cast<bool>(first));

  /* hash 可拷贝、默认构造 */
  cxx14::hash<byte_bitset> hasher;
  cxx14::hash<byte_bitset> copied_hash(hasher);
  cxx14::hash<byte_bitset> assigned_hash;
  assigned_hash = hasher;
  const byte_bitset value(0x5AUL);
  EXPECT_EQ(hasher(value), copied_hash(value));
  EXPECT_EQ(hasher(value), assigned_hash(value));
}
