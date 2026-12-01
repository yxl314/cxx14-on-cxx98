// -*- C++ -*- header.

// Copyright (C) 2015-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

#ifndef CXX14_DETAIL_ATOMIC_FUTEX_HPP
#define CXX14_DETAIL_ATOMIC_FUTEX_HPP 1

// ===========================================================================
// cxx14/detail/atomic/atomic_futex.hpp —— GCC 6.4 bits/atomic_futex.h 的 C++98 改造
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/atomic_futex.h（290 行）。
// 口径（docs/STL与并发_缺口盘点.md §0）：按 __cplusplus == 201402L 求值，逐段
// 拷贝 C++14 分支，保留 __atomic_futex_unsigned 的类名/成员名/注释/控制流；
// 只替换 C++98 不可表达的设施。
//
// 依赖与已知差异（供 future 任务对接）：
//   * GCC 原文件依赖 <chrono>（seconds/nanoseconds/time_point/system_clock）与
//     <mutex>/<condition_variable>（无 futex 平台的回退实现）。本轮 chrono 任务
//     （T2）尚未合入，故：
//       - 时间参数改为「纳秒整数」占位：`_M_load_when_equal_for(..., long long
//         __rtime_ns)`（相对）、`_M_load_when_equal_until(..., long long
//         __atime_ns)`（**绝对** CLOCK_REALTIME/系统时钟纳秒，对齐 GCC 6.4
//         `chrono::system_clock` 语义）。chrono 合入后由 future 任务在前缀处做
//         duration/time_point → 纳秒适配（接口名/语义保持）。
//       - 无 futex 平台的回退用 POSIX pthread_mutex/pthread_cond 直接实现（GCC
//         用 std::mutex/condition_variable，本库此时还没有这两者）；
//       - 深度扫描 T3：回退路径按 detail/platform.hpp 三分支——Linux futex /
//         有 pthread 的 POSIX / 两者都没有（忙等退化，可编译；语义见类注释）。
//   * GCC 8+ 把公开接口改名为 `_M_wait/_M_wait_until/_M_notify_one/
//     _M_notify_all`；本库以 GCC 6.4 名字为主，另提供这 4 个名字作为兼容别名
//     （future 任务按较新 GCC 头改造时可直接使用）。
//   * `_M_futex_wait_until` 在 GCC 里是 out-of-line 的库函数（src/c++11/futex.cc）；
//     本库 header-only，落为 inline 并直接调用 Linux futex 系统调用。
// ===========================================================================

#include <cstddef>
#include <time.h>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/detail/platform.hpp>

/* cxx14 适配：atomic.hpp 末尾会 #undef 内部词法宏；本头独立使用时自备。 */
#ifndef CXX14_ALWAYS_INLINE
# if defined(__GNUC__) || defined(__clang__)
#  define CXX14_ALWAYS_INLINE inline __attribute__((__always_inline__))
# else
#  define CXX14_ALWAYS_INLINE inline
# endif
# define CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE 1
#endif

/* cxx14 适配：C++98 无 `long long` 的 ISO 拼写（-pedantic 报错），用 __extension__ 别名。 */
#if defined(__clang__)
# pragma clang diagnostic push
# pragma clang diagnostic ignored "-Wc++11-long-long"
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wlong-long"
#endif
__extension__ typedef long long __cxx14_futex_ll;
#if defined(__clang__)
# pragma clang diagnostic pop
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
# pragma GCC diagnostic pop
#endif

/* 等待后端三分支（深度扫描 T3；探测宏见 <cxx14/detail/platform.hpp>）：
 *   1) CXX14_PLATFORM_HAS_FUTEX：Linux futex（syscall(SYS_futex)，无语义损失）；
 *   2) 否则 CXX14_PLATFORM_HAS_PTHREAD：pthread_mutex + pthread_cond 回退；
 *   3) 两者都没有（无系统线程的平台）：忙等（busy-wait）退化——可编译、可运行，
 *      但等待期间占 CPU 且超时精度为秒级（见末尾退化类注释）。
 * 注意：SYS_futex 由 <sys/syscall.h> 提供，故先包含再判。 */
