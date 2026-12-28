// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/gthr-posix.h、bits/gthr.h（third_party 只读参考），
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

#ifndef CXX14_DETAIL_PLATFORM_OS_POSIX_GTHREAD_HPP
#define CXX14_DETAIL_PLATFORM_OS_POSIX_GTHREAD_HPP 1

#include <cstddef>

#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <errno.h>

#include <cxx14/detail/platform/os/posix/clock.hpp>

namespace cxx14
{
namespace detail
{
namespace concurrency
{

typedef pthread_t __gthread_t;
typedef pthread_key_t __gthread_key_t;
typedef pthread_once_t __gthread_once_t;
typedef pthread_mutex_t __gthread_mutex_t;
typedef pthread_mutex_t __gthread_recursive_mutex_t;
typedef pthread_cond_t __gthread_cond_t;
typedef struct timespec __gthread_time_t;

#define CXX14_GTHREAD_ONCE_INIT PTHREAD_ONCE_INIT

#define CXX14_GTHREAD_MUTEX_INIT PTHREAD_MUTEX_INITIALIZER
#define CXX14_GTHREAD_COND_INIT PTHREAD_COND_INITIALIZER

#if defined(PTHREAD_RECURSIVE_MUTEX_INITIALIZER)
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT PTHREAD_RECURSIVE_MUTEX_INITIALIZER
#elif defined(PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP)
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP
#else
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION __gthread_recursive_mutex_init_function
#endif

#define CXX14_GTHRW_(name) name

static inline int
CXX14_PLATFORM_THREAD_ACTIVE_P (void)
{
  return 1;
}

static inline int
__gthread_create (__gthread_t *__threadid, void *(*__func) (void*),
		  void *__args)
{
  return CXX14_GTHRW_(pthread_create) (__threadid, NULL, __func, __args);
}

static inline int
__gthread_join (__gthread_t __threadid, void **__value_ptr)
{
  return CXX14_GTHRW_(pthread_join) (__threadid, __value_ptr);
}

static inline int
__gthread_detach (__gthread_t __threadid)
{
  return CXX14_GTHRW_(pthread_detach) (__threadid);
}

static inline int
__gthread_equal (__gthread_t __t1, __gthread_t __t2)
{
  return CXX14_GTHRW_(pthread_equal) (__t1, __t2);
}

static inline __gthread_t
__gthread_self (void)
{
  return CXX14_GTHRW_(pthread_self) ();
}

static inline int
__gthread_yield (void)
{
  return CXX14_GTHRW_(sched_yield) ();
}

static inline int
__gthread_once (__gthread_once_t *__once, void (*__func) (void))
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_once) (__once, __func);
  else
    return -1;
}

static inline int
__gthread_key_create (__gthread_key_t *__key, void (*__dtor) (void *))
{
  return CXX14_GTHRW_(pthread_key_create) (__key, __dtor);
}

static inline int
__gthread_key_delete (__gthread_key_t __key)
{
  return CXX14_GTHRW_(pthread_key_delete) (__key);
}

static inline void *
__gthread_getspecific (__gthread_key_t __key)
{
  return CXX14_GTHRW_(pthread_getspecific) (__key);
}

static inline int
__gthread_setspecific (__gthread_key_t __key, const void *__ptr)
{
  return CXX14_GTHRW_(pthread_setspecific) (__key, __ptr);
}

static inline void
__gthread_mutex_init_function (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    CXX14_GTHRW_(pthread_mutex_init) (__mutex, NULL);
}

static inline int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_destroy) (__mutex);
  else
    return 0;
}

static inline int
__gthread_mutex_lock (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_lock) (__mutex);
  else
    return 0;
}

static inline int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_trylock) (__mutex);
  else
    return 0;
}

#if !defined(CXX14_GTHREAD_NO_TIMEDLOCK)
# if defined(__APPLE__)
static inline int
__gthread_mutex_timedlock (__gthread_mutex_t *__mutex,
			   const __gthread_time_t *__abs_timeout)
{
  if (!CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return 0;
  const cxx14::detail::platform::posix::clock_rep __deadline
      = cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_sec)
	* cxx14::detail::platform::posix::clock_rep (1000000000)
	+ cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_nsec);
  for (;;)
    {
      int __r = CXX14_GTHRW_(pthread_mutex_trylock) (__mutex);
      if (__r != EBUSY)
	return __r;
      if (cxx14::detail::platform::posix::clock::now_realtime_ns () >= __deadline)
	return ETIMEDOUT;
      struct timespec __nap;
      __nap.tv_sec = 0;
      __nap.tv_nsec = 1000000L;
      nanosleep (&__nap, 0);
    }
}
# else
static inline int
__gthread_mutex_timedlock (__gthread_mutex_t *__mutex,
			   const __gthread_time_t *__abs_timeout)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_timedlock) (__mutex, __abs_timeout);
  else
    return 0;
}
# endif
#endif

static inline int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_unlock) (__mutex);
  else
    return 0;
}

#if !defined( PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP) \
  || defined(_GTHREAD_USE_RECURSIVE_MUTEX_INIT_FUNC)
