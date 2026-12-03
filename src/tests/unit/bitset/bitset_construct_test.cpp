// ===========================================================================
// src/tests/unit/bitset/bitset_construct_test.cpp
//
// 契约簇：bitset<N> 构造（[template.bitset] 20.6 / [bitset.cons]）
//   * 默认构造清零；
//   * 64 位载体构造（BUG-BITSET-001 回归：ILP32/LLP64 上 bit32..63 不得丢失）；
//   * basic_string 构造（全串 / pos / pos+len / 自定义 0/1 字符）；
//   * const CharT* 构造（n=npos 自动长度 / 指定 n / 自定义字符）；
//   * 异常：pos > size() → out_of_range；非法字符 → invalid_argument；
//     空指针 → logic_error（GCC 6.4 语义）。
// 黑盒：只 include <cxx14/bitset/bitset.hpp> 与宿主标准头。
// ===========================================================================

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "bitset_test_util.hpp"

namespace
{

// 逐位校验 64 位载体构造：低 min(N,64) 位与输入值一致，更高位为 0。
template <std::size_t _Nb>
void check_u64_ctor(bstest::u64_t __v)
{
  ::cxx14::bitset<_Nb> __b(__v);
  EXPECT_EQ(_Nb, __b.size());
  EXPECT_EQ(std::string(_Nb, '0').size(), __b.to_string().size());

  std::size_t __expect_count = 0;
  for (std::size_t __i = 0; __i < 64; ++__i)
    {
      const bool __expect = ((__v >> __i) & bstest::u64_t(1)) != 0;
      if (__i < _Nb)
        {
          EXPECT_EQ(__expect ? 1 : 0, bstest::bit_value(__b, __i))
              << "bit " << __i;
          if (__expect)
            ++__expect_count;
        }
    }
  // N>64 的高位必须是 0
  for (std::size_t __i = 64; __i < _Nb; ++__i)
    EXPECT_FALSE(__b.test(__i)) << "high bit " << __i;
  EXPECT_EQ(__expect_count, __b.count());

  // to_string 只含 0/1（无 find_first_not_of 越界假象）
  EXPECT_EQ(std::string::npos,
            __b.to_string().find_first_not_of("01"));
}

} // namespace

// ---------------------------------------------------------------------------
// 默认构造
// ---------------------------------------------------------------------------
TEST(BitsetConstruct, Default)
{
  ::cxx14::bitset<0> __b0;
  EXPECT_EQ(0u, __b0.size());
  EXPECT_EQ(0u, __b0.count());
  EXPECT_TRUE(__b0.none());
  EXPECT_FALSE(__b0.any());
  EXPECT_TRUE(__b0.all()); // C++11 [bitset.members]：空集 vacuous true

  ::cxx14::bitset<1> __b1;
  EXPECT_EQ(1u, __b1.size());
  EXPECT_EQ(0u, __b1.count());
  EXPECT_TRUE(__b1.none());

  ::cxx14::bitset<8> __b8;
  EXPECT_EQ("00000000", __b8.to_string());
  EXPECT_EQ(0u, __b8.to_ulong());

  ::cxx14::bitset<64> __b64;
  EXPECT_EQ(64u, __b64.size());
  EXPECT_EQ(0u, __b64.count());
  EXPECT_EQ(0u, __b64.to_ullong() >> 32);

  ::cxx14::bitset<100> __b100;
  EXPECT_EQ(100u, __b100.size());
  EXPECT_EQ(0u, __b100.count());
  EXPECT_EQ(100u, __b100.to_string().size());
}