#define CXX14_ATOMIC_FUTEX_HAS_LINUX_FUTEX 0
#define CXX14_ATOMIC_FUTEX_USE_PTHREAD 0
#define CXX14_ATOMIC_FUTEX_BUSY_WAIT 0
#if CXX14_PLATFORM_HAS_FUTEX
/* sys/syscall.h + unistd.h 在 Linux 上总会用到（futex 与 clock_gettime 的
 * syscall 形式），故与 futex 开关分开包含。 */
# include <sys/syscall.h>
# include <unistd.h>
# include <errno.h>
# include <linux/futex.h>
# if defined(SYS_futex)
#  undef CXX14_ATOMIC_FUTEX_HAS_LINUX_FUTEX
#  define CXX14_ATOMIC_FUTEX_HAS_LINUX_FUTEX 1
# endif
#endif
#if !CXX14_ATOMIC_FUTEX_HAS_LINUX_FUTEX && CXX14_PLATFORM_HAS_PTHREAD
# include <errno.h>
# include <pthread.h>
# include <sys/time.h>
# undef CXX14_ATOMIC_FUTEX_USE_PTHREAD
# define CXX14_ATOMIC_FUTEX_USE_PTHREAD 1
#endif
#if !CXX14_ATOMIC_FUTEX_HAS_LINUX_FUTEX && !CXX14_ATOMIC_FUTEX_USE_PTHREAD
# undef CXX14_ATOMIC_FUTEX_BUSY_WAIT
# define CXX14_ATOMIC_FUTEX_BUSY_WAIT 1
#endif

/* cxx14 适配：老 glibc（el6 2.12）的 clock_gettime 在 librt 里，而本库的门禁
 * 只加 -pthread；Linux 上直接用 syscall(SYS_clock_gettime) 避免额外链接依赖。
 * 有 pthread 但无 clock_gettime 的 POSIX 平台退化为 gettimeofday（wall clock，
 * 精度足够 futex/pthread 回退的绝对超时口径）。 */
#if CXX14_ATOMIC_FUTEX_HAS_LINUX_FUTEX && defined(__NR_clock_gettime)
# define CXX14_FUTEX_CLOCK_GETTIME(__clk, __ts) \
    (void)::syscall(__NR_clock_gettime, (__clk), (__ts))
#elif CXX14_PLATFORM_HAS_CLOCK_GETTIME
# define CXX14_FUTEX_CLOCK_GETTIME(__clk, __ts) \
    (void)::clock_gettime((__clk), (__ts))
#elif CXX14_ATOMIC_FUTEX_USE_PTHREAD
# define CXX14_FUTEX_CLOCK_GETTIME(__clk, __ts) \
    do { \
      struct timeval __tv; \
      ::gettimeofday(&__tv, 0); \
      (void)(__clk); \
      (__ts)->tv_sec = __tv.tv_sec; \
      (__ts)->tv_nsec = (long)__tv.tv_usec * 1000L; \
    } while (0)
#endif

namespace cxx14
{
namespace detail
{
namespace atomic_futex
{

#if CXX14_ATOMIC_FUTEX_HAS_LINUX_FUTEX
  struct __atomic_futex_unsigned_base
  {
    // Returns false iff a timeout occurred.
    bool
    _M_futex_wait_until(unsigned *__addr, unsigned __val, bool __has_timeout,
	long __s, long __ns)
    {
      struct timespec __ts;
      if (__has_timeout)
	{
	  __ts.tv_sec = (time_t)__s;
	  __ts.tv_nsec = __ns;
	}
      // FUTEX_WAIT_BITSET + FUTEX_CLOCK_REALTIME 的超时是**绝对** CLOCK_REALTIME
      // 时间（与 GCC 6.4 system_clock 语义一致）；无超时时传 0。
      int __ret = (int)::syscall(SYS_futex, __addr,
                                 FUTEX_WAIT_BITSET | FUTEX_CLOCK_REALTIME
                                   | FUTEX_PRIVATE_FLAG,
                                 __val, __has_timeout ? &__ts : 0, 0,
                                 FUTEX_BITSET_MATCH_ANY);
      if (__ret == 0)
	return true;
      if (errno == ETIMEDOUT)
	return false;
      // EAGAIN（值已变）/EINTR（被信号打断）：交给调用方重读后重试。
      return true;
    }

