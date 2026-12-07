// ===========================================================================
// tests/unit/bitset/oracle/bitset_oracle_cases.hpp
//
// 双标准差分共享用例表：本文件由两个 TU include：
//   * tests/unit/bitset/bitset_oracle_test.cpp   —— C++98 + cxx14::bitset
//   * tests/unit/bitset/oracle/bitset_oracle_stdref.cpp —— C++14 + std::bitset
// 包含方必须先 `namespace ct = ...;`（两侧只通过 ct:: 访问被测/参考实现）。
//
// 用例只使用两侧都提供的操作（C++14 std::bitset 与 cxx14 移植面交集）；
// 返回值统一为 unsigned long（同一平台两侧宽度一致，逐项相等即 SAME）：
//   - 位型编码 pack<>()：size<=16 的用例把高→低写成二进制值（避免大整数类型）；
//   - 64 位观察量拆成 hi/lo 两个 unsigned long 用例分别比较；
//   - 异常类用例返回"是否按预期抛出"的 0/1（两侧必须同为 1）。
// 纯 C++98 语法，保证被测侧（-std=c++98）可编译。
//
// 【测试资产 ODR/假差分修复（task-166）】
//   本文件被 test（C++98 + cxx14::bitset）与 stdref（C++14 + std::bitset）两个
//   TU 各自 include；用例函数若声明为全局 `inline`，两侧会产生**同名不同体**的
//   弱符号定义（`ct::` 分别是 cxx14/std）→ ODR 违规，链接器只保留其中一份
//   （实测默认保留 cxx14 侧）→ oracle 长期处于“假差分”状态（std 侧根本没执行
//   自己的 body）。因此所有用例函数必须是 **`static inline`**（每 TU 内部链接、
//   各用本体）。详见 git 历史归档（bitset-oracle-widestream-triage.md）。
//
// 【已知环境缺陷对用例的影响（stream_in_wide）】
//   libstdc++ 的 `std::bitset<N>::operator>>` 对宽字符流使用
//   `__builtin_alloca(_Nb)` 分配缓冲区——分配的是 _Nb **字节** 而不是
//   _Nb * sizeof(_CharT) 字节；wchar_t（4 字节）下 `_Nb <= 256` 时必然
//   栈缓冲区溢出（UB）。g++ 上碰巧不崩溃（ASan 仍报 stack-buffer-overflow），
//   clang 上栈布局不同 → 常以 std::invalid_argument("bitset::_M_copy_from_ptr")
//   失败。因此宽流抽取用例改用 `_Nb = 300`（>256，libstdc++ 走正确的
//   `new _CharT[_Nb]` 分支），保持“宽字符流抽取”契约差分；cxx14 侧实现无此
//   缺陷（不经过该 libstdc++ 分支）。该 libstdc++ 缺陷已登记（PR 候选，见报告）。
// ===========================================================================
#ifndef CXX14_TESTS_BITSET_ORACLE_CASES_HPP
#define CXX14_TESTS_BITSET_ORACLE_CASES_HPP 1

#include <climits>
#include <cstddef>
#include <sstream>
#include <string>