// ---------------------------------------------------------------------------
// 64 位载体构造（BUG-BITSET-001 回归；宽度无关的绝对值断言）
// ---------------------------------------------------------------------------
TEST(BitsetConstruct, FromUint64)
{
  check_u64_ctor<1>(bstest::u64_t(0));
  check_u64_ctor<8>(bstest::u64_t(0xA5));
  check_u64_ctor<33>(bstest::u64_t(1) << 32);        // 仅 bit32
  check_u64_ctor<33>(bstest::mk64(0, 0xFFFFFFFFUL)); // 低 32 位全 1
  check_u64_ctor<64>(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL));
  check_u64_ctor<64>(bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL));
  check_u64_ctor<65>(bstest::mk64(0x80000000UL, 0)); // bit63 + bit64=0
  check_u64_ctor<100>(bstest::mk64(0xDEADBEEFUL, 0xCAFEBABEUL));
  check_u64_ctor<128>(bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL));

  // 关键回归点：ILP32/LLP64 上若只写低 32 位，下列断言必失败。
  ::cxx14::bitset<64> __b(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL));
  EXPECT_EQ(32u, __b.count()); // 0x123456789ABCDEF0 的 popcount == 32
  EXPECT_EQ(0x12345678UL, bstest::u64_hi(__b.to_ullong()));
  EXPECT_EQ(0x9ABCDEF0UL, bstest::u64_lo(__b.to_ullong()));
  // 高半字里真正为 1 的位：bit35/34（hi=0x12345678 的低位段 0x78）
  EXPECT_TRUE(__b.test(35));
  EXPECT_TRUE(__b.test(37));
  EXPECT_FALSE(__b.test(32)); // hi 的 bit0 == 0（防"只写低 32 位"假通过）
  EXPECT_FALSE(__b.test(63)); // hi 的 bit31 == 0
  EXPECT_TRUE(__b.test(28));  // 低半字里的 1 位

  // 截断：N 小于 64 时高位被丢弃（与 std 一致）
  ::cxx14::bitset<16> __b16(bstest::mk64(0, 0xFFFF1234UL));
  EXPECT_EQ(bstest::u64_t(0x1234), __b16.to_ullong());
  ::cxx14::bitset<32> __b32(bstest::mk64(0, 0x1FFFFFFFUL));
  EXPECT_EQ(0x1FFFFFFFUL, __b32.to_ulong());

  // to_ullong 往返（N<=64 时等于输入值按 N 截断）
  EXPECT_EQ(bstest::mk64(0xDEADBEEFUL, 0xCAFEBABEUL),
            ::cxx14::bitset<64>(bstest::mk64(0xDEADBEEFUL, 0xCAFEBABEUL))
                .to_ullong());
  EXPECT_EQ(bstest::u64_t(1) << 32,
            ::cxx14::bitset<33>(bstest::u64_t(1) << 32).to_ullong());

  // 从 unsigned long 隐式转换（C++98 中 unsigned long 可转 uint64_t 载体）
  ::cxx14::bitset<8> __from_ul(0xF0UL);
  EXPECT_EQ("11110000", __from_ul.to_string());
}

// ---------------------------------------------------------------------------
// basic_string 构造
// ---------------------------------------------------------------------------
TEST(BitsetConstruct, FromString)
{
  const std::string __s("10110");

  // 全串（position 默认 0）
  ::cxx14::bitset<8> __b1(__s);
  EXPECT_EQ("00010110", __b1.to_string());
  EXPECT_EQ(3u, __b1.count());

  // 子串：position=1, n=2 → 取 "01"
  ::cxx14::bitset<8> __b2(__s, 1, 2);
  EXPECT_EQ("00000001", __b2.to_string());

  // position=1 不带 n → 从 1 到结尾 "0110"
  ::cxx14::bitset<8> __b3(__s, 1);
  EXPECT_EQ("00000110", __b3.to_string());

  // n=0 → 全零（合法，不读字符）
  ::cxx14::bitset<8> __b4(__s, 2, 0);
  EXPECT_EQ("00000000", __b4.to_string());

  // n 超过剩余长度 → 取到结尾
  ::cxx14::bitset<8> __b5(__s, 3, 100);
  EXPECT_EQ("00000010", __b5.to_string());

  // position == size() → 空区间，全零（合法）
  ::cxx14::bitset<8> __b6(__s, __s.size(), 5);
  EXPECT_EQ("00000000", __b6.to_string());

  // N 小于字符串长度 → 只取前 N 位
  ::cxx14::bitset<3> __b7(__s);
  EXPECT_EQ("101", __b7.to_string());

  // N 大于字符串长度 → 高位补零
  ::cxx14::bitset<10> __b8(__s);
  EXPECT_EQ("0000010110", __b8.to_string());

  // 自定义 0/1 字符（LWG 396/853）
  ::cxx14::bitset<8> __b9(std::string("xyxyxxyy"), 0, std::string::npos, 'x',
                          'y');
  EXPECT_EQ("01010011", __b9.to_string());
  ::cxx14::bitset<8> __b10(std::string("oiooi"), 0, std::string::npos, 'i', 'o');
  EXPECT_EQ("00010110", __b10.to_string()); // "oiooi" 在 i/o 意义下 = 10110
}

