// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cxx14/cstddef.hpp>

#include "unit/atomic/support_atomic_traits.hpp"

namespace
{

struct wide_element
{
  long words[4];
};

struct incomplete_holder;

}

TEST(AtomicPointer, LoadStoreExchangeAndCompareExchange)
{
  int first = 0;
  int second = 0;

  cxx14::atomic<int *> pointer;
  EXPECT_TRUE(pointer.load() == 0);

  pointer.store(&first);
  EXPECT_TRUE(pointer.load() == &first);

  EXPECT_TRUE(pointer.exchange(&second) == &first);
  EXPECT_TRUE(pointer.load() == &second);

  int *expected = &second;
  EXPECT_TRUE(pointer.compare_exchange_strong(expected, &first));
  EXPECT_TRUE(pointer.load() == &first);
  EXPECT_TRUE(expected == &second);

  expected = &second;
  EXPECT_FALSE(pointer.compare_exchange_strong(expected, &second));
  EXPECT_TRUE(pointer.load() == &first);
  EXPECT_TRUE(expected == &first);

  expected = &first;
  EXPECT_TRUE(pointer.compare_exchange_weak(expected, &second));
  EXPECT_TRUE(pointer.load() == &second);

  const int *converted = pointer;
  EXPECT_TRUE(converted == &second);
  int *const assigned = (pointer = &first);
  EXPECT_TRUE(assigned == &first);
  EXPECT_TRUE(pointer.load() == &first);

  EXPECT_EQ(pointer.is_lock_free(), cxx14::atomic_is_lock_free(&pointer));
  EXPECT_TRUE(atomic_test_support::has_standard_members<cxx14::atomic<int *> >::store);
  EXPECT_TRUE(atomic_test_support::has_standard_members<
              cxx14::atomic<int *> >::compare_exchange_weak);
}

TEST(AtomicPointer, ValueTypeAndDifferenceType)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic<int *>::value_type, int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic<int *>::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic<wide_element *>::value_type,
                              wide_element *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic<wide_element *>::difference_type,
                              cxx14::ptrdiff_t>::value));
}

TEST(AtomicPointer, FetchAddSubUsesElementUnits)
{
  int values[6];
  for (int i = 0; i < 6; ++i)
    values[i] = i;

  cxx14::atomic<int *> pointer(&values[0]);
  EXPECT_TRUE(pointer.fetch_add(2) == &values[0]);
  EXPECT_TRUE(pointer.load() == &values[2]);
  EXPECT_TRUE(pointer.fetch_sub(1) == &values[2]);
  EXPECT_TRUE(pointer.load() == &values[1]);

  wide_element elements[3];
  cxx14::atomic<wide_element *> wide_pointer(&elements[0]);
  EXPECT_TRUE(wide_pointer.fetch_add(1) == &elements[0]);
  EXPECT_TRUE(wide_pointer.load() == &elements[1]);
  EXPECT_TRUE(wide_pointer.fetch_sub(1) == &elements[1]);
  EXPECT_TRUE(wide_pointer.load() == &elements[0]);
}

TEST(AtomicPointer, IncrementDecrementAndCompoundAssignments)
{
  int values[6];
  cxx14::atomic<int *> pointer(&values[0]);

  EXPECT_TRUE(++pointer == &values[1]);
  EXPECT_TRUE(pointer.load() == &values[1]);
  EXPECT_TRUE(pointer++ == &values[1]);
  EXPECT_TRUE(pointer.load() == &values[2]);
  EXPECT_TRUE(--pointer == &values[1]);
  EXPECT_TRUE(pointer.load() == &values[1]);
  EXPECT_TRUE(pointer-- == &values[1]);
  EXPECT_TRUE(pointer.load() == &values[0]);

  EXPECT_TRUE((pointer += 3) == &values[3]);
  EXPECT_TRUE(pointer.load() == &values[3]);
  EXPECT_TRUE((pointer -= 2) == &values[1]);
  EXPECT_TRUE(pointer.load() == &values[1]);

  wide_element elements[4];
  cxx14::atomic<wide_element *> wide_pointer(&elements[0]);
  EXPECT_TRUE(++wide_pointer == &elements[1]);
  EXPECT_TRUE(wide_pointer.load() == &elements[1]);
  EXPECT_TRUE((wide_pointer += 2) == &elements[3]);
  EXPECT_TRUE(wide_pointer.load() == &elements[3]);
}

TEST(AtomicPointer, FreeFetchAddSubUsesElementUnits)
{
  int values[6];
  cxx14::atomic<int *> pointer(&values[2]);

  EXPECT_TRUE(cxx14::atomic_fetch_add(&pointer, 1) == &values[2]);
  EXPECT_TRUE(pointer.load() == &values[3]);
  EXPECT_TRUE(cxx14::atomic_fetch_sub(&pointer, 3) == &values[3]);
  EXPECT_TRUE(pointer.load() == &values[0]);

  wide_element elements[1];
  cxx14::atomic<wide_element *> wide_pointer(&elements[0]);
  EXPECT_TRUE(cxx14::atomic_fetch_add(&wide_pointer, 0) == &elements[0]);
  EXPECT_TRUE(cxx14::atomic_fetch_sub(&wide_pointer, 0) == &elements[0]);
}

TEST(AtomicPointer, PointerArithmeticRequiresCompleteObjectType)
{
  int values[2];
  cxx14::atomic<int *> complete_pointer(&values[0]);
  EXPECT_TRUE(complete_pointer.fetch_add(1) == &values[0]);
  EXPECT_TRUE(complete_pointer.load() == &values[1]);

  cxx14::atomic<incomplete_holder *> incomplete_pointer;
  EXPECT_TRUE(incomplete_pointer.load() == 0);
  incomplete_holder *expected = 0;
  EXPECT_TRUE(incomplete_pointer.compare_exchange_strong(expected, expected));
  EXPECT_TRUE(expected == 0);
  EXPECT_TRUE(incomplete_pointer.load() == 0);
}
