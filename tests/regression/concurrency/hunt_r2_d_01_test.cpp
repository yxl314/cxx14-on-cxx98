// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/concurrency/hunt_r2_d_01_test.cpp
//
// 回归：HUNT-R2-D-01 —— 极值绝对截止时刻在「时钟 → 后端 CLOCK_REALTIME 绝对
// 纳秒」换算里做 `now + 相对量` 时 int64 溢出，回绕成过去的绝对时刻，导致
// wait_until / try_lock_until / wait_for / try_lock_for 立即返回 timeout/false；
// std 语义是在到期前正常阻塞等待（通知/解锁后返回 no_timeout/成功）。
// 修复后极值相对量饱和并钳到后端安全上限（有效无限等待，约 146 年），
// 极小/负相对时长仍立即超时。
//
// 时序脆弱性治理（w13 timing，根因 = 测试自身竞态，不是库缺陷）：
//   旧手势「先创建通知线程，再让等待方取锁」有丢失唤醒窗口：通知方线程可以在
//   等待方进入 wait_until 之前抢到互斥量、置位并 notify_one（此时还没有等待者），
//   随后等待方以 time_point::max()（≈146 年）阻塞 —— ctest -j3 下偶发 299s
//   TIMEOUT（-j1 单跑 3/3 通过 0.6s）。证据：同一手势改用已知正确的
//   std::condition_variable 同样偶发挂死（300 次 6 次 5s 超时）；而库侧在
//   确定性手势下 300/300 通过。现改为 tests/support/timing_handshake.hpp 的
//   有界确定性握手：等待方在独立线程发布「即将阻塞」状态 → 通知方确认后做
//   有界重复 notify_all → 有界轮询兜底等待方返回（超界判红而不挂 ctest）。
//   断言保持原语义强度：极值截止时刻不会立即超时、能被通知唤醒
//   （ok = no_timeout 且 wait 返回后仍持锁），且 0 < 耗时 < 2s。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include "support/timing_handshake.hpp"

namespace
{

// 条件变量极值等待：进入即持锁，wait 返回后仍持锁；ok = no_timeout。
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
        // ① steady_clock::now() + 8e18ns 量级的绝对时刻（可表示、但换算到后端
        //    CLOCK_REALTIME 绝对纳秒时越界）。
        const cxx14::chrono::nanoseconds huge(
            (cxx14::chrono::nanoseconds::max)().count() / 10 * 9);
        status = __cv.wait_until(lock,
                                 cxx14::chrono::steady_clock::now() + huge);
      }
    else if (kind == 3)
      {
        // ② wait_for(nanoseconds::max())：相对量在公开层 now()+rel 处即溢出。
        status = __cv.wait_for(lock, (cxx14::chrono::nanoseconds::max)());
      }
    else
      {
        // ③ wait_for(hours(3000000))：相对量换算成纳秒时越界。
        status = __cv.wait_for(lock, cxx14::chrono::hours(3000000));
      }
    return status == cxx14::cv_status::no_timeout && lock.owns_lock();
  }
};

// 通知方：有界重复 notify_all（见 support/timing_handshake.hpp）。
struct CvNotifyAll
{
  void operator()(cxx14::mutex &, cxx14::condition_variable &__cv) const
  {
    __cv.notify_all();
  }
};

// 断言一个极值等待用例：三阶段握手 + 语义 + 有界耗时。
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

// timed_mutex 极值 try_lock_until / try_lock_for 形态。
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

// shared_timed_mutex 极值 try_lock_until 形态。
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

// 持有锁直到通知方放行：先 lock，再在 gate 保护下发布 held，然后等 released
// 后 unlock（确定性握手，不用 sleep 猜时序）。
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

// 通知方：放行持锁线程（与 CV 形态的 notify_all 同构：唤醒“另一个线程的等待”）。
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

