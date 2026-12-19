// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 构造契约（[template.bitset] / [bitset.cons]）：
//   #1 定长 N 位（N 为编译期常量，含 N=0）；#2 默认构造全零；
//   #3 64 位值构造（低 N 位、高半字保留、超出 N 截断，BUG-BITSET-001）；
//   #4/#5/#6 basic_string 三种构造形态（pos / pos+n / 自定义 0-1 字符）；
//   #7 CharT* 构造（strlen 与显式 n、空指针、非法字符、截断、宽字符）。
// 只经公开聚合头 <cxx14/bitset/bitset.hpp>；无平台/编译器分支。
//
// 64 位值统一经 bstest::u64_t + mk64(高, 低) 构造（见 support_bitset_types.hpp），
// 32 位 unsigned long 平台也不会把高位断言退化成恒真。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

// CONTRACT: bitset:1
TEST(BitsetConstruct, SizeIsCompileTimeConstant)
{
  EXPECT_EQ(0u, cxx14::bitset<0>().size());
  EXPECT_EQ(1u, cxx14::bitset<1>().size());
  EXPECT_EQ(33u, cxx14::bitset<33>().size());
  EXPECT_EQ(63u, cxx14::bitset<63>().size());
  EXPECT_EQ(64u, cxx14::bitset<64>().size());
  EXPECT_EQ(65u, cxx14::bitset<65>().size());
  EXPECT_EQ(100u, cxx14::bitset<100>().size());
  EXPECT_EQ(128u, cxx14::bitset<128>().size());
}

// CONTRACT: bitset:2
TEST(BitsetConstruct, DefaultConstructorZeroInitializes)
{
  // N=0 合法：空集，vacuous all()
  const cxx14::bitset<0> b0;
  EXPECT_EQ(0u, b0.size());
  EXPECT_EQ(0u, b0.count());
  EXPECT_TRUE(b0.none());
  EXPECT_FALSE(b0.any());
  EXPECT_TRUE(b0.all());

  const cxx14::bitset<1> b1;
  EXPECT_EQ(1u, b1.size());
  EXPECT_FALSE(b1.test(0));

  const cxx14::bitset<8> b8;
  EXPECT_EQ(bstest::text("00000000"), b8.to_string());
  EXPECT_EQ(0ul, b8.to_ulong());

  const cxx14::bitset<64> b64;
  EXPECT_EQ(64u, b64.size());
  EXPECT_EQ(64u, b64._Find_first());

  const cxx14::bitset<100> b100;
  EXPECT_EQ(bstest::text(100u, '0'), b100.to_string());
  EXPECT_EQ(100u, b100._Find_first());
}

// CONTRACT: bitset:3
TEST(BitsetConstruct, FromUint64KeepsLowBitsAndHighHalf)
{
  // 低 32 位原样保留
  EXPECT_EQ(0xA5ul, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).to_ulong());
  EXPECT_EQ(0xFFFFFFFFul,
            cxx14::bitset<32>(bstest::mk64(0, 0xFFFFFFFFUL)).to_ulong());

  // 高半字 bit32..63 必须逐位保留（BUG-BITSET-001：32 位 unsigned long 平台
  // 只写低字会静默丢弃这些位；此处是宽度无关的绝对值断言）。
  for (cxx14::size_t i = 32; i < 64; ++i)
    {
      const cxx14::bitset<64> b(bstest::u64_t(1) << i);
      EXPECT_EQ(1u, b.count()) << "bit=" << i;
      EXPECT_TRUE(b.test(i)) << "bit=" << i;
      EXPECT_EQ(bstest::u64_t(1) << i, b.to_ullong()) << "bit=" << i;
    }

  // N=33：bit32 来自高半字（跨 32 位字的最低高位）
  const cxx14::bitset<33> b33(bstest::u64_t(1) << 32);
  EXPECT_TRUE(b33.test(32));
  EXPECT_EQ(1u, b33.count());

  // 64 位值恰好填满 N=64；N 之外的位（bit64）清零
  const bstest::u64_t max64 = bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL);
  const cxx14::bitset<65> b65(max64);
  EXPECT_EQ(64u, b65.count());
  EXPECT_TRUE(b65.test(63));
  EXPECT_FALSE(b65.test(64));
  EXPECT_EQ(max64, b65.to_ullong());

  // N>64：64 位值只占低 64 位，高位全零
  const cxx14::bitset<100> b100(bstest::u64_t(1) << 63);
  EXPECT_TRUE(b100.test(63));
  EXPECT_EQ(1u, b100.count());
  const cxx14::bitset<128> b128(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL));
  EXPECT_EQ(32u, b128.count());
  EXPECT_FALSE(b128.test(64));
  EXPECT_FALSE(b128.test(127));

  // 截断：N<64 时只保留低 N 位（_Sanitize_val 特化路径）
  EXPECT_EQ(0xFFul, cxx14::bitset<8>(bstest::u64_t(0x1FFUL)).to_ulong());
  EXPECT_EQ(0x1ul, cxx14::bitset<1>(bstest::u64_t(0xFFFFFFFFUL)).to_ulong());

  // N=0：64 位值构造合法，仍是空集
  const cxx14::bitset<0> b0(max64);
  EXPECT_EQ(0u, b0.size());
  EXPECT_EQ(0u, b0.count());
}

