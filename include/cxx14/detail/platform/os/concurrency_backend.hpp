// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_CONCURRENCY_CONCURRENCY_BACKEND_HPP
#define CXX14_DETAIL_CONCURRENCY_CONCURRENCY_BACKEND_HPP 1

#include <cstddef>
#include <ctime>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/os/backend.hpp>
#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/chrono/chrono.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

struct concurrency_native_types
{
  typedef ::cxx14::detail::concurrency::__gthread_mutex_t native_mutex_type;
  typedef ::cxx14::detail::concurrency::__gthread_recursive_mutex_t
      native_recursive_mutex_type;
  typedef ::cxx14::detail::concurrency::__gthread_cond_t native_cond_type;
  typedef ::cxx14::detail::concurrency::__gthread_once_t native_once_type;
  typedef ::cxx14::detail::concurrency::__gthread_rwlock_t native_rwlock_type;
  typedef ::cxx14::detail::concurrency::__gthread_t native_thread_type;
  typedef ::cxx14::detail::concurrency::__gthread_key_t native_key_type;
  typedef ::cxx14::detail::concurrency::__gthread_time_t native_time_type;
};

struct concurrency_ops : public concurrency_native_types
{
  static ::cxx14::chrono::nanoseconds
  _M_backend_max_ns ()
  {
    return (::cxx14::chrono::nanoseconds::max) ();
  }

  static ::cxx14::chrono::nanoseconds
  _M_backend_max_room_ns (const ::cxx14::chrono::nanoseconds &__now)
  {
    const ::cxx14::chrono::nanoseconds __max = _M_backend_max_ns ();
    if (__now > __now.zero ())
      return (__max - __now) / 2;
    return __max / 2;
  }

  template<typename _Duration>
  static ::cxx14::chrono::nanoseconds
  to_backend_rel_ns_saturated (const _Duration &__d)
  {
    typedef ::cxx14::chrono::nanoseconds __ns;
    if (__d <= __d.zero ())
      return (__ns::zero) ();
    const long double __approx
	= (long double)__d.count () * (long double)_Duration::period::num
	  / (long double)_Duration::period::den * (long double)1000000000;
    const long double __cap
	= (long double)(__ns::max)().count ();
    if (!(__approx <= __cap - __cap / 1048576.0L))
      return (__ns::max) ();
    return ::cxx14::chrono::duration_cast<__ns> (__d);
  }

  template<typename _Rep, typename _Period>
  static ::cxx14::chrono::nanoseconds
  to_backend_rel_ns (const ::cxx14::chrono::duration<_Rep, _Period> &__rtime)
  {
    return to_backend_rel_ns_saturated (__rtime);
  }

  template<typename _Clock, typename _Duration>
  static ::cxx14::chrono::nanoseconds
  to_backend_rel_ns_until (
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
    typedef ::cxx14::chrono::nanoseconds __ns;
    const typename _Clock::time_point __clock_now = _Clock::now ();
    if (!(__clock_now < __atime))
      return (__ns::zero) ();
    return to_backend_rel_ns_saturated (__atime - __clock_now);
  }

  template<typename _Clock, typename _Rep, typename _Period>
  static typename _Clock::time_point
  to_backend_deadline_from_now (
      const ::cxx14::chrono::duration<_Rep, _Period> &__rtime)
  {
    typedef ::cxx14::chrono::nanoseconds __ns;
    typedef typename _Clock::duration __clock_dur;
    typedef typename _Clock::time_point __time_point;
    const __ns __rel = to_backend_rel_ns (__rtime);
    const __ns __now = ::cxx14::chrono::duration_cast<__ns>(
	_Clock::now ().time_since_epoch ());
    const __ns __room = _M_backend_max_room_ns (__now);
    const __ns __safe = __rel < __room ? __rel : __room;
    return __time_point (
	::cxx14::chrono::duration_cast<__clock_dur> (__now + __safe));
  }

  template<typename _Clock, typename _Duration>
  static ::cxx14::chrono::nanoseconds
  to_backend_abs_ns (const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
    typedef ::cxx14::chrono::nanoseconds __ns;
    const __ns __now = _M_now_realtime_ns ();
    const __ns __rel = to_backend_rel_ns_until (__atime);
    if (__rel <= __rel.zero ())
      return __now;
    const __ns __room = _M_backend_max_room_ns (__now);
    if (__rel > __room)
      return __now + __room;
    return __now + __rel;
  }

  static CXX14_DETAIL_CONSTEXPR native_mutex_type
  mutex_init_value ()
  {
    native_mutex_type __m = CXX14_GTHREAD_MUTEX_INIT;
    return __m;
  }

  static CXX14_DETAIL_CONSTEXPR native_cond_type
  cond_init_value ()
  {
    native_cond_type __c = CXX14_GTHREAD_COND_INIT;
    return __c;
  }

  static void
  mutex_init (native_mutex_type *__m)
  {
    ::cxx14::detail::concurrency::__gthread_mutex_init_function (__m);
  }

  static void
  mutex_destroy (native_mutex_type *__m)
  {
    ::cxx14::detail::concurrency::__gthread_mutex_destroy (__m);
  }

  static void
  recursive_mutex_init (native_recursive_mutex_type *__m)
  {
#if defined(CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION)
    using namespace ::cxx14::detail::concurrency;
    CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION (__m);
    (void) __m;
#elif defined(CXX14_GTHREAD_RECURSIVE_MUTEX_INIT)
    native_recursive_mutex_type __init = CXX14_GTHREAD_RECURSIVE_MUTEX_INIT;
    *__m = __init;
#else
    (void) __m;
#endif
  }

