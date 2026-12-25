#ifndef CXX14_DETAIL_PLATFORM_OS_SINGLE_GTHREAD_HPP
#define CXX14_DETAIL_PLATFORM_OS_SINGLE_GTHREAD_HPP 1

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace concurrency
{

#if defined(_MSC_VER)
# pragma warning(push)
# pragma warning(disable: 4100)
# pragma warning(disable: 4505)
# define CXX14_UNUSED
#else
# define CXX14_UNUSED __attribute__((__unused__))
#endif

typedef int __gthread_key_t;
typedef int __gthread_once_t;
typedef int __gthread_mutex_t;
typedef int __gthread_recursive_mutex_t;
typedef int __gthread_cond_t;
typedef int __gthread_t;
typedef int __gthread_time_t;

#define CXX14_GTHREAD_ONCE_INIT 0
#define CXX14_GTHREAD_MUTEX_INIT 0
#define CXX14_GTHREAD_COND_INIT 0
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT 0
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION(mx) do {} while (0)

static inline int
CXX14_PLATFORM_THREAD_ACTIVE_P (void)
{
  return 0;
}

static inline int
__gthread_once (__gthread_once_t *__once CXX14_UNUSED,
		void (*__func) (void) CXX14_UNUSED)
{
  return 0;
}

static inline int CXX14_UNUSED
__gthread_key_create (__gthread_key_t *__key CXX14_UNUSED,
		      void (*__func) (void *) CXX14_UNUSED)
{
  return 0;
}

static int CXX14_UNUSED
__gthread_key_delete (__gthread_key_t __key CXX14_UNUSED)
{
  return 0;
}

static inline void *
__gthread_getspecific (__gthread_key_t __key CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_setspecific (__gthread_key_t __key CXX14_UNUSED,
		       const void *__v CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_init_function (__gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_lock (__gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex CXX14_UNUSED)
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

static inline int
__gthread_create (__gthread_t *__threadid CXX14_UNUSED,
		  void *(*__func) (void*) CXX14_UNUSED,
		  void *__args CXX14_UNUSED)
{
  return -1;
}

static inline int
__gthread_join (__gthread_t __threadid CXX14_UNUSED,
		void **__value_ptr CXX14_UNUSED)
{
  return -1;
}

static inline int
__gthread_detach (__gthread_t __threadid CXX14_UNUSED)
{
  return -1;
}

static inline int
__gthread_equal (__gthread_t __t1 CXX14_UNUSED,
		 __gthread_t __t2 CXX14_UNUSED)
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
__gthread_cond_init_function (__gthread_cond_t *__cond CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_broadcast (__gthread_cond_t *__cond CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_signal (__gthread_cond_t *__cond CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_wait (__gthread_cond_t *__cond CXX14_UNUSED,
		     __gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_timedwait (__gthread_cond_t *__cond CXX14_UNUSED,
			  __gthread_mutex_t *__mutex CXX14_UNUSED,
			  const __gthread_time_t *__abs_timeout CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_wait_recursive (__gthread_cond_t *__cond CXX14_UNUSED,
			       __gthread_recursive_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_destroy (__gthread_cond_t* __cond CXX14_UNUSED)
{
  return 0;
}

#define CXX14_GTHREAD_HAS_RWLOCK_TIMED 0
typedef int __gthread_rwlock_t;

static inline int
__gthread_rwlock_init (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_destroy (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_rdlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_tryrdlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_wrlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_trywrlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_unlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

#undef CXX14_UNUSED
#if defined(_MSC_VER)
# pragma warning(pop)
#endif

}
}
}

#endif
