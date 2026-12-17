// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 数值/字符串转换契约（[bitset.members]，含 LWG 396/434/853）：
//   #28 to_ulong：可表示区间 / overflow_error（阈值随宿主 unsigned long 位宽）；
//   #29 to_ullong：64 位表示区间 / overflow_error（载体 detail::uint64_t）；
//   #30–#37 to_string 全重载族：模板 1/2/3 参数 × 默认/自定义 0-1 字符，
//          外加 char 非模板的两个重载；高位在前、长度 N、N=0 空串。
// 位宽边界一律用 sizeof(unsigned long)/sizeof(uint64_t) 参数化，不做平台分支。
//
// 所有模板实参带逗号的 to_string 调用都包一层括号，避免宏实参被逗号拆开。

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <stdexcept>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

// CONTRACT: bitset:28
TEST(BitsetConvert, ToULong)
{
  // N=0 → 0
  EXPECT_EQ(0ul, cxx14::bitset<0>().to_ulong());
  EXPECT_EQ(0xA5ul, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).to_ulong());

  // 边界：恰为 unsigned long 位宽的全 1 可表示（宽度由 sizeof 决定，
  // 同一份断言在 LP64 / ILP32 / LLP64 上都是该平台的标准真值）。
  cxx14::bitset<sizeof(unsigned long) * CHAR_BIT> bmax;
  bmax.set();
  EXPECT_EQ(ULONG_MAX, bmax.to_ulong());

  // 超一位：bit(位宽) 置位 → overflow_error
  cxx14::bitset<sizeof(unsigned long) * CHAR_BIT + 1> bover;
  bover.set(bstest::ulong_bits());
  EXPECT_THROW(bover.to_ulong(), std::overflow_error);

  // N>64 且高位为 1 → 任何平台都溢出
  cxx14::bitset<65> b65;
  b65.set(64);
  EXPECT_THROW(b65.to_ulong(), std::overflow_error);

  // N>64 但高位为 0：低 64 位可表示
  EXPECT_EQ(0xFFFFFFFFul,
            cxx14::bitset<65>(bstest::u64_t(0xFFFFFFFFUL)).to_ulong());

  // N=100 / N=128 的高位同样溢出；全零为 0
  EXPECT_THROW((cxx14::bitset<100>().set(99).to_ulong()),
               std::overflow_error);
  EXPECT_THROW((cxx14::bitset<128>().set(127).to_ulong()),
               std::overflow_error);
  EXPECT_EQ(0ul, cxx14::bitset<100>().to_ulong());
  EXPECT_EQ(0ul, cxx14::bitset<128>().to_ulong());
}

// CONTRACT: bitset:29
TEST(BitsetConvert, ToULLong)
{
  EXPECT_EQ(bstest::u64_t(0), cxx14::bitset<0>().to_ullong());
  EXPECT_EQ(bstest::u64_t(0xDEADBEEFUL),
            cxx14::bitset<32>(bstest::u64_t(0xDEADBEEFUL)).to_ullong());

  // 边界：恰为 uint64_t 位宽的全 1 可表示；返回值按高低 32 位拆分断言
  // （不依赖宿主 long long 打印/比较能力）。
  const bstest::u64_t max64 = bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL);
  cxx14::bitset<sizeof(bstest::u64_t) * CHAR_BIT> ball;
  ball.set();
  EXPECT_EQ(max64, ball.to_ullong());
  EXPECT_EQ(0xFFFFFFFFUL, bstest::u64_hi(ball.to_ullong()));
  EXPECT_EQ(0xFFFFFFFFUL, bstest::u64_lo(ball.to_ullong()));

  // 高/低 32 位合成（跨 32 位字）
  const bstest::u64_t v = bstest::mk64(0x12345678UL, 0x9ABCDEF0UL);
  EXPECT_EQ(v, cxx14::bitset<64>(v).to_ullong());
  EXPECT_EQ(bstest::u64_t(1) << 63,
            cxx14::bitset<64>().set(63).to_ullong());

  // N>64：bit64 置位 → overflow_error；64 位值可表示
  cxx14::bitset<65> b65;
  b65.set(64);
  EXPECT_THROW(b65.to_ullong(), std::overflow_error);
  EXPECT_EQ(v, cxx14::bitset<128>(v).to_ullong());
  EXPECT_THROW((cxx14::bitset<128>().set(127).to_ullong()),
               std::overflow_error);

  // N>64 且高位全 0：低 64 位可表示，不抛
  cxx14::bitset<100> blow;
  blow.set(0);
  blow.set(63);
  EXPECT_EQ(bstest::u64_t(1) | (bstest::u64_t(1) << 63),
            blow.to_ullong());
}

