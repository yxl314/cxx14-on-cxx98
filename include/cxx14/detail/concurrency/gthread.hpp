#ifndef CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP
#define CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP 1

#include <cxx14/detail/platform/platform.hpp>

#if defined(CXX14_GTHREAD_WIN32)
# include <cxx14/detail/platform/os/win32/gthread.hpp>
#elif defined(CXX14_GTHREAD_PTHREAD)
# include <cxx14/detail/platform/os/posix/gthread.hpp>
#else
# include <cxx14/detail/platform/os/single/gthread.hpp>
#endif

#endif
