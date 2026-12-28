// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP
#define CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP 1

#include <cxx14/detail/platform/platform.hpp>

#if defined(CXX14_GTHREAD_WIN32)
# include <cxx14/detail/platform/os/win32/clock.hpp>
# include <cxx14/detail/platform/os/win32/wait_address.hpp>
#elif defined(CXX14_GTHREAD_PTHREAD)
# include <cxx14/detail/platform/os/posix/clock.hpp>
# include <cxx14/detail/platform/os/posix/wait_address.hpp>
#else
# include <cxx14/detail/platform/os/single/clock.hpp>
# include <cxx14/detail/platform/os/single/wait_address.hpp>
#endif

#define CXX14_CLOCK_SOURCE_GETTIMEOFDAY         0
#define CXX14_CLOCK_SOURCE_SYSCALL_CLOCK_GETTIME 1
#define CXX14_CLOCK_SOURCE_LIBC_CLOCK_GETTIME   2
#define CXX14_CLOCK_SOURCE_WIN32_QPC            3
#define CXX14_CLOCK_SOURCE_NONE                 4

#if defined(CXX14_GTHREAD_WIN32)
# define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_WIN32_QPC
#elif defined(CXX14_GTHREAD_PTHREAD)
# if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_SYSCALL
#  define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_SYSCALL_CLOCK_GETTIME
# elif CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_LIBC
#  define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_LIBC_CLOCK_GETTIME
# else
#  define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_GETTIMEOFDAY
# endif
#else
# define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_NONE
#endif

#if CXX14_CLOCK_SOURCE_ID == CXX14_CLOCK_SOURCE_SYSCALL_CLOCK_GETTIME \
    || CXX14_CLOCK_SOURCE_ID == CXX14_CLOCK_SOURCE_LIBC_CLOCK_GETTIME \
    || CXX14_CLOCK_SOURCE_ID == CXX14_CLOCK_SOURCE_WIN32_QPC
# define CXX14_CHRONO_HAS_MONOTONIC_CLOCK 1
#else
# define CXX14_CHRONO_HAS_MONOTONIC_CLOCK 0
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{

struct os_current
{
  typedef ::cxx14::detail::platform::current_platform_backend::clock clock;
  typedef ::cxx14::detail::platform::current_platform_backend::wait_address
      wait_address;
};

typedef os_current::clock backend_clock;

typedef os_current::wait_address backend_wait_address;

typedef platform_traits<CXX14_PLATFORM_ID> backend_platform_traits;

enum
{
	backend_has_native_wait
	    = backend_platform_traits::has_pthread | backend_platform_traits::has_win32,

	backend_has_busy_wait = backend_has_native_wait ? 0 : 1
};

}
}
}

#endif
