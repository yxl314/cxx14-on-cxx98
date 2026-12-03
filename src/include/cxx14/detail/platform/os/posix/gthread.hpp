// -*- C++ -*-
// cxx14/detail/platform/os/posix/gthread.hpp —— POSIX（pthread）gthread 后端
//
// 平台层 P1：本文件由 detail/concurrency/gthread.hpp 在选中
// CXX14_GTHREAD_PTHREAD 时包含（薄转发层只做 include 选择，不实现语义）。
// 内容为从旧 detail/concurrency/gthread.hpp 的 pthread 分支**原样迁移**的
// __gthread_* 原语（GCC 6.4 bits/gthr-posix.h 的 C++98 改造，逐行保真）；
// P1 不改变任何行为，后续 P2a 在本文档内重构/补齐（保持超时与错误码语义）。
//
// 系统头必须在命名空间之外包含（GCC: gthr-posix.h 在全局作用域 include
// <pthread.h>/<sched.h>/<time.h>；本库把 __gthread_* 放进 detail 命名空间，
// 但系统头内容不能跟着进命名空间）。
//
// 本目录是 OS 后端轴：允许原始平台宏（__APPLE__ 等）、系统头与内建 —— 与
// detect.hpp 的探测边界不同，这里做的是实现映射；业务头/select/ 不得模仿。

#ifndef _CXX14_DETAIL_PLATFORM_OS_POSIX_GTHREAD_HPP
#define _CXX14_DETAIL_PLATFORM_OS_POSIX_GTHREAD_HPP 1

#include <cstddef>

#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <errno.h>

/* P2a：定时路径（macOS 缺失 pthread_mutex_timedlock / rwlock_timed* 时的
 * deadline 轮询回退）复用本目录的 POSIX clock 原语，避免 gthread 内再重复一套
 * clock_gettime 口径；clock.hpp 只含 POSIX 系统头与归一化平台宏，无循环依赖。 */
#include <cxx14/detail/platform/os/posix/clock.hpp>

