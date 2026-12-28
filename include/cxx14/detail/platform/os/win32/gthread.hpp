// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_OS_WIN32_GTHREAD_HPP
#define CXX14_DETAIL_PLATFORM_OS_WIN32_GTHREAD_HPP 1

#if !defined(_WIN32) || defined(__CYGWIN__)
# error "cxx14/detail/platform/os/win32/gthread.hpp: 仅适用于 Windows（MSVC 等无 pthread 的工具链）；其它平台请走 os/posix 或 os/single 后端"
#endif

#ifndef WIN32_LEAN_AND_MEAN
# define WIN32_LEAN_AND_MEAN 1
# define CXX14_WIN32_UNDEF_LEAN_AND_MEAN 1
#endif
#ifndef NOMINMAX
# define NOMINMAX 1
# define CXX14_WIN32_UNDEF_NOMINMAX 1
#endif
#include <windows.h>
#include <process.h>
#ifdef CXX14_WIN32_UNDEF_NOMINMAX
# undef NOMINMAX
# undef CXX14_WIN32_UNDEF_NOMINMAX
#endif
#ifdef CXX14_WIN32_UNDEF_LEAN_AND_MEAN
# undef WIN32_LEAN_AND_MEAN
# undef CXX14_WIN32_UNDEF_LEAN_AND_MEAN
#endif

#include <cstddef>
#include <new>
#include <time.h>
#include <errno.h>

#include <cxx14/detail/platform/os/win32/clock.hpp>
#include <cxx14/detail/platform/os/win32/wait_address.hpp>

namespace cxx14
{
namespace detail
{
namespace concurrency
{

#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION \
  ::cxx14::detail::concurrency::__gthread_recursive_mutex_init_function

#define CXX14_GTHREAD_ONCE_INIT { 0 }

#define CXX14_GTHREAD_MUTEX_INIT SRWLOCK_INIT
#define CXX14_GTHREAD_COND_INIT CONDITION_VARIABLE_INIT

typedef struct timespec __gthread_time_t;

#define CXX14_GTHREAD_HAS_RWLOCK_TIMED 1

static inline ULONGLONG
__gthread_now_100ns (void)
{
  return ::cxx14::detail::platform::win32::now_100ns ();
}

static inline ULONGLONG
__gthread_deadline_100ns (const __gthread_time_t *__abs_timeout)
{
  return ::cxx14::detail::platform::win32::deadline_100ns (
      static_cast<LONGLONG> (__abs_timeout->tv_sec),
      static_cast<LONGLONG> (__abs_timeout->tv_nsec));
}

static inline DWORD
__gthread_remaining_ms (ULONGLONG __now_100ns,
			const __gthread_time_t *__abs_timeout)
{
  return ::cxx14::detail::platform::win32::remaining_ms (
      __now_100ns, __gthread_deadline_100ns (__abs_timeout));
}

typedef SRWLOCK __gthread_mutex_t;
typedef CRITICAL_SECTION __gthread_recursive_mutex_t;

static inline int
CXX14_PLATFORM_THREAD_ACTIVE_P (void)
{
  return 1;
}

static inline int
__gthread_mutex_init_function (__gthread_mutex_t *__mutex)
{
  InitializeSRWLock (__mutex);
  return 0;
}

static inline int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex)
{
  (void) __mutex;
  return 0;
}

static inline int
__gthread_mutex_lock (__gthread_mutex_t *__mutex)
{
  AcquireSRWLockExclusive (__mutex);
  return 0;
}

static inline int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex)
{
  return TryAcquireSRWLockExclusive (__mutex) ? 0 : EBUSY;
}

static inline int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex)
{
  ReleaseSRWLockExclusive (__mutex);
  return 0;
}

static inline int
__gthread_mutex_timedlock (__gthread_mutex_t *__mutex,
			   const __gthread_time_t *__abs_timeout)
{
  for (;;)
    {
      if (TryAcquireSRWLockExclusive (__mutex))
	return 0;
      const ULONGLONG __now = __gthread_now_100ns ();
      const DWORD __ms = __gthread_remaining_ms (__now, __abs_timeout);
      if (__ms == 0)
	return ETIMEDOUT;
      Sleep (__ms > 1 ? 1 : __ms);
    }
}

