// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/std_mutex.h、<mutex>（third_party 只读参考），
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

#ifndef CXX14_CONCURRENCY_MUTEX_HPP
#define CXX14_CONCURRENCY_MUTEX_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <ctime>
#include <exception>

#include <cxx14/concurrency/detail/native_ops_include.hpp>
#include <cxx14/concurrency/detail/callable_invoke_include.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{

class __mutex_base
{
 protected:
  typedef detail::concurrency::native_backend::native_mutex_type
      __native_type;

  __native_type _M_mutex;

#if CXX14_TT_CXX14
  CXX14_DETAIL_CONSTEXPR __mutex_base() CXX14_DETAIL_NOEXCEPT
    : _M_mutex(detail::concurrency::native_backend::mutex_init_value())
  { }

  ~__mutex_base() = default;
#else
  __mutex_base() CXX14_DETAIL_NOEXCEPT
  {
    detail::concurrency::native_backend::mutex_init(&_M_mutex);
  }

  ~__mutex_base() CXX14_DETAIL_NOEXCEPT
  { detail::concurrency::native_backend::mutex_destroy(&_M_mutex); }
#endif

 private:
#if CXX14_TT_CXX11
  __mutex_base(const __mutex_base &) = delete;
  __mutex_base &operator=(const __mutex_base &) = delete;
#else
  __mutex_base(const __mutex_base &);
  __mutex_base &operator=(const __mutex_base &);
#endif
};

class mutex : private __mutex_base
{
 public:
  typedef __native_type *native_handle_type;

#if CXX14_TT_CXX14
  CXX14_DETAIL_CONSTEXPR mutex() CXX14_DETAIL_NOEXCEPT { }
#else
  mutex() CXX14_DETAIL_NOEXCEPT { }
  ~mutex() CXX14_DETAIL_NOEXCEPT { }
#endif

