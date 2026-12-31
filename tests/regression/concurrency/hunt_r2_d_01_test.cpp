// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include "support/timing_handshake.hpp"

namespace
{

struct CvHugeWait
{
  int kind;

  bool operator()(cxx14::mutex &__m,
                  cxx14::condition_variable &__cv) const
  {
    cxx14::unique_lock<cxx14::mutex> lock(__m);
    cxx14::cv_status status = cxx14::cv_status::timeout;
    if (kind == 0)
      {
        status = __cv.wait_until(
            lock, cxx14::chrono::steady_clock::time_point::max());
      }
    else if (kind == 1)
      {
        status = __cv.wait_until(
            lock, cxx14::chrono::system_clock::time_point::max());
      }
    else if (kind == 2)
      {
        const cxx14::chrono::nanoseconds huge(
            (cxx14::chrono::nanoseconds::max)().count() / 10 * 9);
        status = __cv.wait_until(lock,
                                 cxx14::chrono::steady_clock::now() + huge);
      }
    else if (kind == 3)
      {
        status = __cv.wait_for(lock, (cxx14::chrono::nanoseconds::max)());
      }
    else
      {
        status = __cv.wait_for(lock, cxx14::chrono::hours(3000000));
      }
    return status == cxx14::cv_status::no_timeout && lock.owns_lock();
  }
};

struct CvNotifyAll
{
  void operator()(cxx14::mutex &, cxx14::condition_variable &__cv) const
  {
    __cv.notify_all();
  }
};

void expect_huge_cv_wait(int __kind)
{
  CvHugeWait wait = { __kind };
  const cxx14_test::BoundedTimingOutcome out
      = cxx14_test::run_bounded_timing_wait(wait, CvNotifyAll(), true);
  EXPECT_TRUE(out.entered);
  EXPECT_TRUE(out.released);
  ASSERT_TRUE(out.completed);
  EXPECT_TRUE(out.ok);
  EXPECT_LT(cxx14::chrono::nanoseconds(0), out.elapsed);
  EXPECT_LT(out.elapsed,
            cxx14::chrono::milliseconds(cxx14_test::kTimingCvElapsedBoundMs));
}

struct TimedLockHugeWait
{
  cxx14::timed_mutex *mutex;
  int kind;

  bool operator()(cxx14::mutex &, cxx14::condition_variable &) const
  {
    bool got = false;
    if (kind == 0)
      {
        got = mutex->try_lock_until(
            cxx14::chrono::steady_clock::time_point::max());
      }
    else if (kind == 1)
      {
        got = mutex->try_lock_for((cxx14::chrono::nanoseconds::max)());
      }
    else
      {
        got = mutex->try_lock_for(cxx14::chrono::hours(3000000));
      }
    if (got)
      mutex->unlock();
    return got;
  }
};

struct SharedLockHugeWait
{
  cxx14::shared_timed_mutex *mutex;

  bool operator()(cxx14::mutex &, cxx14::condition_variable &) const
  {
    const bool got = mutex->try_lock_until(
        cxx14::chrono::steady_clock::time_point::max());
    if (got)
      mutex->unlock();
    return got;
  }
};

template <typename _Mutex>
struct LockHolder
{
  _Mutex *mutex;
  cxx14::mutex *gate;
  cxx14::condition_variable *gate_cv;
  bool *held;
  bool *released;

  void operator()() const
  {
    mutex->lock();
    {
      cxx14::unique_lock<cxx14::mutex> lk(*gate);
      *held = true;
      gate_cv->notify_all();
    }
    cxx14::unique_lock<cxx14::mutex> lk(*gate);
    while (!*released)
      gate_cv->wait(lk);
    lk.unlock();
    mutex->unlock();
  }
};

struct HolderRelease
{
  cxx14::mutex *gate;
  cxx14::condition_variable *gate_cv;
  bool *released;

  void operator()(cxx14::mutex &, cxx14::condition_variable &) const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*gate);
    *released = true;
    gate_cv->notify_all();
  }
};

