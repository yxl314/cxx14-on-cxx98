// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试：fetch 族与算术运算（含二补回绕 + 返回值语义）。
//
// 契约来源：docs/test-contract/atomic.md §1 的 A/B 行。本文件覆盖
//   A5 fetch_add/fetch_sub（返回旧值）；A6 fetch_and/or/xor（返回旧值）；
//   A7 ++/--/复合赋值的返回值语义与有符号二补回绕（历史 BUG-atomic-001 回归）；
//   A21 整型专用自由函数 atomic_fetch_*（返回旧值）。
// 只包含公开聚合头 <cxx14/atomic/atomic.hpp>。无平台/编译器分支；回绕期望值
// 全部由无符号模运算构造（不写死平台相关常量）。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include <climits>

namespace
{

typedef cxx14::atomic_llong::value_type atomic_llong_value;
typedef cxx14::atomic_ullong::value_type atomic_ullong_value;

// LLONG_MAX / LLONG_MIN 的 C++98 可移植构造：先做无符号模运算，再转换到有符号。
// 库契约 A7 明确「按二补回绕」，即转换结果为目标平台的有符号极值。
atomic_llong_value llong_max_value()
{
  return static_cast<atomic_llong_value>(
      (static_cast<atomic_ullong_value>(1) << (sizeof(atomic_ullong_value) * 8 - 1))
      - 1);
}

atomic_llong_value llong_min_value()
{
  return static_cast<atomic_llong_value>(
      static_cast<atomic_ullong_value>(1) << (sizeof(atomic_ullong_value) * 8 - 1));
}

} // namespace

// CONTRACT: atomic:A5
// CONTRACT: atomic:A6 —— fetch_* 返回旧值并按运算写回（含负数与位运算）。
TEST(AtomicArithmetic, FetchOpsReturnOldValue)
{
  cxx14::atomic<int> integer(10);
  EXPECT_EQ(10, integer.fetch_add(5));
  EXPECT_EQ(15, integer.load());
  EXPECT_EQ(15, integer.fetch_sub(7));
  EXPECT_EQ(8, integer.load());
  EXPECT_EQ(8, integer.fetch_add(-3));
  EXPECT_EQ(5, integer.load());
  EXPECT_EQ(5, integer.fetch_sub(-2));
  EXPECT_EQ(7, integer.load());

  EXPECT_EQ(7, integer.fetch_and(3));
  EXPECT_EQ(3, integer.load());
  EXPECT_EQ(3, integer.fetch_or(12));
  EXPECT_EQ(15, integer.load());
  EXPECT_EQ(15, integer.fetch_xor(6));
  EXPECT_EQ(9, integer.load());

  cxx14::atomic<unsigned int> unsigned_integer(0u);
  EXPECT_EQ(0u, unsigned_integer.fetch_add(UINT_MAX));
  EXPECT_EQ(UINT_MAX, unsigned_integer.load());
  EXPECT_EQ(UINT_MAX, unsigned_integer.fetch_add(1u));
  EXPECT_EQ(0u, unsigned_integer.load());
}

// CONTRACT: atomic:A7 —— 有符号回绕：前缀/后缀返回值都必须是回绕后的确定值
// （使用返回值时也不得 UB；UBSan 6 格表的断言级对应）。
TEST(AtomicArithmetic, IntPrefixAndPostfixWrapWithoutUb)
{
  cxx14::atomic<int> prefix_increment(INT_MAX);
  const int incremented = ++prefix_increment;
  EXPECT_EQ(INT_MIN, incremented);
  EXPECT_EQ(INT_MIN, prefix_increment.load());

  cxx14::atomic<int> postfix_increment(INT_MAX);
  const int incremented_old = postfix_increment++;
  EXPECT_EQ(INT_MAX, incremented_old);
  EXPECT_EQ(INT_MIN, postfix_increment.load());

  cxx14::atomic<int> prefix_decrement(INT_MIN);
  const int decremented = --prefix_decrement;
  EXPECT_EQ(INT_MAX, decremented);
  EXPECT_EQ(INT_MAX, prefix_decrement.load());

  cxx14::atomic<int> postfix_decrement(INT_MIN);
  const int decremented_old = postfix_decrement--;
  EXPECT_EQ(INT_MIN, decremented_old);
  EXPECT_EQ(INT_MAX, postfix_decrement.load());
}

// CONTRACT: atomic:A7 —— long 边界回绕（LONG_MAX/LONG_MIN）。
TEST(AtomicArithmetic, LongPrefixAndPostfixWrap)
{
  cxx14::atomic<long> prefix_increment(LONG_MAX);
  EXPECT_EQ(LONG_MIN, ++prefix_increment);
  EXPECT_EQ(LONG_MIN, prefix_increment.load());

  cxx14::atomic<long> postfix_increment(LONG_MAX);
  EXPECT_EQ(LONG_MAX, postfix_increment++);
  EXPECT_EQ(LONG_MIN, postfix_increment.load());

  cxx14::atomic<long> prefix_decrement(LONG_MIN);
  EXPECT_EQ(LONG_MAX, --prefix_decrement);
  EXPECT_EQ(LONG_MAX, prefix_decrement.load());

  cxx14::atomic<long> postfix_decrement(LONG_MIN);
  EXPECT_EQ(LONG_MIN, postfix_decrement--);
  EXPECT_EQ(LONG_MAX, postfix_decrement.load());
}

