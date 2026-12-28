// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_OS_WIN32_WAIT_ADDRESS_HPP
#define CXX14_DETAIL_PLATFORM_OS_WIN32_WAIT_ADDRESS_HPP 1

#if !defined(_WIN32) || defined(__CYGWIN__)
# error "cxx14/detail/platform/os/win32/wait_address.hpp: 仅适用于 Windows（Win32 API）；其它平台请走 os/posix 或 os/single 后端"
#endif

#include <cxx14/detail/platform/os/win32/clock.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace win32
{

namespace detail_wait_address
{

typedef BOOL (WINAPI *wait_on_address_fn) (volatile void *, void *, SIZE_T,
					   DWORD);
typedef void (WINAPI *wake_by_address_fn) (void *);

union wait_on_address_proc
{
  FARPROC _M_raw;
  wait_on_address_fn _M_wait;
  wake_by_address_fn _M_wake;
};

struct wait_on_address_api
{
  wait_on_address_fn _M_wait;
  wake_by_address_fn _M_wake_one;
  wake_by_address_fn _M_wake_all;
  bool _M_available;
};

inline wait_on_address_api &
wait_on_address_api_state (void)
{
  static wait_on_address_api __api = { 0, 0, 0, false };
  static bool __resolved = false;
  if (!__resolved)
    {
      const wchar_t *__mods[2] = { L"KernelBase.dll", L"kernel32.dll" };
      for (int __i = 0; __i < 2 && !__api._M_wait; ++__i)
	{
	  const HMODULE __mod = GetModuleHandleW (__mods[__i]);
	  if (!__mod)
	    continue;
	  union wait_on_address_proc __proc;
	  __proc._M_raw = GetProcAddress (__mod, "WaitOnAddress");
	  __api._M_wait = __proc._M_wait;
	  __proc._M_raw = GetProcAddress (__mod, "WakeByAddressSingle");
	  __api._M_wake_one = __proc._M_wake;
	  __proc._M_raw = GetProcAddress (__mod, "WakeByAddressAll");
	  __api._M_wake_all = __proc._M_wake;
	}
      __api._M_available = __api._M_wait && __api._M_wake_one
			   && __api._M_wake_all;
      __resolved = true;
    }
  return __api;
}

struct entry
{
  const unsigned *_M_addr;
  entry *_M_next;
};

inline SRWLOCK &
fallback_lock (void)
{
  static SRWLOCK __lock = SRWLOCK_INIT;
  return __lock;
}

inline CONDITION_VARIABLE &
fallback_cond (void)
{
  static CONDITION_VARIABLE __cond = CONDITION_VARIABLE_INIT;
  return __cond;
}

inline entry *&
fallback_head (void)
{
  static entry *__head = 0;
  return __head;
}

static inline void
fallback_unlink (entry *__e)
{
  entry **__pp = &fallback_head ();
  while (*__pp)
    {
      if (*__pp == __e)
	{
	  *__pp = __e->_M_next;
	  return;
	}
      __pp = &(*__pp)->_M_next;
    }
}

static inline bool
fallback_wait (const unsigned *__addr, unsigned __expected, bool __has_timeout,
	       long __abs_sec, long __abs_nsec)
{
  const ULONGLONG __deadline
    = deadline_100ns (static_cast<LONGLONG> (__abs_sec),
		      static_cast<LONGLONG> (__abs_nsec));

  AcquireSRWLockExclusive (&fallback_lock ());
  if (*reinterpret_cast<const volatile unsigned *> (__addr) != __expected)
    {
      ReleaseSRWLockExclusive (&fallback_lock ());
      return true;
    }

  entry __e;
  __e._M_addr = __addr;
  __e._M_next = fallback_head ();
  fallback_head () = &__e;

  bool __timed_out = false;
  for (;;)
    {
      DWORD __ms = INFINITE;
      if (__has_timeout)
	{
	  __ms = remaining_ms (now_100ns (), __deadline);
	  if (__ms == 0)
	    {
	      __timed_out = true;
	      break;
	    }
	  if (__ms > 1)
	    __ms = 1;
	}
      if (!SleepConditionVariableSRW (&fallback_cond (), &fallback_lock (),
				      __ms, 0)
	  && GetLastError () != ERROR_TIMEOUT)
	break;
      if (*reinterpret_cast<const volatile unsigned *> (__addr) != __expected)
	break;
      if (__has_timeout && remaining_ms (now_100ns (), __deadline) == 0)
	{
	  __timed_out = true;
	  break;
	}
    }

  fallback_unlink (&__e);
  ReleaseSRWLockExclusive (&fallback_lock ());
  return !__timed_out;
}

static inline void
fallback_notify_all (void)
{
  AcquireSRWLockExclusive (&fallback_lock ());
  WakeAllConditionVariable (&fallback_cond ());
  ReleaseSRWLockExclusive (&fallback_lock ());
}

}

struct wait_address
{
  static bool
  wait (const unsigned *__addr, unsigned __expected, bool __has_timeout,
	long __abs_sec, long __abs_nsec)
  {
#if defined(CXX14_WIN32_WAIT_ADDRESS_FALLBACK)
    return detail_wait_address::fallback_wait (__addr, __expected,
					       __has_timeout, __abs_sec,
					       __abs_nsec);
#else
    if (*reinterpret_cast<const volatile unsigned *> (__addr) != __expected)
      return true;

    DWORD __ms = INFINITE;
    if (__has_timeout)
      {
	const ULONGLONG __deadline
	  = deadline_100ns (static_cast<LONGLONG> (__abs_sec),
			    static_cast<LONGLONG> (__abs_nsec));
	__ms = remaining_ms (now_100ns (), __deadline);
	if (__ms == 0)
	  return false;
      }

    detail_wait_address::wait_on_address_api &__api
      = detail_wait_address::wait_on_address_api_state ();
    if (!__api._M_available)
      return detail_wait_address::fallback_wait (__addr, __expected,
						 __has_timeout, __abs_sec,
						 __abs_nsec);

    const BOOL __ok
      = __api._M_wait (reinterpret_cast<volatile void *> (
			   const_cast<unsigned *> (__addr)),
		       const_cast<unsigned *> (&__expected),
		       sizeof (unsigned), __ms);
    if (__ok)
      return true;
    if (GetLastError () == ERROR_TIMEOUT)
      return false;
    return true;
#endif
  }

  static void
  notify_one (const unsigned *__addr)
  {
#if defined(CXX14_WIN32_WAIT_ADDRESS_FALLBACK)
    detail_wait_address::fallback_notify_all ();
#else
    detail_wait_address::wait_on_address_api &__api
      = detail_wait_address::wait_on_address_api_state ();
    if (__api._M_available)
      __api._M_wake_one (reinterpret_cast<PVOID> (
			     const_cast<unsigned *> (__addr)));
    else
      detail_wait_address::fallback_notify_all ();
#endif
  }

  static void
  notify_all (const unsigned *__addr)
  {
#if defined(CXX14_WIN32_WAIT_ADDRESS_FALLBACK)
    detail_wait_address::fallback_notify_all ();
#else
    detail_wait_address::wait_on_address_api &__api
      = detail_wait_address::wait_on_address_api_state ();
    if (__api._M_available)
      __api._M_wake_all (reinterpret_cast<PVOID> (
			     const_cast<unsigned *> (__addr)));
    else
      detail_wait_address::fallback_notify_all ();
#endif
  }
};

}
}
}
}

#endif
