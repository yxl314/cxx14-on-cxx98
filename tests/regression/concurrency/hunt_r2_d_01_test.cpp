// tests/regression/concurrency/hunt_r2_d_01_test.cpp
//
// 回归：HUNT-R2-D-01 —— 极值绝对截止时刻在「时钟 → 后端 CLOCK_REALTIME 绝对
// 纳秒」换算里做 `now + 相对量` 时 int64 溢出，回绕成过去的绝对时刻，导致
// wait_until / try_lock_until / wait_for / try_lock_for 立即返回 timeout/false；
// std 语义是在到期前正常阻塞等待（通知/解锁后返回 no_timeout/成功）。
// 修复后极值相对量饱和并钳到后端安全上限（有效无限等待，约 146 年），
// 极小/负相对时长仍立即超时。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。
// 同步一律线程握手：通知方先取得互斥量再 notify，等待方在 wait_until 内部
// 释放锁后通知方才能进入临界区，因此不存在「通知先于等待」的丢失唤醒；
// 长超时/短 sleep 只用于给缺陷实现留出「本该阻塞」的窗口，不参与断言结果。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

namespace
{

// 通知方：等锁（= 等待方已进入 wait_* 并释放锁）→ 置位 → notify_one。
struct NotifyThread
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  bool *notified;

  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lock(*m);
    *notified = true;
    cv->notify_one();
  }
};

// 对 timed_mutex：先占住锁并登记「已持有」，短暂保持后解锁；
// 等待方的 try_lock_until 应阻塞到这次 unlock 后成功。
struct HoldThenUnlockTimed
{
  cxx14::timed_mutex *m;
  cxx14::mutex *gate;
  bool *locked;

  void operator()() const
  {
    m->lock();
    {
      cxx14::lock_guard<cxx14::mutex> guard(*gate);
      *locked = true;
    }
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(100));
    m->unlock();
  }
};

// 同上，针对 shared_timed_mutex 的独占写锁。
struct HoldThenUnlockShared
{
  cxx14::shared_timed_mutex *m;
  cxx14::mutex *gate;
  bool *locked;

  void operator()() const
  {
    m->lock();
    {
      cxx14::lock_guard<cxx14::mutex> guard(*gate);
      *locked = true;
    }
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(100));
    m->unlock();
  }
};

void wait_until_holder_locked(cxx14::mutex &__gate, bool &__locked)
{
  cxx14::unique_lock<cxx14::mutex> lock(__gate);
  while (!__locked)
    {
      lock.unlock();
      cxx14::this_thread::yield();
      lock.lock();
    }
}

} // namespace

// REGRESSION: HUNT-R2-D-01
// steady_clock::time_point::max() 作绝对截止时刻：另一线程 notify 后必须返回
// no_timeout（修复前 int64 回绕成过去时刻，立即返回 timeout）。
TEST(ConcurrencyRegression, HuntR2D01WaitUntilSteadyMaxWaitsForNotify)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool notified = false;
  NotifyThread notifier = { &m, &cv, &notified };
  cxx14::thread t(notifier);
  cxx14::cv_status status = cxx14::cv_status::timeout;
  {
    cxx14::unique_lock<cxx14::mutex> lock(m);
    status = cv.wait_until(
        lock, cxx14::chrono::steady_clock::time_point::max());
    EXPECT_TRUE(lock.owns_lock());
  }
  t.join();
  EXPECT_EQ(cxx14::cv_status::no_timeout, status);
  EXPECT_TRUE(notified);
}

// REGRESSION: HUNT-R2-D-01
// system_clock::time_point::max() 同上（另一个时钟的极值时间点）。
TEST(ConcurrencyRegression, HuntR2D01WaitUntilSystemMaxWaitsForNotify)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool notified = false;
  NotifyThread notifier = { &m, &cv, &notified };
  cxx14::thread t(notifier);
  cxx14::cv_status status = cxx14::cv_status::timeout;
  {
    cxx14::unique_lock<cxx14::mutex> lock(m);
    status = cv.wait_until(
        lock, cxx14::chrono::system_clock::time_point::max());
    EXPECT_TRUE(lock.owns_lock());
  }
  t.join();
  EXPECT_EQ(cxx14::cv_status::no_timeout, status);
  EXPECT_TRUE(notified);
}

