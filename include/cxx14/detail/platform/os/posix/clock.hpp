#ifndef CXX14_DETAIL_PLATFORM_OS_POSIX_CLOCK_HPP
#define CXX14_DETAIL_PLATFORM_OS_POSIX_CLOCK_HPP 1

#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/platform.hpp>

#include <time.h>
#include <sys/time.h>
#include <cstdlib>

#if CXX14_PLATFORM_HAS_SYSCALL
# include <sys/syscall.h>
# include <unistd.h>
#endif

#define CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY 0
#define CXX14_DETAIL_POSIX_CLOCK_SYSCALL      1
#define CXX14_DETAIL_POSIX_CLOCK_LIBC         2

#if defined(CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY)
# define CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
#elif CXX14_PLATFORM_HAS_SYSCALL && defined(__NR_clock_gettime)
# define CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID CXX14_DETAIL_POSIX_CLOCK_SYSCALL
#elif CXX14_PLATFORM_HAS_CLOCK_GETTIME
# define CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID CXX14_DETAIL_POSIX_CLOCK_LIBC
#else
# define CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace posix
{

typedef ::cxx14::detail::platform::compiler::long_long clock_rep;

struct clock
{
#if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID != CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
	enum
	{
		has_monotonic = 1
	};
#else
	enum
	{
		has_monotonic = 0
	};
#endif

	static clock_rep now_realtime_ns()
	{
		struct timespec __ts;
		if (posix_clock_realtime(&__ts))
			return to_ns(__ts);
		struct timeval __tv;
		::gettimeofday(&__tv, 0);
		return clock_rep(__tv.tv_sec) * clock_rep(1000000000)
		       + clock_rep(__tv.tv_usec) * clock_rep(1000);
	}

#if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID != CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
	static clock_rep now_monotonic_ns()
	{
		struct timespec __ts;
		if (posix_clock_monotonic(&__ts))
			return to_ns(__ts);
		std::abort();
		return clock_rep(0);
	}
#endif

	static clock_rep now_wall_ns()
	{
		struct timeval __tv;
		::gettimeofday(&__tv, 0);
		return clock_rep(__tv.tv_sec) * clock_rep(1000000000)
		       + clock_rep(__tv.tv_usec) * clock_rep(1000);
	}

private:
	static clock_rep to_ns(const struct timespec& __ts)
	{
		return clock_rep(__ts.tv_sec) * clock_rep(1000000000)
		       + clock_rep(__ts.tv_nsec);
	}

	static bool posix_clock_realtime(struct timespec* __ts)
	{
#if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_SYSCALL
		return ::syscall(__NR_clock_gettime, CLOCK_REALTIME, __ts) == 0;
#elif CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_LIBC
		return ::clock_gettime(CLOCK_REALTIME, __ts) == 0;
#else
		(void)__ts;
		return false;
#endif
	}

#if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID != CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
	static bool posix_clock_monotonic(struct timespec* __ts)
	{
#if defined(CXX14_DETAIL_POSIX_CLOCK_TEST_MONOTONIC_FAIL)
		(void)__ts;
		return false;
#elif CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_SYSCALL
		return ::syscall(__NR_clock_gettime, CLOCK_MONOTONIC, __ts) == 0;
#else
		return ::clock_gettime(CLOCK_MONOTONIC, __ts) == 0;
#endif
	}
#endif
};

}
}
}
}

#endif
