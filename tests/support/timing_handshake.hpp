// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TEST_SUPPORT_TIMING_HANDSHAKE_HPP
#define CXX14_TEST_SUPPORT_TIMING_HANDSHAKE_HPP 1

#include <cxx14/concurrency/concurrency.hpp>

namespace cxx14_test
{

enum TimingBounds
{
  kTimingConfirmBoundMs = 5000,
  kTimingNotifyWindowMs = 2000,
  kTimingNotifyIntervalMs = 10,
  kTimingCompletionBoundMs = 15000,
  kTimingCvElapsedBoundMs = 2000,
  kTimingFutureElapsedBoundMs = 5000
};

struct BoundedTimingOutcome
{
  bool entered;
  bool released;
  bool completed;
  bool ok;
  cxx14::chrono::nanoseconds elapsed;

  BoundedTimingOutcome()
    : entered(false), released(false), completed(false), ok(false),
      elapsed(0) { }
};

inline bool
timing_bound_reached(const cxx14::chrono::steady_clock::time_point &__start,
                     long __ms)
{
  return cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
             cxx14::chrono::steady_clock::now() - __start).count() >= __ms;
}

inline bool
timing_flag_bounded(cxx14::mutex &__mutex, bool &__flag, long __bound_ms)
{
  const cxx14::chrono::steady_clock::time_point __start
    = cxx14::chrono::steady_clock::now();
  for (;;)
    {
      bool __cxx14_value = false;
      {
        cxx14::unique_lock<cxx14::mutex> __lk(__mutex);
        __cxx14_value = __flag;
      }
      if (__cxx14_value)
        return true;
      if (timing_bound_reached(__start, __bound_ms))
        return false;
      cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(1));
    }
}

namespace timing_detail
{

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

}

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
      __waiter.detach();
    }
  return timing_result;
}

}

#endif