// CONTRACT: bitset:4
TEST(BitsetConstruct, FromBasicString)
{
  const bstest::string s("1101");

  // pos 默认 0：取整个串，最右字符是最低位
  const cxx14::bitset<8> b(s);
  EXPECT_EQ(13ul, b.to_ulong());
  EXPECT_EQ(bstest::text("00001101"), b.to_string());
  EXPECT_EQ(3u, b.count());

  // pos：从 pos 取到串尾
  const cxx14::bitset<8> bpos(s, 1);
  EXPECT_EQ(5ul, bpos.to_ulong());
  EXPECT_EQ(bstest::text("00000101"), bpos.to_string());

  // pos == size()：取空区间，全零（合法）
  const cxx14::bitset<8> bend(s, s.size());
  EXPECT_EQ(0u, bend.count());

  // N 小于串长：只取串首 N 个字符
  const cxx14::bitset<4> btrunc(bstest::text("11110000"));
  EXPECT_EQ(0xFul, btrunc.to_ulong());

  // N 大于串长：高位补零
  const cxx14::bitset<12> bpad(bstest::text("101"));
  EXPECT_EQ(5ul, bpad.to_ulong());
  EXPECT_EQ(bstest::text("000000000101"), bpad.to_string());

  // 空串：合法全零
  const bstest::string empty_string;
  const cxx14::bitset<8> bempty(empty_string);
  EXPECT_EQ(0u, bempty.count());

  // wchar_t 实例化
  const bstest::wstring ws(L"1011");
  EXPECT_EQ(11ul, cxx14::bitset<8>(ws).to_ulong());
  EXPECT_EQ(3ul, cxx14::bitset<8>(ws, 2).to_ulong());
}

// CONTRACT: bitset:5
TEST(BitsetConstruct, FromBasicStringSubrange)
{
  const bstest::string s("10101010");

  // 子区间 [pos, pos+n)：字符 idx2..4 = "101" → 0b00000101
  const cxx14::bitset<8> b(s, 2, 3);
  EXPECT_EQ(5ul, b.to_ulong());
  EXPECT_EQ(bstest::text("00000101"), b.to_string());

  // n=0：全零；区间外的非法字符不参与校验
  const cxx14::bitset<8> bz(bstest::text("abc"), 1, 0);
  EXPECT_EQ(0u, bz.count());

  // n 超出剩余长度：取到串尾（"101010" → 0b00101010）
  const cxx14::bitset<8> brest(s, 2, 100);
  EXPECT_EQ(0x2Aul, brest.to_ulong());

  // pos > size() → out_of_range
  EXPECT_THROW(cxx14::bitset<8>(s, s.size() + 1), bstest::out_of_range);
  EXPECT_THROW(cxx14::bitset<8>(s, 100, 1), bstest::out_of_range);

  // 取用区间内出现非 0/1 字符 → invalid_argument；区间外不触发
  EXPECT_THROW(cxx14::bitset<8>(bstest::text("10a1"), 0, 4),
               bstest::invalid_argument);
  EXPECT_NO_THROW(cxx14::bitset<4>(bstest::text("1010a"), 0, 4));

  // wchar_t 子区间
  EXPECT_EQ(5ul, cxx14::bitset<8>(bstest::wtext(L"10101010"), 2, 3)
                      .to_ulong());
}