    // This can be executed after the object has been destroyed.
    static void _M_futex_notify_all(unsigned* __addr)
    {
      (void)::syscall(SYS_futex, __addr, FUTEX_WAKE | FUTEX_PRIVATE_FLAG,
                      (int)0x7fffffff, 0, 0, 0);
    }

    static void _M_futex_notify_one(unsigned* __addr)
    {
      (void)::syscall(SYS_futex, __addr, FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 1,
                      0, 0, 0);
    }
  };

  template <unsigned _Waiter_bit = 0x80000000>
  class __atomic_futex_unsigned : __atomic_futex_unsigned_base
  {
    // This must be lock-free and at offset 0.
    atomic<unsigned> _M_data;

  public:
    explicit
    __atomic_futex_unsigned(unsigned __data) : _M_data(__data)
    { }

    CXX14_ALWAYS_INLINE unsigned
    _M_load(memory_order __mo)
    {
      return _M_data.load(__mo) & ~_Waiter_bit;
    }

  private:
    // If a timeout occurs, returns a current value after the timeout;
    // otherwise, returns the operand's value if equal is true or a different
    // value if equal is false.
    // The assumed value is the caller's assumption about the current value
    // when making the call.
    // cxx14 适配：chrono::seconds/__ns → long（绝对 CLOCK_MONOTONIC 秒/纳秒）。
    unsigned
    _M_load_and_test_until(unsigned __assumed, unsigned __operand,
	bool __equal, memory_order __mo, bool __has_timeout,
	long __s, long __ns)
    {
      for (;;)
	{
	  // Don't bother checking the value again because we expect the caller
	  // to have done it recently.
	  // memory_order_relaxed is sufficient because we can rely on just the
	  // modification order (store_notify uses an atomic RMW operation too),
	  // and the futex syscalls synchronize between themselves.
	  _M_data.fetch_or(_Waiter_bit, memory_order_relaxed);
	  bool __ret = _M_futex_wait_until((unsigned*)(void*)&_M_data,
					   __assumed | _Waiter_bit,
					   __has_timeout, __s, __ns);
	  // Fetch the current value after waiting (clears _Waiter_bit).
	  __assumed = _M_load(__mo);
	  if (!__ret || ((__operand == __assumed) == __equal))
	    return __assumed;
	  // TODO adapt wait time
	}
    }

    // Returns the operand's value if equal is true or a different value if
    // equal is false.
    // The assumed value is the caller's assumption about the current value
    // when making the call.
    unsigned
    _M_load_and_test(unsigned __assumed, unsigned __operand,
	bool __equal, memory_order __mo)
    {
      return _M_load_and_test_until(__assumed, __operand, __equal, __mo,
				    false, 0, 0);
    }

    // If a timeout occurs, returns a current value after the timeout;
    // otherwise, returns the operand's value if equal is true or a different
    // value if equal is false.
    // The assumed value is the caller's assumption about the current value
    // when making the call.
    unsigned
    _M_load_and_test_until_impl(unsigned __assumed, unsigned __operand,
	bool __equal, memory_order __mo, __cxx14_futex_ll __atime_ns)
    {
      long __s = (long)(__atime_ns / (__cxx14_futex_ll)1000000000);
      long __ns = (long)(__atime_ns % (__cxx14_futex_ll)1000000000);
      return _M_load_and_test_until(__assumed, __operand, __equal, __mo,
	  true, __s, __ns);
    }

  public:

    CXX14_ALWAYS_INLINE unsigned
    _M_load_when_not_equal(unsigned __val, memory_order __mo)
    {
      unsigned __i = _M_load(__mo);
      if ((__i & ~_Waiter_bit) != __val)
	return (__i & ~_Waiter_bit);
      // TODO Spin-wait first.
      return _M_load_and_test(__i, __val, false, __mo);
    }

    CXX14_ALWAYS_INLINE void
    _M_load_when_equal(unsigned __val, memory_order __mo)
    {
      unsigned __i = _M_load(__mo);
      if ((__i & ~_Waiter_bit) == __val)
	return;
      // TODO Spin-wait first.
      _M_load_and_test(__i, __val, true, __mo);
    }

