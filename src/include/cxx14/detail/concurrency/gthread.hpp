// -*- C++ -*-
// gthread 平台抽象层（pthread 后端 + 单线程退化）—— 由 GCC 6.4 libstdc++ 改造。
//
// 参考源（只读，C++14 分支）：
//   src/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/gthr.h
//   src/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/gthr-posix.h
//   src/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/gthr-default.h
//   src/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/gthr-single.h
//
// 改造口径（task-38 §0）：
//   * 保留 GCC 的 `__gthread_*` 类型/宏/函数名/注释/控制流；
//   * C++11 设施 C++98 化：`noexcept`→`throw()`、`constexpr` 无、无 `auto`；
//   * __GXX_WEAK__/__gthrw 弱引用机制在 C++98 静态库中无意义（且会引入
//     `__typeof`/`__attribute__((weakref))` 扩展），改为**直接调用** pthread
//     符号；功能语义不变（GCC 注释中的"thread system active"检测退化为
//     编译期后端选择：pthread 后端恒为 active，单线程后端恒 inactive）；
//   * `_GTHREAD_USE_MUTEX_TIMEDLOCK` 平台探测简化为「默认提供，可用
//     CXX14_GTHREAD_NO_TIMEDLOCK 关闭」；
//   * LibObjC 分支、`__BIONIC__`/`__hppa__`/FreeBSD/Solaris 弱符号特判**跳过**
//     （本库不提供 Objective-C 运行时；el6 Linux + MinGW winpthreads 均有
//     pthread_once/pthread_mutex_timedlock 等 POSIX 接口）。
//
// 后端选择：
//   * 默认：POSIX 平台（__unix__/__linux__/__APPLE__/__MINGW32__/__CYGWIN__）
//     使用 pthread 后端（`CXX14_GTHREAD_PTHREAD=1`）；
//   * 定义 `CXX14_GTHREAD_SINGLE` 强制单线程退化（gthr-single 语义）。
//
// 该头是 detail 内部实现，不承诺兼容；后续 mutex/condition_variable/thread
// 任务只读使用，应逐行对照本文件的 `__gthread_*` 命名。

#ifndef _CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP
#define _CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP 1

#include <cstddef>

// 系统头必须在命名空间之外包含（GCC: gthr-posix.h 在全局作用域 include
// <pthread.h>/<sched.h>/<time.h>；本库把 __gthread_* 放进 detail 命名空间，
// 但系统头内容不能跟着进命名空间）。
#include <pthread.h>
#include <sched.h>
#include <time.h>