  void
  lock()
  {
    int __e = detail::concurrency::native_mutex_lock(&_M_mutex);

    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() CXX14_DETAIL_NOEXCEPT
  {
    return !detail::concurrency::native_mutex_trylock(&_M_mutex);
  }

  void
  unlock()
  {
    detail::concurrency::native_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
#if CXX14_TT_CXX11
  mutex(const mutex &) = delete;
  mutex &operator=(const mutex &) = delete;
#else
  mutex(const mutex &);
  mutex &operator=(const mutex &);
#endif
};

class __recursive_mutex_base
{
 protected:
  typedef detail::concurrency::native_backend::
      native_recursive_mutex_type __native_type;

  __native_type _M_mutex;

  __recursive_mutex_base()
  {
    detail::concurrency::native_backend::recursive_mutex_init(
      &_M_mutex);
  }

  ~__recursive_mutex_base()
  {
    detail::concurrency::native_backend::recursive_mutex_destroy(
      &_M_mutex);
  }

 private:
  __recursive_mutex_base(const __recursive_mutex_base &);
  __recursive_mutex_base &operator=(const __recursive_mutex_base &);
};

class recursive_mutex : private __recursive_mutex_base
{
 public:
  typedef __native_type *native_handle_type;

  recursive_mutex() CXX14_DETAIL_NOEXCEPT { }
  ~recursive_mutex() CXX14_DETAIL_NOEXCEPT { }

  void
  lock()
  {
    int __e = detail::concurrency::native_recursive_mutex_lock(&_M_mutex);

    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() CXX14_DETAIL_NOEXCEPT
  {
    return !detail::concurrency::native_recursive_mutex_trylock(&_M_mutex);
  }

  void
  unlock()
  {
    detail::concurrency::native_recursive_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  recursive_mutex(const recursive_mutex &);
  recursive_mutex &operator=(const recursive_mutex &);
};

template <typename _Derived>
class __timed_mutex_impl
{
 protected:
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock __wait_for_clock_t;
#else
  typedef chrono::system_clock __wait_for_clock_t;
#endif

  template <typename _Rep, typename _Period>
  bool
  _M_try_lock_for(const chrono::duration<_Rep, _Period> &__rtime)
  {
    const chrono::nanoseconds __rel
      = detail::concurrency::native_backend::to_backend_rel_ns(__rtime);
    if (__rel <= __rel.zero())
      return static_cast<_Derived *>(this)->_M_try_lock_once();
    return static_cast<_Derived *>(this)->_M_timedlock(
      detail::concurrency::native_backend::
	to_backend_deadline_from_now<__wait_for_clock_t>(__rel));
  }

  template <typename _Clock, typename _Duration>
  bool
  _M_try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    return static_cast<_Derived *>(this)->_M_timedlock(__atime);
  }
};

class timed_mutex
  : private __mutex_base, public __timed_mutex_impl<timed_mutex>
{
 public:
  typedef __native_type *native_handle_type;

  timed_mutex() CXX14_DETAIL_NOEXCEPT { }
  ~timed_mutex() CXX14_DETAIL_NOEXCEPT { }

  void
  lock()
  {
    int __e = detail::concurrency::native_mutex_lock(&_M_mutex);

    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() CXX14_DETAIL_NOEXCEPT
  {
    return !detail::concurrency::native_mutex_trylock(&_M_mutex);
  }

  template <class _Rep, class _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rtime)
  { return this->_M_try_lock_for(__rtime); }

  template <class _Clock, class _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  { return this->_M_try_lock_until(__atime); }

  void
  unlock()
  {
    detail::concurrency::native_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  friend class __timed_mutex_impl<timed_mutex>;

  bool
  _M_try_lock_once()
  { return try_lock(); }

  template <typename _Clock, typename _Duration>
  bool
  _M_timedlock(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    return detail::concurrency::native_backend::
      mutex_timedlock_until(&_M_mutex, __atime);
  }

  timed_mutex(const timed_mutex &);
  timed_mutex &operator=(const timed_mutex &);
};

class recursive_timed_mutex
  : private __recursive_mutex_base,
    public __timed_mutex_impl<recursive_timed_mutex>
{
 public:
  typedef __native_type *native_handle_type;

  recursive_timed_mutex() CXX14_DETAIL_NOEXCEPT { }
  ~recursive_timed_mutex() CXX14_DETAIL_NOEXCEPT { }

  void
  lock()
  {
    int __e = detail::concurrency::native_recursive_mutex_lock(&_M_mutex);

    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() CXX14_DETAIL_NOEXCEPT
  {
    return !detail::concurrency::native_recursive_mutex_trylock(&_M_mutex);
  }

  template <class _Rep, class _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rtime)
  { return this->_M_try_lock_for(__rtime); }

  template <class _Clock, class _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  { return this->_M_try_lock_until(__atime); }

  void
  unlock()
  {
    detail::concurrency::native_recursive_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  friend class __timed_mutex_impl<recursive_timed_mutex>;

  bool
  _M_try_lock_once()
  { return try_lock(); }

  template <typename _Clock, typename _Duration>
  bool
  _M_timedlock(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    return detail::concurrency::native_backend::
      recursive_mutex_timedlock_until(&_M_mutex, __atime);
  }

  recursive_timed_mutex(const recursive_timed_mutex &);
  recursive_timed_mutex &operator=(const recursive_timed_mutex &);
};

struct defer_lock_t
{
#if CXX14_TT_CXX11
  explicit defer_lock_t() = default;
#else
  explicit CXX14_DETAIL_CONSTEXPR defer_lock_t() { }
#endif
};

struct try_to_lock_t
{
#if CXX14_TT_CXX11
  explicit try_to_lock_t() = default;
#else
  explicit CXX14_DETAIL_CONSTEXPR try_to_lock_t() { }
#endif
};

struct adopt_lock_t
{
#if CXX14_TT_CXX11
  explicit adopt_lock_t() = default;
#else
  explicit CXX14_DETAIL_CONSTEXPR adopt_lock_t() { }
#endif
};

static const CXX14_DETAIL_CONSTEXPR defer_lock_t defer_lock = defer_lock_t();

static const CXX14_DETAIL_CONSTEXPR try_to_lock_t try_to_lock = try_to_lock_t();

static const CXX14_DETAIL_CONSTEXPR adopt_lock_t adopt_lock = adopt_lock_t();

template <typename _Mutex>
class lock_guard
{
 public:
  typedef _Mutex mutex_type;

  explicit lock_guard(mutex_type &__m) : _M_device(__m)
  { _M_device.lock(); }

  lock_guard(mutex_type &__m, adopt_lock_t) : _M_device(__m)
  { }

  ~lock_guard()
  { _M_device.unlock(); }

 private:
  lock_guard(const lock_guard &);
  lock_guard &operator=(const lock_guard &);

  mutex_type &_M_device;
};

template <typename _Mutex>
class unique_lock
{
 public:
  typedef _Mutex mutex_type;

  unique_lock() CXX14_DETAIL_NOEXCEPT
    : _M_device(0), _M_owns(false)
  { }

  explicit unique_lock(mutex_type &__m)
    : _M_device(&__m), _M_owns(false)
  {
    lock();
    _M_owns = true;
  }

  unique_lock(mutex_type &__m, defer_lock_t) CXX14_DETAIL_NOEXCEPT
    : _M_device(&__m), _M_owns(false)
  { }

  unique_lock(mutex_type &__m, try_to_lock_t)
    : _M_device(&__m), _M_owns(_M_device->try_lock())
  { }

  unique_lock(mutex_type &__m, adopt_lock_t)
    : _M_device(&__m), _M_owns(true)
  {
  }

  template <typename _Clock, typename _Duration>
  unique_lock(mutex_type &__m,
	      const chrono::time_point<_Clock, _Duration> &__atime)
    : _M_device(&__m),
      _M_owns(_M_device->try_lock_until(__atime))
  { }

  template <typename _Rep, typename _Period>
  unique_lock(mutex_type &__m,
	      const chrono::duration<_Rep, _Period> &__rtime)
    : _M_device(&__m),
      _M_owns(_M_device->try_lock_for(__rtime))
  { }

  unique_lock(const cxx14::tag<unique_lock> &__u) CXX14_DETAIL_NOEXCEPT
    : _M_device(__u.get()._M_device), _M_owns(__u.get()._M_owns)
  {
    __u.get()._M_device = 0;
    __u.get()._M_owns = false;
  }

  ~unique_lock()
  {
    if (_M_owns)
      unlock();
  }

  unique_lock &
  operator=(const cxx14::tag<unique_lock> &__u) CXX14_DETAIL_NOEXCEPT
  {
    if (_M_owns)
      unlock();

    unique_lock __tmp(__u);
    swap(__tmp);

    __u.get()._M_device = 0;
    __u.get()._M_owns = false;
    return *this;
  }

  unique_lock &
  operator=(cxx14::rvalue<unique_lock> __u) CXX14_DETAIL_NOEXCEPT
  { return *this = __u.get(); }

  void
  lock()
  {
    if (!_M_device)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    else
      {
	_M_device->lock();
	_M_owns = true;
      }
  }

  bool
  try_lock()
  {
    if (!_M_device)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    else
      {
	_M_owns = _M_device->try_lock();
	return _M_owns;
      }
  }

  template <typename _Clock, typename _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    if (!_M_device)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    else
      {
	_M_owns = _M_device->try_lock_until(__atime);
	return _M_owns;
      }
  }

  template <typename _Rep, typename _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rtime)
  {
    if (!_M_device)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    else
      {
	_M_owns = _M_device->try_lock_for(__rtime);
	return _M_owns;
      }
  }

  void
  unlock()
  {
    if (!_M_owns)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_device)
      {
	_M_device->unlock();
	_M_owns = false;
      }
  }

  void
  swap(unique_lock &__u) CXX14_DETAIL_NOEXCEPT
  {
    mutex_type *__tmp_device = _M_device;
    _M_device = __u._M_device;
    __u._M_device = __tmp_device;
    bool __tmp_owns = _M_owns;
    _M_owns = __u._M_owns;
    __u._M_owns = __tmp_owns;
  }

  mutex_type *
  release() CXX14_DETAIL_NOEXCEPT
  {
    mutex_type *__ret = _M_device;
    _M_device = 0;
    _M_owns = false;
    return __ret;
  }

  bool
  owns_lock() const CXX14_DETAIL_NOEXCEPT
  { return _M_owns; }

  typedef void (unique_lock::*_Bool_type)() const;
  void _Bool_dummy() const CXX14_DETAIL_NOEXCEPT { }
  operator _Bool_type() const CXX14_DETAIL_NOEXCEPT
  { return _M_owns ? &unique_lock::_Bool_dummy : 0; }

  mutex_type *
  mutex() const CXX14_DETAIL_NOEXCEPT
  { return _M_device; }

 private:
  mutex_type *_M_device;
  bool _M_owns;

  unique_lock(const unique_lock &);
  unique_lock &operator=(const unique_lock &);
};

template <typename _Mutex>
inline void
swap(unique_lock<_Mutex> &__x, unique_lock<_Mutex> &__y) CXX14_DETAIL_NOEXCEPT
{ __x.swap(__y); }

template <typename _Lock1, typename _Lock2>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4,
	  typename _Lock5>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4,
	 _Lock5 &__l5)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  if (!__l5.try_lock())
    {
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 4;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4,
	  typename _Lock5, typename _Lock6>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4,
	 _Lock5 &__l5, _Lock6 &__l6)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  if (!__l5.try_lock())
    {
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 4;
    }
  if (!__l6.try_lock())
    {
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 5;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4,
	  typename _Lock5, typename _Lock6, typename _Lock7>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4,
	 _Lock5 &__l5, _Lock6 &__l6, _Lock7 &__l7)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  if (!__l5.try_lock())
    {
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 4;
    }
  if (!__l6.try_lock())
    {
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 5;
    }
  if (!__l7.try_lock())
    {
      __l6.unlock();
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 6;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4,
	  typename _Lock5, typename _Lock6, typename _Lock7, typename _Lock8>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4,
	 _Lock5 &__l5, _Lock6 &__l6, _Lock7 &__l7, _Lock8 &__l8)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  if (!__l5.try_lock())
    {
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 4;
    }
  if (!__l6.try_lock())
    {
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 5;
    }
  if (!__l7.try_lock())
    {
      __l6.unlock();
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 6;
    }
  if (!__l8.try_lock())
    {
      __l7.unlock();
      __l6.unlock();
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 7;
    }
  return -1;
}