namespace cxx14
{
namespace detail
{
namespace concurrency
{

// ===========================================================================
// pthread 后端（GCC: bits/gthr-posix.h）
// ===========================================================================
#define CXX14_GTHREADS 1
#define CXX14_GTHREADS_CXX0X 1

typedef pthread_t __gthread_t;
typedef pthread_key_t __gthread_key_t;
typedef pthread_once_t __gthread_once_t;
typedef pthread_mutex_t __gthread_mutex_t;
typedef pthread_mutex_t __gthread_recursive_mutex_t;
typedef pthread_cond_t __gthread_cond_t;
typedef struct timespec __gthread_time_t;

/* POSIX like conditional variables are supported.  Please look at comments
   in gthr.h for details. */
#define CXX14_GTHREAD_HAS_COND	1

#define CXX14_GTHREAD_MUTEX_INIT PTHREAD_MUTEX_INITIALIZER
#define CXX14_GTHREAD_MUTEX_INIT_FUNCTION __gthread_mutex_init_function
#define CXX14_GTHREAD_ONCE_INIT PTHREAD_ONCE_INIT
#if defined(PTHREAD_RECURSIVE_MUTEX_INITIALIZER)
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT PTHREAD_RECURSIVE_MUTEX_INITIALIZER
#elif defined(PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP)
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP
#else
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION __gthread_recursive_mutex_init_function
#endif
#define CXX14_GTHREAD_COND_INIT PTHREAD_COND_INITIALIZER
#define CXX14_GTHREAD_TIME_INIT {0,0}

// GCC 6.4 的 __gthrw 弱引用机制：本库不启用弱符号，统一展开为直接调用。
// 宏名必须用本库私有的 CXX14_GTHRW_（**不能**沿用 GCC 的 `__gthrw_`）：宿主
// libstdc++ 的 <bits/gthr.h> 把 __gthrw_(name) 定义为 __gthrw_##name 的弱符号
// 映射，且只声明它自己用到的 pthread 函数；若本头沿用该宏名，在「先包含宿主
// gthr、再包含 cxx14 伞头」的 TU（std_interop_test）里，本头新增的
// pthread_rwlock_* 调用会被映射成未声明的 __gthrw_pthread_rwlock_* 而编不过。
#define CXX14_GTHRW_(name) name

static inline int
CXX14_PLATFORM_THREAD_ACTIVE_P (void)
{
  return 1;
}

static inline int
__gthread_create (__gthread_t *__threadid, void *(*__func) (void*),
		  void *__args)
{
  return CXX14_GTHRW_(pthread_create) (__threadid, NULL, __func, __args);
}

static inline int
__gthread_join (__gthread_t __threadid, void **__value_ptr)
{
  return CXX14_GTHRW_(pthread_join) (__threadid, __value_ptr);
}

static inline int
__gthread_detach (__gthread_t __threadid)
{
  return CXX14_GTHRW_(pthread_detach) (__threadid);
}

static inline int
__gthread_equal (__gthread_t __t1, __gthread_t __t2)
{
  return CXX14_GTHRW_(pthread_equal) (__t1, __t2);
}

static inline __gthread_t
__gthread_self (void)
{
  return CXX14_GTHRW_(pthread_self) ();
}

static inline int
__gthread_yield (void)
{
  return CXX14_GTHRW_(sched_yield) ();
}

static inline int
__gthread_once (__gthread_once_t *__once, void (*__func) (void))
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_once) (__once, __func);
  else
    return -1;
}

static inline int
__gthread_key_create (__gthread_key_t *__key, void (*__dtor) (void *))
{
  return CXX14_GTHRW_(pthread_key_create) (__key, __dtor);
}

static inline int
__gthread_key_delete (__gthread_key_t __key)
{
  return CXX14_GTHRW_(pthread_key_delete) (__key);
}

static inline void *
__gthread_getspecific (__gthread_key_t __key)
{
  return CXX14_GTHRW_(pthread_getspecific) (__key);
}

static inline int
__gthread_setspecific (__gthread_key_t __key, const void *__ptr)
{
  return CXX14_GTHRW_(pthread_setspecific) (__key, __ptr);
}

static inline void
__gthread_mutex_init_function (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    CXX14_GTHRW_(pthread_mutex_init) (__mutex, NULL);
}

static inline int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_destroy) (__mutex);
  else
    return 0;
}

static inline int
__gthread_mutex_lock (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_lock) (__mutex);
  else
    return 0;
}

static inline int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_trylock) (__mutex);
  else
    return 0;
}

#if !defined(CXX14_GTHREAD_NO_TIMEDLOCK)
# if defined(__APPLE__)
/* macOS 没有 pthread_mutex_timedlock；用 trylock + 1ms 睡眠在绝对
   CLOCK_REALTIME 截止时间前轮询（这是平台能力缺口的标准模拟，语义仍是
   “最多等到 deadline”，不是用 sleep 猜同步）。P2a：截止时间比较改用
   posix::clock::now_realtime_ns（与本目录 clock 原语同一口径）。 */
static inline int
__gthread_mutex_timedlock (__gthread_mutex_t *__mutex,
			   const __gthread_time_t *__abs_timeout)
{
  if (!CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return 0;
  const cxx14::detail::platform::posix::clock_rep __deadline
      = cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_sec)
	* cxx14::detail::platform::posix::clock_rep (1000000000)
	+ cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_nsec);
  for (;;)
    {
      int __r = CXX14_GTHRW_(pthread_mutex_trylock) (__mutex);
      if (__r != EBUSY)
	return __r;
      if (cxx14::detail::platform::posix::clock::now_realtime_ns () >= __deadline)
	return ETIMEDOUT;
      struct timespec __nap;
      __nap.tv_sec = 0;
      __nap.tv_nsec = 1000000L;
      nanosleep (&__nap, 0);
    }
}
# else
static inline int
__gthread_mutex_timedlock (__gthread_mutex_t *__mutex,
			   const __gthread_time_t *__abs_timeout)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_timedlock) (__mutex, __abs_timeout);
  else
    return 0;
}
# endif
#endif

