// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试共享辅助头：确定性线程握手（禁止 sleep 定时）。
//
// 只使用公开聚合头 <cxx14/concurrency/concurrency.hpp> 的 mutex / condition_variable /
// unique_lock；所有等待都由「对方线程显式置位 + notify」驱动，不含任何时间量。
//
// 提供：
//   * start_gate：N 个线程的起跑门闩（release() 之后同时开跑），用于把并发窗口
//     放在被测操作上而不是线程创建上；
//   * completion_flag：等待方阻塞直到被等待方显式置位（条件变量握手）。

#ifndef CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_THREAD_HANDSHAKE_HPP
#define CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_THREAD_HANDSHAKE_HPP 1

#include <cxx14/concurrency/concurrency.hpp>

namespace atomic_test_support
{

// 起跑门闩：wait() 阻塞到 release() 被调用；release() 之前到达的线程全部挂起。
class start_gate
{
public:
  start_gate() : _M_mutex(), _M_condition(), _M_open(false) { }

  void wait()
  {
    cxx14::unique_lock<cxx14::mutex> lock(_M_mutex);
    while (!_M_open)
      _M_condition.wait(lock);
  }

  void release()
  {
    cxx14::unique_lock<cxx14::mutex> lock(_M_mutex);
    _M_open = true;
    _M_condition.notify_all();
  }

private:
  start_gate(const start_gate &);
  start_gate &operator=(const start_gate &);

  cxx14::mutex _M_mutex;
  cxx14::condition_variable _M_condition;
  bool _M_open;
};

// 一次性完成门闩：完成方 done()，等待方 wait_done()。
class completion_flag
{
public:
  completion_flag() : _M_mutex(), _M_condition(), _M_done(false) { }

  void done()
  {
    cxx14::unique_lock<cxx14::mutex> lock(_M_mutex);
    _M_done = true;
    _M_condition.notify_all();
  }

  void wait_done()
  {
    cxx14::unique_lock<cxx14::mutex> lock(_M_mutex);
    while (!_M_done)
      _M_condition.wait(lock);
  }

private:
  completion_flag(const completion_flag &);
  completion_flag &operator=(const completion_flag &);

  cxx14::mutex _M_mutex;
  cxx14::condition_variable _M_condition;
  bool _M_done;
};

} // namespace atomic_test_support

#endif // CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_THREAD_HANDSHAKE_HPP