template <typename _L1, typename _L2>
inline void
lock(_L1 &__l1, _L2 &__l2)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      if (__l2.try_lock())
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4, typename _L5>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4, _L5 &__l5)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4, __l5);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4, typename _L5,
	  typename _L6>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4, _L5 &__l5, _L6 &__l6)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4, __l5, __l6);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4, typename _L5,
	  typename _L6, typename _L7>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4, _L5 &__l5, _L6 &__l6,
     _L7 &__l7)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4, __l5, __l6, __l7);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4, typename _L5,
	  typename _L6, typename _L7, typename _L8>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4, _L5 &__l5, _L6 &__l6,
     _L7 &__l7, _L8 &__l8)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4, __l5, __l6, __l7, __l8);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

struct once_flag;

namespace __once_detail
{
struct _Callable_base;
inline void _M_run(once_flag &__once, _Callable_base &__callable);
}

struct once_flag
{
 private:
  typedef detail::concurrency::native_mutex_t __native_type;
  __native_type _M_mutex;
  detail::concurrency::native_cond_t _M_cond;
  int _M_state;

#if CXX14_TT_CXX11
  once_flag(const once_flag &) = delete;
  once_flag &operator=(const once_flag &) = delete;
#else
  once_flag(const once_flag &);
  once_flag &operator=(const once_flag &);
#endif

