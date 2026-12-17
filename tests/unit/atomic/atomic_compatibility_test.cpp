// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试：公开头内的非标准兼容设施（spinlock / 作用域锁 /
// atomic_contract 引用计数原语）。
//
// 契约来源：docs/test-contract/atomic.md §1.8（A27/A28/A29）与 B5 边界行。
// §1.8 表在门禁解析器里不是可标记的「# 契约行」（类列不是 A/B/C/D），按契约
// 该节是「非 C++14 公开面、行为级验证」；本文件按 B5 边界登记行为证据。
// 只包含公开聚合头 <cxx14/atomic/atomic.hpp> 与 <cxx14/concurrency/concurrency.hpp>
// （线程/mutex/条件变量都来自公开 cxx14 接口，不用系统线程 API）。
// 无平台/编译器分支；并发握手全部由显式条件变量/原子状态驱动，不含 sleep。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/concurrency/concurrency.hpp>

#include "unit/atomic/support_atomic_thread_handshake.hpp"

namespace
{

// spinlock 争用握手：holder 先持锁并发布；main 宣布「即将 lock」后立即 lock
// （此时 holder 仍持锁，必然自旋）；holder 观察到宣布后执行一段确定的宽窗口
// 忙等再解锁，保证竞争者的 test_and_set 至少失败一次（覆盖自旋体），
// 且不依赖任何 sleep 定时。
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
  // 宽忙等窗口（不是 sleep）：让竞争者发起并完成至少一次失败的 test_and_set。
  volatile long spin = 0;
  for (long i = 0; i < 2000000L; ++i)
    spin = spin + i;
  (void)spin;
  context->counter += 1;
  context->lock.unlock();
}

} // namespace

// CONTRACT: atomic:B5 —— spinlock 的 lock/try_lock/unlock 基本协议。
TEST(AtomicCompatibility, SpinlockLockTryLockUnlock)
{
  cxx14::spinlock lock;
  EXPECT_TRUE(lock.try_lock());
  lock.unlock();

  lock.lock();
  EXPECT_FALSE(lock.try_lock()); // 已持有时 try_lock 失败（不可重入）
  lock.unlock();
  EXPECT_TRUE(lock.try_lock());
  lock.unlock();

  lock.lock();
  lock.unlock();
  EXPECT_TRUE(lock.try_lock());
  lock.unlock();
}

// CONTRACT: atomic:B5 —— 作用域锁构造即 lock、析构即 unlock（不可拷贝）。
TEST(AtomicCompatibility, LockGuardLocksAndUnlocks)
{
  cxx14::spinlock lock;
  {
    cxx14::CXX14_ATOMIC_LOCK_GUARD<cxx14::spinlock> guard(lock);
    (void)guard;
    EXPECT_FALSE(lock.try_lock()); // 作用域内处于锁住状态
  }
  EXPECT_TRUE(lock.try_lock()); // 析构释放
  lock.unlock();
}

// CONTRACT: atomic:B5 —— 两线程争用下 spinlock 的互斥性（确定性握手）；
// 同时使 lock() 的自旋体在真实争用下执行（非单线程单次 try 的路径）。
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

  context.lock.lock(); // holder 仍持锁：本线程必然自旋等待
  context.counter += 1;
  context.lock.unlock();

  holder.join();
  EXPECT_EQ(2, context.counter); // 两段临界区互斥，计数不丢
}

// CONTRACT: atomic:B5 —— atomic_contract 的引用计数原语（+1 / 取值）。
TEST(AtomicCompatibility, AtomicRefAddAndLoadRelaxed)
{
  int counter = 0;
  cxx14::atomic_contract::atomic_ref_add(&counter, 1);
  cxx14::atomic_contract::atomic_ref_add(&counter, 2);
  EXPECT_EQ(3, cxx14::atomic_contract::atomic_ref_load_relaxed(&counter));

  EXPECT_EQ(3, cxx14::atomic_contract::atomic_ref_exchange_add(&counter, 4));
  EXPECT_EQ(7, cxx14::atomic_contract::atomic_ref_load_relaxed(&counter));
}

// CONTRACT: atomic:B5 —— 栅栏原语与「非 0 才 CAS」语义。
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

// CONTRACT: atomic:B5 —— 公开基类边界（runtime.csv `atomic-公开基类` 43 行）：
// `CXX14_ATOMIC_BASE<T>` 是 `atomic<T>` 的**公开**实现基类（GCC
// `std::__atomic_base` 对位），`atomic_fetch_*` 自由函数以基类形参拼写；
// 该基类是非标准公开兼容设施（契约 A2/A21），本用例锁定「可观测的公开继承」
// 与「经基类指针调用原子操作」两条边界，防止被静默 detail 化。
TEST(AtomicCompatibility, PublicBaseClassIsObservable)
{
  EXPECT_TRUE((cxx14::is_base_of<cxx14::CXX14_ATOMIC_BASE<int>,
                                 cxx14::atomic<int> >::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::CXX14_ATOMIC_BASE<long>,
                                 cxx14::atomic<long> >::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::CXX14_ATOMIC_BASE<unsigned char>,
                                 cxx14::atomic<unsigned char> >::value));

  cxx14::atomic<int> value(41);
  cxx14::CXX14_ATOMIC_BASE<int> *base = &value; // 公开继承：派生到基类隐式转换
  EXPECT_EQ(41, base->load());
  EXPECT_EQ(41, base->fetch_add(1));
  EXPECT_EQ(42, base->load());
}