    // Returns false iff a timeout occurred.
    // cxx14 适配：chrono::duration<_Rep,_Period> → 相对纳秒（见文件头）。
    CXX14_ALWAYS_INLINE bool
    _M_load_when_equal_for(unsigned __val, memory_order __mo,
	__cxx14_futex_ll __rtime_ns)
    {
      __cxx14_futex_ll __atime_ns = __cxx14_system_now_ns() + __rtime_ns;
      return _M_load_when_equal_until(__val, __mo, __atime_ns);
    }

    // Returns false iff a timeout occurred.
    // cxx14 适配：chrono::time_point<_Clock,_Duration> / time_point<system_clock>
    // → 绝对 CLOCK_REALTIME 纳秒（见文件头）。
    CXX14_ALWAYS_INLINE bool
    _M_load_when_equal_until(unsigned __val, memory_order __mo,
	__cxx14_futex_ll __atime_ns)
    {
      unsigned __i = _M_load(__mo);
      if ((__i & ~_Waiter_bit) == __val)
	return true;
      // TODO Spin-wait first.  Ignore effect on timeout.
      __i = _M_load_and_test_until_impl(__i, __val, true, __mo, __atime_ns);
      return (__i & ~_Waiter_bit) == __val;
    }

    CXX14_ALWAYS_INLINE void
    _M_store_notify_all(unsigned __val, memory_order __mo)
    {
      unsigned* __futex = (unsigned *)(void *)&_M_data;
      if (_M_data.exchange(__val, __mo) & _Waiter_bit)
	_M_futex_notify_all(__futex);
    }

    // ---- GCC 8+ 名字兼容别名（非 GCC 6.4 原文；见文件头）----
    void
    _M_wait(unsigned __old, memory_order __mo)
    { _M_load_when_equal(__old, __mo); }

    bool
    _M_wait_until(unsigned __old, memory_order __mo, __cxx14_futex_ll __atime_ns)
    { return _M_load_when_equal_until(__old, __mo, __atime_ns); }

    void
    _M_notify_one()
    { _M_futex_notify_one((unsigned *)(void *)&_M_data); }

    void
    _M_notify_all()
    { _M_futex_notify_all((unsigned *)(void *)&_M_data); }

  private:
    static __cxx14_futex_ll
    __cxx14_system_now_ns()
    {
      struct timespec __now;
      CXX14_FUTEX_CLOCK_GETTIME(CLOCK_REALTIME, &__now);
      return (__cxx14_futex_ll)__now.tv_sec * (__cxx14_futex_ll)1000000000
        + (__cxx14_futex_ll)__now.tv_nsec;
    }
  };

#elif CXX14_ATOMIC_FUTEX_USE_PTHREAD

  // If futexes are not available, use a mutex and a condvar to wait.
  // Because we access the data only within critical sections, all accesses
  // are sequentially consistent; thus, we satisfy any provided memory_order.
  // cxx14 适配：GCC 用 std::mutex/std::condition_variable；本库暂无这两者，
  // 直接用 POSIX pthread（与 GCC gthread 垫片同层，见文件头）。
  template <unsigned _Waiter_bit = 0x80000000>
  class __atomic_futex_unsigned
  {
    atomic<unsigned> _M_data;
    mutable pthread_mutex_t _M_mutex;
    mutable pthread_cond_t _M_condvar;

  public:
    explicit
    __atomic_futex_unsigned(unsigned __data) : _M_data(__data)
    {
      ::pthread_mutex_init(&_M_mutex, 0);
      ::pthread_cond_init(&_M_condvar, 0);
    }

    ~__atomic_futex_unsigned()
    {
      ::pthread_cond_destroy(&_M_condvar);
      ::pthread_mutex_destroy(&_M_mutex);
    }

    CXX14_ALWAYS_INLINE unsigned
    _M_load(memory_order __mo)
    {
      (void)__mo;
      ::pthread_mutex_lock(&_M_mutex);
      unsigned __ret = _M_data.load(memory_order_relaxed);
      ::pthread_mutex_unlock(&_M_mutex);
      return __ret;
    }

