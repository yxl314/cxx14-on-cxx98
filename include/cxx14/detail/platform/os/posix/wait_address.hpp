// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_OS_POSIX_WAIT_ADDRESS_HPP
#define CXX14_DETAIL_PLATFORM_OS_POSIX_WAIT_ADDRESS_HPP 1

#include <cxx14/detail/platform/platform.hpp>

#include <cstddef>
#include <time.h>
#include <errno.h>

#if CXX14_PLATFORM_HAS_FUTEX
# include <sys/syscall.h>
# include <unistd.h>
# include <linux/futex.h>
# if defined(SYS_futex)
#  define CXX14_DETAIL_POSIX_HAS_FUTEX 1
# endif
#endif

#if !defined(CXX14_DETAIL_POSIX_HAS_FUTEX)
# define CXX14_DETAIL_POSIX_HAS_FUTEX 0
# include <pthread.h>
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace posix
{

#if CXX14_DETAIL_POSIX_HAS_FUTEX

struct wait_address
{
	static bool wait(const unsigned* __addr, unsigned __expected,
	                 bool __has_timeout, long __abs_sec, long __abs_nsec)
	{
		struct timespec __ts;
		if (__has_timeout)
		{
			__ts.tv_sec = (time_t)__abs_sec;
			__ts.tv_nsec = __abs_nsec;
		}
		int __ret = (int)::syscall((long)SYS_futex,
		                           const_cast<unsigned*>(__addr),
		                           FUTEX_WAIT_BITSET | FUTEX_CLOCK_REALTIME
		                               | FUTEX_PRIVATE_FLAG,
		                           __expected, __has_timeout ? &__ts : 0, 0,
		                           FUTEX_BITSET_MATCH_ANY);
		if (__ret == 0)
			return true;
		return errno != ETIMEDOUT;
	}

	static void notify_one(const unsigned* __addr)
	{
		(void)::syscall((long)SYS_futex, const_cast<unsigned*>(__addr),
		                FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 1, 0, 0, 0);
	}

	static void notify_all(const unsigned* __addr)
	{
		(void)::syscall((long)SYS_futex, const_cast<unsigned*>(__addr),
		                FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 0x7fffffff, 0, 0, 0);
	}
};

#else

namespace waiter_pool
{

enum
{
	waiter_bucket_count = 32
};

struct bucket
{
	pthread_mutex_t mutex;
	pthread_cond_t cond;
};

#define CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT \
	{ PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER }

inline bucket& bucket_for(const void* __addr)
{
	static bucket __buckets[waiter_bucket_count] = {
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT};
	::std::size_t __index
	    = (reinterpret_cast< ::std::size_t>(__addr) >> 2)
	      & (::std::size_t)(waiter_bucket_count - 1);
	return __buckets[__index];
}

#undef CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT

inline unsigned load_word(const unsigned* __addr)
{
#if defined(__GNUC__) || defined(__clang__)
	return __sync_val_compare_and_swap(const_cast<unsigned*>(__addr), 0u, 0u);
#else
	return *reinterpret_cast<const volatile unsigned*>(__addr);
#endif
}

}

struct wait_address
{
	static bool wait(const unsigned* __addr, unsigned __expected,
	                 bool __has_timeout, long __abs_sec, long __abs_nsec)
	{
		waiter_pool::bucket& __b = waiter_pool::bucket_for(__addr);
		::pthread_mutex_lock(&__b.mutex);
		for (;;)
		{
			if (waiter_pool::load_word(__addr) != __expected)
			{
				::pthread_mutex_unlock(&__b.mutex);
				return true;
			}
			if (!__has_timeout)
			{
				int __rc = ::pthread_cond_wait(&__b.cond, &__b.mutex);
				if (__rc != 0 && __rc != EINTR)
				{
					::pthread_mutex_unlock(&__b.mutex);
					return true;
				}
			}
			else
			{
				struct timespec __ts;
				__ts.tv_sec = (time_t)__abs_sec;
				__ts.tv_nsec = __abs_nsec;
				int __rc = ::pthread_cond_timedwait(&__b.cond, &__b.mutex,
				                                    &__ts);
				if (__rc == ETIMEDOUT)
				{
					const bool __changed
					    = waiter_pool::load_word(__addr) != __expected;
					::pthread_mutex_unlock(&__b.mutex);
					return __changed;
				}
				if (__rc != 0 && __rc != EINTR)
				{
					::pthread_mutex_unlock(&__b.mutex);
					return true;
				}
			}
		}
	}

	static void notify_one(const unsigned* __addr)
	{
		waiter_pool::bucket& __b = waiter_pool::bucket_for(__addr);
		::pthread_mutex_lock(&__b.mutex);
		::pthread_cond_broadcast(&__b.cond);
		::pthread_mutex_unlock(&__b.mutex);
	}

	static void notify_all(const unsigned* __addr)
	{
		waiter_pool::bucket& __b = waiter_pool::bucket_for(__addr);
		::pthread_mutex_lock(&__b.mutex);
		::pthread_cond_broadcast(&__b.cond);
		::pthread_mutex_unlock(&__b.mutex);
	}
};

#endif

}
}
}
}

#endif
