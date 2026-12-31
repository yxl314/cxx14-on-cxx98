// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}

TEST(BitsetIo, InputExtractsZeroOneCharacters)
{
  {
    std::istringstream is("10110");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(bstest::text("1011"), b.to_string());
    EXPECT_FALSE(is.fail());
    int rest = -1;
    is >> rest;
    EXPECT_EQ(0, rest);
  }

  {
    std::istringstream is("101");
    cxx14::bitset<8> b;
    is >> b;
    EXPECT_EQ(bstest::text("00000101"), b.to_string());
    EXPECT_TRUE(is.eof());
    EXPECT_FALSE(is.fail());
  }

  {
    std::istringstream is("   1011");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(bstest::text("1011"), b.to_string());
    EXPECT_FALSE(is.fail());
  }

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
    EXPECT_EQ(2, next);
  }

  {
    std::istringstream is("x101");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(0u, b.count());
    EXPECT_TRUE(is.fail());
  }

  {
    std::istringstream is("");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_TRUE(is.fail());
    EXPECT_TRUE(is.eof());
  }

  {
    std::istringstream is("101");
    is.setstate(std::ios_base::failbit);
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_TRUE(is.fail());
    EXPECT_EQ(0u, b.count());
  }

  {
    std::istringstream is("101");
    cxx14::bitset<0> b;
    is >> b;
    EXPECT_EQ(0u, b.count());
    EXPECT_FALSE(is.fail());
  }
}

TEST(BitsetIo, InputInternalStreamExceptionSetsBadbit)
{
  throwing_streambuf buf;
  std::istream is(&buf);
  cxx14::bitset<4> b;

  is >> b;
  EXPECT_TRUE(is.bad());
}

TEST(BitsetIo, InputExceptionInsideLoopSetsBadbit)
{
  throwing_streambuf buf;
  std::istream is(&buf);
  is >> std::noskipws;
  cxx14::bitset<4> b;

  is >> b;
  EXPECT_TRUE(is.bad());
  EXPECT_EQ(0u, b.count());
}

TEST(BitsetIo, WideInput)
{
  {
    std::wistringstream is(L"1010");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(bstest::wtext(L"1010"), b.to_string<wchar_t>());
    EXPECT_FALSE(is.fail());
  }

  {
    std::wistringstream is(L"10x1");
    cxx14::bitset<4> b;
    is >> b;
    EXPECT_EQ(bstest::wtext(L"0010"), b.to_string<wchar_t>());
    EXPECT_FALSE(is.fail());
    EXPECT_EQ(L'x', is.peek());
  }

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
    EXPECT_EQ(33u, b.count());
    EXPECT_FALSE(is.fail());
  }
}

TEST(BitsetIo, Output)
{
  {
    const cxx14::bitset<8> b(bstest::u64_t(0xA5UL));
    std::ostringstream os;
    os << b;
    EXPECT_EQ("10100101", os.str());
    EXPECT_EQ(b.to_string(), os.str());
    EXPECT_TRUE(os.good());
  }

  {
    std::ostringstream os;
    os << cxx14::bitset<0>();
    EXPECT_EQ("", os.str());
  }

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

  {
    const cxx14::bitset<4> b(bstest::u64_t(0xAUL));
    std::wostringstream os;
    os << b;
    EXPECT_EQ(bstest::wtext(L"1010"), os.str());
    EXPECT_EQ(b.to_string<wchar_t>(), os.str());
  }
}