static inline int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_mutex_unlock) (__mutex);
  else
    return 0;
}

#if !defined( PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP) \
  || defined(_GTHREAD_USE_RECURSIVE_MUTEX_INIT_FUNC)
static inline int
__gthread_recursive_mutex_init_function (__gthread_recursive_mutex_t *__mutex)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    {
      pthread_mutexattr_t __attr;
      int __r;

      __r = CXX14_GTHRW_(pthread_mutexattr_init) (&__attr);
      if (!__r)
	__r = CXX14_GTHRW_(pthread_mutexattr_settype) (&__attr,
					 PTHREAD_MUTEX_RECURSIVE);
      if (!__r)
	__r = CXX14_GTHRW_(pthread_mutex_init) (__mutex, &__attr);
      if (!__r)
	__r = CXX14_GTHRW_(pthread_mutexattr_destroy) (&__attr);
      return __r;
    }
  return 0;
}
#endif

static inline int
__gthread_recursive_mutex_lock (__gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_mutex_lock (__mutex);
}

static inline int
__gthread_recursive_mutex_trylock (__gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_mutex_trylock (__mutex);
}

#if !defined(CXX14_GTHREAD_NO_TIMEDLOCK)
static inline int
__gthread_recursive_mutex_timedlock (__gthread_recursive_mutex_t *__mutex,
				     const __gthread_time_t *__abs_timeout)
{
  return cxx14::detail::concurrency::__gthread_mutex_timedlock (__mutex, __abs_timeout);
}
#endif

static inline int
__gthread_recursive_mutex_unlock (__gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_mutex_unlock (__mutex);
}

static inline int
__gthread_recursive_mutex_destroy (__gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_mutex_destroy (__mutex);
}

static inline int
__gthread_cond_init_function (__gthread_cond_t *__cond)
{
  return CXX14_GTHRW_(pthread_cond_init) (__cond, 0);
}

static inline int
__gthread_cond_broadcast (__gthread_cond_t *__cond)
{
  return CXX14_GTHRW_(pthread_cond_broadcast) (__cond);
}

static inline int
__gthread_cond_signal (__gthread_cond_t *__cond)
{
  return CXX14_GTHRW_(pthread_cond_signal) (__cond);
}

static inline int
__gthread_cond_wait (__gthread_cond_t *__cond, __gthread_mutex_t *__mutex)
{
  return CXX14_GTHRW_(pthread_cond_wait) (__cond, __mutex);
}

static inline int
__gthread_cond_timedwait (__gthread_cond_t *__cond, __gthread_mutex_t *__mutex,
			  const __gthread_time_t *__abs_timeout)
{
  return CXX14_GTHRW_(pthread_cond_timedwait) (__cond, __mutex, __abs_timeout);
}

static inline int
__gthread_cond_wait_recursive (__gthread_cond_t *__cond,
			       __gthread_recursive_mutex_t *__mutex)
{
  return cxx14::detail::concurrency::__gthread_cond_wait (__cond, __mutex);
}

static inline int
__gthread_cond_destroy (__gthread_cond_t* __cond)
{
  return CXX14_GTHRW_(pthread_cond_destroy) (__cond);
}

// ---------------------------------------------------------------------------
// 读写锁原语（非 GCC gthr 原文；cxx14 新增，供 <shared_mutex> 使用）
//
// GCC 6.4 的 <shared_mutex> 直接调 pthread_rwlock_*（bits/std_mutex.h 之外的
// 少数直接平台调用点）。本库按「平台原语集中在 gthread.hpp」的纪律把它收在
// 这里：公共头 cxx14/concurrency/shared_mutex.hpp 只调 __gthread_rwlock_*，
// 不直接出现 pthread API（红线 §12-6）。
//
// 能力宏：
//   CXX14_GTHREAD_HAS_RWLOCK        1 = 有读写锁原语（pthread 后端或单线程退化）
//   CXX14_GTHREAD_HAS_RWLOCK_TIMED  1 = 有带超时的读写锁原语（pthread 平台探测）
// ---------------------------------------------------------------------------
#define CXX14_GTHREAD_HAS_RWLOCK 1

