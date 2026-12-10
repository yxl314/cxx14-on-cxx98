// bitset 单元测试共享辅助（纯 C++98）：64 位构造载体与逐位观察量。
//
// 宽度纪律（契约 #3 / #29 的 B 类边界）：C++98 没有 `long long` 词法，且
// `unsigned long` 在 ILP32 / LLP64 上只有 32 位。若测试把 64 位字面量交给
// `unsigned long` 形参，32 位平台会被静默截断，高位断言退化为恒真（R12 式假通过）。
// 因此所有 64 位值一律经公开签名载体 cxx14::detail::uint64_t + mk64(高, 低) 构造，
// 绝不写宿主字宽未知的 64 位整型字面量。
//
// 黑盒纪律只禁止 include detail/ 头；此处使用的是 bitset 公开构造函数参数类型
// （契约 #3 明示的载体），属公开签名的一部分。
#ifndef CXX14_TESTS_BITSET_SUPPORT_TYPES_HPP
#define CXX14_TESTS_BITSET_SUPPORT_TYPES_HPP 1

#include <cxx14/bitset/bitset.hpp>

#include <climits>
#include <cstddef>
#include <string>

namespace bstest
{

// 契约 #3 / #29：bitset 构造参数与 to_ullong() 返回值的公开载体。
typedef ::cxx14::detail::uint64_t u64_t;

// 64 位值 = 高 32 位与低 32 位两半拼接（任何宿主宽度下都可精确表达）。
inline u64_t mk64(unsigned long hi, unsigned long lo)
{
  return (u64_t(hi) << 32) | u64_t(lo);
}

inline std::size_t ulong_bits()
{
  return sizeof(unsigned long) * CHAR_BIT;
}

inline unsigned long u64_hi(u64_t v)
{
  return static_cast<unsigned long>(v >> 32);
}

inline unsigned long u64_lo(u64_t v)
{
  return static_cast<unsigned long>(v & u64_t(0xFFFFFFFFUL));
}

} // namespace bstest

#endif // CXX14_TESTS_BITSET_SUPPORT_TYPES_HPP
