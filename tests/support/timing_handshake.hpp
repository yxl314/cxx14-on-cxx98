// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/support/timing_handshake.hpp
//
// 注意：本文件/测试辅助头中的局部标识符不要使用 MSVC <sal.h> 的 SAL 宏名
// （`__in`/`__out`/`__inout` 等，经 Windows 头链引入后是宏）；w13 的
// `BoundedTimingOutcome __out;` 会在 MSVC /WX 下展开为无声明符类型
// （C4091→C2220→C2059）。变量名统一用 `timing_result` 等普通标识符。
//
// 时序敏感用例的「有界确定性握手」共享辅助（纯 C++98，只依赖模块聚合头）。
//
// 背景：极值截止时刻用例（wait_until(steady_clock::time_point::max())、
// wait_for(nanoseconds::max())、try_lock_until(time_point::max())）的本意是
// 「不会被误判为立即超时，且能被通知唤醒」。若把这种**无上界**等待直接放在
// 测试线程里：
//   * 旧手势「先创建通知线程，再让等待方取锁」存在天然丢失唤醒窗口 ——
//     通知方可在等待方真正进入 wait 之前抢到互斥量并 notify，随后等待方
//     以 time_point::max()（≈146 年）阻塞，整机 ctest 被拖到 300s TIMEOUT
//     （多机集合轮在 ctest -j3 下实观测 299s；-j1 单跑 3/3 通过 0.6s）；
//   * 即使手势正确，实现一旦回归（丢失唤醒/换算错误），测试线程同样会挂死
//     而不是「快速失败」。
//
// 本头提供确定性协议（不削弱被测语义）：
//   1. 等待方在**独立工作线程**中先发布「即将阻塞」状态（互斥量保护）；
//   2. 通知方（调用线程）确认该状态后才执行唤醒动作（notify_all / set_value /
//      放行“持锁线程”）；
//   3. 通知方在有界窗口内**重复通知**（CV 形态），消除「确认 ⇄ 真正阻塞」
//      之间的调度间隙；
//   4. 通知方用有界轮询兜底等待方返回：超界即返回 completed=false（测试据此
//      判红），绝不把进程挂到 ctest 300s TIMEOUT。超界路径 detach 等待方并
//      **故意泄漏**共享状态（等待方可能仍在使用），只在失败路径发生。
//
// 断言强度：调用方仍断言 wait 返回预期状态（no_timeout/ready/取得锁）、
// 0 < elapsed < 有界上限（区分「立即超时」与「146 年」两级缺陷），并把
// entered/released/completed 三个阶段都作为判据 —— 不是恒真弱断言。
//
// 窗口常量取值理由（常量见下）：
//   * kTimingConfirmBoundMs = 5000：确认等待方已启动的兜底，正常亚毫秒；
//   * kTimingNotifyWindowMs = 2000：文档化的「有界重复通知」窗口（每 10ms 一次，
//     >=200 次通知）；实际重复通知一直持续到完成或完成兜底为止（更强，见实现），
//     2s 只是窗口下界；
//   * kTimingCompletionBoundMs = 15000：远大于正常唤醒（亚毫秒~毫秒），又远小于
//     ctest TIMEOUT=300s；
//   * kTimingCvElapsedBoundMs = 2000 / kTimingFutureElapsedBoundMs = 5000：
//     与完成兜底拉开 7.5x / 3x，能区分「等 3s 才返回」的异常实现，而 future
//     形态包含 100ms 的「确认后延迟置值」检测窗口，故上限更宽。

#ifndef CXX14_TEST_SUPPORT_TIMING_HANDSHAKE_HPP
#define CXX14_TEST_SUPPORT_TIMING_HANDSHAKE_HPP 1

#include <cxx14/concurrency/concurrency.hpp>

namespace cxx14_test
{

// 窗口常量：命名枚举（C++98 未命名枚举不能参与模板实参推导/chrono 构造）。
enum TimingBounds
{
  kTimingConfirmBoundMs = 5000,
  kTimingNotifyWindowMs = 2000,
  kTimingNotifyIntervalMs = 10,
  kTimingCompletionBoundMs = 15000,
  kTimingCvElapsedBoundMs = 2000,
  kTimingFutureElapsedBoundMs = 5000
};

// 有界握手结果（等待方三阶段 + 语义判据 + 耗时）。
struct BoundedTimingOutcome
{
  bool entered;      // 等待方已发布「即将阻塞」状态
  bool released;     // 通知方已执行唤醒动作
  bool completed;    // 等待方在完成兜底内返回
  bool ok;           // wait 返回了预期语义（no_timeout / ready / 取得锁）
  cxx14::chrono::nanoseconds elapsed;  // 等待方从进入到返回的耗时

  BoundedTimingOutcome()
    : entered(false), released(false), completed(false), ok(false),
      elapsed(0) { }
};

// 从「已确认进入 / 已进入等待」起算，是否已到达 __ms 毫秒上限。
inline bool
timing_bound_reached(const cxx14::chrono::steady_clock::time_point &__start,
                     long __ms)
{
  return cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
             cxx14::chrono::steady_clock::now() - __start).count() >= __ms;
}