// 说明：GCC 的 bits/gthr.h 是**全局**名字；本库 <cxx14/...> 头会与 libstdc++
// 自带的 bits/gthr.h（经 <ext/atomicity.h> 间接引入）同 TU 出现，全局
// __gthread_* 会重复定义。故把整族类型/函数放进
// cxx14::detail::concurrency 命名空间；函数名/参数名/注释与 GCC 6.4 完全相同，
// 后续任务在 cxx14 命名空间内可直接用 `using namespace detail::concurrency;`
// 逐行对照改造。宏（__GTHREAD_*）是预处理符号，不受命名空间影响，保持原名。
namespace cxx14
{
namespace detail
{
namespace concurrency
{

// ---------------------------------------------------------------------------
// 后端选择（GCC: gthr.h 末尾 #include <bits/gthr-default.h>）
// ---------------------------------------------------------------------------
#if !defined(CXX14_GTHREAD_SINGLE) \
    && (defined(__unix__) || defined(__linux__) || defined(__APPLE__) \
        || defined(__MINGW32__) || defined(__CYGWIN__) || defined(_WIN32))
# define CXX14_GTHREAD_PTHREAD 1
#endif

#if defined(CXX14_GTHREAD_PTHREAD)

// ===========================================================================
// pthread 后端（GCC: bits/gthr-posix.h）
// ===========================================================================
#define __GTHREADS 1
#define __GTHREADS_CXX0X 1

typedef pthread_t __gthread_t;
typedef pthread_key_t __gthread_key_t;
typedef pthread_once_t __gthread_once_t;
typedef pthread_mutex_t __gthread_mutex_t;
typedef pthread_mutex_t __gthread_recursive_mutex_t;
typedef pthread_cond_t __gthread_cond_t;
typedef struct timespec __gthread_time_t;

/* POSIX like conditional variables are supported.  Please look at comments
   in gthr.h for details. */
#define __GTHREAD_HAS_COND	1

#define __GTHREAD_MUTEX_INIT PTHREAD_MUTEX_INITIALIZER
#define __GTHREAD_MUTEX_INIT_FUNCTION __gthread_mutex_init_function
#define __GTHREAD_ONCE_INIT PTHREAD_ONCE_INIT
#if defined(PTHREAD_RECURSIVE_MUTEX_INITIALIZER)
#define __GTHREAD_RECURSIVE_MUTEX_INIT PTHREAD_RECURSIVE_MUTEX_INITIALIZER
#elif defined(PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP)
#define __GTHREAD_RECURSIVE_MUTEX_INIT PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP
#else
#define __GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION __gthread_recursive_mutex_init_function
#endif
#define __GTHREAD_COND_INIT PTHREAD_COND_INITIALIZER
#define __GTHREAD_TIME_INIT {0,0}

// GCC 6.4 的 __gthrw 弱引用：本库不启用弱符号，但保留同一调用拼写
// `__gthrw_(pthread_xxx)` 以便逐行对照（宏展开为直接调用，见文件头口径）。
#ifndef __gthrw_
#define __gthrw_(name) name
#endif

static inline int
__gthread_active_p (void)
{
  return 1;
}

static inline int
__gthread_create (__gthread_t *__threadid, void *(*__func) (void*),
		  void *__args)
{
  return __gthrw_(pthread_create) (__threadid, NULL, __func, __args);
}

static inline int
__gthread_join (__gthread_t __threadid, void **__value_ptr)
{
  return __gthrw_(pthread_join) (__threadid, __value_ptr);
}

static inline int
__gthread_detach (__gthread_t __threadid)
{
  return __gthrw_(pthread_detach) (__threadid);
}

static inline int
__gthread_equal (__gthread_t __t1, __gthread_t __t2)
{
  return __gthrw_(pthread_equal) (__t1, __t2);
}

static inline __gthread_t
__gthread_self (void)
{
  return __gthrw_(pthread_self) ();
}

static inline int
__gthread_yield (void)
{
  return __gthrw_(sched_yield) ();
}

static inline int
__gthread_once (__gthread_once_t *__once, void (*__func) (void))
{
  if (__gthread_active_p ())
    return __gthrw_(pthread_once) (__once, __func);
  else
    return -1;
}

static inline int
__gthread_key_create (__gthread_key_t *__key, void (*__dtor) (void *))
{
  return __gthrw_(pthread_key_create) (__key, __dtor);
}

static inline int
__gthread_key_delete (__gthread_key_t __key)
{
  return __gthrw_(pthread_key_delete) (__key);
}

static inline void *
__gthread_getspecific (__gthread_key_t __key)
{
  return __gthrw_(pthread_getspecific) (__key);
}

static inline int
__gthread_setspecific (__gthread_key_t __key, const void *__ptr)
{
  return __gthrw_(pthread_setspecific) (__key, __ptr);
}

static inline void
__gthread_mutex_init_function (__gthread_mutex_t *__mutex)
{
  if (__gthread_active_p ())
    __gthrw_(pthread_mutex_init) (__mutex, NULL);
}

static inline int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex)
{
  if (__gthread_active_p ())
    return __gthrw_(pthread_mutex_destroy) (__mutex);
  else
    return 0;
}

static inline int
__gthread_mutex_lock (__gthread_mutex_t *__mutex)
{
  if (__gthread_active_p ())
    return __gthrw_(pthread_mutex_lock) (__mutex);
  else
    return 0;
}

static inline int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex)
{
  if (__gthread_active_p ())
    return __gthrw_(pthread_mutex_trylock) (__mutex);
  else
    return 0;
}

#if !defined(CXX14_GTHREAD_NO_TIMEDLOCK)
static inline int
__gthread_mutex_timedlock (__gthread_mutex_t *__mutex,
			   const __gthread_time_t *__abs_timeout)
{
  if (__gthread_active_p ())
    return __gthrw_(pthread_mutex_timedlock) (__mutex, __abs_timeout);
  else
    return 0;
}
#endif

static inline int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex)
{
  if (__gthread_active_p ())
    return __gthrw_(pthread_mutex_unlock) (__mutex);
  else
    return 0;
}

#if !defined( PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP) \
  || defined(_GTHREAD_USE_RECURSIVE_MUTEX_INIT_FUNC)
