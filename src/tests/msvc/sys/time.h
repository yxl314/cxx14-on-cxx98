// -*- C++ -*-
// 测试专用 <sys/time.h> 兼容层（MSVC / Win32）—— **不是库公共头**
//
// 目的：src/tests/*.cpp 里的并发/原子自测为了构造 CLOCK_REALTIME 绝对超时，
// 直接用了 POSIX 的 `struct timeval` + `gettimeofday()`（老 glibc 上
// clock_gettime 要 -lrt，门禁只加 -pthread，故测试统一用 gettimeofday）。
// MSVC/Windows 没有 <sys/time.h>，本层用 FILETIME（1601-01-01 起 100ns）换算
// 出 Unix 纪元时间，语义与 POSIX gettimeofday 相同（墙钟，微秒）。
//
// 启用方式（见 tools/msvc/run_one.bat）：测试编译命令加
//   /I "<src>\tests\msvc"
// 使 `#include <sys/time.h>` / `#include <pthread.h>` 优先命中本目录。
// 非 MSVC 编译器（GNU/Linux、MinGW、Clang）走 `#include_next` 使用真实系统头，
// 保证同一份测试源码在 POSIX 门禁下行为不变。
//
// 边界：`long tv_sec` 为 32 位（与 WinSock 的 timeval 一致），2038 年后溢出；
// 测试只做毫秒级超时换算，不涉及该边界。

#ifndef CXX14_TESTS_MSVC_SYS_TIME_H
#define CXX14_TESTS_MSVC_SYS_TIME_H 1

#if !defined(_MSC_VER)
# include_next <sys/time.h>
#else

// 测试专用 Win32 墙钟换算层，不是 POSIX <sys/time.h> 等价实现（见 README）。
#ifndef CXX14_TESTS_MSVC_COMPAT_NOTICE
# define CXX14_TESTS_MSVC_COMPAT_NOTICE 1
# pragma message("cxx14-tests-msvc-compat: Win32 sys/time 测试模拟层（非 POSIX 等价），结果不得计为 POSIX 通过")
#endif
#include <windows.h>
#include <time.h>

#ifndef CXX14_TESTS_MSVC_TIMEVAL_DEFINED
#define CXX14_TESTS_MSVC_TIMEVAL_DEFINED 1

struct timeval
{
  long tv_sec;
  long tv_usec;
};

struct timezone
{
  int tz_minuteswest;
  int tz_dsttime;
};

#endif // CXX14_TESTS_MSVC_TIMEVAL_DEFINED

// Unix 纪元 100ns 计数（1601→1970 的 116444736000000000 已扣除）。供本目录的
// pthread.h 换算绝对超时使用（测试代码不必依赖它）。
static inline unsigned long long
cxx14_tests_msvc_now_100ns (void)
{
  FILETIME __ft;
  GetSystemTimeAsFileTime (&__ft);
  const unsigned long long __win_epoch
    = (static_cast<unsigned long long> (__ft.dwHighDateTime) << 32)
      | static_cast<unsigned long long> (__ft.dwLowDateTime);
  return __win_epoch - 116444736000000000ULL;
}

// POSIX gettimeofday 语义：墙钟秒 + 微秒；tz 参数忽略（POSIX 已废弃时区输出）。
static inline int
gettimeofday (struct timeval *__tv, void *__tz)
{
  (void) __tz;
  const unsigned long long __now = cxx14_tests_msvc_now_100ns ();
  __tv->tv_sec = static_cast<long> (__now / 10000000ULL);
  __tv->tv_usec = static_cast<long> ((__now % 10000000ULL) / 10ULL);
  return 0;
}

#endif // _MSC_VER

#endif // CXX14_TESTS_MSVC_SYS_TIME_H
