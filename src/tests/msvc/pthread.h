// -*- C++ -*-
// 测试专用 pthread 子集（MSVC / Win32）—— **不是库公共头**
//
// 用途：`src/tests/*.cpp` 里的并发/原子自测直接用 POSIX pthread 起线程、做
// mutex/condvar 握手（这在 Linux/MinGW 门禁下是权威路径）。MSVC 没有
// <pthread.h>，本文件用 Win32 API 实现**测试实际用到的那部分** pthread 语义，
// 让同一份测试源码能在 cl 下编译运行，不需要为了 MSVC 改写测试逻辑：
//
//   线程        pthread_t / pthread_create / pthread_join / pthread_detach /
//               pthread_self / pthread_equal / pthread_exit
//   互斥量      pthread_mutex_t / init / destroy / lock / trylock / timedlock /
//               unlock（SRWLOCK：静态初始化 = PTHREAD_MUTEX_INITIALIZER）
//   条件变量    pthread_cond_t / init / destroy / wait / timedwait / signal /
//               broadcast（CONDITION_VARIABLE + SRW）
//   once        pthread_once_t / PTHREAD_ONCE_INIT / pthread_once
//   TLS key     pthread_key_t / key_create / key_delete / getspecific /
//               setspecific（TlsAlloc；**不模拟 key 析构器**，当前测试未使用）
//
// 启用方式（见 tools/msvc/run_one.bat）：测试编译命令加
//   /I "<src>\tests\msvc"
// 使 `#include <pthread.h>` 优先命中本文件：本目录另带 <sys/time.h> 兼容层
// （gettimeofday/struct timeval），本头一并包含它，POSIX 测试用到的
// gettimeofday 也在 cl 下可用。
//
// 非 MSVC 编译器（GNU/Linux、MinGW winpthreads、Clang）走 `#include_next`，
// 使用真实系统头——同一份测试源码在 POSIX 门禁下行为完全不变。
//
// 语义边界（测试专用，故意最小）：
//   * pthread_mutex_t = **SRWLOCK**（非递归）。测试里的普通 mutex 均不递归；
//     cxx14::recursive_mutex 由库自身后端提供，不经过这里。
//   * PTHREAD_MUTEX_INITIALIZER / PTHREAD_COND_INITIALIZER 分别就是
//     SRWLOCK_INIT / CONDITION_VARIABLE_INIT（零值静态初始化，与 pthread 的
//     静态初始化器语义等价）。
//   * timedlock/timedwait 的绝对时间按 POSIX CLOCK_REALTIME 语义（FILETIME
//     换算成 Unix 墙钟），实现为「绝对 deadline + 1ms 轮询」，与库内 Win32
//     后端的超时口径一致（不早于 deadline 放弃，可能晚于 deadline 返回）。
//   * pthread_t = HANDLE（_beginthreadex 返回）；pthread_self 返回
//     GetCurrentThread 伪句柄，pthread_equal 用 CompareObjectHandles 比较。
//   * 本头只覆盖测试用到的子集；未实现的 pthread_* 名字不声明，误用即编译期
//     暴露（不伪造可用）。

#ifndef CXX14_TESTS_MSVC_PTHREAD_H
#define CXX14_TESTS_MSVC_PTHREAD_H 1

#if !defined(_MSC_VER)
# include_next <pthread.h>
#else

// 显式提示（每次 MSVC 编译都会出现在构建日志里）：本文件是**测试专用 Win32
// 模拟层**，不是 POSIX pthread 的等价实现。使用它的测试通过只代表"在该模拟
// 层上的行为"，不得计为 POSIX/公开矩阵通过；被掩盖的平台差异逐项列在同目录
// README「掩盖的平台差异」表。禁止把该层结果加入任何白名单。
#ifndef CXX14_TESTS_MSVC_COMPAT_NOTICE
# define CXX14_TESTS_MSVC_COMPAT_NOTICE 1
# pragma message("cxx14-tests-msvc-compat: Win32 pthread 测试模拟层（非 POSIX 等价），结果不得计为 POSIX 通过")
#endif
#define CXX14_TESTS_MSVC_COMPAT_LAYER 1

