// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <stdexcept>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

TEST(BitsetConvert, ToULong)
{
  EXPECT_EQ(0ul, cxx14::bitset<0>().to_ulong());
  EXPECT_EQ(0xA5ul, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).to_ulong());

  cxx14::bitset<sizeof(unsigned long) * CHAR_BIT> bmax;
  bmax.set();
  EXPECT_EQ(ULONG_MAX, bmax.to_ulong());

  cxx14::bitset<sizeof(unsigned long) * CHAR_BIT + 1> bover;
  bover.set(bstest::ulong_bits());
  EXPECT_THROW(bover.to_ulong(), bstest::overflow_error);

  cxx14::bitset<65> b65;
  b65.set(64);
  EXPECT_THROW(b65.to_ulong(), bstest::overflow_error);

  EXPECT_EQ(0xFFFFFFFFul,
            cxx14::bitset<65>(bstest::u64_t(0xFFFFFFFFUL)).to_ulong());

  EXPECT_THROW((cxx14::bitset<100>().set(99).to_ulong()),
               bstest::overflow_error);
  EXPECT_THROW((cxx14::bitset<128>().set(127).to_ulong()),
               bstest::overflow_error);
  EXPECT_EQ(0ul, cxx14::bitset<100>().to_ulong());
  EXPECT_EQ(0ul, cxx14::bitset<128>().to_ulong());
}

TEST(BitsetConvert, ToULLong)
{
  EXPECT_EQ(bstest::u64_t(0), cxx14::bitset<0>().to_ullong());
  EXPECT_EQ(bstest::u64_t(0xDEADBEEFUL),
            cxx14::bitset<32>(bstest::u64_t(0xDEADBEEFUL)).to_ullong());

  const bstest::u64_t max64 = bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL);
  cxx14::bitset<sizeof(bstest::u64_t) * CHAR_BIT> ball;
  ball.set();
  EXPECT_EQ(max64, ball.to_ullong());
  EXPECT_EQ(0xFFFFFFFFUL, bstest::u64_hi(ball.to_ullong()));
  EXPECT_EQ(0xFFFFFFFFUL, bstest::u64_lo(ball.to_ullong()));

  const bstest::u64_t v = bstest::mk64(0x12345678UL, 0x9ABCDEF0UL);
  EXPECT_EQ(v, cxx14::bitset<64>(v).to_ullong());
  EXPECT_EQ(bstest::u64_t(1) << 63,
            cxx14::bitset<64>().set(63).to_ullong());

  cxx14::bitset<65> b65;
  b65.set(64);
  EXPECT_THROW(b65.to_ullong(), bstest::overflow_error);
  EXPECT_EQ(v, cxx14::bitset<128>(v).to_ullong());
  EXPECT_THROW((cxx14::bitset<128>().set(127).to_ullong()),
               bstest::overflow_error);

  cxx14::bitset<100> blow;
  blow.set(0);
  blow.set(63);
  EXPECT_EQ(bstest::u64_t(1) | (bstest::u64_t(1) << 63),
            blow.to_ullong());
}

TEST(BitsetConvert, ToStringTemplateThreeParams)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  const bstest::string s = bstest::to_text<char>(b);
  EXPECT_EQ(bstest::text("00110101"), s);
  EXPECT_EQ(8u, s.size());

  const bstest::wstring ws = bstest::to_text<wchar_t>(b);
  EXPECT_EQ(bstest::wtext(L"00110101"), ws);

  EXPECT_TRUE(bstest::to_text<char>(cxx14::bitset<0>()).empty());
}

TEST(BitsetConvert, ToStringTemplateThreeParamsCustomChars)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(bstest::text("..++.+.+"), bstest::to_text<char>(b, '.', '+'));
  EXPECT_EQ(bstest::text("XX11X1X1"), bstest::to_text<char>(b, 'X'));

  EXPECT_EQ(bstest::wtext(L"..++.+.+"), bstest::to_text<wchar_t>(b, L'.', L'+'));
  EXPECT_EQ(bstest::wtext(L"XX11X1X1"), bstest::to_text<wchar_t>(b, L'X'));
}

TEST(BitsetConvert, ToStringTemplateTwoParams)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(bstest::text("00110101"), bstest::to_text<char>(b));
  EXPECT_EQ(bstest::wtext(L"00110101"), bstest::to_text<wchar_t>(b));
}

TEST(BitsetConvert, ToStringTemplateTwoParamsCustomChars)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(bstest::text("..++.+.+"), bstest::to_text<char>(b, '.', '+'));
  EXPECT_EQ(bstest::wtext(L"..++.+.+"), bstest::to_text<wchar_t>(b, L'.', L'+'));
}

TEST(BitsetConvert, ToStringTemplateOneParam)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(bstest::text("00110101"), (b.to_string<char>()));
  EXPECT_EQ(bstest::wtext(L"00110101"), (b.to_string<wchar_t>()));
}

TEST(BitsetConvert, ToStringTemplateOneParamCustomChars)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(bstest::text("..++.+.+"), (b.to_string<char>('.', '+')));
  EXPECT_EQ(bstest::wtext(L"..++.+.+"), (b.to_string<wchar_t>(L'.', L'+')));
}

TEST(BitsetConvert, ToStringChar)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(bstest::text("00110101"), b.to_string());
  EXPECT_EQ(8u, b.to_string().size());

  EXPECT_EQ(bstest::text("00000001"), cxx14::bitset<8>(bstest::u64_t(1)).to_string());
  EXPECT_EQ(bstest::text("10000000"),
            cxx14::bitset<8>(bstest::u64_t(0x80UL)).to_string());

  cxx14::bitset<64> b64;
  b64.set();
  EXPECT_EQ(bstest::text(64u, '1'), b64.to_string());
  EXPECT_EQ(100u, cxx14::bitset<100>().to_string().size());

  EXPECT_TRUE(cxx14::bitset<0>().to_string().empty());
}

TEST(BitsetConvert, ToStringCharCustomChars)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(bstest::text("..++.+.+"), b.to_string('.', '+'));
  EXPECT_EQ(bstest::text("XX11X1X1"), b.to_string('X'));

  EXPECT_TRUE(cxx14::bitset<0>().to_string('X').empty());
}
