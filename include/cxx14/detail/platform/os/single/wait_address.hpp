#ifndef CXX14_DETAIL_PLATFORM_OS_SINGLE_WAIT_ADDRESS_HPP
#define CXX14_DETAIL_PLATFORM_OS_SINGLE_WAIT_ADDRESS_HPP 1

#include <cxx14/detail/platform/os/single/clock.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace single
{

struct wait_address
{
  static bool
  wait (const unsigned *__addr, unsigned __expected, bool __has_timeout,
	long __abs_sec, long __abs_nsec)
  {
    const volatile unsigned *__p
      = reinterpret_cast<const volatile unsigned *> (__addr);

    for (;;)
      {
	if (*__p != __expected)
	  return true;
	if (!__has_timeout)
	  {
	    continue;
	  }
	if (clock::now_realtime_ns ()
	    >= deadline_ns (static_cast<cxx14_single_ll> (__abs_sec),
			    static_cast<cxx14_single_ll> (__abs_nsec)))
	  return false;
      }
  }

  static void
  notify_one (const unsigned *__addr)
  {
    (void) __addr;
  }

  static void
  notify_all (const unsigned *__addr)
  {
    (void) __addr;
  }
};

}
}
}
}

#endif
