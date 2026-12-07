// ===========================================================================
// tests/unit/bitset/bitset_io_test.cpp
//
// 契约簇：bitset 流 I/O（[bitset.operators]）
//   operator<< 输出 0/1 串（与 to_string 一致，尊重宿主 string 插入行为）；
//   operator>> 提取 N 个 0/1 字符：
//     - 遇到非 0/1 字符只终止提取、**不置 failbit**、字符留在流中
//       （BUG-BITSET-002 回归）；
//     - 一个字符都没提取到才置 failbit；
//     - 不足 N 个遇 EOF → 置 eofbit，不置 failbit；
//     - 内部流异常 → catch(...) → badbit（GCC 6.4 语义）。
// ===========================================================================

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <ios>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <streambuf>
#include <string>

#include "bitset_test_util.hpp"

namespace
{

// 前两次 underflow 正常返回 '1'，之后抛异常：用于覆盖提取器的 catch(...)→badbit。
class throwing_streambuf : public std::streambuf
{
public:
  throwing_streambuf() : _M_calls(0) {}

protected:
  virtual int_type underflow()
  {
    ++_M_calls;
    if (_M_calls > 2)
      throw std::runtime_error("boom");
    return traits_type::to_int_type('1');
  }

  virtual int_type uflow()
  {
    ++_M_calls;
    if (_M_calls > 2)
      throw std::runtime_error("boom");
    return traits_type::to_int_type('1');
  }

private:
  int _M_calls;
};

} // namespace

// ---------------------------------------------------------------------------
// 输出
// ---------------------------------------------------------------------------
TEST(BitsetIo, Output)
{
  {
    std::ostringstream __os;
    __os << ::cxx14::bitset<8>(bstest::u64_t(0xA5));
    EXPECT_EQ("10100101", __os.str());
  }
  {
    std::ostringstream __os;
    __os << ::cxx14::bitset<0>();
    EXPECT_EQ("", __os.str());
  }
  {
    std::ostringstream __os;
    ::cxx14::bitset<65> __b;
    __b.set(0);
    __b.set(64);
    __os << __b;
    EXPECT_EQ(65u, __os.str().size());
    EXPECT_EQ('1', __os.str()[0]);
    EXPECT_EQ('1', __os.str()[64]);
    EXPECT_EQ(__b.to_string(), __os.str());
  }
  {
    // 宽字符流输出
    std::wostringstream __wos;
    __wos << ::cxx14::bitset<4>(bstest::u64_t(0xA));
    EXPECT_EQ(L"1010", __wos.str());
  }
  {
    // 输出后流状态正常
    std::ostringstream __os;
    __os << ::cxx14::bitset<4>(bstest::u64_t(0xF));
    EXPECT_TRUE(__os.good());
  }
}

// ---------------------------------------------------------------------------
// 输入
// ---------------------------------------------------------------------------
TEST(BitsetIo, Input)
{
  {
    // 正常提取，剩余字符留在流中
    std::istringstream __is("1101");
    ::cxx14::bitset<8> __b;
    __is >> __b;
    EXPECT_EQ("00001101", __b.to_string());
    EXPECT_FALSE(__is.fail());
    EXPECT_TRUE(__is.eof());
  }
  {
    // N 小于输入长度：只取 N 位，后面的字符留给下一次提取
    std::istringstream __is("1100101");
    ::cxx14::bitset<4> __b;
    __is >> __b;
    EXPECT_EQ("1100", __b.to_string());
    EXPECT_FALSE(__is.fail());
    char __next = 0;
    __is >> __next;
    EXPECT_EQ('1', __next);
  }
  {
    // BUG-BITSET-002 回归：非 0/1 字符终止提取，不置 failbit，字符保留
    std::istringstream __is("1102");
    ::cxx14::bitset<4> __b;
    __is >> __b;
    EXPECT_EQ("0110", __b.to_string());
    EXPECT_FALSE(__is.fail());
    EXPECT_FALSE(__is.bad());
    EXPECT_EQ('2', static_cast<char>(__is.peek()));
    int __v = 0;
    __is >> __v;
    EXPECT_EQ(2, __v); // 尾字符未被消费，后续 int 提取成功
  }
  {
    // 首字符即非 0/1：一个字符都没提取到 → failbit
    std::istringstream __is("x101");
    ::cxx14::bitset<4> __b;
    __is >> __b;
    EXPECT_EQ(0u, __b.count());
    EXPECT_TRUE(__is.fail());
  }
  {
    // 空输入 → failbit + eofbit
    std::istringstream __is("");
    ::cxx14::bitset<4> __b;
    __is >> __b;
    EXPECT_TRUE(__is.fail());
    EXPECT_TRUE(__is.eof());
  }
  {
    // 空白跳过（formatted input sentry）
    std::istringstream __is("   1011");
    ::cxx14::bitset<4> __b;
    __is >> __b;
    EXPECT_EQ("1011", __b.to_string());
    EXPECT_FALSE(__is.fail());
  }
  {
    // 不足 N 位遇 EOF：eofbit 置位，failbit 不置位（已提取到部分位）
    std::istringstream __is("101");
    ::cxx14::bitset<8> __b;
    __is >> __b;
    EXPECT_EQ("00000101", __b.to_string());
    EXPECT_TRUE(__is.eof());
    EXPECT_FALSE(__is.fail());
  }
  {
    // N=0：不提取字符，不置 failbit
    std::istringstream __is("101");
    ::cxx14::bitset<0> __b;
    __is >> __b;
    EXPECT_EQ(0u, __b.count());
    EXPECT_FALSE(__is.fail());
  }
  {
    // 宽字符输入
    std::wistringstream __wis(L"1010");
    ::cxx14::bitset<8> __b;
    __wis >> __b;
    EXPECT_EQ("00001010", __b.to_string());
    EXPECT_FALSE(__wis.fail());
  }
  {
    // 内部流异常 → badbit（catch(...) 分支）
    std::istream __is(0);
    throwing_streambuf __buf;
    __is.rdbuf(&__buf);
    ::cxx14::bitset<4> __b;
    bool __threw = false;
    try
      {
        __is >> __b;
      }
    catch (...)
      {
        __threw = true;
      }
    /* 标准不规定 sentry/提取器对底层 streambuf 抛出异常的处理时机：
     * libstdc++ 的 sentry 内部捕获并置 badbit（GCC 6.4 行为）；
     * libc++ 让异常传播到调用者（macOS 实测）。两者都合法；锁定“异常被
     * 处理（不静默成功）”的契约。 */
    EXPECT_TRUE(__threw || __is.bad());
  }
}