 public:
#if CXX14_TT_CXX14
  CXX14_DETAIL_CONSTEXPR once_flag() CXX14_DETAIL_NOEXCEPT
    : _M_mutex(detail::concurrency::native_backend::mutex_init_value()),
      _M_cond(detail::concurrency::native_backend::cond_init_value()),
      _M_state(0)
  { }

  ~once_flag() = default;
#else
  once_flag() CXX14_DETAIL_NOEXCEPT
    : _M_state(0)
  {
    detail::concurrency::native_backend::mutex_init(&_M_mutex);
    detail::concurrency::native_backend::cond_init(&_M_cond);
  }

  ~once_flag()
  {
    detail::concurrency::native_backend::cond_destroy(&_M_cond);
    detail::concurrency::native_backend::mutex_destroy(&_M_mutex);
  }
#endif

  friend void __once_detail::_M_run(once_flag &__once,
                                    __once_detail::_Callable_base &__callable);

  template <typename _Callable>
  friend void call_once(once_flag &, _Callable);
  template <typename _Callable, typename _A1>
  friend void call_once(once_flag &, _Callable, _A1 &);
  template <typename _Callable, typename _A1, typename _A2>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4, typename _A5>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &,
			_A5 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4, typename _A5, typename _A6>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &,
			_A5 &, _A6 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4, typename _A5, typename _A6, typename _A7>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &,
			_A5 &, _A6 &, _A7 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4, typename _A5, typename _A6, typename _A7,
	    typename _A8>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &,
			_A5 &, _A6 &, _A7 &, _A8 &);
};

