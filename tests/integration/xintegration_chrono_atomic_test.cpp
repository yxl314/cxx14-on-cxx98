// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

namespace
{

struct IncrementWorker
{
  cxx14::atomic<int> *counter;
  int iterations;

  void operator()() const
  {
    for (int i = 0; i < iterations; ++i)
      ++(*counter);
  }
};

struct FlagPredicate
{
  const bool *flag;

  explicit FlagPredicate(const bool &__flag) : flag(&__flag) { }

  bool operator()() const { return *flag; }
};

struct HandshakeWorker
{
  cxx14::mutex *mutex;
  cxx14::condition_variable *condition;
  cxx14::atomic<int> *counter;
  bool *ready;
  bool *go;
  bool *woke;

  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lock(*mutex);
    *ready = true;
    condition->notify_all();

    const cxx14::chrono::system_clock::time_point deadline =
      cxx14::chrono::system_clock::now() + cxx14::chrono::seconds(60);
    *woke = condition->wait_until(lock, deadline, FlagPredicate(*go));
    if (*woke)
      ++(*counter);
  }
};

}

TEST(IntegrationChronoAtomic, AtomicCounterAcrossThreads)
{
  cxx14::atomic<int> counter(0);
  const int threads = 4;
  const int iterations = 2000;

  IncrementWorker worker;
  worker.counter = &counter;
  worker.iterations = iterations;

  cxx14::vector<cxx14::thread> workers;
  for (int i = 0; i < threads; ++i)
    {
      cxx14::thread thread(worker);
      workers.push_back(cxx14::move(thread));
    }
  for (int i = 0; i < threads; ++i)
    workers[i].join();

  EXPECT_EQ(threads * iterations, counter.load());

  cxx14::atomic<int> value(10);
  EXPECT_EQ(10, value.fetch_add(5));
  EXPECT_EQ(15, value.load());
  value.store(7);
  EXPECT_EQ(7, value.load());
  int expected = 7;
  EXPECT_TRUE(value.compare_exchange_strong(expected, 21));
  EXPECT_EQ(21, value.load());
  EXPECT_EQ(21, value.exchange(3));
  EXPECT_EQ(3, value.load());
}

TEST(IntegrationChronoAtomic, TimeoutHandshakesWithoutSleep)
{
  cxx14::promise<int> never;
  cxx14::future<int> pending = never.get_future();
  EXPECT_EQ(cxx14::future_status::timeout,
            pending.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::future_status::timeout,
            pending.wait_until(cxx14::chrono::system_clock::now()
                               + cxx14::chrono::milliseconds(0)));

  cxx14::mutex mutex;
  cxx14::condition_variable condition;
  cxx14::unique_lock<cxx14::mutex> lock(mutex);
  EXPECT_EQ(cxx14::cv_status::timeout,
            condition.wait_for(lock, cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::cv_status::timeout,
            condition.wait_until(lock, cxx14::chrono::system_clock::now()));
  EXPECT_NE(cxx14::cv_status::timeout, cxx14::cv_status::no_timeout);
  lock.unlock();

  cxx14::atomic<int> counter(0);
  bool ready = false;
  bool go = false;
  bool woke = false;

  HandshakeWorker worker;
  worker.mutex = &mutex;
  worker.condition = &condition;
  worker.counter = &counter;
  worker.ready = &ready;
  worker.go = &go;
  worker.woke = &woke;

  cxx14::thread thread(worker);
  {
    cxx14::unique_lock<cxx14::mutex> guard(mutex);
    while (!ready)
      condition.wait(guard);
    go = true;
    condition.notify_all();
  }
  thread.join();

  EXPECT_TRUE(woke);
  EXPECT_EQ(1, counter.load());
}

TEST(IntegrationChronoAtomic, DurationAndTimePointArithmetic)
{
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
                 cxx14::chrono::milliseconds(1999)).count());
  EXPECT_EQ(-1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
                  cxx14::chrono::milliseconds(-1500)).count());
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::microseconds>(
                 cxx14::chrono::nanoseconds(1500)).count());

  EXPECT_TRUE(cxx14::chrono::seconds(1) == cxx14::chrono::milliseconds(1000));
  EXPECT_TRUE(cxx14::chrono::milliseconds(999) < cxx14::chrono::seconds(1));

  const cxx14::chrono::system_clock::time_point epoch;
  const cxx14::chrono::system_clock::time_point later =
    epoch + cxx14::chrono::milliseconds(2500);
  EXPECT_EQ(2500, cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                    later - epoch).count());
  EXPECT_TRUE(epoch < later);
  EXPECT_TRUE(later - epoch > cxx14::chrono::seconds(2));

  const cxx14::chrono::system_clock::time_point now =
    cxx14::chrono::system_clock::now();
  EXPECT_EQ(0, (now - now).count());
}
