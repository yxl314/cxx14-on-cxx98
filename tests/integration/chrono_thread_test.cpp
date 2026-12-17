// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（四）：chrono + concurrency 的定时 / 等待链。
//
// 依据：README 的两级公开面承诺 + 各模块契约的跨模块可观察语义：
//   * chrono #19 duration_cast、#20 单位别名；
//   * concurrency #3 this_thread::sleep_for、#1 thread、#17 promise、
//     #15 future wait_for、#21 future_status、#7 unique_lock、#11
//     condition_variable wait_for、#5 mutex；
//   * 伞头 cxx14 #1：以上模块经 <cxx14/cxx14.hpp> 一次 include 即组合可用。
//
// 定时断言用「小数延迟 + 大超时」的确定性组合，不依赖真实时钟精度：
// 工作线程先睡极短时间再置值/通知，主线程以秒级上限等待。
//
// 纯 C++98、只 include 伞头、无平台/编译器/语言标准分支。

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

// 谓词形态的 wait_for：即使发生伪唤醒，返回值也是谓词在锁内求值的结果，
// 不依赖「唤醒原因」这一不可控因素。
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

} // namespace

// CONTRACT: cxx14:1
// CONTRACT: chrono:19 —— duration_cast 换算
// CONTRACT: chrono:20 —— 单位别名（seconds / milliseconds）
// CONTRACT: concurrency:3 —— this_thread::sleep_for（chrono duration）
// CONTRACT: concurrency:1 —— thread 构造 + join
// CONTRACT: atomic:A3 —— atomic<bool> store/load 跨线程可见性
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

// CONTRACT: chrono:19 —— duration_cast + duration 等待参数
// CONTRACT: concurrency:17 —— promise::set_value / get_future
// CONTRACT: concurrency:15 —— future::wait_for 相对超时
// CONTRACT: concurrency:21 —— future_status::timeout / ready
// CONTRACT: concurrency:1 —— thread join 后 future 已就绪
TEST(ChronoConcurrencyChain, FutureWaitForUsesChronoDuration)
{
  cxx14::promise<int> promise;
  cxx14::future<int> result = promise.get_future();

  // 工作线程尚未启动：0ms 相对超时确定性为 timeout（不存在竞态）。
  EXPECT_EQ(cxx14::future_status::timeout,
            result.wait_for(cxx14::chrono::milliseconds(0)));

  cxx14::thread worker(&delayed_set, &promise, 5);
  // 秒级上限等待必为 ready（工作线程只睡 5ms）。
  EXPECT_EQ(cxx14::future_status::ready,
            result.wait_for(cxx14::chrono::seconds(5)));
  EXPECT_EQ(50, result.get());

  worker.join();
}

// CONTRACT: chrono:19 —— duration_cast 作为 condition_variable 等待参数
// CONTRACT: concurrency:7 —— unique_lock
// CONTRACT: concurrency:11 —— condition_variable wait_for / notify_one
// CONTRACT: concurrency:1 —— 通知线程 join
TEST(ChronoConcurrencyChain, ConditionVariableWaitForTimeoutAndNotification)
{
  cxx14::mutex mutual_exclusion;
  cxx14::condition_variable condition;

  // 1) 无人通知：短相对超时返回 cv_status::timeout。
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutual_exclusion);
    EXPECT_FALSE(condition.wait_for(lock, cxx14::chrono::milliseconds(1),
                                    never_ready()));
    EXPECT_TRUE(lock.owns_lock());
  }

  // 2) 工作线程先睡 2ms 再通知：秒级上限等待返回 no_timeout。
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
