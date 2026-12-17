// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// concurrency 单元测试共享辅助头（纯 C++98，只依赖模块聚合头）。
//
// 并发用例一律用 mutex + condition_variable 握手（Latch / Barrier / OtherThreadHolds），
// 禁止用 sleep 猜时序：等待方阻塞在条件变量上，唤醒方持有互斥量改变状态后再 notify，
// 因此任何调度顺序下断言结果都确定。

#ifndef CXX14_TEST_UNIT_CONCURRENCY_SUPPORT_CONCURRENCY_HPP
#define CXX14_TEST_UNIT_CONCURRENCY_SUPPORT_CONCURRENCY_HPP 1

#include <cxx14/concurrency/concurrency.hpp>

namespace cxx14_test
{

// 一次性闩锁：set() 之后 wait() 立即返回；可重复 wait。
class Latch
{
public:
  Latch() : _M_open(false) { }

  void set()
  {
    cxx14::unique_lock<cxx14::mutex> __lk(_M_mutex);
    _M_open = true;
    _M_cv.notify_all();
  }

  void wait()
  {
    cxx14::unique_lock<cxx14::mutex> __lk(_M_mutex);
    while (!_M_open)
      _M_cv.wait(__lk);
  }

  bool is_open()
  {
    cxx14::unique_lock<cxx14::mutex> __lk(_M_mutex);
    return _M_open;
  }

private:
  Latch(const Latch &);
  Latch &operator=(const Latch &);

  cxx14::mutex _M_mutex;
  cxx14::condition_variable _M_cv;
  bool _M_open;
};

// 引用一个 bool 的谓词（把栈上 flag 传给 wait 的谓词重载）。
struct PredicateRef
{
  bool *p;
  explicit PredicateRef(bool &__b) : p(&__b) { }
  bool operator()() const { return *p; }
};

// 多线程起跑栅栏：所有参与者到齐后一起放行（避免创建顺序造成的伪时序）。
class Barrier
{
public:
  explicit Barrier(int __n) : _M_n(__n), _M_count(0) { }

  void arrive_and_wait()
  {
    cxx14::unique_lock<cxx14::mutex> __lk(_M_mutex);
    ++_M_count;
    if (_M_count == _M_n)
      _M_cv.notify_all();
    else
      while (_M_count < _M_n)
        _M_cv.wait(__lk);
  }

private:
  Barrier(const Barrier &);
  Barrier &operator=(const Barrier &);

  cxx14::mutex _M_mutex;
  cxx14::condition_variable _M_cv;
  int _M_n;
  int _M_count;
};

// 让另一个线程持有 _Mutex 直到本对象析构：
// 构造返回时锁确定已被后台线程持有（后台线程在 set(acquired) 前先 lock），
// 因此调用方可以确定性地断言 try_lock()/try_lock_for() 失败。
template <typename _Mutex>
class OtherThreadHolds
{
public:
  explicit OtherThreadHolds(_Mutex &__m)
    : _M_mutex(&__m), _M_acquired(), _M_release(), _M_thread(&_S_hold, this)
  {
    _M_acquired.wait();
  }

  ~OtherThreadHolds()
  {
    _M_release.set();
    _M_thread.join();
  }

private:
  OtherThreadHolds(const OtherThreadHolds &);
  OtherThreadHolds &operator=(const OtherThreadHolds &);

  static void _S_hold(OtherThreadHolds *__self)
  {
    __self->_M_mutex->lock();
    __self->_M_acquired.set();
    __self->_M_release.wait();
    __self->_M_mutex->unlock();
  }

  _Mutex *_M_mutex;
  Latch _M_acquired;
  Latch _M_release;
  cxx14::thread _M_thread;
};

// 可注入失败的 Lockable 探针：try_lock() 在 _M_fail_next 置位时首次必失败，
// 用于确定性地让 cxx14::lock(...) 走「回滚 + 重试」路径（不依赖真实竞争）。
struct RetryProbe
{
  int attempts;      // try_lock 调用次数
  int fail_next;     // 非 0：下一次 try_lock 返回 false
  int held;          // 当前持有次数
  int lock_calls;
  int unlock_calls;

  RetryProbe()
    : attempts(0), fail_next(0), held(0), lock_calls(0), unlock_calls(0)
  { }

  void lock()
  {
    ++lock_calls;
    ++held;
  }

  void unlock()
  {
    ++unlock_calls;
    --held;
  }

  bool try_lock()
  {
    ++attempts;
    if (fail_next != 0)
      {
        fail_next = 0;
        return false;
      }
    ++held;
    return true;
  }
};

// 让另一个线程对 _Mutex 做一次 try_lock 并记录结果：
// 构造返回时结果已确定（失败者不阻塞），用于断言“锁当前已被本线程持有”。
template <typename _Mutex>
class OtherThreadTryLock
{
public:
  explicit OtherThreadTryLock(_Mutex &__m)
    : _M_mutex(&__m), _M_done(), _M_ok(false), _M_thread(&_S_try, this)
  {
    _M_done.wait();
  }

  ~OtherThreadTryLock() { _M_thread.join(); }

  bool got() const { return _M_ok; }

private:
  OtherThreadTryLock(const OtherThreadTryLock &);
  OtherThreadTryLock &operator=(const OtherThreadTryLock &);

  static void _S_try(OtherThreadTryLock *__self)
  {
    __self->_M_ok = __self->_M_mutex->try_lock();
    if (__self->_M_ok)
      __self->_M_mutex->unlock();
    __self->_M_done.set();
  }

  _Mutex *_M_mutex;
  Latch _M_done;
  bool _M_ok;
  cxx14::thread _M_thread;
};

// 计数型任务体（0 元）：进入后先发 entered 信号，再等 release 信号。
struct BlockingTask
{
  Latch *entered;
  Latch *release;

  BlockingTask(Latch &__entered, Latch &__release)
    : entered(&__entered), release(&__release) { }

  void operator()() const
  {
    entered->set();
    release->wait();
  }
};

} // namespace cxx14_test

#endif