// CONTRACT: bitset:6
TEST(BitsetConstruct, FromBasicStringCustomZeroOne)
{
  // 自定义 0/1 字符：'x'→0、'y'→1，字符集与 '0'/'1' 无关
  const cxx14::bitset<8> b(bstest::text("xyxy"), 0, 4, 'x', 'y');
  EXPECT_EQ(5ul, b.to_ulong());
  EXPECT_EQ(bstest::text("00000101"), b.to_string());

  // 单参 zero：one 默认 '1'
  const cxx14::bitset<8> bz(bstest::text("X1X1"), 0, 4, 'X');
  EXPECT_EQ(5ul, bz.to_ulong());

  // zero == one：同一字符按 zero 解释（不置位；零字符判定在前）
  const cxx14::bitset<4> bsame(bstest::text("aaaa"), 0, 4, 'a', 'a');
  EXPECT_EQ(0u, bsame.count());

  // 与 '0'/'1' 无关的字符集：'0'/'1' 反而非法
  EXPECT_THROW(cxx14::bitset<4>(bstest::text("0101"), 0, 4, 'x', 'y'),
               bstest::invalid_argument);

  // 子区间 + 自定义字符
  EXPECT_EQ(5ul, cxx14::bitset<8>(bstest::text("--xyxy--"), 2, 4, 'x', 'y')
                      .to_ulong());

  // wchar_t 自定义字符
  EXPECT_EQ(5ul, cxx14::bitset<8>(bstest::wtext(L"xyxy"), 0, 4, L'x', L'y')
                      .to_ulong());
}

// CONTRACT: bitset:7
TEST(BitsetConstruct, FromCharArray)
{
  // n 省略：自动 strlen
  EXPECT_EQ(11ul, cxx14::bitset<8>("1011").to_ulong());
  EXPECT_EQ(11ul, cxx14::bitset<8>("1011", 4).to_ulong());

  // 显式 n 截断：只取前 n 个字符
  EXPECT_EQ(0xFul, cxx14::bitset<8>("11110000", 4).to_ulong());

  // n=0：全零（不校验字符）
  EXPECT_EQ(0u, cxx14::bitset<8>("101", 0).count());

  // 自定义 0/1 字符
  EXPECT_EQ(5ul, cxx14::bitset<8>("xyxy", 4, 'x', 'y').to_ulong());

  // 空串：合法全零
  EXPECT_EQ(0u, cxx14::bitset<8>("").count());

  // 非法字符 → invalid_argument
  EXPECT_THROW(cxx14::bitset<8>("10x1"), bstest::invalid_argument);

  // 空指针 → logic_error（契约 #7）；(void) 强制按表达式解析，避免被
  // 当成 `bitset<8> null_c;` 的变量声明（vexing parse）。
  const char* null_c = 0;
  EXPECT_THROW((void)cxx14::bitset<8>(null_c), bstest::logic_error);
}

TEST(BitsetConstruct, FromWideCharArray)
{
  EXPECT_EQ(11ul, cxx14::bitset<8>(L"1011").to_ulong());
  EXPECT_EQ(0xFul, cxx14::bitset<8>(L"11110000", 4).to_ulong());
  EXPECT_EQ(0u, cxx14::bitset<8>(L"101", 0).count());
  EXPECT_EQ(5ul, cxx14::bitset<8>(L"xyxy", 4, L'x', L'y').to_ulong());
  EXPECT_EQ(0u, cxx14::bitset<8>(L"").count());
  EXPECT_THROW(cxx14::bitset<8>(L"10x1"), bstest::invalid_argument);
  const wchar_t* null_w = 0;
  EXPECT_THROW((void)cxx14::bitset<8>(null_w), bstest::logic_error);
}
