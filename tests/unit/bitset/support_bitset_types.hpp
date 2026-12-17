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
// 因此所有 64 位值一律经公开签名载体 cxx14::detail::uint64_t + mk64(高, 低) 构造，
// 绝不写宿主字宽未知的 64 位整型字面量。
//
// 黑盒纪律只禁止 include detail/ 头、或把 detail 实现细节当断言对象。此处使用的是
// bitset **公开签名**的参数/返回类型载体（契约 #3 的 64 位值构造形参、#29 的
// to_ullong() 返回值）：C++98 无 `unsigned long long` 词法，公开头用
// `cxx14::detail::uint64_t` 作为该签名的定宽载体，调用点无法绕开。bitset 模块公开面
// 未提供同名公开别名（`cxx14::uint64_t` 仅由 chrono 模块 ratio.hpp 公开，跨模块引入
// 会破坏单模块聚合头自足性），故保留该公开签名载体并在此注明；不新增库 API。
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
