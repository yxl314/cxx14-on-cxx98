// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

namespace
{

void expect_macro_is_legal(int macro_value)
{
  EXPECT_TRUE(macro_value == 0 || macro_value == 1 || macro_value == 2);
}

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

}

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

  cxx14::atomic<int> first;
  cxx14::atomic<int> second;
  EXPECT_EQ(first.is_lock_free(), second.is_lock_free());
}
