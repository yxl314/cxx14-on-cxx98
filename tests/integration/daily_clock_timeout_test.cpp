// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（daily 6）：定时 / 超时 / 时钟。
//
// 场景：chrono（duration / duration_cast / time_point / time_point_cast /
// system_clock / steady_clock）+ condition_variable（wait_for / wait_until，
// 谓词版）+ future（wait_for / wait_until）+ atomic（唤醒后计数）。断言时间算术
// 与截断、超时与完成两条路径（确定性握手，不依赖 sleep 精度）、steady_clock
// 单调性（唯一允许的能力宏守卫）。
//
// 确定性：超时路径针对「永不会被通知」的状态（0 相对超时 + 恒假谓词）；完成
// 路径用谓词版 wait_until：通知先于等待时谓词已真、等待先于通知时被 notify
// 唤醒，两种情况都可判，无 lost-wakeup 竞态。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支
// （steady_clock 能力宏守卫是规范允许的唯一例外）。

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

// 工作线程：谓词版 wait_until 等待放行，醒来后原子计数 +1（完成路径）。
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

} // namespace

// CONTRACT: cxx14:1 —— 伞头一次 include 组合全部模块
// CONTRACT: chrono:10 —— duration 的 rep/period 类型
// CONTRACT: chrono:14 —— duration::count 取值
// CONTRACT: chrono:15 —— duration 算术 + - / % 与复合运算
// CONTRACT: chrono:16 —— duration::zero/min/max 静态值
// CONTRACT: chrono:19 —— duration_cast 向零截断
// CONTRACT: chrono:20 —— 标准单位别名（ns/us/ms/s/min/h）
// CONTRACT: chrono:21 —— 自由 operator+/-（不同周期 duration 合成）
// CONTRACT: chrono:23 —— duration/duration 整除
// CONTRACT: chrono:24 —— duration%duration 求余
// CONTRACT: chrono:25 —— duration 跨单位比较（不丢精度）
// CONTRACT: chrono:26 —— time_point 的 clock/duration/rep/period
// CONTRACT: chrono:27 —— time_point 默认构造与 duration 构造
// CONTRACT: chrono:29 —— time_since_epoch()
// CONTRACT: chrono:31 —— time_point::min()/max()
// CONTRACT: chrono:32 —— time_point_cast 截断
// CONTRACT: chrono:33 —— time_point 算术：tp+duration / tp-tp
// CONTRACT: chrono:34 —— time_point 比较
// CONTRACT: chrono:35 —— system_clock::now()/is_steady/time_point
// CONTRACT: chrono:37 —— high_resolution_clock 时钟类型可用
// CONTRACT: chrono:42 —— common_type<duration, duration>
TEST(DailyClockTimeout, DurationAndTimePointArithmetic)
{
  // duration_cast：向零截断（正负两侧）。
  EXPECT_EQ(1000, cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                    cxx14::chrono::seconds(1)).count());
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
                 cxx14::chrono::milliseconds(1999)).count());
  EXPECT_EQ(-1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
                  cxx14::chrono::milliseconds(-1500)).count());
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::microseconds>(
                 cxx14::chrono::nanoseconds(1500)).count());

  // 跨单位比较 + 合成算术：common_type 让不同周期可直接运算。
  EXPECT_TRUE(cxx14::chrono::seconds(1) == cxx14::chrono::milliseconds(1000));
  EXPECT_TRUE(cxx14::chrono::milliseconds(999) < cxx14::chrono::seconds(1));
  EXPECT_EQ(2500, (cxx14::chrono::seconds(2)
                   + cxx14::chrono::milliseconds(500)).count());
  EXPECT_EQ(1500, (cxx14::chrono::milliseconds(2500)
                   - cxx14::chrono::seconds(1)).count());
  EXPECT_EQ(1, cxx14::chrono::seconds(3) / cxx14::chrono::seconds(2));
  EXPECT_EQ(500, (cxx14::chrono::milliseconds(2500)
                  % cxx14::chrono::seconds(1)).count());

  // duration 的 rep/period 公开成员别名。
  EXPECT_TRUE((cxx14::is_same<int, cxx14::chrono::duration<int>::rep>::value));
  EXPECT_EQ(1000, (cxx14::chrono::duration<int, cxx14::milli>::period::den));

  // 跨周期 common_type：seconds 与 milliseconds 的公因子为 milliseconds。
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::milliseconds,
               cxx14::common_type<cxx14::chrono::seconds,
                                  cxx14::chrono::milliseconds>::type>::value));

  // duration 静态极值。
  typedef cxx14::chrono::duration<int> int_seconds;
  EXPECT_EQ(0, int_seconds::zero().count());
  EXPECT_LT(int_seconds::min().count(), 0);
  EXPECT_GT(int_seconds::max().count(), 0);

  // time_point：默认（纪元）构造、加减、差、比较、time_point_cast 截断。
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

  // time_point += duration。
  cxx14::chrono::system_clock::time_point advanced = epoch;
  advanced += cxx14::chrono::milliseconds(1500);
  EXPECT_EQ(1500, cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                    advanced - epoch).count());

  // system_clock / high_resolution_clock 的 now() 与自身差为 0（类型自洽）。
  const cxx14::chrono::system_clock::time_point now =
    cxx14::chrono::system_clock::now();
  EXPECT_EQ(0, (now - now).count());
  EXPECT_FALSE(cxx14::chrono::system_clock::is_steady);
  const cxx14::chrono::high_resolution_clock::time_point high_now =
    cxx14::chrono::high_resolution_clock::now();
  EXPECT_EQ(0, (high_now - high_now).count());
}

