/* MSVC 测试专用 pthread 兼容层（不进入库公共头）。
 * 仅实现 src/tests 里实际用到的子集：mutex/cond/thread join。 */
#ifndef CXX14_TESTS_MSVC_PTHREAD_H
#define CXX14_TESTS_MSVC_PTHREAD_H 1

#include <winsock2.h>
#include <windows.h>
#include <process.h>
#include <stddef.h>
#include <intrin.h>

/* 测试直接使用了 GCC __sync_*；在 MSVC 上映射到等价 Interlocked 原语。 */
#ifndef __sync_fetch_and_add
#define __sync_fetch_and_add(p, v) \
  _InterlockedExchangeAdd(reinterpret_cast<long *>(p), static_cast<long>(v))
#endif
#ifndef __sync_synchronize
#define __sync_synchronize() \
  do { _ReadWriteBarrier(); _mm_mfence(); _ReadWriteBarrier(); } while (0)
#endif

typedef HANDLE pthread_t;

typedef struct {
  CRITICAL_SECTION cs;
  volatile LONG inited;
} pthread_mutex_t;

typedef struct {
  CONDITION_VARIABLE cv;
  volatile LONG inited;
} pthread_cond_t;

#define PTHREAD_MUTEX_INITIALIZER { { 0 }, 0 }
#define PTHREAD_COND_INITIALIZER  { { 0 }, 0 }

static __inline void __cxx14_test_mutex_ensure(pthread_mutex_t *m) {
  if (InterlockedCompareExchange(&m->inited, 1, 0) == 0)
    InitializeCriticalSection(&m->cs);
}
static __inline void __cxx14_test_cond_ensure(pthread_cond_t *c) {
  if (InterlockedCompareExchange(&c->inited, 1, 0) == 0)
    InitializeConditionVariable(&c->cv);
}

static __inline int pthread_mutex_init(pthread_mutex_t *m, const void *) {
  m->inited = 1;
  InitializeCriticalSection(&m->cs);
  return 0;
}
static __inline int pthread_mutex_destroy(pthread_mutex_t *m) {
  if (m->inited) DeleteCriticalSection(&m->cs);
  m->inited = 0;
  return 0;
}
static __inline int pthread_mutex_lock(pthread_mutex_t *m) {
  __cxx14_test_mutex_ensure(m);
  EnterCriticalSection(&m->cs);
  return 0;
}
static __inline int pthread_mutex_unlock(pthread_mutex_t *m) {
  LeaveCriticalSection(&m->cs);
  return 0;
}

static __inline int pthread_cond_init(pthread_cond_t *c, const void *) {
  c->inited = 1;
  InitializeConditionVariable(&c->cv);
  return 0;
}
static __inline int pthread_cond_destroy(pthread_cond_t *c) {
  c->inited = 0;
  return 0;
}
static __inline int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m) {
  __cxx14_test_cond_ensure(c);
  __cxx14_test_mutex_ensure(m);
  SleepConditionVariableCS(&c->cv, &m->cs, INFINITE);
  return 0;
}
static __inline int pthread_cond_signal(pthread_cond_t *c) {
  __cxx14_test_cond_ensure(c);
  WakeConditionVariable(&c->cv);
  return 0;
}
static __inline int pthread_cond_broadcast(pthread_cond_t *c) {
  __cxx14_test_cond_ensure(c);
  WakeAllConditionVariable(&c->cv);
  return 0;
}

typedef struct {
  void *(*fn)(void *);
  void *arg;
} __cxx14_test_thread_ctx;

static __inline unsigned __stdcall __cxx14_test_thread_entry(void *p) {
  __cxx14_test_thread_ctx *ctx = (__cxx14_test_thread_ctx *)p;
  void *(*fn)(void *) = ctx->fn;
  void *arg = ctx->arg;
  free(ctx);
  fn(arg);
  return 0;
}

static __inline int pthread_create(pthread_t *th, const void *,
                                   void *(*fn)(void *), void *arg) {
  __cxx14_test_thread_ctx *ctx =
      (__cxx14_test_thread_ctx *)malloc(sizeof(*ctx));
  if (!ctx) return 1;
  ctx->fn = fn;
  ctx->arg = arg;
  *th = (HANDLE)_beginthreadex(0, 0, __cxx14_test_thread_entry, ctx, 0, 0);
  return *th ? 0 : 1;
}
static __inline int pthread_join(pthread_t th, void **retval) {
  DWORD rc = 0;
  if (retval) *retval = 0;
  if (!th) return 1;
  WaitForSingleObject(th, INFINITE);
  GetExitCodeThread(th, &rc);
  CloseHandle(th);
  return 0;
}

#endif