static inline int
__gthread_recursive_mutex_init_function (__gthread_recursive_mutex_t *__mutex)
{
  if (__gthread_active_p ())
    {
      pthread_mutexattr_t __attr;
      int __r;

      __r = __gthrw_(pthread_mutexattr_init) (&__attr);
      if (!__r)
	__r = __gthrw_(pthread_mutexattr_settype) (&__attr,
					 PTHREAD_MUTEX_RECURSIVE);
      if (!__r)
	__r = __gthrw_(pthread_mutex_init) (__mutex, &__attr);
      if (!__r)
	__r = __gthrw_(pthread_mutexattr_destroy) (&__attr);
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
__gthread_cond_broadcast (__gthread_cond_t *__cond)
{
  return __gthrw_(pthread_cond_broadcast) (__cond);
}

static inline int
__gthread_cond_signal (__gthread_cond_t *__cond)
{
  return __gthrw_(pthread_cond_signal) (__cond);
}

static inline int
__gthread_cond_wait (__gthread_cond_t *__cond, __gthread_mutex_t *__mutex)
{
  return __gthrw_(pthread_cond_wait) (__cond, __mutex);
}

static inline int
__gthread_cond_timedwait (__gthread_cond_t *__cond, __gthread_mutex_t *__mutex,
			  const __gthread_time_t *__abs_timeout)
{
  return __gthrw_(pthread_cond_timedwait) (__cond, __mutex, __abs_timeout);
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
  return __gthrw_(pthread_cond_destroy) (__cond);
}

#else /* !CXX14_GTHREAD_PTHREAD */

// ===========================================================================
// 单线程退化（GCC: bits/gthr-single.h）
// ===========================================================================
/* Just provide compatibility for mutex handling.  */

typedef int __gthread_key_t;
typedef int __gthread_once_t;
typedef int __gthread_mutex_t;
typedef int __gthread_recursive_mutex_t;
typedef int __gthread_cond_t;
typedef int __gthread_t;
typedef int __gthread_time_t;

#define __GTHREAD_ONCE_INIT 0
#define __GTHREAD_MUTEX_INIT 0
#define __GTHREAD_MUTEX_INIT_FUNCTION(mx) do {} while (0)
#define __GTHREAD_RECURSIVE_MUTEX_INIT 0
#define __GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION(mx) do {} while (0)
#define __GTHREAD_COND_INIT 0
#define __GTHREAD_TIME_INIT {0,0}

#define _GLIBCXX_UNUSED __attribute__((__unused__))

static inline int
__gthread_active_p (void)
{
  return 0;
}

static inline int
__gthread_once (__gthread_once_t *__once _GLIBCXX_UNUSED,
		void (*__func) (void) _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int _GLIBCXX_UNUSED
__gthread_key_create (__gthread_key_t *__key _GLIBCXX_UNUSED,
		      void (*__func) (void *) _GLIBCXX_UNUSED)
{
  return 0;
}

static int _GLIBCXX_UNUSED
__gthread_key_delete (__gthread_key_t __key _GLIBCXX_UNUSED)
{
  return 0;
}

static inline void *
__gthread_getspecific (__gthread_key_t __key _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_setspecific (__gthread_key_t __key _GLIBCXX_UNUSED,
		       const void *__v _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_lock (__gthread_mutex_t *__mutex _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_recursive_mutex_lock (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_lock (__mutex);
}

static inline int
__gthread_recursive_mutex_trylock (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_trylock (__mutex);
}

static inline int
__gthread_recursive_mutex_unlock (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_unlock (__mutex);
}

static inline int
__gthread_recursive_mutex_destroy (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_destroy (__mutex);
}

/* 单线程后端：线程/条件变量接口的退化实现（GCC gthr-single 未提供线程
   创建接口；本库为让上层模板无条件编译，补 -1/0 桩，语义为"无并发能力"）。 */
static inline int
__gthread_create (__gthread_t *__threadid _GLIBCXX_UNUSED,
		  void *(*__func) (void*) _GLIBCXX_UNUSED,
		  void *__args _GLIBCXX_UNUSED)
{
  return -1;
}

static inline int
__gthread_join (__gthread_t __threadid _GLIBCXX_UNUSED,
		void **__value_ptr _GLIBCXX_UNUSED)
{
  return -1;
}

static inline int
__gthread_detach (__gthread_t __threadid _GLIBCXX_UNUSED)
{
  return -1;
}

static inline int
__gthread_equal (__gthread_t __t1 _GLIBCXX_UNUSED,
		 __gthread_t __t2 _GLIBCXX_UNUSED)
{
  return 1;
}

static inline __gthread_t
__gthread_self (void)
{
  return 0;
}

static inline int
__gthread_yield (void)
{
  return 0;
}

static inline int
__gthread_cond_broadcast (__gthread_cond_t *__cond _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_signal (__gthread_cond_t *__cond _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_wait (__gthread_cond_t *__cond _GLIBCXX_UNUSED,
		     __gthread_mutex_t *__mutex _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_timedwait (__gthread_cond_t *__cond _GLIBCXX_UNUSED,
			  __gthread_mutex_t *__mutex _GLIBCXX_UNUSED,
			  const __gthread_time_t *__abs_timeout _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_wait_recursive (__gthread_cond_t *__cond _GLIBCXX_UNUSED,
			       __gthread_recursive_mutex_t *__mutex _GLIBCXX_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_destroy (__gthread_cond_t* __cond _GLIBCXX_UNUSED)
{
  return 0;
}

#undef _GLIBCXX_UNUSED

#endif /* CXX14_GTHREAD_PTHREAD */

} // namespace concurrency
} // namespace detail
} // namespace cxx14

#endif /* _CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP */
