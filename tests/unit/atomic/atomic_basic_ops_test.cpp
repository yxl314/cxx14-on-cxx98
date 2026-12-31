// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include "unit/atomic/support_atomic_traits.hpp"

TEST(AtomicBasicOps, StoreLoadExchangeAreVisibleAndReturnOldValue)
{
  cxx14::atomic<int> integer(0);
  integer.store(42);
  EXPECT_EQ(42, integer.load());
  EXPECT_EQ(42, integer.exchange(7));
  EXPECT_EQ(7, integer.load());

  cxx14::atomic<bool> boolean(false);
  boolean.store(true);
  EXPECT_TRUE(boolean.load());
  EXPECT_TRUE(boolean.exchange(false));
  EXPECT_FALSE(boolean.load());

  int first = 0;
  int second = 0;
  cxx14::atomic<int *> pointer(&first);
  pointer.store(&second);
  EXPECT_TRUE(pointer.load() == &second);
  EXPECT_TRUE(pointer.exchange(&first) == &second);
  EXPECT_TRUE(pointer.load() == &first);
}

TEST(AtomicBasicOps, CompareExchangeWeakAndStrongSuccessAndFailure)
{
  cxx14::atomic<int> integer(10);

  int expected = 10;
  EXPECT_TRUE(integer.compare_exchange_strong(expected, 20));
  EXPECT_EQ(20, integer.load());
  EXPECT_EQ(10, expected);

  expected = 10;
  EXPECT_FALSE(integer.compare_exchange_strong(expected, 30));
  EXPECT_EQ(20, integer.load());
  EXPECT_EQ(20, expected);

  expected = 20;
  EXPECT_TRUE(integer.compare_exchange_weak(expected, 40));
  EXPECT_EQ(40, integer.load());
  EXPECT_EQ(20, expected);

  expected = 20;
  EXPECT_FALSE(integer.compare_exchange_weak(expected, 50));
  EXPECT_EQ(40, integer.load());
  EXPECT_EQ(40, expected);

  cxx14::atomic<bool> boolean(false);
  bool bool_expected = false;
  EXPECT_TRUE(boolean.compare_exchange_strong(bool_expected, true));
  EXPECT_TRUE(boolean.load());
  bool_expected = false;
  EXPECT_FALSE(boolean.compare_exchange_weak(bool_expected, false));
  EXPECT_TRUE(bool_expected);
  EXPECT_TRUE(boolean.load());

  int first = 0;
  int second = 0;
  cxx14::atomic<int *> pointer(&first);
  int *pointer_expected = &first;
  EXPECT_TRUE(pointer.compare_exchange_strong(pointer_expected, &second));
  EXPECT_TRUE(pointer.load() == &second);
  EXPECT_TRUE(pointer_expected == &first);
  pointer_expected = &first;
  EXPECT_FALSE(pointer.compare_exchange_weak(pointer_expected, &first));
  EXPECT_TRUE(pointer.load() == &second);
  EXPECT_TRUE(pointer_expected == &second);
}

TEST(AtomicBasicOps, AssignmentAndConversionOperators)
{
  cxx14::atomic<int> integer(1);
  const int assigned = (integer = 33);
  EXPECT_EQ(33, assigned);
  EXPECT_EQ(33, integer.load());
  const int converted = integer;
  EXPECT_EQ(33, converted);

  cxx14::atomic<bool> boolean(false);
  const bool assigned_bool = (boolean = true);
  EXPECT_TRUE(assigned_bool);
  const bool converted_bool = boolean;
  EXPECT_TRUE(converted_bool);

  int first = 0;
  int second = 0;
  cxx14::atomic<int *> pointer(&first);
  int *const assigned_pointer = (pointer = &second);
  EXPECT_TRUE(assigned_pointer == &second);
  const int *converted_pointer = pointer;
  EXPECT_TRUE(converted_pointer == &second);
}

TEST(AtomicBasicOps, FreeStoreLoadExchangeOnIntegral)
{
  cxx14::atomic<int> integer(0);
  cxx14::atomic_store(&integer, 5);
  EXPECT_EQ(5, cxx14::atomic_load(&integer));
  EXPECT_EQ(5, cxx14::atomic_exchange(&integer, 9));
  EXPECT_EQ(9, cxx14::atomic_load(&integer));

  cxx14::atomic<bool> boolean(false);
  cxx14::atomic_store(&boolean, true);
  EXPECT_TRUE(cxx14::atomic_load(&boolean));
  EXPECT_TRUE(cxx14::atomic_exchange(&boolean, false));
  EXPECT_FALSE(cxx14::atomic_load(&boolean));

  int first = 0;
  int second = 0;
  cxx14::atomic<int *> pointer(&first);
  cxx14::atomic_store(&pointer, &second);
  EXPECT_TRUE(cxx14::atomic_load(&pointer) == &second);
  EXPECT_TRUE(cxx14::atomic_exchange(&pointer, &first) == &second);
  EXPECT_TRUE(cxx14::atomic_load(&pointer) == &first);
}

TEST(AtomicBasicOps, FreeCompareExchangeWeakAndStrong)
{
  cxx14::atomic<int> integer(1);

  int expected = 1;
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&integer, &expected, 2));
  EXPECT_EQ(2, integer.load());
  EXPECT_EQ(1, expected);

  expected = 1;
  EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&integer, &expected, 3));
  EXPECT_EQ(2, integer.load());
  EXPECT_EQ(2, expected);

  expected = 2;
  EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&integer, &expected, 4));
  EXPECT_EQ(4, integer.load());

  int first = 0;
  int second = 0;
  cxx14::atomic<int *> pointer(&first);
  int *pointer_expected = &first;
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&pointer, &pointer_expected,
                                                    &second));
  EXPECT_TRUE(pointer.load() == &second);
}

TEST(AtomicBasicOps, BoolSpecializationHasNoFetchOrArithmeticMembers)
{
  typedef cxx14::atomic<bool> bool_atomic;

  EXPECT_FALSE(atomic_test_support::has_fetch_add<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_sub<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_and<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_or<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_xor<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_plus_assign<bool_atomic>::value);

  EXPECT_TRUE(atomic_test_support::has_fetch_add<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_sub<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_and<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_or<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_xor<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_plus_assign<cxx14::atomic<int> >::value);

  EXPECT_TRUE(atomic_test_support::has_fetch_add<cxx14::atomic<int *> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_sub<cxx14::atomic<int *> >::value);
  EXPECT_TRUE(atomic_test_support::has_plus_assign<cxx14::atomic<int *> >::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_and<cxx14::atomic<int *> >::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_or<cxx14::atomic<int *> >::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_xor<cxx14::atomic<int *> >::value);
}