    CXX14_ALWAYS_INLINE unsigned
    _M_load_when_not_equal(unsigned __val, memory_order __mo)
    {
      (void)__mo;
      ::pthread_mutex_lock(&_M_mutex);
      while (_M_data.load(memory_order_relaxed) == __val)
	::pthread_cond_wait(&_M_condvar, &_M_mutex);
      unsigned __ret = _M_data.load(memory_order_relaxed);
      ::pthread_mutex_unlock(&_M_mutex);
      return __ret;
    }

    CXX14_ALWAYS_INLINE void
    _M_load_when_equal(unsigned __val, memory_order __mo)
    {
      (void)__mo;
      ::pthread_mutex_lock(&_M_mutex);
      while (_M_data.load(memory_order_relaxed) != __val)
	::pthread_cond_wait(&_M_condvar, &_M_mutex);
      ::pthread_mutex_unlock(&_M_mutex);
    }

    // cxx14 适配：chrono::duration<_Rep,_Period> → 相对纳秒（见文件头）。
    CXX14_ALWAYS_INLINE bool
    _M_load_when_equal_for(unsigned __val, memory_order __mo,
	__cxx14_futex_ll __rtime_ns)
    {
      __cxx14_futex_ll __atime_ns = __cxx14_system_now_ns() + __rtime_ns;
      return _M_load_when_equal_until(__val, __mo, __atime_ns);
    }

    // cxx14 适配：chrono::time_point<_Clock,_Duration> → 绝对 CLOCK_REALTIME
    // 纳秒；回退实现直接用该绝对时间交给 pthread_cond_timedwait。
    CXX14_ALWAYS_INLINE bool
    _M_load_when_equal_until(unsigned __val, memory_order __mo,
	__cxx14_futex_ll __atime_ns)
    {
      (void)__mo;
      bool __ret = true;
      ::pthread_mutex_lock(&_M_mutex);
      while (_M_data.load(memory_order_relaxed) != __val)
	{
	  __cxx14_futex_ll __left_ns = __atime_ns - __cxx14_system_now_ns();
	  if (__left_ns <= 0)
	    {
	      __ret = false;
	      break;
	    }
	  struct timespec __deadline;
	  __deadline.tv_sec = (time_t)(__atime_ns / (__cxx14_futex_ll)1000000000);
	  __deadline.tv_nsec = (long)(__atime_ns % (__cxx14_futex_ll)1000000000);
	  int __rc = ::pthread_cond_timedwait(&_M_condvar, &_M_mutex,
	                                      &__deadline);
	  if (__rc == ETIMEDOUT)
	    {
	      __ret = _M_data.load(memory_order_relaxed) == __val;
	      break;
	    }
	}
      ::pthread_mutex_unlock(&_M_mutex);
      return __ret;
    }

    CXX14_ALWAYS_INLINE void
    _M_store_notify_all(unsigned __val, memory_order __mo)
    {
      (void)__mo;
      ::pthread_mutex_lock(&_M_mutex);
      _M_data.store(__val, memory_order_relaxed);
      ::pthread_cond_broadcast(&_M_condvar);
      ::pthread_mutex_unlock(&_M_mutex);
    }

    // ---- GCC 8+ 名字兼容别名（非 GCC 6.4 原文；见文件头）----
    void
    _M_wait(unsigned __old, memory_order __mo)
    { _M_load_when_equal(__old, __mo); }

    bool
    _M_wait_until(unsigned __old, memory_order __mo, __cxx14_futex_ll __atime_ns)
    { return _M_load_when_equal_until(__old, __mo, __atime_ns); }

    void
    _M_notify_one()
    { ::pthread_cond_signal(&_M_condvar); }

    void
    _M_notify_all()
    { ::pthread_cond_broadcast(&_M_condvar); }

  private:
    static __cxx14_futex_ll
    __cxx14_system_now_ns()
    {
      struct timespec __now;
      CXX14_FUTEX_CLOCK_GETTIME(CLOCK_REALTIME, &__now);
      return (__cxx14_futex_ll)__now.tv_sec * (__cxx14_futex_ll)1000000000
        + (__cxx14_futex_ll)__now.tv_nsec;
    }
  };

#else // CXX14_ATOMIC_FUTEX_BUSY_WAIT