static inline int
__gthread_recursive_mutex_init_function (__gthread_recursive_mutex_t *__mutex)
{
  InitializeCriticalSection (__mutex);
  return 0;
}

static inline int
__gthread_recursive_mutex_lock (__gthread_recursive_mutex_t *__mutex)
{
  EnterCriticalSection (__mutex);
  return 0;
}

static inline int
__gthread_recursive_mutex_trylock (__gthread_recursive_mutex_t *__mutex)
{
  return TryEnterCriticalSection (__mutex) ? 0 : EBUSY;
}

static inline int
__gthread_recursive_mutex_unlock (__gthread_recursive_mutex_t *__mutex)
{
  LeaveCriticalSection (__mutex);
  return 0;
}

static inline int
__gthread_recursive_mutex_destroy (__gthread_recursive_mutex_t *__mutex)
{
  DeleteCriticalSection (__mutex);
  return 0;
}

static inline int
__gthread_recursive_mutex_timedlock (__gthread_recursive_mutex_t *__mutex,
				     const __gthread_time_t *__abs_timeout)
{
  for (;;)
    {
      if (TryEnterCriticalSection (__mutex))
	return 0;
      const ULONGLONG __now = __gthread_now_100ns ();
      const DWORD __ms = __gthread_remaining_ms (__now, __abs_timeout);
      if (__ms == 0)
	return ETIMEDOUT;
      Sleep (__ms > 1 ? 1 : __ms);
    }
}

typedef CONDITION_VARIABLE __gthread_cond_t;

static inline int
__gthread_cond_init_function (__gthread_cond_t *__cond)
{
  InitializeConditionVariable (__cond);
  return 0;
}

static inline int
__gthread_cond_destroy (__gthread_cond_t *__cond)
{
  (void) __cond;
  return 0;
}

static inline int
__gthread_cond_broadcast (__gthread_cond_t *__cond)
{
  WakeAllConditionVariable (__cond);
  return 0;
}

static inline int
__gthread_cond_signal (__gthread_cond_t *__cond)
{
  WakeConditionVariable (__cond);
  return 0;
}

static inline int
__gthread_cond_wait (__gthread_cond_t *__cond,
		     __gthread_mutex_t *__mutex)
{
  if (!SleepConditionVariableSRW (__cond, __mutex, INFINITE, 0))
    {
      return GetLastError () == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
    }
  return 0;
}

static inline int
__gthread_cond_timedwait (__gthread_cond_t *__cond,
			  __gthread_mutex_t *__mutex,
			  const __gthread_time_t *__abs_timeout)
{
  const ULONGLONG __now = __gthread_now_100ns ();
  const DWORD __ms = __gthread_remaining_ms (__now, __abs_timeout);
  if (__ms == 0)
    return ETIMEDOUT;
  if (!SleepConditionVariableSRW (__cond, __mutex, __ms, 0))
    {
      return GetLastError () == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
    }
  return 0;
}

static inline int
__gthread_cond_wait_recursive (__gthread_cond_t *__cond,
			       __gthread_recursive_mutex_t *__mutex)
{
  if (!SleepConditionVariableCS (__cond, __mutex, INFINITE))
    return GetLastError () == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
  return 0;
}

struct __gthread_once_t
{
  long _M_state;
};

inline SRWLOCK &
__gthread_once_lock (void)
{
  static SRWLOCK __lock = SRWLOCK_INIT;
  return __lock;
}

inline CONDITION_VARIABLE &
__gthread_once_cond (void)
{
  static CONDITION_VARIABLE __cond = CONDITION_VARIABLE_INIT;
  return __cond;
}

