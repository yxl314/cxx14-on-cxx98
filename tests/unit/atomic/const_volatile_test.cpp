// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 模块 1.1.1 const/volatile 回归测试：
//   * const 对象只读 API（load / operator T / is_lock_free）；
//   * C++14 volatile / const volatile 重载：atomic<T>、atomic<bool>、
//     atomic<T*>、atomic_flag 的完整操作族（C++20 移除，本库按 C++14 提供）；
//   * 非成员 atomic_* 函数的 volatile 指针重载。
// 只包含公开聚合头 <cxx14/atomic/atomic.hpp>；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

// const atomic<T>：C++14 的只读 API（load/operator T/is_lock_free）为 const。
TEST(AtomicConstVolatile, ConstObjectReadApis)
{
  const cxx14::atomic<int> ci(5);
  EXPECT_EQ(5, ci.load());
  EXPECT_EQ(5, static_cast<int>(ci));
  (void)ci.is_lock_free();

  const cxx14::atomic<bool> cb(true);
  EXPECT_TRUE(cb.load());
  EXPECT_TRUE(static_cast<bool>(cb));

  int value = 0;
  const cxx14::atomic<int *> cp(&value);
  EXPECT_TRUE(cp.load() == &value);
  EXPECT_TRUE(static_cast<int *>(cp) == &value);
}

// volatile atomic<int>：C++14 volatile 重载完整操作族。
// CONTRACT: atomic:A32
TEST(AtomicConstVolatile, VolatileIntegralOperations)
{
  volatile cxx14::atomic<int> a(1);

  EXPECT_EQ(1, a.load());
  EXPECT_EQ(1, static_cast<int>(a));
  (void)a.is_lock_free();

  a.store(2);
  EXPECT_EQ(2, a.load());

  a = 3;
  EXPECT_EQ(3, a.load());

  EXPECT_EQ(3, a.exchange(4));
  EXPECT_EQ(4, a.load());

  int expected = 4;
  EXPECT_TRUE(a.compare_exchange_weak(expected, 5));
  EXPECT_EQ(5, a.load());
  expected = 0;
  EXPECT_FALSE(a.compare_exchange_strong(expected, 6));
  EXPECT_EQ(5, expected);

  EXPECT_EQ(5, a.fetch_add(2));
  EXPECT_EQ(7, a.load());
  EXPECT_EQ(7, a.fetch_sub(1));
  EXPECT_EQ(6, a.load());
  a &= 3;
  a |= 8;
  a ^= 1;
  EXPECT_EQ(11, a.load()); /* ((6 & 3) | 8) ^ 1 = 11 */

  ++a;
  EXPECT_EQ(12, a.load());
  a++;
  EXPECT_EQ(13, a.load());
  --a;
  EXPECT_EQ(12, a.load());
  a--;
  EXPECT_EQ(11, a.load());
  a += 4;
  a -= 1;
  EXPECT_EQ(14, a.load());
}

// const volatile atomic<T>：const 只读 API 在 volatile 对象上同样可用。
TEST(AtomicConstVolatile, ConstVolatileObjectReadApis)
{
  const volatile cxx14::atomic<int> a(9);
  EXPECT_EQ(9, a.load());
  EXPECT_EQ(9, static_cast<int>(a));
  (void)a.is_lock_free();

  int value = 0;
  const volatile cxx14::atomic<int *> p(&value);
  EXPECT_TRUE(p.load() == &value);
}

// volatile atomic<bool>：C++14 volatile 重载。
TEST(AtomicConstVolatile, VolatileBoolOperations)
{
  volatile cxx14::atomic<bool> b(false);
  EXPECT_FALSE(b.load());
  EXPECT_FALSE(static_cast<bool>(b));

  b.store(true);
  EXPECT_TRUE(b.load());
  b = false;
  EXPECT_FALSE(b.load());
  EXPECT_FALSE(b.exchange(true));
  EXPECT_TRUE(b.load());

  bool expected = true;
  EXPECT_TRUE(b.compare_exchange_weak(expected, false));
  expected = false;
  EXPECT_TRUE(b.compare_exchange_strong(expected, true));
  EXPECT_TRUE(b.load());
  (void)b.is_lock_free();
}

