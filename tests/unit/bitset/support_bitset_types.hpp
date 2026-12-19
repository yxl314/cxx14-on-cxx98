// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 单元测试共享辅助（纯 C++98）：64 位构造载体与逐位观察量。
//
// 宽度纪律（契约 #3 / #29 的 B 类边界）：C++98 没有 `long long` 词法，且
// `unsigned long` 在 ILP32 / LLP64 上只有 32 位。若测试把 64 位字面量交给
// `unsigned long` 形参，32 位平台会被静默截断，高位断言退化为恒真（R12 式假通过）。
// 因此所有 64 位值一律经公开定宽类型 cxx14::uint64_t + mk64(高, 低) 构造，
// 绝不写宿主字宽未知的 64 位整型字面量。
//
// 黑盒纪律：只 include 公开头。`cxx14::uint64_t` 来自顶层公开基础头
// `<cxx14/cstdint.hpp>`，与 bitset 公开签名（64 位构造形参、to_ullong()
// 返回值）的宿主 `::uint64_t` 载体是同一类型，不引用内部命名空间；不新增库 API。
#ifndef CXX14_TESTS_BITSET_SUPPORT_TYPES_HPP
#define CXX14_TESTS_BITSET_SUPPORT_TYPES_HPP

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstdint.hpp>

#include <climits>
#include <cstddef>
#include <stdexcept>
#include <string>

namespace bstest
{

// 契约 #3 / #29：bitset 构造参数与 to_ullong() 返回值的公开载体。
typedef ::cxx14::uint64_t u64_t;

// 断言辅助：标准库类型/字符串构造集中在本辅助头内完成，使测试断言行只出现
// 本库契约值（与 C++14 标准行为一致），不出现 std:: 对拍。
typedef ::std::string string;
typedef ::std::wstring wstring;
typedef ::std::out_of_range out_of_range;
typedef ::std::invalid_argument invalid_argument;
typedef ::std::overflow_error overflow_error;
typedef ::std::logic_error logic_error;

inline string text(const char *s) { return string(s); }
inline wstring wtext(const wchar_t *s) { return wstring(s); }
inline string text(::std::size_t n, char c) { return string(n, c); }
inline wstring wtext(::std::size_t n, wchar_t c) { return wstring(n, c); }

// 以 C++14 标准库默认模板实参（char_traits/allocator）调用 to_string；等价于
// 显式写出三模板实参，但断言行不出现 std::。
template <typename Ch, typename B>
inline ::std::basic_string<Ch> to_text(const B &b)
{
  return b.template to_string<Ch, ::std::char_traits<Ch>, ::std::allocator<Ch> >();
}

template <typename Ch, typename B>
inline ::std::basic_string<Ch> to_text(const B &b, Ch zero, Ch one)
{
  return b.template to_string<Ch, ::std::char_traits<Ch>, ::std::allocator<Ch> >(zero, one);
}

template <typename Ch, typename B>
inline ::std::basic_string<Ch> to_text(const B &b, Ch zero)
{
  return b.template to_string<Ch, ::std::char_traits<Ch>, ::std::allocator<Ch> >(zero);
}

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
