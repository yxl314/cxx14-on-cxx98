#ifndef CXX14_DETAIL_PLATFORM_OS_SINGLE_CLOCK_HPP
#define CXX14_DETAIL_PLATFORM_OS_SINGLE_CLOCK_HPP 1

#include <time.h>

#include <cxx14/detail/platform/compiler/types.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace single
{

typedef ::cxx14::detail::platform::compiler::long_long cxx14_single_ll;

struct clock
{
  enum
  {
    has_monotonic = 0
  };

  static cxx14_single_ll
  now_realtime_ns ();
  static cxx14_single_ll
  now_monotonic_ns ();
  static cxx14_single_ll
  now_wall_ns ();
};

static inline cxx14_single_ll
deadline_ns (cxx14_single_ll __abs_sec, cxx14_single_ll __abs_nsec)
{
  return __abs_sec * 1000000000 + __abs_nsec;
}

inline cxx14_single_ll
clock::now_realtime_ns ()
{
  return static_cast<cxx14_single_ll> (::time (0)) * 1000000000;
}

inline cxx14_single_ll
clock::now_monotonic_ns ()
{
  return clock::now_realtime_ns ();
}

inline cxx14_single_ll
clock::now_wall_ns ()
{
  return clock::now_realtime_ns ();
}

}
}
}
}

#endif
