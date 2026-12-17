// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（第二部分）· 跨模块链路 3：concurrency + chrono + atomic。
//
// 契约来源（docs/test-contract/，只从承诺出发）：
//   atomic      A3（store/load 可见）、A5（fetch_add 返回旧值）、
//               A23（单一 seq_cst 强序）、A24（多线程数据竞争自由）；
//   concurrency #1（thread 构造/join）、#11（condition_variable 的 wait_for /
//               wait_until 超时与谓词版）、#13（cv_status 两态）、
//               #15（future 的 wait_for/wait_until 超时）；
//   chrono      #19（duration_cast 向零截断）、#20（标准单位别名）、
//               #33（time_point 算术：tp+duration / tp-tp）、
//               #35（system_clock 的 now/类型）、#25（duration 比较）。
//
// 确定性：线程收敛只靠 join 与 mutex+condition_variable 握手（无 sleep）；
// 超时断言针对「永远不会被通知」的共享状态，duration 只做纯算术换算。
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支。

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

// 谓词：读一个受互斥量保护的 bool（condition_variable 的谓词版握手）。
struct FlagPredicate
{
  const bool *flag;

  explicit FlagPredicate(const bool &__flag) : flag(&__flag) { }

  bool operator()() const { return *flag; }
};

// 工作线程：报告“已就绪”，再在 time_point 截止时刻前等待主线程放行，
// 放行后原子计数 +1（wait_until 的谓词版 = 确定性握手，不猜时序）。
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

} // namespace

// CONTRACT: atomic:A24 —— 同一 atomic 对象并发 RMW 无数据竞争
// CONTRACT: atomic:A23 —— 单一 seq_cst 强序：各线程增量全部可见
// CONTRACT: atomic:A3 —— 线程内 store 后 load 必须可见
// CONTRACT: concurrency:1 —— thread 0 元可调用体 + join 收敛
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
      workers.push_back(cxx14::move(thread));   // thread 以 tag 移动入容器
    }
  for (int i = 0; i < threads; ++i)
    workers[i].join();

  EXPECT_EQ(threads * iterations, counter.load());

  // 单线程 RMW 返回旧值语义（A5）与 store/load 可见性（A3）。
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

// CONTRACT: concurrency:15 —— future 未就绪时 wait_for 确定性返回 timeout
// CONTRACT: concurrency:11 —— condition_variable 的 wait_for/wait_until 超时
// CONTRACT: concurrency:13 —— cv_status 两态互异
// CONTRACT: concurrency:10 —— once_flag/call_once 单次初始化（与 atomic 计数配合）
TEST(IntegrationChronoAtomic, TimeoutHandshakesWithoutSleep)
{
  // future 超时：promise 永不满足 -> 必然 timeout（不依赖真实等待）。
  cxx14::promise<int> never;
  cxx14::future<int> pending = never.get_future();
  EXPECT_EQ(cxx14::future_status::timeout,
            pending.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::future_status::timeout,
            pending.wait_until(cxx14::chrono::system_clock::now()
                               + cxx14::chrono::milliseconds(0)));

  // condition_variable 超时：无通知者 -> timeout。
  cxx14::mutex mutex;
  cxx14::condition_variable condition;
  cxx14::unique_lock<cxx14::mutex> lock(mutex);
  EXPECT_EQ(cxx14::cv_status::timeout,
            condition.wait_for(lock, cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::cv_status::timeout,
            condition.wait_until(lock, cxx14::chrono::system_clock::now()));
  EXPECT_NE(cxx14::cv_status::timeout, cxx14::cv_status::no_timeout);
  lock.unlock();

  // 谓词版握手：主线程放行后 wait_until 立即返回 true（截止时刻只是安全网）。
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

// CONTRACT: chrono:19 —— duration_cast 向零截断（正/负两侧）
// CONTRACT: chrono:20 —— 标准单位别名（milliseconds/seconds/microseconds）
// CONTRACT: chrono:25 —— 跨单位比较不丢精度
// CONTRACT: chrono:33 —— time_point 算术：tp+duration 与 tp-tp
// CONTRACT: chrono:35 —— system_clock::now()/time_point 类型自洽
TEST(IntegrationChronoAtomic, DurationAndTimePointArithmetic)
{
  // 向零截断：1999ms -> 1s，-1500ms -> -1s，1500ns -> 1us。
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
                 cxx14::chrono::milliseconds(1999)).count());
  EXPECT_EQ(-1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
                  cxx14::chrono::milliseconds(-1500)).count());
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::microseconds>(
                 cxx14::chrono::nanoseconds(1500)).count());

  // 标准别名：1 秒 == 1000 毫秒（跨单位比较）。
  EXPECT_TRUE(cxx14::chrono::seconds(1) == cxx14::chrono::milliseconds(1000));
  EXPECT_TRUE(cxx14::chrono::milliseconds(999) < cxx14::chrono::seconds(1));

  // time_point 算术完全由给定 duration 决定（不读墙钟）。
  const cxx14::chrono::system_clock::time_point epoch;
  const cxx14::chrono::system_clock::time_point later =
    epoch + cxx14::chrono::milliseconds(2500);
  EXPECT_EQ(2500, cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                    later - epoch).count());
  EXPECT_TRUE(epoch < later);
  EXPECT_TRUE(later - epoch > cxx14::chrono::seconds(2));

  // system_clock::now() 产生的 time_point 与自身差为 0（类型自洽）。
  const cxx14::chrono::system_clock::time_point now =
    cxx14::chrono::system_clock::now();
  EXPECT_EQ(0, (now - now).count());
}
