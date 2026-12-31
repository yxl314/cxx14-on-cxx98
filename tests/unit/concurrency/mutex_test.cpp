// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <cstddef>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

using cxx14_test::OtherThreadHolds;

template <typename _Mutex>
void check_plain_lock_family(_Mutex &__m)
{
  EXPECT_TRUE(__m.try_lock());
  __m.unlock();
  __m.lock();
  __m.unlock();
  (void) __m.native_handle();
}

}

TEST(Mutex, LockUnlockTryLockAndNativeHandle)
{
  cxx14::mutex m;
  check_plain_lock_family(m);
  EXPECT_TRUE(m.try_lock());
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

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

TEST(RecursiveMutex, RecursiveLockAndTryLock)
{
  cxx14::recursive_mutex m;
  check_plain_lock_family(m);

  m.lock();
  m.lock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
  m.unlock();
  m.unlock();

  {
    OtherThreadHolds<cxx14::recursive_mutex> holder(m);
    EXPECT_FALSE(m.try_lock());
  }
  m.lock();
  m.unlock();
}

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