TEST(BitsetConstruct, FromStringErrors)
{
  const std::string __s("10110");

  // position > size() → out_of_range
  EXPECT_THROW(::cxx14::bitset<8>(__s, __s.size() + 1), std::out_of_range);
  EXPECT_THROW(::cxx14::bitset<8>(__s, 100, 1), std::out_of_range);
  EXPECT_THROW(::cxx14::bitset<8>(__s, 6, 2, '0', '1'), std::out_of_range);

  // 非法字符 → invalid_argument（即使只取部分区间，区间内非法也抛）
  const std::string __bad("10x1");
  EXPECT_THROW((void)::cxx14::bitset<8>(__bad), std::invalid_argument);
  EXPECT_THROW(::cxx14::bitset<8>(__bad, 2, 2), std::invalid_argument);
  EXPECT_THROW(::cxx14::bitset<8>(__bad, 0, 4, 'a', 'b'),
               std::invalid_argument);

  // 未使用的尾部非法字符不触发（只校验被取用区间）
  ::cxx14::bitset<8> __ok("10", 2);
  EXPECT_EQ("00000010", __ok.to_string());
}

// ---------------------------------------------------------------------------
// const CharT* 构造
// ---------------------------------------------------------------------------
TEST(BitsetConstruct, FromCharArray)
{
  // n = npos → 自动 strlen
  ::cxx14::bitset<8> __b1("10110");
  EXPECT_EQ("00010110", __b1.to_string());

  // 指定 n
  ::cxx14::bitset<8> __b2("101101", 3);
  EXPECT_EQ("00000101", __b2.to_string());

  // 自定义 0/1 字符
  ::cxx14::bitset<8> __b3("abc", 2, 'a', 'b');
  EXPECT_EQ("00000001", __b3.to_string()); // 前 2 字符 "ab" = 0,1 → 值 1

  // 嵌入式字符数组（非字面量，带 NUL 结尾）
  const char __arr[6] = {'1', '0', '1', '0', '1', '\0'};
  ::cxx14::bitset<8> __b4(__arr);
  EXPECT_EQ("00010101", __b4.to_string());

  // n=0 → 全零
  ::cxx14::bitset<8> __b5("1111", 0);
  EXPECT_EQ("00000000", __b5.to_string());

  // 空串 → 全零
  ::cxx14::bitset<8> __b6("");
  EXPECT_EQ("00000000", __b6.to_string());

  // 空指针 → logic_error（GCC 6.4 语义；显式指针对齐 char* 构造重载）
  const char *__nullp = 0;
  EXPECT_THROW(::cxx14::bitset<8>((const char *)__nullp), std::logic_error);

  // 非法字符 → invalid_argument
  EXPECT_THROW(::cxx14::bitset<8>("1021"), std::invalid_argument);
}

// ---------------------------------------------------------------------------
// 宽字符（basic_string<wchar_t>）构造与 to_string 往返
// ---------------------------------------------------------------------------
TEST(BitsetConstruct, WideString)
{
  std::wstring __ws(L"1010");
  ::cxx14::bitset<8> __b1(__ws);
  EXPECT_EQ("00001010", __b1.to_string());

  std::wstring __custom(L"abba");
  ::cxx14::bitset<8> __b2(__custom, 0, std::wstring::npos, L'a', L'b');
  EXPECT_EQ("00000110", __b2.to_string()); // "abba" = 0,1,1,0 → 值 6

  // wchar_t 的 char* 构造
  ::cxx14::bitset<8> __b3(L"1100");
  EXPECT_EQ("00001100", __b3.to_string());

  // to_string<wchar_t> 往返
  ::cxx14::bitset<8> __b4(bstest::u64_t(0x5A));
  EXPECT_EQ(8u, __b4.to_string<wchar_t>().size());
  EXPECT_EQ(L'0', __b4.to_string<wchar_t>()[0]);
  EXPECT_EQ(L'1', __b4.to_string<wchar_t>()[1]);
}
