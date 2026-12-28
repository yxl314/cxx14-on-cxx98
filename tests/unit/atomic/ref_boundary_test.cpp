// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>


#include <cxx14/atomic/atomic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

TEST(AtomicRefBoundary, CopyAndCvConstructionTraits)
{
  typedef cxx14::atomic<int> ai;

  EXPECT_TRUE((bool)(cxx14::is_constructible<ai, volatile ai &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<ai, const volatile ai &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<ai, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<const ai &, int>::value));
}

TEST(AtomicRefBoundary, VolatileAssignmentBoundary)
{
  typedef cxx14::atomic<int> ai;
  EXPECT_TRUE((bool)(cxx14::is_assignable<volatile ai &, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<const volatile ai &, ai &>::value));

  volatile cxx14::atomic<int> a(1);
  a = 5;
  EXPECT_EQ(5, a.load());
  volatile cxx14::atomic<int> b(2);
  a = b;
  EXPECT_EQ(2, a.load());
}

TEST(AtomicRefBoundary, RvalueObjectMemberCalls)
{
  EXPECT_EQ(5, cxx14::atomic<int>(5).load());
  EXPECT_EQ(5, static_cast<int>(cxx14::atomic<int>(5)));
  cxx14::atomic<int>(5).store(6);
  cxx14::atomic<int>(5) = 7;
  ++cxx14::atomic<int>(1);
  (void)cxx14::atomic<int>(2).fetch_add(1);
  (void)cxx14::atomic<int>(3).exchange(4);
  cxx14::atomic_flag().clear();
  (void)cxx14::atomic_flag().test_and_set();

  int x = 0;
  int y = 0;
  EXPECT_TRUE(cxx14::atomic<int *>(&x).load() == &x);
  (void)cxx14::atomic<int *>(&x).fetch_add(1);
  (void)cxx14::atomic<int *>(&x).exchange(&y);

  EXPECT_TRUE(cxx14::atomic<bool>(true).load());
  cxx14::atomic<bool>(true).store(false);
  (void)cxx14::atomic<bool>(true).exchange(false);
  bool expected = true;
  (void)cxx14::atomic<bool>(true).compare_exchange_weak(expected, false);
}

TEST(AtomicRefBoundary, ConstReadAndConstRvalueCalls)
{
  const cxx14::atomic<int> ca(5);
  EXPECT_EQ(5, ca.load());
  EXPECT_EQ(5, static_cast<int>(ca));
  (void)ca.is_lock_free();
  EXPECT_EQ(5, cxx14::move(ca).load());
  EXPECT_EQ(5, static_cast<int>(cxx14::move(ca)));

  const volatile cxx14::atomic<int> cva(7);
  EXPECT_EQ(7, cva.load());
  EXPECT_EQ(7, static_cast<int>(cva));
  (void)cva.is_lock_free();
}

TEST(AtomicRefBoundary, VolatileInteropReadsAndConstruction)
{
  volatile cxx14::atomic<int> va(9);
  EXPECT_EQ(9, va.load());
  EXPECT_EQ(9, static_cast<int>(va));
  int copied = va;
  EXPECT_EQ(9, copied);

  cxx14::atomic<int> from_volatile(va);
  EXPECT_EQ(9, from_volatile.load());

  va.store(11);
  EXPECT_EQ(11, va.load());
  va = 12;
  EXPECT_EQ(12, va.load());
  va += 1;
  ++va;
  EXPECT_EQ(14, va.load());

  volatile cxx14::atomic<int *> vp(&copied);
  EXPECT_TRUE(vp.load() == &copied);

  volatile cxx14::atomic<bool> vb(false);
  vb = true;
  EXPECT_TRUE(vb.load());
}