// REGRESSION: HUNT-R2-D-01
// 超大相对时长（约 146 年量级、nanoseconds::max()）走 wait_for：必须等到
// 通知返回 no_timeout，而不是因 now()+rel 溢出立即 timeout。
TEST(ConcurrencyRegression, HuntR2D01WaitForHugeDurationsWaitsForNotify)
{
  // ① steady_clock::now() + 8e18ns 量级的绝对时刻（可表示、但换算到后端
  //    CLOCK_REALTIME 绝对纳秒时越界）。
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    bool notified = false;
    NotifyThread notifier = { &m, &cv, &notified };
    cxx14::thread t(notifier);
    cxx14::cv_status status = cxx14::cv_status::timeout;
    {
      cxx14::unique_lock<cxx14::mutex> lock(m);
      // ≈8.3e18ns（> int64 溢出的 ~7.43e18ns 阈值），加在 steady now 上仍在
      // 表示范围内（now 是开机以来的纳秒数）。
      const cxx14::chrono::nanoseconds huge(
          (cxx14::chrono::nanoseconds::max)().count() / 10 * 9);
      status = cv.wait_until(lock, cxx14::chrono::steady_clock::now() + huge);
      EXPECT_TRUE(lock.owns_lock());
    }
    t.join();
    EXPECT_EQ(cxx14::cv_status::no_timeout, status);
    EXPECT_TRUE(notified);
  }
  // ② wait_for(nanoseconds::max())：相对量在公开层 now()+rel 处即溢出。
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    bool notified = false;
    NotifyThread notifier = { &m, &cv, &notified };
    cxx14::thread t(notifier);
    cxx14::cv_status status = cxx14::cv_status::timeout;
    {
      cxx14::unique_lock<cxx14::mutex> lock(m);
      status = cv.wait_for(lock, (cxx14::chrono::nanoseconds::max)());
      EXPECT_TRUE(lock.owns_lock());
    }
    t.join();
    EXPECT_EQ(cxx14::cv_status::no_timeout, status);
    EXPECT_TRUE(notified);
  }
  // ③ wait_for(hours(3000000))：相对量换算成纳秒时越界。
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    bool notified = false;
    NotifyThread notifier = { &m, &cv, &notified };
    cxx14::thread t(notifier);
    cxx14::cv_status status = cxx14::cv_status::timeout;
    {
      cxx14::unique_lock<cxx14::mutex> lock(m);
      status = cv.wait_for(lock, cxx14::chrono::hours(3000000));
      EXPECT_TRUE(lock.owns_lock());
    }
    t.join();
    EXPECT_EQ(cxx14::cv_status::no_timeout, status);
    EXPECT_TRUE(notified);
  }
}

// REGRESSION: HUNT-R2-D-01
// timed_mutex::try_lock_until(steady_clock::time_point::max()) / try_lock_for(
// 极值相对量)：另一线程解锁后必须成功取得锁（修复前立即返回 false）。
TEST(ConcurrencyRegression, HuntR2D01TimedMutexHugeDeadlineAcquiresAfterUnlock)
{
  // ① try_lock_until(max())。
  {
    cxx14::timed_mutex m;
    cxx14::mutex gate;
    bool locked = false;
    HoldThenUnlockTimed body = { &m, &gate, &locked };
    cxx14::thread t(body);
    wait_until_holder_locked(gate, locked);
    const bool got
        = m.try_lock_until(cxx14::chrono::steady_clock::time_point::max());
    if (got)
      m.unlock();
    t.join();
    EXPECT_TRUE(got);
  }
  // ② try_lock_for(nanoseconds::max())。
  {
    cxx14::timed_mutex m;
    cxx14::mutex gate;
    bool locked = false;
    HoldThenUnlockTimed body = { &m, &gate, &locked };
    cxx14::thread t(body);
    wait_until_holder_locked(gate, locked);
    const bool got = m.try_lock_for((cxx14::chrono::nanoseconds::max)());
    if (got)
      m.unlock();
    t.join();
    EXPECT_TRUE(got);
  }
  // ③ try_lock_for(hours(3000000))（换算越界形态）。
  {
    cxx14::timed_mutex m;
    cxx14::mutex gate;
    bool locked = false;
    HoldThenUnlockTimed body = { &m, &gate, &locked };
    cxx14::thread t(body);
    wait_until_holder_locked(gate, locked);
    const bool got = m.try_lock_for(cxx14::chrono::hours(3000000));
    if (got)
      m.unlock();
    t.join();
    EXPECT_TRUE(got);
  }
}

// REGRESSION: HUNT-R2-D-01
// shared_timed_mutex 的 try_lock_until 走同一后端换算：极值截止时刻在另一线程
// 解锁后必须成功（修复前立即失败）。
TEST(ConcurrencyRegression, HuntR2D01SharedTimedMutexHugeDeadlineAcquires)
{
  cxx14::shared_timed_mutex m;
  cxx14::mutex gate;
  bool locked = false;
  HoldThenUnlockShared body = { &m, &gate, &locked };
  cxx14::thread t(body);
  wait_until_holder_locked(gate, locked);
  const bool got
      = m.try_lock_until(cxx14::chrono::steady_clock::time_point::max());
  if (got)
    m.unlock();
  t.join();
  EXPECT_TRUE(got);
}

// REGRESSION: HUNT-R2-D-01
// 边界另一侧：极小/负相对时长与已过去的绝对时刻（含 time_point::min()，
// 修复前 now() 与它相减即 int64 溢出）仍立即按 timeout 返回，不多等。
TEST(ConcurrencyRegression, HuntR2D01PastAndNegativeDeadlinesStillTimeOut)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lock(m);
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_until(lock, cxx14::chrono::steady_clock::now()
                                    - cxx14::chrono::seconds(1)));
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_until(lock, cxx14::chrono::steady_clock::time_point::min()));
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_for(lock, cxx14::chrono::nanoseconds(-5)));
  EXPECT_TRUE(lock.owns_lock());
}