// CONTRACT: atomic:A7 —— long long 边界回绕（长整型载体）。
TEST(AtomicArithmetic, LongLongPrefixAndPostfixWrap)
{
  const atomic_llong_value maximum = llong_max_value();
  const atomic_llong_value minimum = llong_min_value();

  cxx14::atomic_llong prefix_increment(maximum);
  EXPECT_EQ(minimum, ++prefix_increment);
  EXPECT_EQ(minimum, prefix_increment.load());

  cxx14::atomic_llong postfix_increment(maximum);
  EXPECT_EQ(maximum, postfix_increment++);
  EXPECT_EQ(minimum, postfix_increment.load());

  cxx14::atomic_llong prefix_decrement(minimum);
  EXPECT_EQ(maximum, --prefix_decrement);
  EXPECT_EQ(maximum, prefix_decrement.load());

  cxx14::atomic_llong postfix_decrement(minimum);
  EXPECT_EQ(minimum, postfix_decrement--);
  EXPECT_EQ(maximum, postfix_decrement.load());
}

// CONTRACT: atomic:A7 —— 无符号自然回绕。
TEST(AtomicArithmetic, UnsignedWrap)
{
  cxx14::atomic<unsigned int> unsigned_integer(0u);
  EXPECT_EQ(0u, unsigned_integer--);
  EXPECT_EQ(UINT_MAX, unsigned_integer.load());
  EXPECT_EQ(UINT_MAX, unsigned_integer++);
  EXPECT_EQ(0u, unsigned_integer.load());

  const atomic_ullong_value ullong_maximum =
      static_cast<atomic_ullong_value>(~static_cast<atomic_ullong_value>(0));
  cxx14::atomic_ullong unsigned_long_long_integer(0u);
  EXPECT_EQ(0u, unsigned_long_long_integer--);
  EXPECT_EQ(ullong_maximum, unsigned_long_long_integer.load());
  EXPECT_EQ(ullong_maximum, unsigned_long_long_integer.fetch_add(1u));
  EXPECT_EQ(0u, unsigned_long_long_integer.load());
}

// CONTRACT: atomic:A7 —— 复合赋值返回新值（+=/-= 的有符号回绕）。
TEST(AtomicArithmetic, CompoundAssignmentsReturnNewValue)
{
  cxx14::atomic<int> integer(10);
  EXPECT_EQ(13, (integer += 3));
  EXPECT_EQ(13, integer.load());
  EXPECT_EQ(10, (integer -= 3));
  EXPECT_EQ(10, integer.load());

  cxx14::atomic<int> maximum(INT_MAX);
  EXPECT_EQ(INT_MIN, (maximum += 1));
  EXPECT_EQ(INT_MIN, maximum.load());

  cxx14::atomic<int> minimum(INT_MIN);
  EXPECT_EQ(INT_MAX, (minimum -= 1));
  EXPECT_EQ(INT_MAX, minimum.load());

  cxx14::atomic<unsigned long> unsigned_long_integer(0);
  EXPECT_EQ(ULONG_MAX, (unsigned_long_integer -= 1));
  EXPECT_EQ(ULONG_MAX, unsigned_long_integer.load());
}

// CONTRACT: atomic:A7 —— 位运算复合赋值返回新值；&/|/^ 就地按位写回。
TEST(AtomicArithmetic, BitwiseCompoundAssignments)
{
  cxx14::atomic<unsigned int> integer(0x0Fu);
  EXPECT_EQ(0xFFu, (integer |= 0xF0u));
  EXPECT_EQ(0xFFu, integer.load());
  EXPECT_EQ(0x3Cu, (integer &= 0x3Cu));
  EXPECT_EQ(0x3Cu, integer.load());
  EXPECT_EQ(0xC3u, (integer ^= 0xFFu));
  EXPECT_EQ(0xC3u, integer.load());

  cxx14::atomic<int> signed_integer(0x0F);
  EXPECT_EQ(0x1F, (signed_integer |= 0x10));
  EXPECT_EQ(0x1F, signed_integer.load());
  EXPECT_EQ(0x1E, (signed_integer &= 0x3E));
  EXPECT_EQ(0x1E, signed_integer.load());
  EXPECT_EQ(0x11, (signed_integer ^= 0x0F));
  EXPECT_EQ(0x11, signed_integer.load());
}

// CONTRACT: atomic:A21 —— 整型专用自由函数 atomic_fetch_* 返回旧值。
TEST(AtomicArithmetic, FreeFetchFunctionsReturnOldValue)
{
  cxx14::atomic<int> integer(1);
  EXPECT_EQ(1, cxx14::atomic_fetch_add(&integer, 2));
  EXPECT_EQ(3, integer.load());
  EXPECT_EQ(3, cxx14::atomic_fetch_sub(&integer, 1));
  EXPECT_EQ(2, integer.load());
  EXPECT_EQ(2, cxx14::atomic_fetch_and(&integer, 3));
  EXPECT_EQ(2, integer.load());
  EXPECT_EQ(2, cxx14::atomic_fetch_or(&integer, 1));
  EXPECT_EQ(3, integer.load());
  EXPECT_EQ(3, cxx14::atomic_fetch_xor(&integer, 1));
  EXPECT_EQ(2, integer.load());

  cxx14::atomic<unsigned int> unsigned_integer(0u);
  EXPECT_EQ(0u, cxx14::atomic_fetch_sub(&unsigned_integer, 1u));
  EXPECT_EQ(UINT_MAX, unsigned_integer.load());
}
