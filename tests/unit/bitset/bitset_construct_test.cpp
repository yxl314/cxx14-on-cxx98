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

TEST(BitsetConstruct, DefaultConstructorZeroInitializes)
{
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

TEST(BitsetConstruct, FromUint64KeepsLowBitsAndHighHalf)
{
  EXPECT_EQ(0xA5ul, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).to_ulong());
  EXPECT_EQ(0xFFFFFFFFul,
            cxx14::bitset<32>(bstest::mk64(0, 0xFFFFFFFFUL)).to_ulong());

  for (cxx14::size_t i = 32; i < 64; ++i)
    {
      const cxx14::bitset<64> b(bstest::u64_t(1) << i);
      EXPECT_EQ(1u, b.count()) << "bit=" << i;
      EXPECT_TRUE(b.test(i)) << "bit=" << i;
      EXPECT_EQ(bstest::u64_t(1) << i, b.to_ullong()) << "bit=" << i;
    }

  const cxx14::bitset<33> b33(bstest::u64_t(1) << 32);
  EXPECT_TRUE(b33.test(32));
  EXPECT_EQ(1u, b33.count());

  const bstest::u64_t max64 = bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL);
  const cxx14::bitset<65> b65(max64);
  EXPECT_EQ(64u, b65.count());
  EXPECT_TRUE(b65.test(63));
  EXPECT_FALSE(b65.test(64));
  EXPECT_EQ(max64, b65.to_ullong());

  const cxx14::bitset<100> b100(bstest::u64_t(1) << 63);
  EXPECT_TRUE(b100.test(63));
  EXPECT_EQ(1u, b100.count());
  const cxx14::bitset<128> b128(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL));
  EXPECT_EQ(32u, b128.count());
  EXPECT_FALSE(b128.test(64));
  EXPECT_FALSE(b128.test(127));

  EXPECT_EQ(0xFFul, cxx14::bitset<8>(bstest::u64_t(0x1FFUL)).to_ulong());
  EXPECT_EQ(0x1ul, cxx14::bitset<1>(bstest::u64_t(0xFFFFFFFFUL)).to_ulong());

  const cxx14::bitset<0> b0(max64);
  EXPECT_EQ(0u, b0.size());
  EXPECT_EQ(0u, b0.count());
}

TEST(BitsetConstruct, FromBasicString)
{
  const bstest::string s("1101");

  const cxx14::bitset<8> b(s);
  EXPECT_EQ(13ul, b.to_ulong());
  EXPECT_EQ(bstest::text("00001101"), b.to_string());
  EXPECT_EQ(3u, b.count());

  const cxx14::bitset<8> bpos(s, 1);
  EXPECT_EQ(5ul, bpos.to_ulong());
  EXPECT_EQ(bstest::text("00000101"), bpos.to_string());

  const cxx14::bitset<8> bend(s, s.size());
  EXPECT_EQ(0u, bend.count());

  const cxx14::bitset<4> btrunc(bstest::text("11110000"));
  EXPECT_EQ(0xFul, btrunc.to_ulong());

  const cxx14::bitset<12> bpad(bstest::text("101"));
  EXPECT_EQ(5ul, bpad.to_ulong());
  EXPECT_EQ(bstest::text("000000000101"), bpad.to_string());

  const bstest::string empty_string;
  const cxx14::bitset<8> bempty(empty_string);
  EXPECT_EQ(0u, bempty.count());

  const bstest::wstring ws(L"1011");
  EXPECT_EQ(11ul, cxx14::bitset<8>(ws).to_ulong());
  EXPECT_EQ(3ul, cxx14::bitset<8>(ws, 2).to_ulong());
}

TEST(BitsetConstruct, FromBasicStringSubrange)
{
  const bstest::string s("10101010");

  const cxx14::bitset<8> b(s, 2, 3);
  EXPECT_EQ(5ul, b.to_ulong());
  EXPECT_EQ(bstest::text("00000101"), b.to_string());

  const cxx14::bitset<8> bz(bstest::text("abc"), 1, 0);
  EXPECT_EQ(0u, bz.count());

  const cxx14::bitset<8> brest(s, 2, 100);
  EXPECT_EQ(0x2Aul, brest.to_ulong());

  EXPECT_THROW(cxx14::bitset<8>(s, s.size() + 1), bstest::out_of_range);
  EXPECT_THROW(cxx14::bitset<8>(s, 100, 1), bstest::out_of_range);

  EXPECT_THROW(cxx14::bitset<8>(bstest::text("10a1"), 0, 4),
               bstest::invalid_argument);
  EXPECT_NO_THROW(cxx14::bitset<4>(bstest::text("1010a"), 0, 4));

  EXPECT_EQ(5ul, cxx14::bitset<8>(bstest::wtext(L"10101010"), 2, 3)
                      .to_ulong());
}

TEST(BitsetConstruct, FromBasicStringCustomZeroOne)
{
  const cxx14::bitset<8> b(bstest::text("xyxy"), 0, 4, 'x', 'y');
  EXPECT_EQ(5ul, b.to_ulong());
  EXPECT_EQ(bstest::text("00000101"), b.to_string());

  const cxx14::bitset<8> bz(bstest::text("X1X1"), 0, 4, 'X');
  EXPECT_EQ(5ul, bz.to_ulong());

  const cxx14::bitset<4> bsame(bstest::text("aaaa"), 0, 4, 'a', 'a');
  EXPECT_EQ(0u, bsame.count());

  EXPECT_THROW(cxx14::bitset<4>(bstest::text("0101"), 0, 4, 'x', 'y'),
               bstest::invalid_argument);

  EXPECT_EQ(5ul, cxx14::bitset<8>(bstest::text("--xyxy--"), 2, 4, 'x', 'y')
                      .to_ulong());

  EXPECT_EQ(5ul, cxx14::bitset<8>(bstest::wtext(L"xyxy"), 0, 4, L'x', L'y')
                      .to_ulong());
}

TEST(BitsetConstruct, FromCharArray)
{
  EXPECT_EQ(11ul, cxx14::bitset<8>("1011").to_ulong());
  EXPECT_EQ(11ul, cxx14::bitset<8>("1011", 4).to_ulong());

  EXPECT_EQ(0xFul, cxx14::bitset<8>("11110000", 4).to_ulong());

  EXPECT_EQ(0u, cxx14::bitset<8>("101", 0).count());

  EXPECT_EQ(5ul, cxx14::bitset<8>("xyxy", 4, 'x', 'y').to_ulong());

  EXPECT_EQ(0u, cxx14::bitset<8>("").count());

  EXPECT_THROW(cxx14::bitset<8>("10x1"), bstest::invalid_argument);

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
