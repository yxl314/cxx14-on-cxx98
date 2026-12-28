// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/concurrency/concurrency.hpp>

#include "unit/atomic/support_atomic_thread_handshake.hpp"

namespace
{

struct spinlock_contention_context
{
  cxx14::spinlock lock;
  cxx14::mutex mutex;
  cxx14::condition_variable condition;
  bool holder_locked;
  bool contender_ready;
  int counter;

  spinlock_contention_context()
    : lock(), mutex(), condition(),
      holder_locked(false), contender_ready(false), counter(0)
  { }
};

void hold_spinlock_through_contention(spinlock_contention_context *context)
{
  context->lock.lock();
  {
    cxx14::unique_lock<cxx14::mutex> guard(context->mutex);
    context->holder_locked = true;
    context->condition.notify_all();
    while (!context->contender_ready)
      context->condition.wait(guard);
  }
  volatile long spin = 0;
  for (long i = 0; i < 2000000L; ++i)
    spin = spin + i;
  (void)spin;
  context->counter += 1;
  context->lock.unlock();
}

}

TEST(AtomicCompatibility, SpinlockLockTryLockUnlock)
{
  cxx14::spinlock lock;
  EXPECT_TRUE(lock.try_lock());
  lock.unlock();

  lock.lock();
  EXPECT_FALSE(lock.try_lock());
  lock.unlock();
  EXPECT_TRUE(lock.try_lock());
  lock.unlock();

  lock.lock();
  lock.unlock();
  EXPECT_TRUE(lock.try_lock());
  lock.unlock();
}

TEST(AtomicCompatibility, LockGuardLocksAndUnlocks)
{
  cxx14::spinlock lock;
  {
    cxx14::CXX14_ATOMIC_LOCK_GUARD<cxx14::spinlock> guard(lock);
    (void)guard;
    EXPECT_FALSE(lock.try_lock());
  }
  EXPECT_TRUE(lock.try_lock());
  lock.unlock();
}

TEST(AtomicCompatibility, SpinlockMutualExclusionProtocol)
{
  spinlock_contention_context context;
  cxx14::thread holder(hold_spinlock_through_contention, &context);

  {
    cxx14::unique_lock<cxx14::mutex> guard(context.mutex);
    while (!context.holder_locked)
      context.condition.wait(guard);
    context.contender_ready = true;
    context.condition.notify_all();
  }

  context.lock.lock();
  context.counter += 1;
  context.lock.unlock();

  holder.join();
  EXPECT_EQ(2, context.counter);
}

TEST(AtomicCompatibility, AtomicRefAddAndLoadRelaxed)
{
  int counter = 0;
  cxx14::atomic_contract::atomic_ref_add(&counter, 1);
  cxx14::atomic_contract::atomic_ref_add(&counter, 2);
  EXPECT_EQ(3, cxx14::atomic_contract::atomic_ref_load_relaxed(&counter));

  EXPECT_EQ(3, cxx14::atomic_contract::atomic_ref_exchange_add(&counter, 4));
  EXPECT_EQ(7, cxx14::atomic_contract::atomic_ref_load_relaxed(&counter));
}

TEST(AtomicCompatibility, AtomicRefFenceAndCompareExchange)
{
  int counter = 5;
  cxx14::atomic_contract::atomic_ref_fence_acq_rel();

  int expected = 5;
  EXPECT_TRUE(cxx14::atomic_contract::atomic_ref_compare_exchange(&counter,
                                                                  expected, 6));
  EXPECT_EQ(6, counter);

  expected = 5;
  EXPECT_FALSE(cxx14::atomic_contract::atomic_ref_compare_exchange(&counter,
                                                                   expected, 7));
  EXPECT_EQ(6, counter);
  EXPECT_EQ(6, expected);

  cxx14::atomic_contract::atomic_ref_fence_acq_rel();
  EXPECT_EQ(6, cxx14::atomic_contract::atomic_ref_load_relaxed(&counter));
}

TEST(AtomicCompatibility, PublicBaseClassIsObservable)
{
  EXPECT_TRUE((cxx14::is_base_of<cxx14::CXX14_ATOMIC_BASE<int>,
                                 cxx14::atomic<int> >::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::CXX14_ATOMIC_BASE<long>,
                                 cxx14::atomic<long> >::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::CXX14_ATOMIC_BASE<unsigned char>,
                                 cxx14::atomic<unsigned char> >::value));

  cxx14::atomic<int> value(41);
  cxx14::CXX14_ATOMIC_BASE<int> *base = &value;
  EXPECT_EQ(41, base->load());
  EXPECT_EQ(41, base->fetch_add(1));
  EXPECT_EQ(42, base->load());
}