static inline int
__gthread_once (__gthread_once_t *__once, void (*__func) (void))
{
  AcquireSRWLockExclusive (&__gthread_once_lock ());
  while (__once->_M_state == 1)
    SleepConditionVariableSRW (&__gthread_once_cond (),
			       &__gthread_once_lock (), INFINITE, 0);
  if (__once->_M_state == 2)
    {
      ReleaseSRWLockExclusive (&__gthread_once_lock ());
      return 0;
    }
  __once->_M_state = 1;
  ReleaseSRWLockExclusive (&__gthread_once_lock ());

  try
    {
      __func ();
    }
  catch (...)
    {
      AcquireSRWLockExclusive (&__gthread_once_lock ());
      __once->_M_state = 0;
      WakeAllConditionVariable (&__gthread_once_cond ());
      ReleaseSRWLockExclusive (&__gthread_once_lock ());
      throw;
    }

  AcquireSRWLockExclusive (&__gthread_once_lock ());
  __once->_M_state = 2;
  WakeAllConditionVariable (&__gthread_once_cond ());
  ReleaseSRWLockExclusive (&__gthread_once_lock ());
  return 0;
}

struct __gthread_key_t
{
  DWORD _M_index;
  void (*_M_dtor) (void*);
};

struct __gthread_key_node
{
  void *_M_value;
  void (*_M_dtor) (void*);
};

static VOID WINAPI
__gthread_key_callback (PVOID __p)
{
  __gthread_key_node *__node = static_cast<__gthread_key_node *> (__p);
  if (!__node)
    return;
  if (__node->_M_dtor)
    __node->_M_dtor (__node->_M_value);
  delete __node;
}

static inline int
__gthread_key_create (__gthread_key_t *__key, void (*__dtor) (void *))
{
  const DWORD __index = FlsAlloc (&__gthread_key_callback);
  if (__index == FLS_OUT_OF_INDEXES)
    return EAGAIN;
  __key->_M_index = __index;
  __key->_M_dtor = __dtor;
  return 0;
}

static inline int
__gthread_key_delete (__gthread_key_t __key)
{
  return FlsFree (__key._M_index) ? 0 : EINVAL;
}

static inline void *
__gthread_getspecific (__gthread_key_t __key)
{
  __gthread_key_node *__node
    = static_cast<__gthread_key_node *> (FlsGetValue (__key._M_index));
  return __node ? __node->_M_value : 0;
}

static inline int
__gthread_setspecific (__gthread_key_t __key, const void *__ptr)
{
  __gthread_key_node *__node
    = static_cast<__gthread_key_node *> (FlsGetValue (__key._M_index));
  if (!__node)
    {
      __node = new (std::nothrow) __gthread_key_node;
      if (!__node)
	return ENOMEM;
      __node->_M_value = 0;
      __node->_M_dtor = __key._M_dtor;
      if (!FlsSetValue (__key._M_index, __node))
	{
	  delete __node;
	  return EINVAL;
	}
    }
  __node->_M_value = const_cast<void *> (__ptr);
  return 0;
}

struct __gthread_thread_record;

struct __gthread_t
{
  HANDLE _M_handle;
  unsigned long _M_id;
  __gthread_thread_record *_M_state;

  __gthread_t () : _M_handle (0), _M_id (0), _M_state (0) { }
  __gthread_t (HANDLE __handle, unsigned long __id)
    : _M_handle (__handle), _M_id (__id), _M_state (0) { }

  operator HANDLE () const { return _M_handle; }
};

static inline bool
operator== (const __gthread_t &__x, const __gthread_t &__y)
{
  return __x._M_id == __y._M_id;
}

static inline bool
operator!= (const __gthread_t &__x, const __gthread_t &__y)
{
  return !(__x == __y);
}

static inline bool
operator< (const __gthread_t &__x, const __gthread_t &__y)
{
  return __x._M_id < __y._M_id;
}

struct __gthread_thread_record
{
  void *(*_M_func) (void *);
  void *_M_arg;
  void *_M_ret;
  volatile LONG _M_refs;

  __gthread_thread_record (void *(*__func) (void *), void *__arg)
    : _M_func (__func), _M_arg (__arg), _M_ret (0), _M_refs (2)
  {
  }
};

