// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TEST_UNIT_CONCURRENCY_SUPPORT_CONCURRENCY_HPP
#define CXX14_TEST_UNIT_CONCURRENCY_SUPPORT_CONCURRENCY_HPP 1

#include <cxx14/concurrency/concurrency.hpp>

namespace cxx14_test
{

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

struct PredicateRef
{
  bool *p;
  explicit PredicateRef(bool &__b) : p(&__b) { }
  bool operator()() const { return *p; }
};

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

struct RetryProbe
{
  int attempts;
  int fail_next;
  int held;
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

}

#endif