  static void
  recursive_mutex_destroy (native_recursive_mutex_type *__m)
  {
    ::cxx14::detail::concurrency::__gthread_recursive_mutex_destroy (__m);
  }

  static void
  cond_init (native_cond_type *__c)
  {
    ::cxx14::detail::concurrency::__gthread_cond_init_function (__c);
  }

  static void
  cond_destroy (native_cond_type *__c)
  {
    ::cxx14::detail::concurrency::__gthread_cond_destroy (__c);
  }

  template<typename _Clock, typename _Duration>
  static bool
  mutex_timedlock_until (native_mutex_type *__m,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return !::cxx14::detail::concurrency::__gthread_mutex_timedlock (__m,
								     &__ts);
#else
    (void) __atime;
    ::cxx14::detail::concurrency::__gthread_mutex_lock (__m);
    return true;
#endif
  }

  template<typename _Clock, typename _Duration>
  static bool
  recursive_mutex_timedlock_until (native_recursive_mutex_type *__m,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return !::cxx14::detail::concurrency::__gthread_recursive_mutex_timedlock (
	__m, &__ts);
#else
    (void) __atime;
    ::cxx14::detail::concurrency::__gthread_recursive_mutex_lock (__m);
    return true;
#endif
  }

  template<typename _Clock, typename _Duration>
  static bool
  cond_timedwait_until (native_cond_type *__c, native_mutex_type *__m,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return ::cxx14::detail::concurrency::__gthread_cond_timedwait (
	__c, __m, &__ts) == ETIMEDOUT;
#else
    (void) __c;
    (void) __m;
    const ::cxx14::chrono::nanoseconds __abs = to_backend_abs_ns (__atime);
    while (_M_now_realtime_ns () < __abs)
      ::cxx14::detail::concurrency::__gthread_yield ();
    return true;
#endif
  }

  template<typename _Clock, typename _Duration>
  static bool
  rwlock_timedrdlock_until (native_rwlock_type *__r,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
# if CXX14_GTHREAD_HAS_RWLOCK_TIMED
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return !::cxx14::detail::concurrency::__gthread_rwlock_timedrdlock (__r,
									&__ts);
# else
    const ::cxx14::chrono::nanoseconds __abs = to_backend_abs_ns (__atime);
    for (;;)
      {
	if (!::cxx14::detail::concurrency::__gthread_rwlock_tryrdlock (__r))
	  return true;
	if (_M_now_realtime_ns () >= __abs)
	  return false;
	::cxx14::detail::concurrency::__gthread_yield ();
      }
# endif
#else
    (void) __atime;
    return !::cxx14::detail::concurrency::__gthread_rwlock_rdlock (__r);
#endif
  }

  template<typename _Clock, typename _Duration>
  static bool
  rwlock_timedwrlock_until (native_rwlock_type *__r,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
# if CXX14_GTHREAD_HAS_RWLOCK_TIMED
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return !::cxx14::detail::concurrency::__gthread_rwlock_timedwrlock (__r,
									&__ts);
# else
    const ::cxx14::chrono::nanoseconds __abs = to_backend_abs_ns (__atime);
    for (;;)
      {
	if (!::cxx14::detail::concurrency::__gthread_rwlock_trywrlock (__r))
	  return true;
	if (_M_now_realtime_ns () >= __abs)
	  return false;
	::cxx14::detail::concurrency::__gthread_yield ();
      }
# endif
#else
    (void) __atime;
    return !::cxx14::detail::concurrency::__gthread_rwlock_wrlock (__r);
#endif
  }

private:
  static ::cxx14::chrono::nanoseconds
  _M_now_realtime_ns ()
  {
    return ::cxx14::chrono::nanoseconds (backend_clock::now_realtime_ns ());
  }

  template<typename _Time>
  static void
  make_abs_time (_Time *__ts, ::cxx14::chrono::nanoseconds __abs_ns)
  {
    typedef ::cxx14::chrono::nanoseconds::rep __rep;
    const __rep __n = __abs_ns.count ();
    __rep __sec = __n / (__rep)1000000000;
    __rep __rem = __n % (__rep)1000000000;
    if (__rem < 0)
      {
	__rem += (__rep)1000000000;
	--__sec;
      }
    if (sizeof(::std::time_t) < sizeof(__rep))
      {
	const __rep __tmax = static_cast<__rep>(
	    (::std::numeric_limits< ::std::time_t>::max) ());
	if (__sec > __tmax)
	  {
	    __sec = __tmax;
	    __rem = 0;
	  }
      }
    __ts->tv_sec = static_cast< ::std::time_t> (__sec);
    __ts->tv_nsec = static_cast<long> (__rem);
  }
};

template<platform_id P, typename _Enable = void>
struct concurrency_capabilities;

template<typename _Enable>
struct concurrency_capabilities<id_posix, _Enable>
{
  enum
  {
    has_native_at_thread_exit = 1
  };
};

template<typename _Enable>
struct concurrency_capabilities<id_win32, _Enable>
{
  enum
  {
    has_native_at_thread_exit = 1
  };
};

template<typename _Enable>
struct concurrency_capabilities<id_single, _Enable>
{
  enum
  {
    has_native_at_thread_exit = 0
  };
};

typedef ::cxx14::detail::platform::current_platform_backend::concurrency
    current_concurrency_backend;
typedef concurrency_capabilities<CXX14_PLATFORM_ID>
    current_concurrency_capabilities;

}
}
}

#endif