static inline void
__gthread_thread_record_release (__gthread_thread_record *__rec)
{
  if (__rec && InterlockedDecrement (&__rec->_M_refs) == 0)
    delete __rec;
}

static inline unsigned __stdcall
__gthread_thread_trampoline (void *__arg)
{
  __gthread_thread_record *__rec
    = static_cast<__gthread_thread_record *> (__arg);
  void *__ret = 0;
  try
    {
      __ret = __rec->_M_func (__rec->_M_arg);
    }
  catch (...)
    {
      __rec->_M_ret = 0;
      __gthread_thread_record_release (__rec);
      _endthreadex (0);
    }
  __rec->_M_ret = __ret;
  const unsigned __code
    = static_cast<unsigned> (reinterpret_cast<UINT_PTR> (__ret));
  __gthread_thread_record_release (__rec);
  return __code;
}

static inline int
__gthread_create (__gthread_t *__threadid, void *(*__func) (void *),
		  void *__args)
{
  if (!__threadid || !__func)
    return EINVAL;
  __gthread_thread_record *__rec = new (std::nothrow) __gthread_thread_record (
      __func, __args);
  if (!__rec)
    return EAGAIN;
  const UINT_PTR __handle
    = _beginthreadex (0, 0, &__gthread_thread_trampoline, __rec, 0, 0);
  if (!__handle)
    {
      const int __err = errno;
      __rec->_M_refs = 1;
      __gthread_thread_record_release (__rec);
      return __err ? __err : EAGAIN;
    }
  const DWORD __id = GetThreadId (reinterpret_cast<HANDLE> (__handle));
  if (__id == 0)
    {
      CloseHandle (reinterpret_cast<HANDLE> (__handle));
      __gthread_thread_record_release (__rec);
      return EINVAL;
    }
  *__threadid = __gthread_t (reinterpret_cast<HANDLE> (__handle), __id);
  __threadid->_M_state = __rec;
  return 0;
}

static inline int
__gthread_join (__gthread_t __threadid, void **__value_ptr)
{
  if (__threadid._M_handle == 0)
    return EINVAL;
  if (__threadid._M_id == GetCurrentThreadId ())
    return EDEADLK;
  if (WaitForSingleObject (__threadid._M_handle, INFINITE) == WAIT_FAILED)
    return EINVAL;
  DWORD __code = 0;
  GetExitCodeThread (__threadid._M_handle, &__code);
  if (__value_ptr)
    {
      *__value_ptr = __threadid._M_state
		       ? __threadid._M_state->_M_ret
		       : reinterpret_cast<void *> (
			     static_cast<UINT_PTR> (__code));
    }
  CloseHandle (__threadid._M_handle);
  __gthread_thread_record_release (__threadid._M_state);
  return 0;
}

static inline int
__gthread_detach (__gthread_t __threadid)
{
  if (__threadid._M_handle == 0)
    return EINVAL;
  const BOOL __ok = CloseHandle (__threadid._M_handle);
  __gthread_thread_record_release (__threadid._M_state);
  return __ok ? 0 : EINVAL;
}

static inline int
__gthread_equal (__gthread_t __t1, __gthread_t __t2)
{
  return __t1._M_id == __t2._M_id;
}

static inline __gthread_t
__gthread_self (void)
{
  return __gthread_t (0, static_cast<unsigned long> (GetCurrentThreadId ()));
}

static inline int
__gthread_yield (void)
{
  SwitchToThread ();
  return 0;
}

static inline void
__gthread_sleep_for (LONGLONG __nanoseconds)
{
  ::cxx14::detail::platform::win32::sleep_for_ns (__nanoseconds);
}

struct __gthread_rwlock_t
{
  CRITICAL_SECTION _M_cs;
  CONDITION_VARIABLE _M_cv;
  unsigned long _M_readers;
  unsigned long _M_writer;
  unsigned long _M_waiting_writers;
};