namespace __once_detail
{

struct _Callable_base
{
  virtual ~_Callable_base() { }
  virtual void _M_run() = 0;
};

inline void
_M_run(once_flag &__once, _Callable_base &__callable)
{
  detail::concurrency::native_mutex_t *__m = &__once._M_mutex;
  detail::concurrency::native_cond_t *__c = &__once._M_cond;

  detail::concurrency::native_mutex_lock(__m);
  while (__once._M_state == 1)
    detail::concurrency::native_cond_wait(__c, __m);
  if (__once._M_state == 2)
    {
      detail::concurrency::native_mutex_unlock(__m);
      return;
    }
  __once._M_state = 1;
  detail::concurrency::native_mutex_unlock(__m);

  try
    {
      __callable._M_run();
    }
  catch (...)
    {
      detail::concurrency::native_mutex_lock(__m);
      __once._M_state = 0;
      detail::concurrency::native_cond_broadcast(__c);
      detail::concurrency::native_mutex_unlock(__m);
      throw;
    }

  detail::concurrency::native_mutex_lock(__m);
  __once._M_state = 2;
  detail::concurrency::native_cond_broadcast(__c);
  detail::concurrency::native_mutex_unlock(__m);
}

template <typename _Callable>
struct _Call0 : _Callable_base
{
  _Callable _M_f;
  explicit _Call0(const _Callable &__f) : _M_f(__f) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f); }
};

template <typename _Callable, typename _A1>
struct _Call1 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _Call1(const _Callable &__f, _A1 &__a1) : _M_f(__f), _M_a1(__a1) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1); }
};