  // 既无 futex 也无 pthread 的平台（无系统线程的裸机/RTOS 等）：忙等退化。
  // 语义：值仍由无锁 atomic 保存，wait 以 spin+yield 轮询；无系统线程时
  // 「等待方」与「通知方」不会真正并行，因此本类只在真实并发环境里有意义，
  // 这里保证**可编译、不依赖任何线程系统头/系统调用**（深度扫描 T3 要求）。
  // 超时口径为秒级（::time(0)），wait 期间占 CPU，属文档化退化。
  template <unsigned _Waiter_bit = 0x80000000>
  class __atomic_futex_unsigned
  {
    atomic<unsigned> _M_data;

  public:
    explicit
    __atomic_futex_unsigned(unsigned __data) : _M_data(__data)
    { }

    CXX14_ALWAYS_INLINE unsigned
    _M_load(memory_order __mo)
    {
      return _M_data.load(__mo) & ~_Waiter_bit;
    }

    CXX14_ALWAYS_INLINE unsigned
    _M_load_when_not_equal(unsigned __val, memory_order __mo)
    {
      unsigned __i = _M_load(__mo);
      while ((__i & ~_Waiter_bit) == __val)
	{
	  __cxx14_busy_relax();
	  __i = _M_load(__mo);
	}
      return (__i & ~_Waiter_bit);
    }

    CXX14_ALWAYS_INLINE void
    _M_load_when_equal(unsigned __val, memory_order __mo)
    {
      while (_M_load(__mo) != __val)
	__cxx14_busy_relax();
    }

    // Returns false iff a timeout occurred.
    CXX14_ALWAYS_INLINE bool
    _M_load_when_equal_for(unsigned __val, memory_order __mo,
	__cxx14_futex_ll __rtime_ns)
    {
      __cxx14_futex_ll __atime_ns = __cxx14_system_now_ns() + __rtime_ns;
      return _M_load_when_equal_until(__val, __mo, __atime_ns);
    }

    // Returns false iff a timeout occurred（绝对系统时钟纳秒；秒级精度）。
    CXX14_ALWAYS_INLINE bool
    _M_load_when_equal_until(unsigned __val, memory_order __mo,
	__cxx14_futex_ll __atime_ns)
    {
      while (_M_load(__mo) != __val)
	{
	  if (__cxx14_system_now_ns() >= __atime_ns)
	    return false;
	  __cxx14_busy_relax();
	}
      return true;
    }

    CXX14_ALWAYS_INLINE void
    _M_store_notify_all(unsigned __val, memory_order __mo)
    { _M_data.store(__val, __mo); }

    // ---- GCC 8+ 名字兼容别名（非 GCC 6.4 原文；见文件头）----
    void
    _M_wait(unsigned __old, memory_order __mo)
    { _M_load_when_equal(__old, __mo); }

    bool
    _M_wait_until(unsigned __old, memory_order __mo, __cxx14_futex_ll __atime_ns)
    { return _M_load_when_equal_until(__old, __mo, __atime_ns); }

    void
    _M_notify_one()
    { }

    void
    _M_notify_all()
    { }

  private:
    static void
    __cxx14_busy_relax()
    {
#if defined(__GNUC__) || defined(__clang__)
# if defined(__i386__) || defined(__x86_64__)
      __asm__ __volatile__("pause");
# else
      __asm__ __volatile__("");
# endif
#else
      /* 无可移植的 relax 指令：空循环体即可（退化实现不承诺性能）。 */
#endif
    }

    static __cxx14_futex_ll
    __cxx14_system_now_ns()
    {
      return (__cxx14_futex_ll)::time(0) * (__cxx14_futex_ll)1000000000;
    }
  };

#endif // CXX14_ATOMIC_FUTEX_BUSY_WAIT

} // namespace atomic_futex
} // namespace detail
} // namespace cxx14

#if defined(CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE)
# undef CXX14_ALWAYS_INLINE
# undef CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE
#endif
#undef CXX14_FUTEX_CLOCK_GETTIME

#endif // CXX14_DETAIL_ATOMIC_FUTEX_HPP
