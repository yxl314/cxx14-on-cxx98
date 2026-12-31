// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_OS_THREAD_OPS_HPP
#define CXX14_DETAIL_PLATFORM_OS_THREAD_OPS_HPP 1

#include <cstddef>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/chrono/chrono.hpp>

#if defined(CXX14_GTHREAD_WIN32)
# include <cxx14/detail/platform/os/win32/clock.hpp>
# include <windows.h>
#elif defined(CXX14_GTHREAD_PTHREAD)
# include <unistd.h>
# include <time.h>
# include <errno.h>
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{

struct thread_ops
{
#if defined(CXX14_GTHREAD_WIN32) || defined(CXX14_GTHREAD_PTHREAD)
  enum
  {
    has_native_sleep = 1
  };
#else
  enum
  {
    has_native_sleep = 0
  };
#endif

  static unsigned
  hardware_concurrency ()
  {
#if defined(CXX14_GTHREAD_WIN32)
    ::SYSTEM_INFO __si;
    ::GetSystemInfo (&__si);
    return static_cast<unsigned> (__si.dwNumberOfProcessors);
#elif defined(CXX14_GTHREAD_PTHREAD)
# if defined(_SC_NPROCESSORS_ONLN)
    const long __n = ::sysconf (_SC_NPROCESSORS_ONLN);
    return __n > 0 ? static_cast<unsigned> (__n) : 0u;
# else
    return 0u;
# endif
#else
    return 0u;
#endif
  }

  static void
  sleep_ns (::cxx14::chrono::nanoseconds __ns)
  {
#if defined(CXX14_GTHREAD_WIN32)
    ::cxx14::detail::platform::win32::sleep_for_ns (__ns.count ());
#elif defined(CXX14_GTHREAD_PTHREAD)
    struct timespec __ts;
    const ::cxx14::chrono::nanoseconds::rep __n = __ns.count ();
    __ts.tv_sec = static_cast< ::time_t> (__n / 1000000000);
    __ts.tv_nsec = static_cast<long> (__n % 1000000000);
    while (::nanosleep (&__ts, &__ts) == -1 && errno == EINTR)
      { }
#else
    (void) __ns;
#endif
  }

  static ::std::size_t
  hash_id (const ::cxx14::detail::concurrency::__gthread_t &__id)
  {
#if defined(CXX14_GTHREAD_WIN32)
    return ::cxx14::detail::container::_Hash_impl::hash (__id._M_id);
#else
    return ::cxx14::detail::container::_Hash_impl::hash (__id);
#endif
  }

  static ::cxx14::detail::concurrency::__gthread_t
  this_id ()
  {
#if defined(CXX14_GTHREAD_WIN32)
    return ::cxx14::detail::concurrency::__gthread_self ();
#elif defined(CXX14_GTHREAD_PTHREAD)
# if defined(__GLIBC__)
    if (!::cxx14::detail::concurrency::CXX14_PLATFORM_THREAD_ACTIVE_P ())
      {
	typedef ::cxx14::detail::concurrency::__gthread_t __native_type;
	return __native_type (1);
      }
# endif
    return ::cxx14::detail::concurrency::__gthread_self ();
#else
    typedef ::cxx14::detail::concurrency::__gthread_t __native_type;
    return __native_type (1);
#endif
  }

  static void (*start_thread_proxy ()) ()
  {
#if defined(CXX14_GTHREAD_PTHREAD) && defined(GTHR_ACTIVE_PROXY)
    return reinterpret_cast<void (*) ()> (&::pthread_create);
#else
    return 0;
#endif
  }
};

}
}
}

#endif