// CONTRACT: cxx14:1 —— 伞头组合 chrono/concurrency/atomic
// CONTRACT: concurrency:1 —— 等待线程构造 + join
// CONTRACT: concurrency:5 —— mutex 保护握手标志
// CONTRACT: concurrency:7 —— unique_lock 与条件等待
// CONTRACT: concurrency:11 —— condition_variable wait_for/wait_until（谓词版）
// CONTRACT: concurrency:13 —— cv_status 两态互异
// CONTRACT: concurrency:15 —— future::wait_for/wait_until 状态
// CONTRACT: concurrency:17 —— promise::set_value
// CONTRACT: concurrency:21 —— future_status ready/timeout/deferred 互异
// CONTRACT: chrono:19 —— duration_cast 作为等待参数
// CONTRACT: chrono:27 —— time_point 由 now()+duration 构造
// CONTRACT: chrono:30 —— time_point += duration
// CONTRACT: atomic:A3 —— store/load 跨线程可见（唤醒计数）
// CONTRACT: atomic:A5 —— fetch_add 返回旧值
TEST(DailyClockTimeout, TimedWaitTimeoutAndCompletionHandshake)
{
  // 超时路径：future 永不就绪 -> 0 相对超时/过去截止时刻必然 timeout。
  cxx14::promise<int> never;
  cxx14::future<int> pending = never.get_future();
  EXPECT_EQ(cxx14::future_status::timeout,
            pending.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::future_status::timeout,
            pending.wait_until(cxx14::chrono::system_clock::now()));
  EXPECT_NE(cxx14::future_status::ready, cxx14::future_status::timeout);
  EXPECT_NE(cxx14::future_status::ready, cxx14::future_status::deferred);
  EXPECT_NE(cxx14::future_status::timeout, cxx14::future_status::deferred);

  // 就绪路径：set_value 后 0 超时立即 ready。
  never.set_value(11);
  EXPECT_EQ(cxx14::future_status::ready,
            pending.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(11, pending.get());
  EXPECT_FALSE(pending.valid());

  // condition_variable 超时路径：无通知者 + 恒假谓词 -> 确定返回 false。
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

  // 完成路径：谓词版 wait_until 握手；通知后 worker 原子计数 +1。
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

// CONTRACT: cxx14:1 —— 伞头提供 chrono 全部公开时钟
// CONTRACT: chrono:16 —— duration::zero 与 since_epoch 比较
// CONTRACT: chrono:29 —— time_since_epoch 单调不减
// CONTRACT: chrono:34 —— time_point 比较（<=）
// CONTRACT: chrono:36 —— steady_clock 条件提供（B/C 边界）
// CONTRACT: chrono:39 —— CXX14_CHRONO_HAS_STEADY_CLOCK 公开特性宏
TEST(DailyClockTimeout, SteadyClockIsMonotonicWhenProvided)
{
  // 规范允许的唯一条件编译：公开能力宏的精确守卫形态。
#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
  EXPECT_TRUE(cxx14::chrono::steady_clock::is_steady);

  cxx14::chrono::steady_clock::time_point previous =
    cxx14::chrono::steady_clock::now();
  for (int i = 0; i < 64; ++i)
    {
      const cxx14::chrono::steady_clock::time_point current =
        cxx14::chrono::steady_clock::now();
      EXPECT_TRUE(previous <= current); // 单调不减
      previous = current;
    }
  EXPECT_GE(cxx14::chrono::steady_clock::now().time_since_epoch().count(), 0);
#else
  // 无单调时钟平台：仍验证 system_clock 时间戳自洽（同一时钟源）。
  const cxx14::chrono::system_clock::time_point first =
    cxx14::chrono::system_clock::now();
  const cxx14::chrono::system_clock::time_point second =
    cxx14::chrono::system_clock::now();
  EXPECT_TRUE(first <= second);
#endif
}
