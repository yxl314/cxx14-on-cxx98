// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

namespace
{

struct never_ready
{
  bool operator()() const { return false; }
};

struct go_flag
{
  explicit go_flag(const bool *flag) : flag(flag) { }
  bool operator()() const { return *flag; }
  const bool *flag;
};

struct timed_waiter
{
  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lock(*mutex);
    const cxx14::chrono::system_clock::time_point deadline =
      cxx14::chrono::system_clock::now() + cxx14::chrono::seconds(30);
    *woke = condition->wait_until(lock, deadline, go_flag(go));
    if (*woke)
      ++(*counter);
  }

  cxx14::mutex *mutex;
  cxx14::condition_variable *condition;
  bool *go;
  bool *woke;
  cxx14::atomic<int> *counter;
};

}

TEST(DailyClockTimeout, DurationAndTimePointArithmetic)
{
  EXPECT_EQ(1000, cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                    cxx14::chrono::seconds(1)).count());
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
                 cxx14::chrono::milliseconds(1999)).count());
  EXPECT_EQ(-1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
                  cxx14::chrono::milliseconds(-1500)).count());
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::microseconds>(
                 cxx14::chrono::nanoseconds(1500)).count());

  EXPECT_TRUE(cxx14::chrono::seconds(1) == cxx14::chrono::milliseconds(1000));
  EXPECT_TRUE(cxx14::chrono::milliseconds(999) < cxx14::chrono::seconds(1));
  EXPECT_EQ(2500, (cxx14::chrono::seconds(2)
                   + cxx14::chrono::milliseconds(500)).count());
  EXPECT_EQ(1500, (cxx14::chrono::milliseconds(2500)
                   - cxx14::chrono::seconds(1)).count());
  EXPECT_EQ(1, cxx14::chrono::seconds(3) / cxx14::chrono::seconds(2));
  EXPECT_EQ(500, (cxx14::chrono::milliseconds(2500)
                  % cxx14::chrono::seconds(1)).count());

  EXPECT_TRUE((cxx14::is_same<int, cxx14::chrono::duration<int>::rep>::value));
  EXPECT_EQ(1000, (cxx14::chrono::duration<int, cxx14::milli>::period::den));

  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::milliseconds,
               cxx14::common_type<cxx14::chrono::seconds,
                                  cxx14::chrono::milliseconds>::type>::value));

  typedef cxx14::chrono::duration<int> int_seconds;
  EXPECT_EQ(0, int_seconds::zero().count());
  EXPECT_LT(int_seconds::min().count(), 0);
  EXPECT_GT(int_seconds::max().count(), 0);

  const cxx14::chrono::system_clock::time_point epoch;
  EXPECT_EQ(0, epoch.time_since_epoch().count());
  typedef cxx14::chrono::time_point<cxx14::chrono::system_clock,
                                    cxx14::chrono::milliseconds> milli_point;
  const milli_point explicit_point(cxx14::chrono::milliseconds(1500));
  EXPECT_EQ(1500, explicit_point.time_since_epoch().count());
  const cxx14::chrono::system_clock::time_point later =
    epoch + cxx14::chrono::milliseconds(2500);
  EXPECT_TRUE(epoch < later);
  EXPECT_TRUE(later > epoch);
  EXPECT_EQ(2500, cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                    later - epoch).count());
  EXPECT_EQ(2, cxx14::chrono::time_point_cast<cxx14::chrono::seconds>(later)
                 .time_since_epoch().count());
  EXPECT_TRUE(cxx14::chrono::system_clock::time_point::min()
              < cxx14::chrono::system_clock::time_point::max());
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::system_clock::duration,
               cxx14::chrono::system_clock::time_point::duration>::value));

  cxx14::chrono::system_clock::time_point advanced = epoch;
  advanced += cxx14::chrono::milliseconds(1500);
  EXPECT_EQ(1500, cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                    advanced - epoch).count());

  const cxx14::chrono::system_clock::time_point now =
    cxx14::chrono::system_clock::now();
  EXPECT_EQ(0, (now - now).count());
  EXPECT_FALSE(cxx14::chrono::system_clock::is_steady);
  const cxx14::chrono::high_resolution_clock::time_point high_now =
    cxx14::chrono::high_resolution_clock::now();
  EXPECT_EQ(0, (high_now - high_now).count());
}

TEST(DailyClockTimeout, TimedWaitTimeoutAndCompletionHandshake)
{
  cxx14::promise<int> never;
  cxx14::future<int> pending = never.get_future();
  EXPECT_EQ(cxx14::future_status::timeout,
            pending.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::future_status::timeout,
            pending.wait_until(cxx14::chrono::system_clock::now()));
  EXPECT_NE(cxx14::future_status::ready, cxx14::future_status::timeout);
  EXPECT_NE(cxx14::future_status::ready, cxx14::future_status::deferred);
  EXPECT_NE(cxx14::future_status::timeout, cxx14::future_status::deferred);

  never.set_value(11);
  EXPECT_EQ(cxx14::future_status::ready,
            pending.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(11, pending.get());
  EXPECT_FALSE(pending.valid());

  cxx14::mutex mutex;
  cxx14::condition_variable condition;
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex);
    EXPECT_FALSE(condition.wait_for(lock, cxx14::chrono::milliseconds(0),
                                    never_ready()));
    EXPECT_FALSE(condition.wait_until(lock, cxx14::chrono::system_clock::now(),
                                      never_ready()));
    EXPECT_TRUE(lock.owns_lock());
  }
  EXPECT_NE(cxx14::cv_status::timeout, cxx14::cv_status::no_timeout);

  bool go = false;
  bool woke = false;
  cxx14::atomic<int> counter(0);
  timed_waiter waiter;
  waiter.mutex = &mutex;
  waiter.condition = &condition;
  waiter.go = &go;
  waiter.woke = &woke;
  waiter.counter = &counter;

  cxx14::thread worker(waiter);
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex);
    go = true;
    condition.notify_all();
  }
  worker.join();
  EXPECT_FALSE(worker.joinable());
  EXPECT_TRUE(woke);
  EXPECT_EQ(1, counter.load());
  EXPECT_EQ(1, counter.fetch_add(1));
  EXPECT_EQ(2, counter.load());
}

TEST(DailyClockTimeout, SystemClockTimestampAndComparison)
{
  const cxx14::chrono::system_clock::time_point first =
    cxx14::chrono::system_clock::now();
  EXPECT_NE(0, first.time_since_epoch().count());
  const cxx14::chrono::steady_clock::time_point steady_first =
    cxx14::chrono::steady_clock::now();
  const cxx14::chrono::steady_clock::time_point steady_second =
    cxx14::chrono::steady_clock::now();
  EXPECT_TRUE(steady_first <= steady_second);
  EXPECT_EQ(0, (steady_second - steady_second).count());
}
