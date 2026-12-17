// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// mutex 家族单元测试：mutex / recursive_mutex / timed_mutex / recursive_timed_mutex
// 的 lock / try_lock / unlock / try_lock_for / try_lock_until / native_handle。
//
// 契约行：docs/test-contract/concurrency.md #5。
// 竞争场景一律由后台线程确定性地持锁（OtherThreadHolds：先 lock 再发信号），
// 不依赖调度时序，也不用 sleep 计时。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <cstddef>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

using cxx14_test::OtherThreadHolds;

// 通用互斥量行为：同一线程 lock/unlock 后 try_lock 成功，native_handle 可取。
template <typename _Mutex>
void check_plain_lock_family(_Mutex &__m)
{
  EXPECT_TRUE(__m.try_lock());
  __m.unlock();
  __m.lock();
  __m.unlock();
  (void) __m.native_handle();
}

} // namespace

// CONTRACT: concurrency:5
// mutex：lock/unlock、try_lock 成功路径与 native_handle。
TEST(Mutex, LockUnlockTryLockAndNativeHandle)
{
  cxx14::mutex m;
  check_plain_lock_family(m);
  // 未被持有时 try_lock 成功；解锁后可再次获取（同一线程重复 try_lock 的标准语义
  // 对非递归互斥量未定义，不作断言）。
  EXPECT_TRUE(m.try_lock());
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

// CONTRACT: concurrency:5
// mutex：其他线程持有时 try_lock 确定性失败（后台线程先拿到锁再发信号）。
TEST(Mutex, TryLockContendedByOtherThreadFails)
{
  cxx14::mutex m;
  {
    OtherThreadHolds<cxx14::mutex> holder(m);
    EXPECT_FALSE(m.try_lock());
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

// CONTRACT: concurrency:5
// recursive_mutex：可重入；递归次数未归零前其他线程/本线程 try_lock 的语义。
TEST(RecursiveMutex, RecursiveLockAndTryLock)
{
  cxx14::recursive_mutex m;
  check_plain_lock_family(m);

  m.lock();
  m.lock();
  EXPECT_TRUE(m.try_lock());   // 递归同一线程：再次 try_lock 成功
  m.unlock();
  m.unlock();
  m.unlock();

  {
    OtherThreadHolds<cxx14::recursive_mutex> holder(m);
    EXPECT_FALSE(m.try_lock());   // 其他线程持有：本线程 try_lock 失败
  }
  m.lock();
  m.unlock();
}

// CONTRACT: concurrency:5
// timed_mutex：lock/unlock/try_lock/native_handle + try_lock_for(正/零/负 duration)。
TEST(TimedMutex, TryLockForMatrix)
{
  cxx14::timed_mutex m;
  check_plain_lock_family(m);

  {
    OtherThreadHolds<cxx14::timed_mutex> holder(m);
    EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
    EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(0)));
    EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(-5)));
  }
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(0)));
  m.unlock();
}

// CONTRACT: concurrency:5
// timed_mutex：try_lock_until 按传入 Clock 判定；过去时刻立即失败，未来时刻成功。
TEST(TimedMutex, TryLockUntilMatrix)
{
  cxx14::timed_mutex m;
  {
    OtherThreadHolds<cxx14::timed_mutex> holder(m);
    EXPECT_FALSE(m.try_lock_until(cxx14::chrono::steady_clock::now()));
    EXPECT_FALSE(m.try_lock_until(cxx14::chrono::steady_clock::now()
                                  + cxx14::chrono::milliseconds(1)));
  }
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::system_clock::now()
                               + cxx14::chrono::milliseconds(1)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::system_clock::now()));
  m.unlock();
}

// CONTRACT: concurrency:5
// recursive_timed_mutex：可重入 + 定时接口；本线程重入成功，他线程确定性失败。
TEST(RecursiveTimedMutex, RecursiveAndTimedOperations)
{
  cxx14::recursive_timed_mutex m;
  check_plain_lock_family(m);

  m.lock();
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(0)));
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::steady_clock::now()));
  m.unlock();
  m.unlock();
  m.unlock();
  m.unlock();

  {
    OtherThreadHolds<cxx14::recursive_timed_mutex> holder(m);
    EXPECT_FALSE(m.try_lock());
    EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
    EXPECT_FALSE(m.try_lock_until(cxx14::chrono::steady_clock::now()));
  }
  m.lock();
  m.unlock();
}
