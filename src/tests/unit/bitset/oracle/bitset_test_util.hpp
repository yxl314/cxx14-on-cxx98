// ===========================================================================
// src/tests/unit/bitset/oracle/bitset_test_util.hpp
//
// bitset 契约测试共享辅助（纯 C++98；由各 *_test.cpp 在 include 公开头
// <cxx14/bitset/bitset.hpp> 之后 include）。
//
// 宽度纪律（BUG-BITSET-001 / R12 教训）：64 位值一律用
// cxx14::detail::uint64_t 载体 + "高低 32 位两半拼接"构造，绝不写
// `0x...UL` 大范围字面量（会被宿主截成 unsigned long 宽度，在 LLP64/ILP32
// 上把 64 位构造测试退化成假通过）；形参/成员也统一用 detail::uint64_t。
// 该载体是公开头 bitset 构造函数的参数类型（非 detail include），
// 黑盒规则只禁止 include detail/**，不禁止使用公开签名暴露的载体类型。
// ===========================================================================
#ifndef CXX14_TESTS_BITSET_TEST_UTIL_HPP
#define CXX14_TESTS_BITSET_TEST_UTIL_HPP 1

#include <climits>
#include <cstddef>
#include <string>

namespace bstest
{

typedef ::cxx14::detail::uint64_t u64_t;

// 64 位值：高/低 32 位两半拼接（任何宿主宽度都可精确表达，-Woverflow 0 告警）。
inline u64_t mk64(unsigned long __hi, unsigned long __lo)
{
  return (u64_t(__hi) << 32) | u64_t(__lo);
}

// 宿主 unsigned long 的位宽（LP64=64、ILP32/LLP64=32）。
inline std::size_t ulong_bits() { return sizeof(unsigned long) * CHAR_BIT; }

// detail::uint64_t 的位宽（恒 64；用于 "to_ullong 可表示" 断言）。
inline std::size_t u64_bits() { return sizeof(u64_t) * CHAR_BIT; }

// 16 进制观察量：把 u64 拆成 32 位两半，便于跨平台断言不依赖 long long 词法。
inline unsigned long u64_hi(u64_t __v) { return (unsigned long)(__v >> 32); }
inline unsigned long u64_lo(u64_t __v) { return (unsigned long)(__v & u64_t(0xFFFFFFFFUL)); }

// 逐位绝对值断言辅助：bit i 是否等于给定值（测试内直接用 EXPECT）。
template <std::size_t _Nb>
inline int bit_value(const ::cxx14::bitset<_Nb> &__b, std::size_t __i)
{
  return __b.test(__i) ? 1 : 0;
}

// 把 bitset 转成 "低位在前" 的 0/1 串（to_string 是高位在前，逐位比较更直观）。
template <std::size_t _Nb>
inline std::string low_first_string(const ::cxx14::bitset<_Nb> &__b)
{
  std::string __s;
  __s.reserve(_Nb);
  for (std::size_t __i = 0; __i < _Nb; ++__i)
    __s.push_back(__b[__i] ? '1' : '0');
  return __s;
}

} // namespace bstest

#endif // CXX14_TESTS_BITSET_TEST_UTIL_HPP
