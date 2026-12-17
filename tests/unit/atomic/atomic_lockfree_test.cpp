// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试：is_lock_free 与 ATOMIC_*_LOCK_FREE 宏的一致性。
//
// 契约来源：docs/test-contract/atomic.md §1 的 A/B 行。本文件覆盖
//   A9  is_lock_free() 与 10 个 ATOMIC_*_LOCK_FREE 宏的一致性（宏=2 ⇒ true、
//       宏=0 ⇒ false；BUG-atomic-002 回归）；atomic_is_lock_free(ptr) 与成员一致；
//   A18 自由函数 atomic_is_lock_free 转调成员；
//   B3  is_lock_free/宏取值随后端变化（契约只断可观察承诺，不硬编码后端选择）。
// 只包含公开聚合头 <cxx14/atomic/atomic.hpp>。无平台/编译器分支：测试不判断
// 「当前是哪个后端」，只校验契约要求的跨后端一致性关系。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

namespace
{

// 宏取值只允许 0（从不无锁）/1（有时无锁）/2（总是无锁）。
void expect_macro_is_legal(int macro_value)
{
  EXPECT_TRUE(macro_value == 0 || macro_value == 1 || macro_value == 2);
}

// A9/B3 的一致性承诺：
//   宏 = 2 ⇒ is_lock_free() 必须 true；
//   宏 = 0 ⇒ is_lock_free() 必须 false；
//   宏 = 1 ⇒ 运行期两种结果都合法（「有时无锁」由平台决定，不硬编码）。
template <typename Atomic>
void expect_is_lock_free_consistent_with_macro(int macro_value)
{
  Atomic instance;
  const bool runtime = instance.is_lock_free();
  if (macro_value == 2)
    {
      EXPECT_TRUE(runtime);
    }
  if (macro_value == 0)
    {
      EXPECT_FALSE(runtime);
    }
}

} // namespace

// CONTRACT: atomic:A18 —— 自由函数 atomic_is_lock_free 与成员一致。
TEST(AtomicLockFree, AtomicIsLockFreeAgreesWithMember)
{
  cxx14::atomic<bool> boolean;
  EXPECT_EQ(boolean.is_lock_free(), cxx14::atomic_is_lock_free(&boolean));

  cxx14::atomic<char> character;
  EXPECT_EQ(character.is_lock_free(), cxx14::atomic_is_lock_free(&character));

  cxx14::atomic<int> integer;
  EXPECT_EQ(integer.is_lock_free(), cxx14::atomic_is_lock_free(&integer));

  cxx14::atomic<long> long_integer;
  EXPECT_EQ(long_integer.is_lock_free(), cxx14::atomic_is_lock_free(&long_integer));

  cxx14::atomic_llong long_long_integer;
  EXPECT_EQ(long_long_integer.is_lock_free(),
            cxx14::atomic_is_lock_free(&long_long_integer));

  cxx14::atomic<int *> pointer;
  EXPECT_EQ(pointer.is_lock_free(), cxx14::atomic_is_lock_free(&pointer));

  cxx14::atomic<int> const const_integer(0);
  EXPECT_EQ(const_integer.is_lock_free(),
            cxx14::atomic_is_lock_free(&const_integer));
}

// CONTRACT: atomic:A9
// CONTRACT: atomic:B3 —— 10 个锁自由度宏取值合法，且与运行期 is_lock_free()
// 满足「宏=2 ⇒ true、宏=0 ⇒ false」；close 关系随后端/平台变化，测试只断
// 可观察承诺，不写死任何后端选择（BUG-atomic-002 的默认后端与 -m32 场景回归）。
TEST(AtomicLockFree, MacrosAreLegalAndConsistentWithIsLockFree)
{
  expect_macro_is_legal(ATOMIC_BOOL_LOCK_FREE);
  expect_macro_is_legal(ATOMIC_CHAR_LOCK_FREE);
  expect_macro_is_legal(ATOMIC_CHAR16_T_LOCK_FREE);
  expect_macro_is_legal(ATOMIC_CHAR32_T_LOCK_FREE);
  expect_macro_is_legal(ATOMIC_WCHAR_T_LOCK_FREE);
  expect_macro_is_legal(ATOMIC_SHORT_LOCK_FREE);
  expect_macro_is_legal(ATOMIC_INT_LOCK_FREE);
  expect_macro_is_legal(ATOMIC_LONG_LOCK_FREE);
  expect_macro_is_legal(ATOMIC_LLONG_LOCK_FREE);
  expect_macro_is_legal(ATOMIC_POINTER_LOCK_FREE);

  expect_is_lock_free_consistent_with_macro<cxx14::atomic<bool> >(
      ATOMIC_BOOL_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<char> >(
      ATOMIC_CHAR_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<signed char> >(
      ATOMIC_CHAR_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<unsigned char> >(
      ATOMIC_CHAR_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<wchar_t> >(
      ATOMIC_WCHAR_T_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<short> >(
      ATOMIC_SHORT_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<unsigned short> >(
      ATOMIC_SHORT_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<int> >(
      ATOMIC_INT_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<unsigned int> >(
      ATOMIC_INT_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<long> >(
      ATOMIC_LONG_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<unsigned long> >(
      ATOMIC_LONG_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic_llong>(
      ATOMIC_LLONG_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic_ullong>(
      ATOMIC_LLONG_LOCK_FREE);
  expect_is_lock_free_consistent_with_macro<cxx14::atomic<int *> >(
      ATOMIC_POINTER_LOCK_FREE);

  // 同类型不同实例的 is_lock_free 必须一致（同一后端判据，不随对象地址变化）。
  cxx14::atomic<int> first;
  cxx14::atomic<int> second;
  EXPECT_EQ(first.is_lock_free(), second.is_lock_free());
}