// 在「另一线程持有锁」的确定性前提出发，等待极值截止时刻的 try_lock；返回
// 等待方是否在完成兜底内返回（false 时锁对象必须泄漏，等待方可能仍在使用）。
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
  // 兜底放行 holder：即使上面的确认/通知路径异常，也必须能 join 成功。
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

// 边界另一侧：极小/负相对时长与已过去的绝对时刻（含 time_point::min()，
// 修复前 now() 与它相减即 int64 溢出）仍立即按 timeout 返回，不多等。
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

} // namespace

// REGRESSION: HUNT-R2-D-01
// steady_clock::time_point::max() 作绝对截止时刻：另一线程 notify 后必须返回
// no_timeout（修复前 int64 回绕成过去时刻，立即返回 timeout）。
TEST(ConcurrencyRegression, HuntR2D01WaitUntilSteadyMaxWaitsForNotify)
{
  expect_huge_cv_wait(0);
}

// REGRESSION: HUNT-R2-D-01
// system_clock::time_point::max() 同上（另一个时钟的极值时间点）。
TEST(ConcurrencyRegression, HuntR2D01WaitUntilSystemMaxWaitsForNotify)
{
  expect_huge_cv_wait(1);
}

// REGRESSION: HUNT-R2-D-01
// 超大相对时长（约 146 年量级、nanoseconds::max()）走 wait_for：必须等到
// 通知返回 no_timeout，而不是因 now()+rel 溢出立即 timeout。
TEST(ConcurrencyRegression, HuntR2D01WaitForHugeDurationsWaitsForNotify)
{
  // ① steady_clock::now() + 8e18ns 量级的绝对时刻。
  expect_huge_cv_wait(2);
  // ② wait_for(nanoseconds::max())。
  expect_huge_cv_wait(3);
  // ③ wait_for(hours(3000000))。
  expect_huge_cv_wait(4);
}

// REGRESSION: HUNT-R2-D-01
// timed_mutex::try_lock_until(steady_clock::time_point::max()) / try_lock_for(
// 极值相对量)：另一线程解锁后必须成功取得锁（修复前立即返回 false）。
TEST(ConcurrencyRegression, HuntR2D01TimedMutexHugeDeadlineAcquiresAfterUnlock)
{
  // ① try_lock_until(max())。
  {
    cxx14::timed_mutex *mutex = new cxx14::timed_mutex();
    TimedLockHugeWait wait = { mutex, 0 };
    const bool completed = expect_huge_timed_lock(wait, mutex);
    if (completed)
      delete mutex;
  }
  // ② try_lock_for(nanoseconds::max())。
  {
    cxx14::timed_mutex *mutex = new cxx14::timed_mutex();
    TimedLockHugeWait wait = { mutex, 1 };
    const bool completed = expect_huge_timed_lock(wait, mutex);
    if (completed)
      delete mutex;
  }
  // ③ try_lock_for(hours(3000000))（换算越界形态）。
  {
    cxx14::timed_mutex *mutex = new cxx14::timed_mutex();
    TimedLockHugeWait wait = { mutex, 2 };
    const bool completed = expect_huge_timed_lock(wait, mutex);
    if (completed)
      delete mutex;
  }
}

// REGRESSION: HUNT-R2-D-01
// shared_timed_mutex 的 try_lock_until 走同一后端换算：极值截止时刻在另一线程
// 解锁后必须成功（修复前立即失败）。
TEST(ConcurrencyRegression, HuntR2D01SharedTimedMutexHugeDeadlineAcquires)
{
  cxx14::shared_timed_mutex *mutex = new cxx14::shared_timed_mutex();
  SharedLockHugeWait wait = { mutex };
  const bool completed = expect_huge_timed_lock(wait, mutex);
  if (completed)
    delete mutex;
}

// REGRESSION: HUNT-R2-D-01
// 边界另一侧：极小/负相对时长与已过去的绝对时刻仍立即按 timeout 返回，不多等。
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