// 有界轮询一个由 __mutex 保护的状态标志（1ms 粒度），到达上界后返回当前值。
inline bool
timing_flag_bounded(cxx14::mutex &__mutex, bool &__flag, long __bound_ms)
{
  const cxx14::chrono::steady_clock::time_point __start
    = cxx14::chrono::steady_clock::now();
  for (;;)
    {
      bool __value = false;
      {
        cxx14::unique_lock<cxx14::mutex> __lk(__mutex);
        __value = __flag;
      }
      if (__value)
        return true;
      if (timing_bound_reached(__start, __bound_ms))
        return false;
      cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(1));
    }
}

namespace timing_detail
{

// 等待线程与通知方共享的状态。堆上分配：超界路径 detach 等待方后不释放
// （等待方可能仍在使用 mutex/condition_variable），只在失败路径泄漏。
struct SharedState
{
  cxx14::mutex mutex;
  cxx14::condition_variable cv;
  bool entered;
  bool completed;
  bool ok;
  cxx14::chrono::nanoseconds elapsed;

  SharedState()
    : entered(false), completed(false), ok(false), elapsed(0) { }
};

// 等待方本体：先发布 entered，再执行真正的（可能无上界的）等待，最后回填结果。
// _WaitCall 契约：bool operator()(cxx14::mutex &, cxx14::condition_variable &) const
//   —— 忽略参数表示该形态不使用条件变量（future / timed_mutex）；
//      返回 true 表示 wait 得到预期语义。
template <typename _WaitCall>
struct WaiterBody
{
  SharedState *state;
  const _WaitCall *wait_call;

  void operator()() const
  {
    {
      cxx14::unique_lock<cxx14::mutex> __lk(state->mutex);
      state->entered = true;
    }
    const cxx14::chrono::steady_clock::time_point __begin
      = cxx14::chrono::steady_clock::now();
    const bool __ok = (*wait_call)(state->mutex, state->cv);
    const cxx14::chrono::nanoseconds __elapsed
      = cxx14::chrono::duration_cast<cxx14::chrono::nanoseconds>(
          cxx14::chrono::steady_clock::now() - __begin);
    {
      cxx14::unique_lock<cxx14::mutex> __lk(state->mutex);
      state->ok = __ok;
      state->elapsed = __elapsed;
      state->completed = true;
    }
  }
};

} // namespace timing_detail

// 执行一次有界确定性握手等待。
// _WaitCall 契约见 timing_detail::WaiterBody；
// _ReleaseCall 契约：void operator()(cxx14::mutex &, cxx14::condition_variable &) const
// 通知方在确认等待方 published entered 之后调用一次；__repeat_release 为 true 时
// （CV notify_all 形态）在完成兜底窗口内每 kTimingNotifyIntervalMs 重复调用，
// 覆盖「确认 ⇄ 真正阻塞」的调度间隙。
template <typename _WaitCall, typename _ReleaseCall>
BoundedTimingOutcome
run_bounded_timing_wait(const _WaitCall &__wait_call,
                        const _ReleaseCall &__release_call,
                        bool __repeat_release)
{
  timing_detail::SharedState *__state = new timing_detail::SharedState();
  timing_detail::WaiterBody<_WaitCall> __body = { __state, &__wait_call };
  cxx14::thread __waiter(__body);
  const cxx14::chrono::steady_clock::time_point __start
    = cxx14::chrono::steady_clock::now();
  BoundedTimingOutcome timing_result;

  // 1) 有界确认等待方已发布「即将阻塞」状态（它随后在 wait 内部原子释放互斥量）。
  for (;;)
    {
      {
        cxx14::unique_lock<cxx14::mutex> __lk(__state->mutex);
        if (__state->entered)
          timing_result.entered = true;
      }
      if (timing_result.entered)
        break;
      if (timing_bound_reached(__start, kTimingConfirmBoundMs))
        break;
      cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(1));
    }

  // 2) 通知方确认后执行唤醒动作；CV 形态在整个完成窗口内重复通知。
  if (timing_result.entered)
    {
      __release_call(__state->mutex, __state->cv);
      timing_result.released = true;
      for (;;)
        {
          bool __done = false;
          {
            cxx14::unique_lock<cxx14::mutex> __lk(__state->mutex);
            __done = __state->completed;
          }
          if (__done)
            break;
          if (timing_bound_reached(__start, kTimingCompletionBoundMs))
            break;
          if (__repeat_release)
            __release_call(__state->mutex, __state->cv);
          cxx14::this_thread::sleep_for(
              cxx14::chrono::milliseconds(kTimingNotifyIntervalMs));
        }
      {
        cxx14::unique_lock<cxx14::mutex> __lk(__state->mutex);
        timing_result.completed = __state->completed;
        timing_result.ok = __state->ok;
        timing_result.elapsed = __state->elapsed;
      }
    }

  if (timing_result.completed)
    {
      __waiter.join();
      delete __state;
    }
  else
    {
      // 实现回归/丢失唤醒：不在测试线程上无限等待。detach 后状态故意泄漏
      // （等待方可能仍在访问 mutex/cv）——只在失败路径发生。
      __waiter.detach();
    }
  return timing_result;
}

} // namespace cxx14_test

#endif // CXX14_TEST_SUPPORT_TIMING_HANDSHAKE_HPP