static inline int
__gthread_recursive_mutex_init_function (__gthread_recursive_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    {
      pthread_mutexattr_t __attr;
      int __r;

      __r = CXX14_GTHRW_(pthread_mutexattr_init) (&__attr);
      if (!__r)
	__r = CXX14_GTHRW_(pthread_mutexattr_settype) (&__attr,
					 PTHREAD_MUTEX_RECURSIVE);
      if (!__r)
	__r = CXX14_GTHRW_(pthread_mutex_init) (__mutex, &__attr);
      if (!__r)
	__r = CXX14_GTHRW_(pthread_mutexattr_destroy) (&__attr);
      return __r;
    }
  return 0;
}
#endif

static inline int
__gthread_recursive_mutex_lock (__gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_mutex_lock (__mutex);
}

static inline int
__gthread_recursive_mutex_trylock (__gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_mutex_trylock (__mutex);
}

#if !defined(CXX14_GTHREAD_NO_TIMEDLOCK)
static inline int
__gthread_recursive_mutex_timedlock (__gthread_recursive_mutex_t *__mutex,
				     const __gthread_time_t *__abs_timeout)
{
  return cxx14::detail::concurrency::__gthread_mutex_timedlock (__mutex, __abs_timeout);
}
#endif

static inline int
__gthread_recursive_mutex_unlock (__gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_mutex_unlock (__mutex);
}

static inline int
__gthread_recursive_mutex_destroy (__gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_mutex_destroy (__mutex);
}

static inline int
__gthread_cond_init_function (__gthread_cond_t *__cond)
{
  return CXX14_GTHRW_(pthread_cond_init) (__cond, 0);
}

static inline int
__gthread_cond_broadcast (__gthread_cond_t *__cond)
{
  return CXX14_GTHRW_(pthread_cond_broadcast) (__cond);
}

static inline int
__gthread_cond_signal (__gthread_cond_t *__cond)
{
  return CXX14_GTHRW_(pthread_cond_signal) (__cond);
}

static inline int
__gthread_cond_wait (__gthread_cond_t *__cond, __gthread_mutex_t *__mutex)
{
  return CXX14_GTHRW_(pthread_cond_wait) (__cond, __mutex);
}

static inline int
__gthread_cond_timedwait (__gthread_cond_t *__cond, __gthread_mutex_t *__mutex,
			  const __gthread_time_t *__abs_timeout)
{
  return CXX14_GTHRW_(pthread_cond_timedwait) (__cond, __mutex, __abs_timeout);
}

static inline int
__gthread_cond_wait_recursive (__gthread_cond_t *__cond,
			       __gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_cond_wait (__cond, __mutex);
}

static inline int
__gthread_cond_destroy (__gthread_cond_t* __cond)
{
  return CXX14_GTHRW_(pthread_cond_destroy) (__cond);
}

typedef pthread_rwlock_t __gthread_rwlock_t;

static inline int
__gthread_rwlock_init (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_init) (__rwlock, NULL);
  return 0;
}

static inline int
__gthread_rwlock_destroy (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_destroy) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_rdlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_rdlock) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_tryrdlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_tryrdlock) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_wrlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_wrlock) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_trywrlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_trywrlock) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_unlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_unlock) (__rwlock);
  return 0;
}

#if defined(__linux__) || defined(__FreeBSD__) \
    || defined(__CYGWIN__) || defined(__MINGW32__)
# define CXX14_GTHREAD_HAS_RWLOCK_TIMED 1

static inline int
__gthread_rwlock_timedrdlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  return CXX14_GTHRW_(pthread_rwlock_timedrdlock) (__rwlock, __abs_timeout);
}

static inline int
__gthread_rwlock_timedwrlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  return CXX14_GTHRW_(pthread_rwlock_timedwrlock) (__rwlock, __abs_timeout);
}
#elif defined(__APPLE__)
# define CXX14_GTHREAD_HAS_RWLOCK_TIMED 1
static inline int
__gthread_rwlock_timedrdlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  const cxx14::detail::platform::posix::clock_rep __deadline
      = cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_sec)
	* cxx14::detail::platform::posix::clock_rep (1000000000)
	+ cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_nsec);
  for (;;)
    {
      int __r = CXX14_GTHRW_(pthread_rwlock_tryrdlock) (__rwlock);
      if (__r != EBUSY)
	return __r;
      if (cxx14::detail::platform::posix::clock::now_realtime_ns () >= __deadline)
	return ETIMEDOUT;
      struct timespec __nap;
      __nap.tv_sec = 0;
      __nap.tv_nsec = 1000000L;
      nanosleep (&__nap, 0);
    }
}

static inline int
__gthread_rwlock_timedwrlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  const cxx14::detail::platform::posix::clock_rep __deadline
      = cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_sec)
	* cxx14::detail::platform::posix::clock_rep (1000000000)
	+ cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_nsec);
  for (;;)
    {
      int __r = CXX14_GTHRW_(pthread_rwlock_trywrlock) (__rwlock);
      if (__r != EBUSY)
	return __r;
      if (cxx14::detail::platform::posix::clock::now_realtime_ns () >= __deadline)
	return ETIMEDOUT;
      struct timespec __nap;
      __nap.tv_sec = 0;
      __nap.tv_nsec = 1000000L;
      nanosleep (&__nap, 0);
    }
}
#else
# define CXX14_GTHREAD_HAS_RWLOCK_TIMED 0
#endif

}
}
}

#undef CXX14_GTHRW_

#endif
