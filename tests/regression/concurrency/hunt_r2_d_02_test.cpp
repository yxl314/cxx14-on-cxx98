// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/concurrency/hunt_r2_d_02_test.cpp
//
// 回归：HUNT-R2-D-02 —— future/shared_future 的 wait_for / wait_until 传入极值
// 相对时长或极远绝对时刻时，内部「相对时长 → 绝对 CLOCK_REALTIME 纳秒」换算
// int64 溢出并回绕成负的绝对时刻，等待后端对无效时刻立即返回（EINVAL）却被
// 当成「值可能已变」，循环再无进展空转：有 setter 时烧满一个核，无 setter 时
// 永不返回（std 语义是正常阻塞，到期/就绪后返回）。
// 修复后相对量饱和并钳到后端安全上限，setter 设置后返回 ready；窗口内无
// setter 时线程阻塞在真实等待原语上（不占 CPU）。
//
// 判定不依赖精确耗时：状态断言为主；唯一的计时判据是「观察窗口内进程 CPU
// 时间 < 宽窗口的一半」——忙等缺陷必然接近占满窗口，修复后趋近 0，阈值两侧
// 各留 2x 以上余量（见 HuntR2D02HugeWaitForDoesNotBusySpin）。
//
// 时序脆弱性治理（w13 timing）：
//   * 极值等待改走 tests/support/timing_handshake.hpp 的有界确定性握手：等待方
//     在独立线程发布「即将阻塞」状态→通知方确认后延迟置值→有界轮询兜底等待方
//     返回（超界判红，不把整机 ctest 拖到 300s TIMEOUT）；
//   * CPU 忙等检测改为「CPU 时钟能力分档 + 宽窗口」：先探测 std::clock() 是否
//     CPU 时间（Windows 的 clock() 是墙钟，不可测即只做语义断言），可测时用
//     300ms 窗口、阈值取窗口一半（150ms），既保留「近 100% CPU 自旋」检出能力，
//     又对调度/覆盖率/高负载噪声留出余量；
//   * 100ms「置值延迟」只是检测窗口（缺陷在 wait 入口换算时才暴露），不参与
//     断言；调度异常时只会降低检出灵敏度，不会造成假失败。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <ctime>

#include "support/timing_handshake.hpp"

namespace
{

// future 极值等待形态（kind 与文件头缺陷形态一一对应）。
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

// 通知方（future 形态）：确认等待方已发布「即将阻塞」后，延迟 100ms 再置值。
struct PromiseSetValue
{
  cxx14::promise<int> *promise;

  void operator()(cxx14::mutex &, cxx14::condition_variable &) const
  {
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(100));
    promise->set_value(42);
  }
};

// 断言一个 future 极值等待用例：三阶段握手 + 语义 + 有界耗时。
// （极值等待本体在独立线程，有界兜底保证实现回归时判红而不是挂死 ctest。）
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
      // 缺陷实现「立即 timeout」由 ok=false 判红；「146 年」由 completed=false
      // （完成兜底 15s）判红。耗时上限与完成兜底拉开 3x，区分明显异常实现。
      EXPECT_LT(out.elapsed, cxx14::chrono::milliseconds(
                                 cxx14_test::kTimingFutureElapsedBoundMs));
      delete future;
      delete promise;
    }
  // 超界时等待方已 detach 且可能仍在访问 promise/future：故意泄漏。
}

// 未来设置方（past-deadline 用例）：短暂让出，随后 set_value。
struct FutureSetter
{
  cxx14::promise<int> *promise;

  void operator()() const
  {
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(100));
    promise->set_value(42);
  }
};

// 无 setter 的忙等检测：等待方在独立线程中调用 wait_for(极值相对量)。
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

} // namespace

// REGRESSION: HUNT-R2-D-02
// future::wait_for(极值相对时长) 在 setter 设置后返回 ready（修复前靠自旋等待，
// 有 setter 时状态正确但烧 CPU，无 setter 时永不返回）。
TEST(ConcurrencyRegression, HuntR2D02WaitForHugeDurationsReturnsReady)
{
  expect_huge_future_wait(0);
  expect_huge_future_wait(1);
  expect_huge_future_wait(2);
}

// REGRESSION: HUNT-R2-D-02
// future::wait_until(steady_clock::time_point::max()) 在 setter 设置后返回 ready。
TEST(ConcurrencyRegression, HuntR2D02WaitUntilSteadyMaxReturnsReady)
{
  expect_huge_future_wait(3);
}

// REGRESSION: HUNT-R2-D-02
// 无 setter 的观察窗口内，wait_for(极值相对时长) 必须阻塞在真实等待原语上，
// 不能占满 CPU 忙等（缺陷实现 ≈ 100% 一个核；修复后 ≈ 0）。
TEST(ConcurrencyRegression, HuntR2D02HugeWaitForDoesNotBusySpin)
{
  // CPU 时钟能力分档：先做一次「无忙线程的睡眠窗口」探测——CPU 时钟（POSIX）
  // 在睡眠期间几乎不前进，墙钟（Windows MSVC/MinGW 的 clock()）会前进 ≈睡眠
  // 时长。不可测时只做语义断言（不引入平台/编译器分支）。
  const long wall_ticks_80ms
      = static_cast<long>(CLOCKS_PER_SEC) * 80L / 1000L;
  const ::std::clock_t probe_begin = ::std::clock();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(80));
  const ::std::clock_t probe_end = ::std::clock();
  const bool clock_is_cpu
      = static_cast<long>(probe_end - probe_begin) < wall_ticks_80ms / 2;
  // 分档：CLOCKS_PER_SEC 过小（<1000）时窗口内 tick 数太少，判据不可靠 → 不测。
  const bool clock_tier_ok = static_cast<long>(CLOCKS_PER_SEC) >= 1000L;
  const bool can_measure_cpu = clock_is_cpu && clock_tier_ok;

  BusySpinState *state = new BusySpinState();
  state->promise = new cxx14::promise<int>();
  state->future = new cxx14::future<int>(state->promise->get_future());
  BusySpinWaiter body = { state };
  cxx14::thread waiter(body);
  const bool entered = cxx14_test::timing_flag_bounded(
      state->gate, state->entered, cxx14_test::kTimingConfirmBoundMs);

  // 观察窗口 300ms：缺陷实现（忙等）在窗口内 CPU ≈ 300ms；修复后（阻塞在真实
  // 等待原语）CPU ≈ 0。判据 = 窗口一半 = CLOCKS_PER_SEC*3/20（POSIX 150ms），
  // 对正常实现留 >10x 余量、对忙等缺陷留 2x 余量。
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

// REGRESSION: HUNT-R2-D-02
// 边界另一侧：已过去的绝对时刻（含 time_point::min()）与负相对时长仍立即
// 返回 timeout；已就绪的 future 对极值相对时长走快速路径返回 ready。
TEST(ConcurrencyRegression, HuntR2D02PastDeadlinesAndReadyFastPath)
{
  // ① 已过去/极小的绝对时刻：必须立即 timeout。setter 在 100ms 后才设置，
  //    修复前把 time_point::min() 与 now 相减溢出成「很远的未来」的实现会一直
  //    等到这次 set 后返回 ready，断言据此失败（不靠挂死判缺陷）。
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
  // ② 已就绪：极值相对时长不应进入等待路径，直接 ready。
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