typedef pthread_rwlock_t __gthread_rwlock_t;

#if defined(PTHREAD_RWLOCK_INITIALIZER)
#define CXX14_GTHREAD_RWLOCK_INIT PTHREAD_RWLOCK_INITIALIZER
#endif

static inline int
__gthread_rwlock_init (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_init) (__rwlock, NULL);
  return 0;
}

static inline int
__gthread_rwlock_destroy (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_destroy) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_rdlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_rdlock) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_tryrdlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_tryrdlock) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_wrlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_wrlock) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_trywrlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_trywrlock) (__rwlock);
  return 0;
}

static inline int
__gthread_rwlock_unlock (__gthread_rwlock_t *__rwlock)
{
  if (CXX14_PLATFORM_THREAD_ACTIVE_P ())
    return CXX14_GTHRW_(pthread_rwlock_unlock) (__rwlock);
  return 0;
}

/* 带超时的读写锁：POSIX 2001 的 pthread_rwlock_timed*（绝对 CLOCK_REALTIME）。
 * 平台探测口径：本库已验证的 pthread 平台（Linux/Apple/FreeBSD/Cygwin/
 * MinGW winpthreads）都提供；其它 POSIX 平台若没有，则 CXX14_GTHREAD_HAS_
 * RWLOCK_TIMED=0，shared_mutex 退化为「trylock + 让出 CPU 轮询」（B 边界）。 */
#if defined(__linux__) || defined(__FreeBSD__) \
    || defined(__CYGWIN__) || defined(__MINGW32__)
# define CXX14_GTHREAD_HAS_RWLOCK_TIMED 1

static inline int
__gthread_rwlock_timedrdlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  return CXX14_GTHRW_(pthread_rwlock_timedrdlock) (__rwlock, __abs_timeout);
}

static inline int
__gthread_rwlock_timedwrlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  return CXX14_GTHRW_(pthread_rwlock_timedwrlock) (__rwlock, __abs_timeout);
}
#elif defined(__APPLE__)
# define CXX14_GTHREAD_HAS_RWLOCK_TIMED 1
/* macOS 也没有 pthread_rwlock_timed*；同样按绝对 deadline 轮询 trylock
   （P2a：deadline 比较复用 posix::clock::now_realtime_ns）。 */
static inline int
__gthread_rwlock_timedrdlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  const cxx14::detail::platform::posix::clock_rep __deadline
      = cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_sec)
	* cxx14::detail::platform::posix::clock_rep (1000000000)
	+ cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_nsec);
  for (;;)
    {
      int __r = CXX14_GTHRW_(pthread_rwlock_tryrdlock) (__rwlock);
      if (__r != EBUSY)
	return __r;
      if (cxx14::detail::platform::posix::clock::now_realtime_ns () >= __deadline)
	return ETIMEDOUT;
      struct timespec __nap;
      __nap.tv_sec = 0;
      __nap.tv_nsec = 1000000L;
      nanosleep (&__nap, 0);
    }
}

static inline int
__gthread_rwlock_timedwrlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  const cxx14::detail::platform::posix::clock_rep __deadline
      = cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_sec)
	* cxx14::detail::platform::posix::clock_rep (1000000000)
	+ cxx14::detail::platform::posix::clock_rep (__abs_timeout->tv_nsec);
  for (;;)
    {
      int __r = CXX14_GTHRW_(pthread_rwlock_trywrlock) (__rwlock);
      if (__r != EBUSY)
	return __r;
      if (cxx14::detail::platform::posix::clock::now_realtime_ns () >= __deadline)
	return ETIMEDOUT;
      struct timespec __nap;
      __nap.tv_sec = 0;
      __nap.tv_nsec = 1000000L;
      nanosleep (&__nap, 0);
    }
}
#else
# define CXX14_GTHREAD_HAS_RWLOCK_TIMED 0
#endif

} // namespace concurrency
} // namespace detail
} // namespace cxx14

#undef CXX14_GTHRW_

#endif // _CXX14_DETAIL_PLATFORM_OS_POSIX_GTHREAD_HPP
