// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <shared_mutex>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1

#ifndef CXX14_CONCURRENCY_SHARED_MUTEX_HPP
#define CXX14_CONCURRENCY_SHARED_MUTEX_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <ctime>
#include <cerrno>

#include <cxx14/concurrency/detail/native_ops_include.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/concurrency/mutex.hpp>

namespace cxx14
{

namespace __shared_mutex_detail
{

class __shared_mutex_pthread
{
public:
  __shared_mutex_pthread()
  {
    int __ret = detail::concurrency::native_rwlock_init(&_M_rwlock);
    if (__ret == ENOMEM)
      __throw_system_error(int(errc::not_enough_memory));
    else if (__ret == EAGAIN)
      __throw_system_error(int(errc::resource_unavailable_try_again));
    else if (__ret == EPERM)
      __throw_system_error(int(errc::operation_not_permitted));
  }

  ~__shared_mutex_pthread()
  {
    detail::concurrency::native_rwlock_destroy(&_M_rwlock);
  }

  void
  lock()
  {
    int __ret = detail::concurrency::native_rwlock_wrlock(&_M_rwlock);
    if (__ret == EDEADLK)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
  }

  bool
  try_lock()
  {
    int __ret = detail::concurrency::native_rwlock_trywrlock(&_M_rwlock);
    if (__ret == EBUSY)
      return false;
    return true;
  }

  void
  unlock()
  {
    detail::concurrency::native_rwlock_unlock(&_M_rwlock);
  }

  void
  lock_shared()
  {
    int __ret;
    do
      __ret = detail::concurrency::native_rwlock_rdlock(&_M_rwlock);
    while (__ret == EAGAIN);
    if (__ret == EDEADLK)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
  }

  bool
  try_lock_shared()
  {
    int __ret = detail::concurrency::native_rwlock_tryrdlock(&_M_rwlock);
    if (__ret == EBUSY || __ret == EAGAIN)
      return false;
    return true;
  }

  void
  unlock_shared()
  {
    unlock();
  }

protected:
  template <typename _Clock, typename _Duration>
  bool
  _M_timed_wrlock(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    return detail::concurrency::native_backend::
      rwlock_timedwrlock_until(&_M_rwlock, __atime);
  }

  template <typename _Clock, typename _Duration>
  bool
  _M_timed_rdlock(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    return detail::concurrency::native_backend::
      rwlock_timedrdlock_until(&_M_rwlock, __atime);
  }

private:
  __shared_mutex_pthread(const __shared_mutex_pthread &);
  __shared_mutex_pthread &operator=(const __shared_mutex_pthread &);

  detail::concurrency::native_rwlock_t _M_rwlock;
};

}

class shared_timed_mutex
  : private __shared_mutex_detail::__shared_mutex_pthread
{
  typedef __shared_mutex_detail::__shared_mutex_pthread _Base;

#if CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock __wait_for_clock_t;
#else
  typedef chrono::system_clock __wait_for_clock_t;
#endif

public:
  shared_timed_mutex() CXX14_DETAIL_NOEXCEPT { }
  ~shared_timed_mutex() CXX14_DETAIL_NOEXCEPT { }

  void
  lock()
  { _Base::lock(); }

  bool
  try_lock()
  { return _Base::try_lock(); }

  void
  unlock()
  { _Base::unlock(); }

  template <typename _Rep, typename _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rel_time)
  {
    return try_lock_until(detail::concurrency::native_backend::
			      to_backend_deadline_from_now<__wait_for_clock_t>(
				  __rel_time));
  }

  void
  lock_shared()
  { _Base::lock_shared(); }

  bool
  try_lock_shared()
  { return _Base::try_lock_shared(); }

  void
  unlock_shared()
  { _Base::unlock_shared(); }

  template <typename _Rep, typename _Period>
  bool
  try_lock_shared_for(const chrono::duration<_Rep, _Period> &__rel_time)
  {
    return try_lock_shared_until(
	detail::concurrency::native_backend::
	  to_backend_deadline_from_now<__wait_for_clock_t>(__rel_time));
  }

  template <typename _Clock, typename _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  { return _Base::_M_timed_wrlock(__atime); }

  template <typename _Clock, typename _Duration>
  bool
  try_lock_shared_until(const chrono::time_point<_Clock, _Duration> &__atime)
  { return _Base::_M_timed_rdlock(__atime); }

private:
  shared_timed_mutex(const shared_timed_mutex &);
  shared_timed_mutex &operator=(const shared_timed_mutex &);
};

