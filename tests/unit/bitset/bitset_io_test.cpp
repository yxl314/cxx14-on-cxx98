// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 流交互契约（[bitset.operators]）：
//   #50 operator>>(basic_istream&, bitset&)：取 N 个 0/1 字符；遇非 0/1 只终止
//       提取（不置 failbit、字符保留，BUG-BITSET-002）；一个都没取到才置 failbit；
//       不足 N 遇 EOF 置 eofbit 不置 failbit；N=0 不取字符不置 fail；内部流异常
//       → catch(...) → badbit；char/wchar_t 两种流。
//   #51 operator<<(basic_ostream&, const bitset&)：输出与 to_string 一致的 0/1 串，
//       char/wchar_t 流、N=0 空串。
// 只经公开聚合头；无平台/编译器分支（流类型一律用标准库标准设施）。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <ios>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <streambuf>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

namespace
{

// 任何一次底层取字符都抛异常：用于覆盖提取器内 catch(...) → badbit 分支。
// 不假设 sentry/提取循环各读几次字符（libc++ 与 libstdc++ 的 sentry 读取时机不同），
// 只要求「提取期间底层流抛出的异常被接住并置 badbit」这一契约语义。
class throwing_streambuf : public std::streambuf
{
public:
  throwing_streambuf() {}

protected:
  virtual int_type underflow()
  {
    throw std::runtime_error("throwing_streambuf");
  }

  virtual int_type uflow()
  {
    throw std::runtime_error("throwing_streambuf");
  }
};

} // namespace

// CONTRACT: bitset:50
TEST(BitsetIo, InputExtractsZeroOneCharacters)
{
  // 正常提取：首字符对应最高位；满 N 位后停止，剩余字符留给后续提取
  {
    std::istringstream is("10110");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(bstest::text("1011"), b.to_string());
    EXPECT_FALSE(is.fail());
    int rest = -1;
    is >> rest;
    EXPECT_EQ(0, rest); // 剩余字符 '0'
  }

  // N 大于输入长度：全部取完；输入充分时读到 EOF 置 eofbit、不置 failbit
  {
    std::istringstream is("101");
    cxx14::bitset<8> b;
    is >> b;
    EXPECT_EQ(bstest::text("00000101"), b.to_string());
    EXPECT_TRUE(is.eof());
    EXPECT_FALSE(is.fail());
  }

  // 前导空白被格式化输入跳过
  {
    std::istringstream is("   1011");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(bstest::text("1011"), b.to_string());
    EXPECT_FALSE(is.fail());
  }

  // 遇到非 0/1 字符：只终止提取，不置 failbit、不消费该字符（BUG-BITSET-002）
  {
    std::istringstream is("1102");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(bstest::text("0110"), b.to_string());
    EXPECT_FALSE(is.fail());
    EXPECT_FALSE(is.bad());
    EXPECT_EQ('2', static_cast<char>(is.peek()));
    int next = 0;
    is >> next;
    EXPECT_EQ(2, next); // 尾字符未被 bitset 消费，后续 int 提取成功
  }

  // 一个字符都没取到 → failbit
  {
    std::istringstream is("x101");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(0u, b.count());
    EXPECT_TRUE(is.fail());
  }

  // 空输入 → eofbit + failbit
  {
    std::istringstream is("");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_TRUE(is.fail());
    EXPECT_TRUE(is.eof());
  }

  // 流已处于失败态（sentry 失败）：不提取字符，仍未取到 → failbit
  {
    std::istringstream is("101");
    is.setstate(std::ios_base::failbit);
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_TRUE(is.fail());
    EXPECT_EQ(0u, b.count());
  }

  // N=0：不取字符、不置 failbit
  {
    std::istringstream is("101");
    cxx14::bitset<0> b;
    is >> b;
    EXPECT_EQ(0u, b.count());
    EXPECT_FALSE(is.fail());
  }
}

// CONTRACT: bitset:50
TEST(BitsetIo, InputInternalStreamExceptionSetsBadbit)
{
  throwing_streambuf buf;
  std::istream is(&buf);
  cxx14::bitset<4> b;

  // 提取器内部捕获底层流异常 → badbit（契约 #50 的异常路径）
  is >> b;
  EXPECT_TRUE(is.bad());
}

// CONTRACT: bitset:50
TEST(BitsetIo, WideInput)
{
  // 正常提取
  {
    std::wistringstream is(L"1010");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(bstest::wtext(L"1010"), b.to_string<wchar_t>());
    EXPECT_FALSE(is.fail());
  }

  // 非 0/1 字符只终止、不置 failbit、字符保留
  {
    std::wistringstream is(L"10x1");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(bstest::wtext(L"0010"), b.to_string<wchar_t>());
    EXPECT_FALSE(is.fail());
    EXPECT_EQ(L'x', is.peek());
  }

  // N=0 不取字符、不置 fail；N=65 跨字提取
  {
    std::wistringstream is(L"101");
    cxx14::bitset<0> b;
    is >> b;
    EXPECT_EQ(0u, b.count());
    EXPECT_FALSE(is.fail());
  }
  {
    std::wistringstream is(
        L"10101010101010101010101010101010101010101010101010101010101010101");
    cxx14::bitset<65> b;
    is >> b;
    EXPECT_TRUE(b.test(64));
    EXPECT_FALSE(b.test(63));
    EXPECT_EQ(33u, b.count()); // 65 字符 "10" 交替 + 末位 '1'
    EXPECT_FALSE(is.fail());
  }
}

// CONTRACT: bitset:51
TEST(BitsetIo, Output)
{
  // char 流：输出与 to_string 一致（高位在前）
  {
    const cxx14::bitset<8> b(bstest::u64_t(0xA5UL));
    std::ostringstream os;
    os << b;
    EXPECT_EQ("10100101", os.str());
    EXPECT_EQ(b.to_string(), os.str());
    EXPECT_TRUE(os.good());
  }

  // N=0 → 空串
  {
    std::ostringstream os;
    os << cxx14::bitset<0>();
    EXPECT_EQ("", os.str());
  }

  // N=65 跨字输出
  {
    cxx14::bitset<65> b;
    b.set(0);
    b.set(64);
    std::ostringstream os;
    os << b;
    EXPECT_EQ(65u, os.str().size());
    EXPECT_EQ('1', os.str()[0]);
    EXPECT_EQ('1', os.str()[64]);
    EXPECT_EQ(b.to_string(), os.str());
  }

  // wchar_t 流
  {
    const cxx14::bitset<4> b(bstest::u64_t(0xAUL));
    std::wostringstream os;
    os << b;
    EXPECT_EQ(bstest::wtext(L"1010"), os.str());
    EXPECT_EQ(b.to_string<wchar_t>(), os.str());
  }
}