namespace bso
{

// 高→低位串 → 数值（size<=16 用例专用）。
template<class _Bitset>
unsigned long pack(const _Bitset& __b)
{
  unsigned long __v = 0;
  for (std::size_t __i = __b.size(); __i > 0; --__i)
    __v = (__v << 1) | (__b[__i - 1] ? 1UL : 0UL);
  return __v;
}

// ---- 构造 / 查询 ----
static inline unsigned long default_queries()
{
  ct::bitset<8> __b;
  /* C4267：size()/count() 返回 size_t（Windows 64 位为 64-bit），显式收窄到
     本用例 checksum 的 unsigned long（值域远小于 2^32，语义无损）。 */
  unsigned long __r = static_cast<unsigned long>(__b.size()) * 1000UL
                    + static_cast<unsigned long>(__b.count()) * 100UL;
  __r += __b.none() ? 10 : 0;
  __r += __b.any() ? 1 : 0;
  return __r;
}

static inline unsigned long all_query()
{
  ct::bitset<0> __z;
  ct::bitset<8> __b;
  __b.set();
  return (__z.all() ? 100UL : 0UL) + (__b.all() ? 10UL : 0UL) +
         (__b.any() ? 1UL : 0UL);
}

static inline unsigned long from_ulong()
{
  return ct::bitset<16>(0xABCDUL).to_ulong();
}

static inline unsigned long from_string()
{
  return pack(ct::bitset<8>("10110"));
}

static inline unsigned long from_string_sub()
{
  return pack(ct::bitset<8>(std::string("10110"), 1, 2));
}

static inline unsigned long from_string_custom_chars()
{
  return pack(ct::bitset<8>(std::string("xyxyxxyy"), 0,
                            std::string::npos, 'x', 'y'));
}

static inline unsigned long from_char_ptr()
{
  return pack(ct::bitset<8>("101101", 4, '0', '1'));
}

static inline unsigned long from_wstring()
{
  return pack(ct::bitset<8>(std::wstring(L"1010")));
}

// ---- 位操作 ----
static inline unsigned long set_reset_flip()
{
  ct::bitset<16> __b;
  __b.set();
  __b.reset(3);
  __b.flip(15);
  __b.set(7, false);
  unsigned long __r = pack(__b) | (pack(__b) << 16);
  __b.flip();
  return ((__r * 3UL) & 0xFFFFFFFFUL) + pack(__b);
}

static inline unsigned long reference_proxy()
{
  ct::bitset<8> __b;
  __b[0] = true;
  __b[7] = true;
  __b[1] = __b[0];
  __b[0] = __b[1];
  bool __n1 = ~__b[2];
  __b[2].flip();
  return pack(__b) * 10 + (__n1 ? 1UL : 0UL);
}

static inline unsigned long test_and_index()
{
  ct::bitset<16> __b;
  __b.set(15);
  __b.set(8);
  unsigned long __r = 0;
  for (std::size_t __i = 0; __i < 16; ++__i)
    __r = __r * 2 + (__b.test(__i) ? 1UL : 0UL);
  return __r;
}

// ---- 位运算 / 比较 ----
static inline unsigned long bitwise_ops()
{
  ct::bitset<16> __a(0xF0F0UL), __b(0x0FF0UL);
  unsigned long __r = pack(__a & __b) | (pack(__a | __b) << 16);
  __r = ((__r * 3UL) & 0xFFFFFFFFUL) + pack(__a ^ __b);
  __r = ((__r * 3UL) & 0xFFFFFFFFUL) + pack(~__a);
  ct::bitset<16> __c(__a);
  __c &= __b;
  __c |= ct::bitset<16>(0x000FUL);
  __c ^= ct::bitset<16>(0x8000UL);
  __r = ((__r * 3UL) & 0xFFFFFFFFUL) + pack(__c);
  return __r & 0xFFFFFFFFUL;
}

static inline unsigned long compare_ops()
{
  ct::bitset<8> __a(0xA5UL), __b(0xA5UL), __c(0x5AUL);
  return (__a == __b ? 1UL : 0UL) + (__a != __b ? 2UL : 0UL) +
         (__a == __c ? 4UL : 0UL) + (__a != __c ? 8UL : 0UL);
}

// ---- 移位 ----
static inline unsigned long shifts_basic()
{
  ct::bitset<16> __b(0x0011UL);
  unsigned long __r = pack(__b << 1);
  __r = __r * 10000UL + pack(__b >> 1);
  __r = __r * 10000UL + pack(__b << 0);
  __r = __r * 10000UL + pack(__b << 16);
  __r = __r * 10000UL + pack(__b >> 15);
  return __r;
}

static inline unsigned long shifts_cross_word()
{
  // N=65：bit32 跨 32 位字边界（ILP32 的 _WordT；LP64 也在同一路径）
  ct::bitset<65> __b;
  __b.set(0);
  ct::bitset<65> __l32 = __b << 32;
  ct::bitset<65> __l63 = __b << 63;
  ct::bitset<65> __l64 = __b << 64;
  ct::bitset<65> __r = __l64 >> 64;
  unsigned long __r0 = __l32.test(32) ? 1UL : 0UL;
  __r0 += __l63.test(63) ? 2UL : 0UL;
  __r0 += __l64.test(64) ? 4UL : 0UL;
  __r0 += __r.test(0) ? 8UL : 0UL;
  __r0 += (__b << 65).count() == 0 ? 16UL : 0UL;
  return __r0;
}

// ---- 转换 ----
static inline unsigned long to_ulong_small()
{
  return ct::bitset<8>(0xA5UL).to_ulong() * 1000UL + ct::bitset<0>().to_ulong();
}

static inline unsigned long to_ulong_boundary()
{
  // unsigned long 位宽恰好可表示的最高位
  ct::bitset<sizeof(unsigned long) * CHAR_BIT> __b;
  __b.set(sizeof(unsigned long) * CHAR_BIT - 1);
  return __b.to_ulong() == (1UL << (sizeof(unsigned long) * CHAR_BIT - 1))
             ? 1UL
             : 0UL;
}

static inline unsigned long to_ulong_overflow()
{
  ct::bitset<sizeof(unsigned long) * CHAR_BIT + 1> __b;
  __b.set(sizeof(unsigned long) * CHAR_BIT);
  try
    {
      (void)__b.to_ulong();
    }
  catch (const std::overflow_error&)
    {
      return 1;
    }
  catch (...)
    {
      return 2;
    }
  return 0;
}

static inline unsigned long to_ullong_hi()
{
  ct::bitset<64> __b;
  __b.set(0);
  __b.set(32);
  __b.set(63);
  return (unsigned long)(__b.to_ullong() >> 32);
}

static inline unsigned long to_ullong_lo()
{
  ct::bitset<64> __b;
  __b.set(0);
  __b.set(32);
  __b.set(63);
  return (unsigned long)(__b.to_ullong());
}

static inline unsigned long to_ullong_overflow()
{
  ct::bitset<65> __b;
  __b.set(64);
  try
    {
      (void)__b.to_ullong();
    }
  catch (const std::overflow_error&)
    {
      return 1;
    }
  catch (...)
    {
      return 2;
    }
  return 0;
}

static inline unsigned long to_string_default()
{
  return ct::bitset<8>(0xA5UL).to_string() == "10100101" ? 1UL : 0UL;
}

static inline unsigned long to_string_custom()
{
  /* C4834：to_string 返回的字符串此处刻意丢弃（同时验证不抛/不崩），显式 void。 */
  (void)ct::bitset<8>(0xA5UL).to_string('a', 'b');
  return ct::bitset<8>(0xA5UL).to_string('a', 'b') == "babaabab" ? 1UL : 0UL;
}

static inline unsigned long to_string_empty()
{
  ct::bitset<0> __b;
  return __b.to_string().empty() ? 1UL : 0UL;
}

// ---- 流 I/O ----
static inline unsigned long stream_out()
{
  std::ostringstream __os;
  __os << ct::bitset<8>(0x5AUL);
  return __os.str() == ct::bitset<8>(0x5AUL).to_string() ? 1UL : 0UL;
}

static inline unsigned long stream_in_normal()
{
  std::istringstream __is("1101");
  ct::bitset<8> __b;
  __is >> __b;
  return pack(__b) * 100 + (__is.fail() ? 10UL : 0UL) +
         (__is.eof() ? 1UL : 0UL);
}

static inline unsigned long stream_in_stop_char()
{
  // BUG-BITSET-002：非 0/1 字符终止、不置 failbit、字符保留
  std::istringstream __is("1102");
  ct::bitset<4> __b;
  __is >> __b;
  int __next = 0;
  __is >> __next;
  return pack(__b) * 1000 + (__is.fail() ? 100UL : 0UL) +
         (unsigned long)__next * 10 + (__is.bad() ? 1UL : 0UL);
}

static inline unsigned long stream_in_empty()
{
  std::istringstream __is("");
  ct::bitset<4> __b;
  __is >> __b;
  return (__is.fail() ? 1UL : 0UL) + (__is.eof() ? 2UL : 0UL) +
         (__b.count() == 0 ? 4UL : 0UL);
}

static inline unsigned long stream_in_bad_first()
{
  std::istringstream __is("x101");
  ct::bitset<4> __b;
  __is >> __b;
  return (__is.fail() ? 1UL : 0UL) + (__b.count() == 0 ? 2UL : 0UL);
}

static inline unsigned long stream_in_partial_eof()
{
  std::istringstream __is("101");
  ct::bitset<8> __b;
  __is >> __b;
  return pack(__b) * 100 + (__is.fail() ? 10UL : 0UL) +
         (__is.eof() ? 1UL : 0UL);
}

static inline unsigned long stream_in_no_chars_zero_n()
{
  std::istringstream __is("101");
  ct::bitset<0> __b;
  __is >> __b;
  return pack(__b) + (__is.fail() ? 0UL : 1UL);
}

// 宽字符流抽取（见文件头【已知环境缺陷】：N 必须 > 256，避开 libstdc++
// operator>> 的 alloca 尺寸缺陷；语义与 std 侧逐项差分）。
static inline unsigned long stream_in_wide()
{
  std::wistringstream __wis(L"1010");
  ct::bitset<300> __b;
  __wis >> __b;
  return __b.to_ulong();
}

// ---- 越界异常 ----
static inline unsigned long out_of_range_set()
{
  ct::bitset<8> __b;
  unsigned long __r = 0;
  try
    {
      __b.set(8);
    }
  catch (const std::out_of_range&)
    {
      __r = 1;
    }
  return __r;   /* 不以 catch 内 return 收口：MSVC /O2 判后续 return 不可达(C4702) */
}

static inline unsigned long out_of_range_test()
{
  ct::bitset<0> __b;
  unsigned long __r = 0;
  try
    {
      (void)__b.test(0);
    }
  catch (const std::out_of_range&)
    {
      __r = 1;
    }
  return __r;   /* 同上：避免 MSVC C4702 */
}

static inline unsigned long invalid_string_char()
{
  try
    {
      ct::bitset<8>(std::string("10x1"));
    }
  catch (const std::invalid_argument&)
    {
      return 1;
    }
  return 0;
}

// ---- 用例表（名称唯一；两侧 TU 分别生成 extern "C" 包装） ----
#define CXX14_BITSET_ORACLE_CASES(X) \
  X(default_queries)                 \
  X(all_query)                       \
  X(from_ulong)                      \
  X(from_string)                     \
  X(from_string_sub)                 \
  X(from_string_custom_chars)        \
  X(from_char_ptr)                   \
  X(from_wstring)                    \
  X(set_reset_flip)                  \
  X(reference_proxy)                 \
  X(test_and_index)                  \
  X(bitwise_ops)                     \
  X(compare_ops)                     \
  X(shifts_basic)                    \
  X(shifts_cross_word)               \
  X(to_ulong_small)                  \
  X(to_ulong_boundary)               \
  X(to_ulong_overflow)               \
  X(to_ullong_hi)                    \
  X(to_ullong_lo)                    \
  X(to_ullong_overflow)              \
  X(to_string_default)               \
  X(to_string_custom)                \
  X(to_string_empty)                 \
  X(stream_out)                      \
  X(stream_in_normal)                \
  X(stream_in_stop_char)             \
  X(stream_in_empty)                 \
  X(stream_in_bad_first)             \
  X(stream_in_partial_eof)           \
  X(stream_in_no_chars_zero_n)       \
  X(stream_in_wide)                  \
  X(out_of_range_set)                \
  X(out_of_range_test)               \
  X(invalid_string_char)

} // namespace bso

#endif // CXX14_TESTS_BITSET_ORACLE_CASES_HPP