static inline int
__gthread_rwlock_init (__gthread_rwlock_t *__rwlock)
{
  InitializeCriticalSection (&__rwlock->_M_cs);
  InitializeConditionVariable (&__rwlock->_M_cv);
  __rwlock->_M_readers = 0;
  __rwlock->_M_writer = 0;
  __rwlock->_M_waiting_writers = 0;
  return 0;
}

static inline int
__gthread_rwlock_destroy (__gthread_rwlock_t *__rwlock)
{
  DeleteCriticalSection (&__rwlock->_M_cs);
  return 0;
}

static inline int
__gthread_rwlock_rdlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  while (__rwlock->_M_writer || __rwlock->_M_waiting_writers)
    SleepConditionVariableCS (&__rwlock->_M_cv, &__rwlock->_M_cs, INFINITE);
  ++__rwlock->_M_readers;
  LeaveCriticalSection (&__rwlock->_M_cs);
  return 0;
}

static inline int
__gthread_rwlock_tryrdlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  const bool __ok = !__rwlock->_M_writer && !__rwlock->_M_waiting_writers;
  if (__ok)
    ++__rwlock->_M_readers;
  LeaveCriticalSection (&__rwlock->_M_cs);
  return __ok ? 0 : EBUSY;
}

static inline int
__gthread_rwlock_wrlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  ++__rwlock->_M_waiting_writers;
  while (__rwlock->_M_writer || __rwlock->_M_readers)
    SleepConditionVariableCS (&__rwlock->_M_cv, &__rwlock->_M_cs, INFINITE);
  --__rwlock->_M_waiting_writers;
  __rwlock->_M_writer = 1;
  LeaveCriticalSection (&__rwlock->_M_cs);
  return 0;
}

static inline int
__gthread_rwlock_trywrlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  const bool __ok = !__rwlock->_M_writer && __rwlock->_M_readers == 0;
  if (__ok)
    __rwlock->_M_writer = 1;
  LeaveCriticalSection (&__rwlock->_M_cs);
  return __ok ? 0 : EBUSY;
}

static inline int
__gthread_rwlock_unlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  int __ret = 0;
  if (__rwlock->_M_writer)
    __rwlock->_M_writer = 0;
  else if (__rwlock->_M_readers)
    --__rwlock->_M_readers;
  else
    __ret = EPERM;
  WakeAllConditionVariable (&__rwlock->_M_cv);
  LeaveCriticalSection (&__rwlock->_M_cs);
  return __ret;
}

static inline int
__gthread_rwlock_timedrdlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  for (;;)
    {
      if (!__rwlock->_M_writer && !__rwlock->_M_waiting_writers)
	{
	  ++__rwlock->_M_readers;
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return 0;
	}
      const DWORD __ms = __gthread_remaining_ms (__gthread_now_100ns (),
						__abs_timeout);
      if (__ms == 0)
	{
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return ETIMEDOUT;
	}
      if (!SleepConditionVariableCS (&__rwlock->_M_cv, &__rwlock->_M_cs,
				     __ms > 1 ? 1 : __ms)
	  && GetLastError () != ERROR_TIMEOUT)
	{
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return EINVAL;
	}
    }
}

static inline int
__gthread_rwlock_timedwrlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  ++__rwlock->_M_waiting_writers;
  for (;;)
    {
      if (!__rwlock->_M_writer && __rwlock->_M_readers == 0)
	{
	  --__rwlock->_M_waiting_writers;
	  __rwlock->_M_writer = 1;
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return 0;
	}
      const DWORD __ms = __gthread_remaining_ms (__gthread_now_100ns (),
						__abs_timeout);
      if (__ms == 0)
	{
	  --__rwlock->_M_waiting_writers;
	  WakeAllConditionVariable (&__rwlock->_M_cv);
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return ETIMEDOUT;
	}
      if (!SleepConditionVariableCS (&__rwlock->_M_cv, &__rwlock->_M_cs,
				     __ms > 1 ? 1 : __ms)
	  && GetLastError () != ERROR_TIMEOUT)
	{
	  --__rwlock->_M_waiting_writers;
	  WakeAllConditionVariable (&__rwlock->_M_cv);
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return EINVAL;
	}
    }
}

}
}
}

#endif