template <typename _Mutex>
class shared_lock
{
public:
  typedef _Mutex mutex_type;

  shared_lock() CXX14_DETAIL_NOEXCEPT
    : _M_pm(0), _M_owns(false)
  { }

  explicit
  shared_lock(mutex_type &__m)
    : _M_pm(&__m), _M_owns(true)
  { __m.lock_shared(); }

  shared_lock(mutex_type &__m, defer_lock_t) CXX14_DETAIL_NOEXCEPT
    : _M_pm(&__m), _M_owns(false)
  { }

  shared_lock(mutex_type &__m, try_to_lock_t)
    : _M_pm(&__m), _M_owns(__m.try_lock_shared())
  { }

  shared_lock(mutex_type &__m, adopt_lock_t)
    : _M_pm(&__m), _M_owns(true)
  { }

  template <typename _Clock, typename _Duration>
  shared_lock(mutex_type &__m,
              const chrono::time_point<_Clock, _Duration> &__abs_time)
    : _M_pm(&__m), _M_owns(__m.try_lock_shared_until(__abs_time))
  { }

  template <typename _Rep, typename _Period>
  shared_lock(mutex_type &__m,
              const chrono::duration<_Rep, _Period> &__rel_time)
    : _M_pm(&__m), _M_owns(__m.try_lock_shared_for(__rel_time))
  { }

  ~shared_lock()
  {
    if (_M_owns && _M_pm != 0)
      _M_pm->unlock_shared();
  }

  shared_lock(const cxx14::tag<shared_lock> &__sl) CXX14_DETAIL_NOEXCEPT
    : _M_pm(__sl.get()._M_pm), _M_owns(__sl.get()._M_owns)
  {
    __sl.get()._M_pm = 0;
    __sl.get()._M_owns = false;
  }

  shared_lock &
  operator=(const cxx14::tag<shared_lock> &__sl) CXX14_DETAIL_NOEXCEPT
  {
    if (_M_owns)
      unlock();

    shared_lock __tmp(__sl);
    swap(__tmp);

    __sl.get()._M_pm = 0;
    __sl.get()._M_owns = false;
    return *this;
  }

  shared_lock &
  operator=(cxx14::rvalue<shared_lock> __sl) CXX14_DETAIL_NOEXCEPT
  { return *this = __sl.get(); }

  void
  lock()
  {
    _M_lockable();
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    __pm->lock_shared();
    _M_owns = true;
  }

  bool
  try_lock()
  {
    _M_lockable();
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    return _M_owns = __pm->try_lock_shared();
  }

  template <typename _Rep, typename _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rel_time)
  {
    _M_lockable();
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    return _M_owns = __pm->try_lock_shared_for(__rel_time);
  }

  template <typename _Clock, typename _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__abs_time)
  {
    _M_lockable();
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    return _M_owns = __pm->try_lock_shared_until(__abs_time);
  }

  void
  unlock()
  {
    if (!_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    __pm->unlock_shared();
    _M_owns = false;
  }

  void
  swap(shared_lock &__u) CXX14_DETAIL_NOEXCEPT
  {
    mutex_type *__tmp_pm = _M_pm;
    _M_pm = __u._M_pm;
    __u._M_pm = __tmp_pm;
    bool __tmp_owns = _M_owns;
    _M_owns = __u._M_owns;
    __u._M_owns = __tmp_owns;
  }

  mutex_type *
  release() CXX14_DETAIL_NOEXCEPT
  {
    mutex_type *__ret = _M_pm;
    _M_pm = 0;
    _M_owns = false;
    return __ret;
  }

  bool
  owns_lock() const CXX14_DETAIL_NOEXCEPT
  { return _M_owns; }

  typedef void (shared_lock::*_Bool_type)() const;
  void _Bool_dummy() const CXX14_DETAIL_NOEXCEPT { }
  operator _Bool_type() const CXX14_DETAIL_NOEXCEPT
  { return _M_owns ? &shared_lock::_Bool_dummy : 0; }

  mutex_type *
  mutex() const CXX14_DETAIL_NOEXCEPT
  { return _M_pm; }

private:
  void
  _M_lockable() const
  {
    if (_M_pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
  }

  mutex_type *_M_pm;
  bool _M_owns;

  shared_lock(const shared_lock &);
  shared_lock &operator=(const shared_lock &);
};

template <typename _Mutex>
inline void
swap(shared_lock<_Mutex> &__x, shared_lock<_Mutex> &__y) CXX14_DETAIL_NOEXCEPT
{ __x.swap(__y); }

}

#endif