// CONTRACT: bitset:30
TEST(BitsetConvert, ToStringTemplateThreeParams)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  const std::string s =
      (b.to_string<char, std::char_traits<char>, std::allocator<char> >());
  EXPECT_EQ(std::string("00110101"), s);
  EXPECT_EQ(8u, s.size());

  const std::wstring ws =
      (b.to_string<wchar_t, std::char_traits<wchar_t>,
                   std::allocator<wchar_t> >());
  EXPECT_EQ(std::wstring(L"00110101"), ws);

  // N=0 → 空串
  EXPECT_TRUE(
      (cxx14::bitset<0>().to_string<char, std::char_traits<char>,
                                   std::allocator<char> >()).empty());
}

// CONTRACT: bitset:31
TEST(BitsetConvert, ToStringTemplateThreeParamsCustomChars)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(std::string("..++.+.+"),
            (b.to_string<char, std::char_traits<char>,
                         std::allocator<char> >('.', '+')));
  // 单参 zero：one 默认 '1'
  EXPECT_EQ(std::string("XX11X1X1"),
            (b.to_string<char, std::char_traits<char>,
                         std::allocator<char> >('X')));

  EXPECT_EQ(std::wstring(L"..++.+.+"),
            (b.to_string<wchar_t, std::char_traits<wchar_t>,
                         std::allocator<wchar_t> >(L'.', L'+')));
  EXPECT_EQ(std::wstring(L"XX11X1X1"),
            (b.to_string<wchar_t, std::char_traits<wchar_t>,
                         std::allocator<wchar_t> >(L'X')));
}

// CONTRACT: bitset:32
TEST(BitsetConvert, ToStringTemplateTwoParams)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(std::string("00110101"),
            (b.to_string<char, std::char_traits<char> >()));
  EXPECT_EQ(std::wstring(L"00110101"),
            (b.to_string<wchar_t, std::char_traits<wchar_t> >()));
}

// CONTRACT: bitset:33
TEST(BitsetConvert, ToStringTemplateTwoParamsCustomChars)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(std::string("..++.+.+"),
            (b.to_string<char, std::char_traits<char> >('.', '+')));
  EXPECT_EQ(std::wstring(L"..++.+.+"),
            (b.to_string<wchar_t, std::char_traits<wchar_t> >(L'.', L'+')));
}

// CONTRACT: bitset:34
TEST(BitsetConvert, ToStringTemplateOneParam)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(std::string("00110101"), (b.to_string<char>()));
  EXPECT_EQ(std::wstring(L"00110101"), (b.to_string<wchar_t>()));
}

// CONTRACT: bitset:35
TEST(BitsetConvert, ToStringTemplateOneParamCustomChars)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(std::string("..++.+.+"), (b.to_string<char>('.', '+')));
  EXPECT_EQ(std::wstring(L"..++.+.+"), (b.to_string<wchar_t>(L'.', L'+')));
}

// CONTRACT: bitset:36
TEST(BitsetConvert, ToStringChar)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  // 非模板 char 重载返回 std::string；高位在前、长度 N
  EXPECT_EQ(std::string("00110101"), b.to_string());
  EXPECT_EQ(8u, b.to_string().size());

  // 顺序：bit0 在最右
  EXPECT_EQ(std::string("00000001"), cxx14::bitset<8>(bstest::u64_t(1)).to_string());
  EXPECT_EQ(std::string("10000000"),
            cxx14::bitset<8>(bstest::u64_t(0x80UL)).to_string());

  // 64/100 位长度
  cxx14::bitset<64> b64;
  b64.set();
  EXPECT_EQ(std::string(64u, '1'), b64.to_string());
  EXPECT_EQ(100u, cxx14::bitset<100>().to_string().size());

  // N=0 → 空串
  EXPECT_TRUE(cxx14::bitset<0>().to_string().empty());
}

// CONTRACT: bitset:37
TEST(BitsetConvert, ToStringCharCustomChars)
{
  const cxx14::bitset<8> b(bstest::u64_t(0x35UL));

  EXPECT_EQ(std::string("..++.+.+"), b.to_string('.', '+'));
  // 单参 zero：one 默认 '1'
  EXPECT_EQ(std::string("XX11X1X1"), b.to_string('X'));

  // N=0 自定义字符仍为空串
  EXPECT_TRUE(cxx14::bitset<0>().to_string('X').empty());
}