template <typename _Callable, typename _A1, typename _A2>
struct _Call2 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _Call2(const _Callable &__f, _A1 &__a1, _A2 &__a2)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3>
struct _Call3 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _Call3(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4>
struct _Call4 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _Call4(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5>
struct _Call5 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _A5 &_M_a5;
  _Call5(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
	 _A5 &__a5)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
      _M_a5(__a5) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6>
struct _Call6 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _A5 &_M_a5;
  _A6 &_M_a6;
  _Call6(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
	 _A5 &__a5, _A6 &__a6)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
      _M_a5(__a5), _M_a6(__a6) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE
  { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7>
struct _Call7 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _A5 &_M_a5;
  _A6 &_M_a6;
  _A7 &_M_a7;
  _Call7(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
	 _A5 &__a5, _A6 &__a6, _A7 &__a7)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
      _M_a5(__a5), _M_a6(__a6), _M_a7(__a7) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE
  { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7,
	  typename _A8>
struct _Call8 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _A5 &_M_a5;
  _A6 &_M_a6;
  _A7 &_M_a7;
  _A8 &_M_a8;
  _Call8(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
	 _A5 &__a5, _A6 &__a6, _A7 &__a7, _A8 &__a8)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
      _M_a5(__a5), _M_a6(__a6), _M_a7(__a7), _M_a8(__a8) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE
  { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7, _M_a8); }
};

}

template <typename _Callable>
inline void
call_once(once_flag &__once, _Callable __f)
{
  __once_detail::_Call0<_Callable> __callable(__f);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1)
{
  __once_detail::_Call1<_Callable, _A1> __callable(__f, __a1);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2)
{
  __once_detail::_Call2<_Callable, _A1, _A2> __callable(__f, __a1, __a2);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3)
{
  __once_detail::_Call3<_Callable, _A1, _A2, _A3> __callable(__f, __a1, __a2,
							     __a3);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4)
{
  __once_detail::_Call4<_Callable, _A1, _A2, _A3, _A4> __callable(
    __f, __a1, __a2, __a3, __a4);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4, _A5 &__a5)
{
  __once_detail::_Call5<_Callable, _A1, _A2, _A3, _A4, _A5> __callable(
    __f, __a1, __a2, __a3, __a4, __a5);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4, _A5 &__a5, _A6 &__a6)
{
  __once_detail::_Call6<_Callable, _A1, _A2, _A3, _A4, _A5, _A6> __callable(
    __f, __a1, __a2, __a3, __a4, __a5, __a6);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4, _A5 &__a5, _A6 &__a6, _A7 &__a7)
{
  __once_detail::_Call7<_Callable, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7,
	  typename _A8>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4, _A5 &__a5, _A6 &__a6, _A7 &__a7, _A8 &__a8)
{
  __once_detail::_Call8<_Callable, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1)
{
  __once_detail::_Call1<_Callable, const _A1>
    __callable(__f, __a1);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2)
{
  __once_detail::_Call2<_Callable, const _A1, const _A2>
    __callable(__f, __a1, __a2);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3)
{
  __once_detail::_Call3<_Callable, const _A1, const _A2, const _A3>
    __callable(__f, __a1, __a2, __a3);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4)
{
  __once_detail::_Call4<_Callable, const _A1, const _A2, const _A3, const _A4>
    __callable(__f, __a1, __a2, __a3, __a4);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  __once_detail::_Call5<_Callable, const _A1, const _A2, const _A3, const _A4,
			const _A5>
    __callable(__f, __a1, __a2, __a3, __a4, __a5);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  __once_detail::_Call6<_Callable, const _A1, const _A2, const _A3, const _A4,
			const _A5, const _A6>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
	  const _A7 &__a7)
{
  __once_detail::_Call7<_Callable, const _A1, const _A2, const _A3, const _A4,
			const _A5, const _A6, const _A7>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
	  const _A7 &__a7, const _A8 &__a8)
{
  __once_detail::_Call8<_Callable, const _A1, const _A2, const _A3, const _A4,
			const _A5, const _A6, const _A7, const _A8>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  __once_detail::_M_run(__once, __callable);
}

}

#endif
