// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <ctime>

#include "support/timing_handshake.hpp"

namespace
{

struct FutureHugeWait
{
  cxx14::future<int> *future;
  int kind;

  bool operator()(cxx14::mutex &, cxx14::condition_variable &) const
  {
    cxx14::future_status status = cxx14::future_status::timeout;
    if (kind == 0)
      {
        status = future->wait_for((cxx14::chrono::nanoseconds::max)());
      }
    else if (kind == 1)
      {
        status = future->wait_for(cxx14::chrono::hours(3000000));
      }
    else if (kind == 2)
      {
        const cxx14::chrono::nanoseconds huge(
            (cxx14::chrono::nanoseconds::max)().count() - 1000000000);
        status = future->wait_for(huge);
      }
    else
      {
        status = future->wait_until(
            cxx14::chrono::steady_clock::time_point::max());
      }
    return status == cxx14::future_status::ready;
  }
};

struct PromiseSetValue
{
  cxx14::promise<int> *promise;

  void operator()(cxx14::mutex &, cxx14::condition_variable &) const
  {
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(100));
    promise->set_value(42);
  }
};

void expect_huge_future_wait(int __kind)
{
  cxx14::promise<int> *promise = new cxx14::promise<int>();
  cxx14::future<int> *future
      = new cxx14::future<int>(promise->get_future());
  FutureHugeWait wait = { future, __kind };
  PromiseSetValue set = { promise };
  const cxx14_test::BoundedTimingOutcome out
      = cxx14_test::run_bounded_timing_wait(wait, set, false);
  EXPECT_TRUE(out.entered);
  EXPECT_TRUE(out.released);
  EXPECT_TRUE(out.completed);
  EXPECT_TRUE(out.ok);
  if (out.completed)
    {
      EXPECT_LT(out.elapsed, cxx14::chrono::milliseconds(
                                 cxx14_test::kTimingFutureElapsedBoundMs));
      delete future;
      delete promise;
    }
}

struct FutureSetter
{
  cxx14::promise<int> *promise;

  void operator()() const
  {
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(100));
    promise->set_value(42);
  }
};

struct BusySpinState
{
  cxx14::promise<int> *promise;
  cxx14::future<int> *future;
  cxx14::mutex gate;
  bool entered;
  bool completed;
  bool ready;

  BusySpinState()
    : promise(0), future(0), entered(false), completed(false), ready(false) { }
};

struct BusySpinWaiter
{
  BusySpinState *state;

  void operator()() const
  {
    {
      cxx14::unique_lock<cxx14::mutex> lk(state->gate);
      state->entered = true;
    }
    const cxx14::future_status status
        = state->future->wait_for((cxx14::chrono::nanoseconds::max)());
    {
      cxx14::unique_lock<cxx14::mutex> lk(state->gate);
      state->ready = status == cxx14::future_status::ready;
      state->completed = true;
    }
  }
};

}

TEST(ConcurrencyRegression, HuntR2D02WaitForHugeDurationsReturnsReady)
{
  expect_huge_future_wait(0);
  expect_huge_future_wait(1);
  expect_huge_future_wait(2);
}

TEST(ConcurrencyRegression, HuntR2D02WaitUntilSteadyMaxReturnsReady)
{
  expect_huge_future_wait(3);
}

TEST(ConcurrencyRegression, HuntR2D02HugeWaitForDoesNotBusySpin)
{
  const long wall_ticks_80ms
      = static_cast<long>(CLOCKS_PER_SEC) * 80L / 1000L;
  const ::std::clock_t probe_begin = ::std::clock();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(80));
  const ::std::clock_t probe_end = ::std::clock();
  const bool clock_is_cpu
      = static_cast<long>(probe_end - probe_begin) < wall_ticks_80ms / 2;
  const bool clock_tier_ok = static_cast<long>(CLOCKS_PER_SEC) >= 1000L;
  const bool can_measure_cpu = clock_is_cpu && clock_tier_ok;

  BusySpinState *state = new BusySpinState();
  state->promise = new cxx14::promise<int>();
  state->future = new cxx14::future<int>(state->promise->get_future());
  BusySpinWaiter body = { state };
  cxx14::thread waiter(body);
  const bool entered = cxx14_test::timing_flag_bounded(
      state->gate, state->entered, cxx14_test::kTimingConfirmBoundMs);

  ::std::clock_t cpu_begin = 0;
  ::std::clock_t cpu_end = 0;
  if (can_measure_cpu)
    cpu_begin = ::std::clock();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(300));
  if (can_measure_cpu)
    cpu_end = ::std::clock();

  state->promise->set_value(42);
  const bool completed = cxx14_test::timing_flag_bounded(
      state->gate, state->completed, cxx14_test::kTimingCompletionBoundMs);
  if (completed)
    waiter.join();
  else
    waiter.detach();

  EXPECT_TRUE(entered);
  EXPECT_TRUE(completed);
  if (completed)
    {
      EXPECT_TRUE(state->ready);
      delete state->future;
      delete state->promise;
      delete state;
    }
  if (can_measure_cpu)
    {
      const long spin_threshold = static_cast<long>(CLOCKS_PER_SEC) * 3L / 20L;
      EXPECT_LT(static_cast<long>(cpu_end - cpu_begin), spin_threshold);
    }
}

TEST(ConcurrencyRegression, HuntR2D02PastDeadlinesAndReadyFastPath)
{
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    FutureSetter setter = { &p };
    cxx14::thread t(setter);
    EXPECT_EQ(cxx14::future_status::timeout,
              f.wait_until(cxx14::chrono::steady_clock::now()
                           - cxx14::chrono::seconds(1)));
    EXPECT_EQ(cxx14::future_status::timeout,
              f.wait_until(cxx14::chrono::steady_clock::time_point::min()));
    EXPECT_EQ(cxx14::future_status::timeout,
              f.wait_for(cxx14::chrono::nanoseconds(-5)));
    t.join();
  }
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    p.set_value(7);
    EXPECT_EQ(cxx14::future_status::ready,
              f.wait_for((cxx14::chrono::nanoseconds::max)()));
    EXPECT_EQ(cxx14::future_status::ready,
              f.wait_for(cxx14::chrono::hours(3000000)));
  }
}