// volatile atomic<T*>：C++14 volatile 重载（含指针算术族）。
TEST(AtomicConstVolatile, VolatilePointerOperations)
{
  int values[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  volatile cxx14::atomic<int *> p(&values[0]);

  EXPECT_TRUE(p.load() == &values[0]);
  EXPECT_TRUE(static_cast<int *>(p) == &values[0]);
  (void)p.is_lock_free();

  p.store(&values[1]);
  EXPECT_TRUE(p.load() == &values[1]);
  p = &values[0];
  EXPECT_TRUE(p.load() == &values[0]);
  EXPECT_TRUE(p.exchange(&values[2]) == &values[0]);
  EXPECT_TRUE(p.load() == &values[2]);

  int *expected = &values[2];
  EXPECT_TRUE(p.compare_exchange_weak(expected, &values[3]));
  EXPECT_TRUE(p.load() == &values[3]);
  expected = 0;
  EXPECT_FALSE(p.compare_exchange_strong(expected, &values[0]));
  EXPECT_TRUE(expected == &values[3]);

  EXPECT_TRUE(p.fetch_add(1) == &values[3]);
  EXPECT_TRUE(p.load() == &values[4]);
  EXPECT_TRUE(p.fetch_sub(1) == &values[4]);
  EXPECT_TRUE(p.load() == &values[3]);
  p += 1;
  EXPECT_TRUE(p.load() == &values[4]);
  p -= 1;
  EXPECT_TRUE(p.load() == &values[3]);
  ++p;
  EXPECT_TRUE(p.load() == &values[4]);
  p++;
  EXPECT_TRUE(p.load() == &values[5]);
  --p;
  EXPECT_TRUE(p.load() == &values[4]);
  p--;
  EXPECT_TRUE(p.load() == &values[3]);
}

// volatile atomic_flag：test_and_set / clear 的 C++14 volatile 重载。
TEST(AtomicConstVolatile, VolatileAtomicFlagOperations)
{
  volatile cxx14::atomic_flag flag;
  EXPECT_FALSE(flag.test_and_set());
  EXPECT_TRUE(flag.test_and_set());
  flag.clear();
  EXPECT_FALSE(flag.test_and_set());
}

// 非成员 atomic_* 函数的 volatile 指针重载（C++14 [atomics.types.operations]）。
TEST(AtomicConstVolatile, VolatileFreeFunctionOverloads)
{
  volatile cxx14::atomic_flag flag;
  EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&flag));
  EXPECT_TRUE(cxx14::atomic_flag_test_and_set(&flag));
  cxx14::atomic_flag_clear(&flag);
  EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&flag));

  volatile cxx14::atomic<int> a(1);
  (void)cxx14::atomic_is_lock_free(
      static_cast<const volatile cxx14::atomic<int> *>(&a));
  cxx14::atomic_store(&a, 10);
  EXPECT_EQ(10, cxx14::atomic_load(
      static_cast<const volatile cxx14::atomic<int> *>(&a)));
  EXPECT_EQ(10, cxx14::atomic_exchange(&a, 11));
  EXPECT_EQ(11, cxx14::atomic_load(
      static_cast<const volatile cxx14::atomic<int> *>(&a)));

  int expected = 11;
  EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&a, &expected, 12));
  expected = 0;
  EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&a, &expected, 13));
  EXPECT_EQ(12, expected);

  EXPECT_EQ(12, cxx14::atomic_fetch_add(&a, 2));
  EXPECT_EQ(14, cxx14::atomic_fetch_sub(&a, 1));
  a.store(6);
  EXPECT_EQ(6, cxx14::atomic_fetch_and(&a, 3));
  EXPECT_EQ(2, cxx14::atomic_fetch_or(&a, 8));
  EXPECT_EQ(10, cxx14::atomic_fetch_xor(&a, 1));

  int values[2] = {0, 0};
  volatile cxx14::atomic<int *> p(&values[0]);
  EXPECT_TRUE(cxx14::atomic_fetch_add(&p, 1) == &values[0]);
  EXPECT_TRUE(cxx14::atomic_load(
      static_cast<const volatile cxx14::atomic<int *> *>(&p)) == &values[1]);
  EXPECT_TRUE(cxx14::atomic_fetch_sub(&p, 1) == &values[1]);
}
