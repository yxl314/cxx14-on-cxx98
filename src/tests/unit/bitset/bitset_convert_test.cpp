// ===========================================================================
// src/tests/unit/bitset/bitset_convert_test.cpp
//
// 契约簇：bitset 数值/字符串转换（[bitset.members] / [template.bitset]）
//   to_ulong / to_ullong（可表示/溢出 → overflow_error，溢出阈值随宿主
//   unsigned long 宽度变化，用条件编译验证 LP64 与 ILP32/LLP64 两侧）；
//   to_string 全重载族（默认/自定义 0/1 字符/charT/char_traits/allocator）；
//   N=0 边界。
// ===========================================================================

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <stdexcept>
#include <string>

#include "bitset_test_util.hpp"

// ---------------------------------------------------------------------------
// to_ulong：可表示区间与溢出
// ---------------------------------------------------------------------------
TEST(BitsetConvert, ToULong)
{
  // 小值往返
  for (unsigned long __v = 0; __v < 256; ++__v)
    {
      ::cxx14::bitset<8> __b((bstest::u64_t(__v)));
      EXPECT_EQ(__v, __b.to_ulong());
      EXPECT_EQ(__v, ::cxx14::bitset<8>(__b.to_ulong()).to_ulong());
    }

  // N=0 → 0
  EXPECT_EQ(0UL, ::cxx14::bitset<0>().to_ulong());

  // 位宽恰好等于 unsigned long 位宽时：最高位可表示
  ::cxx14::bitset<sizeof(unsigned long) * CHAR_BIT> __bmax;
  __bmax.set(sizeof(unsigned long) * CHAR_BIT - 1);
  EXPECT_EQ(1UL << (sizeof(unsigned long) * CHAR_BIT - 1),
            __bmax.to_ulong());

  // 超出 unsigned long 表示范围 → overflow_error
  ::cxx14::bitset<sizeof(unsigned long) * CHAR_BIT + 1> __bover;
  __bover.set(sizeof(unsigned long) * CHAR_BIT);
  bool __caught = false;
  try
    {
      (void)__bover.to_ulong();
    }
  catch (const std::overflow_error &)
    {
      __caught = true;
    }
  EXPECT_TRUE(__caught);

  // N>64 的高位（即便低 64 位为 0）也溢出
  ::cxx14::bitset<65> __b65;
  __b65.set(64);
  EXPECT_THROW(__b65.to_ulong(), std::overflow_error);

  ::cxx14::bitset<100> __b100;
  __b100.set(99);
  EXPECT_THROW(__b100.to_ulong(), std::overflow_error);
  EXPECT_EQ(0UL, ::cxx14::bitset<100>().to_ulong());
}

// ---------------------------------------------------------------------------
// to_ullong：64 位可表示区间与溢出
// ---------------------------------------------------------------------------
TEST(BitsetConvert, ToULLong)
{
  // 低 32 位
  EXPECT_EQ(bstest::u64_t(0xDEADBEEFUL),
            ::cxx14::bitset<32>(bstest::u64_t(0xDEADBEEFUL)).to_ullong());
  // 高 32 位（BUG-BITSET-001 相关：32 位平台上 to_ullong 也要正确合成）
  EXPECT_EQ(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL),
            ::cxx14::bitset<64>(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL))
                .to_ullong());
  EXPECT_EQ(bstest::u64_t(1) << 63,
            ::cxx14::bitset<64>().set(63).to_ullong());
  EXPECT_EQ(bstest::u64_t(0), ::cxx14::bitset<0>().to_ullong());

  // N>64 的高位为 1 → overflow_error
  ::cxx14::bitset<65> __b65;
  __b65.set(64);
  EXPECT_THROW(__b65.to_ullong(), std::overflow_error);

  ::cxx14::bitset<100> __b100;
  __b100.set(64);
  EXPECT_THROW(__b100.to_ullong(), std::overflow_error);

  ::cxx14::bitset<128> __b128;
  __b128.set(127);
  EXPECT_THROW(__b128.to_ullong(), std::overflow_error);

  // N>64 且高位全 0：低 64 位可表示，不抛
  ::cxx14::bitset<100> __low;
  __low.set(0);
  __low.set(63);
  EXPECT_EQ(bstest::u64_t(1) | (bstest::u64_t(1) << 63),
            __low.to_ullong());
}

// ---------------------------------------------------------------------------
// to_string 重载族
// ---------------------------------------------------------------------------
TEST(BitsetConvert, ToString)
{
  ::cxx14::bitset<8> __b(bstest::u64_t(0x5A));
  EXPECT_EQ("01011010", __b.to_string());

  // 自定义零/一字符
  EXPECT_EQ("ababbaba", __b.to_string('a', 'b'));
  EXPECT_EQ("X1X11X1X", __b.to_string('X')); // 单参：zero='X'，one 默认 '1'

  // charT 模板参数
  std::wstring __ws = __b.to_string<wchar_t>();
  EXPECT_EQ(8u, __ws.size());
  EXPECT_EQ(L'0', __ws[0]);
  EXPECT_EQ(L'1', __ws[1]);

  // char_traits/allocator 显式重载族
  std::string __s1 =
      __b.to_string<char, std::char_traits<char>, std::allocator<char> >();
  EXPECT_EQ("01011010", __s1);
  EXPECT_EQ(
      L"01011010",
      (__b.to_string<wchar_t, std::char_traits<wchar_t>,
                     std::allocator<wchar_t> >()));

  // 3 参数全显式 + 自定义字符
  EXPECT_EQ("xyxyyxyx",
            (__b.to_string<char, std::char_traits<char>,
                           std::allocator<char> >('x', 'y')));
  // 2 参数（charT, traits）重载族
  EXPECT_EQ("01011010", (__b.to_string<char, std::char_traits<char> >()));
  EXPECT_EQ("xyxyyxyx", (__b.to_string<char, std::char_traits<char> >('x', 'y')));
  EXPECT_EQ(8u,
            (__b.to_string<wchar_t, std::char_traits<wchar_t> >()).size());
  EXPECT_EQ(std::wstring(L"xyxyyxyx"),
            (__b.to_string<wchar_t, std::char_traits<wchar_t> >(L'x', L'y')));
  // 1 参数（charT）重载族
  EXPECT_EQ("01011010", (__b.to_string<char>()));
  EXPECT_EQ("xyxyyxyx", (__b.to_string<char>('x', 'y')));
  EXPECT_EQ(std::wstring(L"xyxyyxyx"),
            (__b.to_string<wchar_t>(L'x', L'y')));

  // 自定义字符 + charT
  EXPECT_EQ(std::wstring(L"bb"), (::cxx14::bitset<2>(bstest::u64_t(3))
                                      .to_string<wchar_t>(L'a', L'b')));

  // N=0 → 空串
  EXPECT_TRUE(::cxx14::bitset<0>().to_string().empty());
  EXPECT_TRUE(::cxx14::bitset<0>().to_string<wchar_t>().empty());

  // 64/100 位长度
  ::cxx14::bitset<64> __b64;
  __b64.set();
  EXPECT_EQ(std::string(64, '1'), __b64.to_string());
  ::cxx14::bitset<100> __b100;
  EXPECT_EQ(100u, __b100.to_string().size());
}
