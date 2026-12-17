// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试：基础操作与自由函数（store/load/exchange、compare_exchange、
// 赋值/转换运算符、非 explicit 自由函数族）以及 atomic<bool> 的成员集边界。
//
// 契约来源：docs/test-contract/atomic.md §1 的 A/B 行。本文件覆盖
//   A3 store/load/exchange；A4 compare_exchange_weak/strong；A8 operator=/operator T；
//   A19 atomic_store/load/exchange；A20 自由 CAS；A25 bool 无 fetch/算术成员。
// 只包含公开聚合头 <cxx14/atomic/atomic.hpp>。无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include "unit/atomic/support_atomic_traits.hpp"

// CONTRACT: atomic:A3 —— store 后 load 可见；exchange 返回旧值并写入新值。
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

// CONTRACT: atomic:A4 —— 成功：写 desired、expected 不变、返回 true；
// 失败：值不变、expected 回写当前值、返回 false。
// weak 允许伪失败；本实现不主动制造伪失败（契约 A4 边界注），单线程匹配
// 期望值的 weak CAS 因此必须成功——该断言在实现把 weak 错接成必失败时变红。
TEST(AtomicBasicOps, CompareExchangeWeakAndStrongSuccessAndFailure)
{
  cxx14::atomic<int> integer(10);

  int expected = 10;
  EXPECT_TRUE(integer.compare_exchange_strong(expected, 20));
  EXPECT_EQ(20, integer.load());
  EXPECT_EQ(10, expected); // 成功时 expected 不变

  expected = 10; // 与当前值 20 不符
  EXPECT_FALSE(integer.compare_exchange_strong(expected, 30));
  EXPECT_EQ(20, integer.load());
  EXPECT_EQ(20, expected); // 失败时 expected 回写当前值

  expected = 20;
  EXPECT_TRUE(integer.compare_exchange_weak(expected, 40));
  EXPECT_EQ(40, integer.load());
  EXPECT_EQ(20, expected);

  expected = 20; // 与当前值 40 不符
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

// CONTRACT: atomic:A8 —— operator= 返回写入值；operator T() 返回当前值。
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

// CONTRACT: atomic:A19 —— 自由函数 atomic_store/atomic_load/atomic_exchange 转调成员。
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

// CONTRACT: atomic:A20 —— 自由 CAS 的 expected 失败回写语义与成员一致。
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

// CONTRACT: atomic:A25 —— atomic<bool> 没有 fetch/算术成员（标准如此）；
// 整型特化有 fetch_* 与复合赋值，指针特化只有 add/sub 族。
TEST(AtomicBasicOps, BoolSpecializationHasNoFetchOrArithmeticMembers)
{
  typedef cxx14::atomic<bool> bool_atomic;

  EXPECT_FALSE(atomic_test_support::has_fetch_add<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_sub<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_and<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_or<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_xor<bool_atomic>::value);
  EXPECT_FALSE(atomic_test_support::has_plus_assign<bool_atomic>::value);

  // 正向对照：整型特化确实具备这些成员（否则上面的「没有」可能只是探针坏了）。
  EXPECT_TRUE(atomic_test_support::has_fetch_add<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_sub<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_and<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_or<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_xor<cxx14::atomic<int> >::value);
  EXPECT_TRUE(atomic_test_support::has_plus_assign<cxx14::atomic<int> >::value);

  // 指针特化：有 add/sub（含复合赋值），没有位运算 fetch（A14 的成员边界）。
  EXPECT_TRUE(atomic_test_support::has_fetch_add<cxx14::atomic<int *> >::value);
  EXPECT_TRUE(atomic_test_support::has_fetch_sub<cxx14::atomic<int *> >::value);
  EXPECT_TRUE(atomic_test_support::has_plus_assign<cxx14::atomic<int *> >::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_and<cxx14::atomic<int *> >::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_or<cxx14::atomic<int *> >::value);
  EXPECT_FALSE(atomic_test_support::has_fetch_xor<cxx14::atomic<int *> >::value);
}
