// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

namespace
{

void delayed_set(cxx14::promise<int> *promise, int delay_ms)
{
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(delay_ms));
  promise->set_value(delay_ms * 10);
}

void delayed_notify(cxx14::condition_variable *condition,
                    cxx14::mutex *mutual_exclusion, bool *ready)
{
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(2));
  {
    cxx14::unique_lock<cxx14::mutex> lock(*mutual_exclusion);
    *ready = true;
  }
  condition->notify_one();
}

void delayed_flag(cxx14::atomic<bool> *finished, int delay_ms)
{
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(delay_ms));
  finished->store(true);
}

struct never_ready
{
  bool operator()() const { return false; }
};

struct ready_flag
{
  explicit ready_flag(const bool *ready) : ready(ready) { }
  bool operator()() const { return *ready; }
  const bool *ready;
};

}

TEST(ChronoConcurrencyChain, DurationAliasesFeedThreadSleep)
{
  EXPECT_EQ(1000, cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                    cxx14::chrono::seconds(1)).count());
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
                 cxx14::chrono::milliseconds(1500)).count());

  cxx14::atomic<bool> finished(false);
  cxx14::thread worker(&delayed_flag, &finished, 1);
  worker.join();

  EXPECT_TRUE(finished.load());
  EXPECT_FALSE(worker.joinable());
}

TEST(ChronoConcurrencyChain, FutureWaitForUsesChronoDuration)
{
  cxx14::promise<int> promise;
  cxx14::future<int> result = promise.get_future();

  EXPECT_EQ(cxx14::future_status::timeout,
            result.wait_for(cxx14::chrono::milliseconds(0)));

  cxx14::thread worker(&delayed_set, &promise, 5);
  EXPECT_EQ(cxx14::future_status::ready,
            result.wait_for(cxx14::chrono::seconds(5)));
  EXPECT_EQ(50, result.get());

  worker.join();
}

TEST(ChronoConcurrencyChain, ConditionVariableWaitForTimeoutAndNotification)
{
  cxx14::mutex mutual_exclusion;
  cxx14::condition_variable condition;

  {
    cxx14::unique_lock<cxx14::mutex> lock(mutual_exclusion);
    EXPECT_FALSE(condition.wait_for(lock, cxx14::chrono::milliseconds(1),
                                    never_ready()));
    EXPECT_TRUE(lock.owns_lock());
  }

  bool ready = false;
  cxx14::thread notifier(&delayed_notify, &condition, &mutual_exclusion,
                          &ready);
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutual_exclusion);
    EXPECT_TRUE(condition.wait_for(lock, cxx14::chrono::seconds(10),
                                   ready_flag(&ready)));
    EXPECT_TRUE(ready);
  }
  notifier.join();
  EXPECT_FALSE(notifier.joinable());
}