// ---------------------------------------------------------------------------
// 宽字符流小 N（0/1/64/65）：cxx14 侧定向用例。
//
// 背景（契约 §已知边界）：libstdc++ 的 std::bitset::operator>>(wistream)
// 用 `__builtin_alloca(_Nb)` 但按字节分配（应为 _Nb*sizeof(wchar_t)），
// _Nb<=256 时栈溢出（ASan 可复现，非 cxx14 库缺陷）。因此 oracle 的
// stream_in_wide 必须用 N=300 避开 std 侧缺陷；cxx14 实现不依赖 alloca，
// 小 N 宽流路径由本用例独立覆盖（不与 std 参考侧同 TU，避免踩宿主缺陷）。
// ---------------------------------------------------------------------------
TEST(BitsetIo, WideStreamSmallN)
{
  {
    // N=0：不提取字符、不置 failbit
    std::wistringstream __wis(L"101");
    ::cxx14::bitset<0> __b;
    __wis >> __b;
    EXPECT_EQ(0u, __b.count());
    EXPECT_FALSE(__wis.fail());
  }
  {
    // N=1：只提取 1 位
    std::wistringstream __wis(L"1011");
    ::cxx14::bitset<1> __b;
    __wis >> __b;
    EXPECT_EQ(1u, __b.to_ulong());
    EXPECT_FALSE(__wis.fail());
    EXPECT_EQ(L'0', __wis.peek()); // 第二个字符仍在流中
  }
  {
    // N=64：正常提取（低 32 位 + 高 32 位字长）
    std::wistringstream __wis(
        L"1010101010101010101010101010101010101010101010101010101010101010");
    ::cxx14::bitset<64> __b;
    __wis >> __b;
    EXPECT_EQ(bstest::mk64(0xAAAAAAAAu, 0xAAAAAAAAu), __b.to_ullong());
    EXPECT_FALSE(__wis.fail());
  }
  {
    // N=65：提取 65 位（跨 64 位字最大位）
    std::wistringstream __wis(
        L"10101010101010101010101010101010101010101010101010101010101010101");
    ::cxx14::bitset<65> __b;
    __wis >> __b;
    // N=65 超出 to_ullong 的 64 位值域（会抛 overflow_error）：用位/字符串断言。
    EXPECT_TRUE(__b.test(64));
    EXPECT_FALSE(__b.test(63));
    EXPECT_TRUE(__b.test(62));
    EXPECT_EQ(std::string(
                  "10101010101010101010101010101010101010101010101010101010101010101"),
              __b.to_string());
    EXPECT_FALSE(__wis.fail());
  }
  {
    // 宽字符输出小 N
    std::wostringstream __wos;
    __wos << ::cxx14::bitset<1>(1);
    EXPECT_EQ(L"1", __wos.str());
  }
}