template <typename _WaitCall, typename _Mutex>
bool expect_huge_timed_lock(const _WaitCall &__wait, _Mutex *__mutex)
{
  cxx14::mutex gate;
  cxx14::condition_variable gate_cv;
  bool held = false;
  bool released = false;
  LockHolder<_Mutex> holder = { __mutex, &gate, &gate_cv, &held, &released };
  cxx14::thread holder_thread(holder);
  const bool holder_ready = cxx14_test::timing_flag_bounded(
      gate, held, cxx14_test::kTimingConfirmBoundMs);
  HolderRelease release = { &gate, &gate_cv, &released };
  const cxx14_test::BoundedTimingOutcome out
      = cxx14_test::run_bounded_timing_wait(__wait, release, false);
  {
    cxx14::unique_lock<cxx14::mutex> lk(gate);
    released = true;
    gate_cv.notify_all();
  }
  holder_thread.join();
  EXPECT_TRUE(holder_ready);
  EXPECT_TRUE(out.entered);
  EXPECT_TRUE(out.released);
  EXPECT_TRUE(out.completed);
  EXPECT_TRUE(out.ok);
  if (out.completed)
    {
      EXPECT_LT(out.elapsed,
                cxx14::chrono::milliseconds(cxx14_test::kTimingCvElapsedBoundMs));
    }
  return out.completed;
}

struct PastDeadlineWaits
{
  bool operator()(cxx14::mutex &__m,
                  cxx14::condition_variable &__cv) const
  {
    cxx14::unique_lock<cxx14::mutex> lock(__m);
    const bool t1
        = __cv.wait_until(lock, cxx14::chrono::steady_clock::now()
                                    - cxx14::chrono::seconds(1))
          == cxx14::cv_status::timeout;
    const bool t2
        = __cv.wait_until(lock,
                          cxx14::chrono::steady_clock::time_point::min())
          == cxx14::cv_status::timeout;
    const bool t3
        = __cv.wait_for(lock, cxx14::chrono::nanoseconds(-5))
          == cxx14::cv_status::timeout;
    return t1 && t2 && t3 && lock.owns_lock();
  }
};

struct NoRelease
{
  void operator()(cxx14::mutex &, cxx14::condition_variable &) const { }
};

}

TEST(ConcurrencyRegression, HuntR2D01WaitUntilSteadyMaxWaitsForNotify)
{
  expect_huge_cv_wait(0);
}

TEST(ConcurrencyRegression, HuntR2D01WaitUntilSystemMaxWaitsForNotify)
{
  expect_huge_cv_wait(1);
}

TEST(ConcurrencyRegression, HuntR2D01WaitForHugeDurationsWaitsForNotify)
{
  expect_huge_cv_wait(2);
  expect_huge_cv_wait(3);
  expect_huge_cv_wait(4);
}

TEST(ConcurrencyRegression, HuntR2D01TimedMutexHugeDeadlineAcquiresAfterUnlock)
{
  {
    cxx14::timed_mutex *mutex = new cxx14::timed_mutex();
    TimedLockHugeWait wait = { mutex, 0 };
    const bool completed = expect_huge_timed_lock(wait, mutex);
    if (completed)
      delete mutex;
  }
  {
    cxx14::timed_mutex *mutex = new cxx14::timed_mutex();
    TimedLockHugeWait wait = { mutex, 1 };
    const bool completed = expect_huge_timed_lock(wait, mutex);
    if (completed)
      delete mutex;
  }
  {
    cxx14::timed_mutex *mutex = new cxx14::timed_mutex();
    TimedLockHugeWait wait = { mutex, 2 };
    const bool completed = expect_huge_timed_lock(wait, mutex);
    if (completed)
      delete mutex;
  }
}

TEST(ConcurrencyRegression, HuntR2D01SharedTimedMutexHugeDeadlineAcquires)
{
  cxx14::shared_timed_mutex *mutex = new cxx14::shared_timed_mutex();
  SharedLockHugeWait wait = { mutex };
  const bool completed = expect_huge_timed_lock(wait, mutex);
  if (completed)
    delete mutex;
}

TEST(ConcurrencyRegression, HuntR2D01PastAndNegativeDeadlinesStillTimeOut)
{
  PastDeadlineWaits wait;
  const cxx14_test::BoundedTimingOutcome out
      = cxx14_test::run_bounded_timing_wait(wait, NoRelease(), false);
  EXPECT_TRUE(out.entered);
  EXPECT_TRUE(out.released);
  ASSERT_TRUE(out.completed);
  EXPECT_TRUE(out.ok);
  EXPECT_LT(out.elapsed,
            cxx14::chrono::milliseconds(cxx14_test::kTimingCvElapsedBoundMs));
}