// <windows.h> 宏卫生：测试只需要 Win32 线程原语，避免 min/max 宏泄漏到测试
// 代码里（测试包含顺序可能是 cxx14 头在前、pthread.h 在后）。
#ifndef WIN32_LEAN_AND_MEAN
# define WIN32_LEAN_AND_MEAN 1
# define CXX14_TESTS_PTHREAD_UNDEF_LEAN 1
#endif
#ifndef NOMINMAX
# define NOMINMAX 1
# define CXX14_TESTS_PTHREAD_UNDEF_NOMINMAX 1
#endif
#include <windows.h>
#include <process.h>
#ifdef CXX14_TESTS_PTHREAD_UNDEF_NOMINMAX
# undef NOMINMAX
# undef CXX14_TESTS_PTHREAD_UNDEF_NOMINMAX
#endif
#ifdef CXX14_TESTS_PTHREAD_UNDEF_LEAN
# undef WIN32_LEAN_AND_MEAN
# undef CXX14_TESTS_PTHREAD_UNDEF_LEAN
#endif

#include <errno.h>
#include <stddef.h>
#include <time.h>

// 本目录的 <sys/time.h> 兼容层（struct timeval + gettimeofday）；POSIX 测试
// 的超时换算是基于墙钟 gettimeofday 的。
#include <sys/time.h>

#ifndef ETIMEDOUT
# define ETIMEDOUT 138
#endif
#ifndef EBUSY
# define EBUSY 16
#endif

typedef HANDLE pthread_t;
typedef SRWLOCK pthread_mutex_t;
typedef CONDITION_VARIABLE pthread_cond_t;
typedef INIT_ONCE pthread_once_t;
typedef DWORD pthread_key_t;

// 属性对象：测试一律传 0，故只需前向声明（不完整类型指针可接 0）。
struct pthread_mutexattr_t;
struct pthread_condattr_t;
struct pthread_attr_t;

#define PTHREAD_MUTEX_INITIALIZER SRWLOCK_INIT
#define PTHREAD_COND_INITIALIZER CONDITION_VARIABLE_INIT
#define PTHREAD_ONCE_INIT INIT_ONCE_STATIC_INIT

/* =========================================================================
 * 绝对 CLOCK_REALTIME timespec → 剩余毫秒（Win32 超时是相对时间）
 * ========================================================================= */
static inline int
cxx14_tests_pthread_deadline_ms (const struct timespec *__abs_timeout)
{
  const unsigned long long __deadline
    = static_cast<unsigned long long> (__abs_timeout->tv_sec) * 10000000ULL
      + static_cast<unsigned long long> (__abs_timeout->tv_nsec) / 100ULL;
  const unsigned long long __now = cxx14_tests_msvc_now_100ns ();
  if (__now >= __deadline)
    return 0;
  const unsigned long long __ms = (__deadline - __now + 9999ULL) / 10000ULL;
  return __ms > 0x7FFFFFFFULL ? 0x7FFFFFFF : static_cast<int> (__ms);
}

/* =========================================================================
 * 线程
 * ========================================================================= */
struct cxx14_tests_pthread_start
{
  void *(*_M_fn) (void *);
  void *_M_arg;
};

static inline unsigned __stdcall
cxx14_tests_pthread_trampoline (void *__p)
{
  cxx14_tests_pthread_start *__s
    = static_cast<cxx14_tests_pthread_start *> (__p);
  void *__ret = __s->_M_fn (__s->_M_arg);
  delete __s;
  return static_cast<unsigned> (reinterpret_cast<UINT_PTR> (__ret));
}

static inline int
pthread_create (pthread_t *__th, const struct pthread_attr_t *,
		void *(*__fn) (void *), void *__arg)
{
  cxx14_tests_pthread_start *__s = new cxx14_tests_pthread_start;
  __s->_M_fn = __fn;
  __s->_M_arg = __arg;
  const UINT_PTR __h
    = _beginthreadex (0, 0, &cxx14_tests_pthread_trampoline, __s, 0, 0);
  if (!__h)
    {
      delete __s;
      return errno != 0 ? errno : EAGAIN;
    }
  *__th = reinterpret_cast<HANDLE> (__h);
  return 0;
}

static inline int
pthread_join (pthread_t __th, void **__retval)
{
  if (__th == 0)
    return EINVAL;
  if (WaitForSingleObject (__th, INFINITE) == WAIT_FAILED)
    return EINVAL;
  DWORD __code = 0;
  GetExitCodeThread (__th, &__code);
  if (__retval)
    *__retval = reinterpret_cast<void *> (static_cast<UINT_PTR> (__code));
  CloseHandle (__th);
  return 0;
}

static inline int
pthread_detach (pthread_t __th)
{
  if (__th == 0)
    return EINVAL;
  return CloseHandle (__th) ? 0 : EINVAL;
}

static inline pthread_t
pthread_self (void)
{
  return GetCurrentThread ();
}

static inline int
pthread_equal (pthread_t __a, pthread_t __b)
{
  if (__a == __b)
    return 1;
  return CompareObjectHandles (__a, __b) ? 1 : 0;
}

static inline void
pthread_exit (void *__retval)
{
  _endthreadex (static_cast<unsigned> (
      reinterpret_cast<UINT_PTR> (__retval)));
}

/* =========================================================================
 * 互斥量（SRWLOCK：非递归，测试的普通 mutex 语义）
 * ========================================================================= */
static inline int
pthread_mutex_init (pthread_mutex_t *__m, const struct pthread_mutexattr_t *)
{
  InitializeSRWLock (__m);
  return 0;
}

static inline int
pthread_mutex_destroy (pthread_mutex_t *)
{
  return 0;
}

static inline int
pthread_mutex_lock (pthread_mutex_t *__m)
{
  AcquireSRWLockExclusive (__m);
  return 0;
}

static inline int
pthread_mutex_trylock (pthread_mutex_t *__m)
{
  return TryAcquireSRWLockExclusive (__m) ? 0 : EBUSY;
}

static inline int
pthread_mutex_unlock (pthread_mutex_t *__m)
{
  ReleaseSRWLockExclusive (__m);
  return 0;
}

static inline int
pthread_mutex_timedlock (pthread_mutex_t *__m,
			 const struct timespec *__abs_timeout)
{
  for (;;)
    {
      if (TryAcquireSRWLockExclusive (__m))
	return 0;
      const int __ms = cxx14_tests_pthread_deadline_ms (__abs_timeout);
      if (__ms == 0)
	return ETIMEDOUT;
      Sleep (1);
    }
}

/* =========================================================================
 * 条件变量（CONDITION_VARIABLE + SRW）
 * ========================================================================= */
static inline int
pthread_cond_init (pthread_cond_t *__c, const struct pthread_condattr_t *)
{
  InitializeConditionVariable (__c);
  return 0;
}

static inline int
pthread_cond_destroy (pthread_cond_t *)
{
  return 0;
}

static inline int
pthread_cond_signal (pthread_cond_t *__c)
{
  WakeConditionVariable (__c);
  return 0;
}

static inline int
pthread_cond_broadcast (pthread_cond_t *__c)
{
  WakeAllConditionVariable (__c);
  return 0;
}

static inline int
pthread_cond_wait (pthread_cond_t *__c, pthread_mutex_t *__m)
{
  if (!SleepConditionVariableSRW (__c, __m, INFINITE, 0))
    return GetLastError () == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
  return 0;
}

static inline int
pthread_cond_timedwait (pthread_cond_t *__c, pthread_mutex_t *__m,
			const struct timespec *__abs_timeout)
{
  const int __ms = cxx14_tests_pthread_deadline_ms (__abs_timeout);
  if (__ms == 0)
    return ETIMEDOUT;
  if (!SleepConditionVariableSRW (__c, __m, static_cast<DWORD> (__ms), 0))
    return GetLastError () == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
  return 0;
}

/* =========================================================================
 * pthread_once（INIT_ONCE；回调不抛异常——测试的 once 回调都是简单函数）
 * ========================================================================= */
struct cxx14_tests_pthread_once_arg
{
  void (*_M_fn) (void);
};

static inline BOOL CALLBACK
cxx14_tests_pthread_once_cb (PINIT_ONCE, PVOID __p, PVOID *)
{
  static_cast<cxx14_tests_pthread_once_arg *> (__p)->_M_fn ();
  return TRUE;
}

static inline int
pthread_once (pthread_once_t *__once, void (*__fn) (void))
{
  cxx14_tests_pthread_once_arg __a;
  __a._M_fn = __fn;
  return InitOnceExecuteOnce (__once, &cxx14_tests_pthread_once_cb, &__a, 0)
	     ? 0 : EINVAL;
}

/* =========================================================================
 * 线程私有数据（TlsAlloc 简化实现；**不模拟注销时析构器**）
 * ========================================================================= */
static inline int
pthread_key_create (pthread_key_t *__key, void (*) (void *))
{
  const DWORD __index = TlsAlloc ();
  if (__index == TLS_OUT_OF_INDEXES)
    return EAGAIN;
  *__key = __index;
  return 0;
}

static inline int
pthread_key_delete (pthread_key_t __key)
{
  return TlsFree (__key) ? 0 : EINVAL;
}

static inline void *
pthread_getspecific (pthread_key_t __key)
{
  return TlsGetValue (__key);
}

static inline int
pthread_setspecific (pthread_key_t __key, const void *__value)
{
  return TlsSetValue (__key, const_cast<void *> (__value)) ? 0 : EINVAL;
}

#endif // _MSC_VER

#endif // CXX14_TESTS_MSVC_PTHREAD_H
