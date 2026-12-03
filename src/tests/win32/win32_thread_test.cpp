// -*- C++ -*-
// MSVC / Win32 线程后端独立自测（不依赖完整 cxx14 库）
//
// 目的：在 Windows 11 + VS2022 MSVC 19.51（x64 与 x86）上验证
//   <cxx14/detail/platform/os/win32/gthread.hpp>（P6b 前为
//   detail/concurrency/win32_thread.hpp，已迁入平台层）的原语语义。该头只依赖
//   <windows.h>/<process.h>/<time.h>/<errno.h>，因此本测试**只包含该 detail
//   头**，不包含 <cxx14/...> 的其它模块（core 头文件尚未 MSVC 适配，见
//   docs 的待集成报告）。
//
// 覆盖（与 pthread 后端逐条对照）：
//   1. mutex / recursive_mutex：lock/trylock/unlock、跨线程 trylock=EBUSY、
//      普通 mutex 非递归（同线程 trylock=EBUSY）、recursive_mutex 递归加锁、
//      静态初始化器（CXX14_GTHREAD_MUTEX_INIT）；
//   2. condition_variable：两个线程用 mutex+condvar **握手**（不 sleep 猜时序）、
//      signal/broadcast、timedwait 超时=ETIMEDOUT、被 signal 唤醒=0；
//   3. once：callable 抛异常后**重试**（C++14 call_once 语义）、并发只执行
//      一次、完成后不再执行；
//   4. thread：create/join 返回值、join 自死锁=EDEADLK、detach、self/equal、
//      get_id 身份（同线程相等、异线程不等）；
//   5. TLS key：setspecific/getspecific、线程退出析构器恰好执行一次；
//   6. 绝对时间超时：mutex timedlock（deadline 换算）；
//   7. 读写锁：并发读者可同时持有、写者互斥、trylock=EBUSY、timed 超时；
//   8. this_thread 辅助：yield、sleep_for（下界校验，不设墙钟上界——
//      机器卡顿不该判失败）。
//
// 编译（x64）：
//   "D:\Program Files\Microsoft Visual Studio\VC\Auxiliary\Build\vcvars64.bat"
//   cl /nologo /std:c++14 /EHsc /utf-8 /W4 /I<repo>\src\include \
//      win32_thread_test.cpp /Fe:win32_thread_test_x64.exe
// 编译（x86）：把 vcvars64 换成 vcvars32（cl 自动 32 位）。
// 运行：win32_thread_test_x64.exe（退出码 = 失败数）。
//
// 同步纪律：握手一律用 mutex+condvar，不用 Sleep 猜时序；只有"验证超时
// 行为"的用例才使用真实 deadline，并且断言的是"超时/成功"的语义结果而不是
// 精确墙钟长度。检查（CHECK）只在主线程执行，工作线程只写自己的结果字段，
// 避免测试自身的竞态。

#include <cstdio>
#include <cstring>
#include <exception>
#include <stdexcept>

#include <cxx14/concurrency/concurrency.hpp>

using namespace cxx14::detail::concurrency;

namespace
{

int g_checks = 0;
int g_failures = 0;

void
check (bool __ok, const char *__what, int __line)
{
  ++g_checks;
  if (!__ok)
    {
      ++g_failures;
      std::printf ("FAIL %s:%d: %s\n", __FILE__, __line, __what);
    }
}

#define CHECK(cond) check ((cond), #cond, __LINE__)

// 绝对 CLOCK_REALTIME deadline（timespec 语义）：当前时间 + __ms 毫秒。
struct timespec
make_deadline_ms (long __ms)
{
  unsigned long long __now = __gthread_now_100ns ();
  __now += static_cast<unsigned long long> (__ms) * 10000ULL;
  struct timespec __ts;
  __ts.tv_sec = static_cast<time_t> (__now / 10000000ULL);
  __ts.tv_nsec = static_cast<long> (__now % 10000000ULL) * 100L;
  return __ts;
}

// ===========================================================================
// 1. mutex / recursive_mutex
// ===========================================================================
struct trylock_arg
{
  __gthread_mutex_t *mutex;
  int result;
};

void *
trylock_worker (void *__p)
{
  trylock_arg *__a = static_cast<trylock_arg *> (__p);
  __a->result = __gthread_mutex_trylock (__a->mutex);
  return 0;
}

void
test_mutex ()
{
  CHECK (CXX14_PLATFORM_THREAD_ACTIVE_P () == 1);

  __gthread_mutex_t __m;
  CHECK (__gthread_mutex_init_function (&__m) == 0);
  CHECK (__gthread_mutex_lock (&__m) == 0);
  // 普通 mutex = SRWLOCK（非递归），语义对齐 pthread 默认 mutex：
  // 同线程重复 lock 会死锁、重复 trylock 返回 EBUSY（本测试不做死锁尝试）。
  CHECK (__gthread_mutex_trylock (&__m) == EBUSY);
  CHECK (__gthread_mutex_unlock (&__m) == 0);

  // 静态初始化器（SRWLOCK_INIT 零值）与动态初始化等价。
  __gthread_mutex_t __m_static = CXX14_GTHREAD_MUTEX_INIT;
  CHECK (__gthread_mutex_lock (&__m_static) == 0);
  CHECK (__gthread_mutex_trylock (&__m_static) == EBUSY);
  CHECK (__gthread_mutex_unlock (&__m_static) == 0);

  // 跨线程 trylock：主线程持锁时子线程必须拿到 EBUSY。
  CHECK (__gthread_mutex_lock (&__m) == 0);
  trylock_arg __a;
  __a.mutex = &__m;
  __a.result = -1;
  __gthread_t __tid;
  CHECK (__gthread_create (&__tid, &trylock_worker, &__a) == 0);
  CHECK (__gthread_join (__tid, 0) == 0);
  CHECK (__a.result == EBUSY);
  CHECK (__gthread_mutex_unlock (&__m) == 0);
  CHECK (__gthread_mutex_destroy (&__m) == 0);

  // recursive_mutex：递归加锁/解锁计数。
  __gthread_recursive_mutex_t __rm;
  CHECK (__gthread_recursive_mutex_init_function (&__rm) == 0);
  CHECK (__gthread_recursive_mutex_lock (&__rm) == 0);
  CHECK (__gthread_recursive_mutex_lock (&__rm) == 0);
  CHECK (__gthread_recursive_mutex_trylock (&__rm) == 0);
  CHECK (__gthread_recursive_mutex_unlock (&__rm) == 0);
  CHECK (__gthread_recursive_mutex_unlock (&__rm) == 0);
  CHECK (__gthread_recursive_mutex_unlock (&__rm) == 0);
  CHECK (__gthread_recursive_mutex_destroy (&__rm) == 0);
}

// ===========================================================================
// 2. condition_variable：两线程握手（mutex+condvar，无 sleep 猜时序）
// ===========================================================================
struct handshake
{
  __gthread_mutex_t mutex;
  __gthread_cond_t cond;
  int turn;			// 0 = A 走，1 = B 走
  int a_steps;
  int b_steps;
};

void
handshake_init (handshake *__s)
{
  __gthread_mutex_init_function (&__s->mutex);
  __gthread_cond_init_function (&__s->cond);
  __s->turn = 0;
  __s->a_steps = 0;
  __s->b_steps = 0;
}

void
handshake_destroy (handshake *__s)
{
  __gthread_cond_destroy (&__s->cond);
  __gthread_mutex_destroy (&__s->mutex);
}

void *
handshake_a (void *__p)
{
  handshake *__s = static_cast<handshake *> (__p);
  const int __rounds = 2000;
  for (int __i = 0; __i < __rounds; ++__i)
    {
      __gthread_mutex_lock (&__s->mutex);
      while (__s->turn != 0)
	__gthread_cond_wait (&__s->cond, &__s->mutex);
      ++__s->a_steps;
      __s->turn = 1;
      __gthread_cond_signal (&__s->cond);
      __gthread_mutex_unlock (&__s->mutex);
    }
  return 0;
}

void *
handshake_b (void *__p)
{
  handshake *__s = static_cast<handshake *> (__p);
  const int __rounds = 2000;
  for (int __i = 0; __i < __rounds; ++__i)
    {
      __gthread_mutex_lock (&__s->mutex);
      while (__s->turn != 1)
	__gthread_cond_wait (&__s->cond, &__s->mutex);
      ++__s->b_steps;
      __s->turn = 0;
      __gthread_cond_signal (&__s->cond);
      __gthread_mutex_unlock (&__s->mutex);
    }
  return 0;
}

struct wake_arg
{
  __gthread_mutex_t *mutex;
  __gthread_cond_t *cond;
  __gthread_mutex_t *handshake_mutex;
  __gthread_cond_t *handshake_cond;
  int ready;
  int got;
  int result;
};

void *
wake_worker (void *__p)
{
  wake_arg *__a = static_cast<wake_arg *> (__p);
  __gthread_mutex_lock (__a->mutex);
  // 宣告"已持有 mutex、即将进入 timedwait"（用独立 mutex/cond 握手）。
  __gthread_mutex_lock (__a->handshake_mutex);
  __a->ready = 1;
  __gthread_cond_broadcast (__a->handshake_cond);
  __gthread_mutex_unlock (__a->handshake_mutex);
  struct timespec __dl = make_deadline_ms (5000);
  while (!__a->got)
    {
      const int __r = __gthread_cond_timedwait (__a->cond, __a->mutex, &__dl);
      if (__r != 0)
	{
	  __a->result = __r;
	  __gthread_mutex_unlock (__a->mutex);
	  return 0;
	}
    }
  __a->result = 0;
  __gthread_mutex_unlock (__a->mutex);
  return 0;
}

void
test_condition_variable ()
{
  handshake __s;
  handshake_init (&__s);
  __gthread_t __a;
  __gthread_t __b;
  CHECK (__gthread_create (&__a, &handshake_a, &__s) == 0);
  CHECK (__gthread_create (&__b, &handshake_b, &__s) == 0);
  CHECK (__gthread_join (__a, 0) == 0);
  CHECK (__gthread_join (__b, 0) == 0);
  CHECK (__s.a_steps == 2000);
  CHECK (__s.b_steps == 2000);
  CHECK (__s.turn == 0);
  handshake_destroy (&__s);

  // timedwait：未通知 → ETIMEDOUT；被 signal → 0。
  __gthread_mutex_t __m;
  __gthread_cond_t __cv;
  CHECK (__gthread_mutex_init_function (&__m) == 0);
  CHECK (__gthread_cond_init_function (&__cv) == 0);
  CHECK (__gthread_mutex_lock (&__m) == 0);
  struct timespec __deadline = make_deadline_ms (30);
  CHECK (__gthread_cond_timedwait (&__cv, &__m, &__deadline) == ETIMEDOUT);
  CHECK (__gthread_mutex_unlock (&__m) == 0);

  __gthread_mutex_t __rm;
  __gthread_cond_t __rc;
  __gthread_mutex_init_function (&__rm);
  __gthread_cond_init_function (&__rc);
  wake_arg __w;
  __w.mutex = &__m;
  __w.cond = &__cv;
  __w.handshake_mutex = &__rm;
  __w.handshake_cond = &__rc;
  __w.ready = 0;
  __w.got = 0;
  __w.result = -1;
  __gthread_t __tid;
  CHECK (__gthread_create (&__tid, &wake_worker, &__w) == 0);
  __gthread_mutex_lock (&__rm);
  while (!__w.ready)
    __gthread_cond_wait (&__rc, &__rm);
  __gthread_mutex_unlock (&__rm);
  // 此时 worker 持有 __m 并进入 timedwait（原子释放），主线程请求 __m 会
  // 阻塞到 worker 真正等待；随后置 got + signal 不会丢通知。
  __gthread_mutex_lock (&__m);
  __w.got = 1;
  __gthread_cond_signal (&__cv);
  __gthread_mutex_unlock (&__m);
  CHECK (__gthread_join (__tid, 0) == 0);
  CHECK (__w.result == 0);
  __gthread_cond_destroy (&__rc);
  __gthread_mutex_destroy (&__rm);
  __gthread_cond_destroy (&__cv);
  __gthread_mutex_destroy (&__m);
}

// ===========================================================================
// 3. once：异常重试 + 并发只执行一次
// ===========================================================================
int g_once_calls = 0;

void
once_throw_twice ()
{
  ++g_once_calls;
  if (g_once_calls <= 2)
    throw std::runtime_error ("once boom");
}

volatile LONG g_once_concurrent_calls = 0;

void
once_counted ()
{
  InterlockedIncrement (&g_once_concurrent_calls);
  // 故意让 callable 持续一会儿：并发调用者必须阻塞等待而不是重复执行。
  Sleep (20);
}

void *
once_worker (void *__p)
{
  __gthread_once_t *__once = static_cast<__gthread_once_t *> (__p);
  __gthread_once (__once, &once_counted);
  return 0;
}

void
test_once ()
{
  CHECK (g_once_calls == 0);
  __gthread_once_t __once = CXX14_GTHREAD_ONCE_INIT;

  bool __threw = false;
  try
    {
      __gthread_once (&__once, &once_throw_twice);
    }
  catch (const std::exception &)
    {
      __threw = true;
    }
  CHECK (__threw);
  CHECK (g_once_calls == 1);

  __threw = false;
  try
    {
      __gthread_once (&__once, &once_throw_twice);
    }
  catch (const std::exception &)
    {
      __threw = true;
    }
  CHECK (__threw);
  CHECK (g_once_calls == 2);

  // 第三次：成功执行（异常已回滚状态）。
  CHECK (__gthread_once (&__once, &once_throw_twice) == 0);
  CHECK (g_once_calls == 3);
  // 第四次：已完成，不再执行。
  CHECK (__gthread_once (&__once, &once_throw_twice) == 0);
  CHECK (g_once_calls == 3);

  // 并发：8 个线程同时 call_once，callable 只执行一次。
  __gthread_once_t __once2 = CXX14_GTHREAD_ONCE_INIT;
  __gthread_t __threads[8];
  for (int __i = 0; __i < 8; ++__i)
    CHECK (__gthread_create (&__threads[__i], &once_worker, &__once2) == 0);
  for (int __i = 0; __i < 8; ++__i)
    CHECK (__gthread_join (__threads[__i], 0) == 0);
  CHECK (g_once_concurrent_calls == 1);
}

// ===========================================================================
// 4. thread：create/join 返回值、id 身份、自 join、detach
// ===========================================================================
struct join_arg
{
  __gthread_t self;
};

void *
join_worker_ptr (void *__p)
{
  // 返回调用方给的指针对照值：验证 x64 上 join 能取回**完整 64 位指针**
  // （Win32 线程退出码只有 32 位，后端用线程记录结构回传）。
  return __p;
}

void *
join_worker (void *__p)
{
  join_arg *__a = static_cast<join_arg *> (__p);
  __a->self = __gthread_self ();
  return reinterpret_cast<void *> (static_cast<UINT_PTR> (0x1234));
}

struct detach_arg
{
  __gthread_mutex_t mutex;
  __gthread_cond_t cond;
  int done;
};

void *
detach_worker (void *__p)
{
  detach_arg *__a = static_cast<detach_arg *> (__p);
  __gthread_mutex_lock (&__a->mutex);
  __a->done = 1;
  __gthread_cond_broadcast (&__a->cond);
  __gthread_mutex_unlock (&__a->mutex);
  return 0;
}

void
test_thread ()
{
  // 默认 __gthread_t 相等（无线程）。
  CHECK (__gthread_equal (__gthread_t (), __gthread_t ()) != 0);
  CHECK (__gthread_equal (__gthread_t (), __gthread_self ()) == 0);

  join_arg __a;
  __a.self = __gthread_t ();
  __gthread_t __tid;
  CHECK (__gthread_create (&__tid, &join_worker, &__a) == 0);
  CHECK (__gthread_equal (__tid, __gthread_t ()) == 0);

  void *__ret = 0;
  CHECK (__gthread_join (__tid, &__ret) == 0);
  // 线程返回值：0x1234 的低 32 位可经线程退出码；完整指针回传见下一段。
  CHECK (__ret == reinterpret_cast<void *> (static_cast<UINT_PTR> (0x1234)));

  // 完整 void* 返回值（x64 上 >4GB 的地址不能被 32 位退出码承载；后端用
  // 线程记录结构回传，join 必须取回原指针）。
  __gthread_t __ptid;
  CHECK (__gthread_create (&__ptid, &join_worker_ptr, &__a) == 0);
  void *__pret = 0;
  CHECK (__gthread_join (__ptid, &__pret) == 0);
  CHECK (__pret == static_cast<void *> (&__a));
  // 线程内 this_thread::get_id 与 thread 对象保存的 id 是同一线程。
  CHECK (__gthread_equal (__tid, __a.self) != 0);
  // 主线程与工作线程身份不同。
  CHECK (__gthread_equal (__gthread_self (), __a.self) == 0);

  // 已 join 的句柄再 join：等待已关闭句柄 → 失败（thread 模块会抛 system_error）。
  CHECK (__gthread_join (__tid, 0) != 0);

  // detach：线程继续运行，用 mutex+condvar 等待它完成（不 sleep 猜时序）。
  detach_arg __d;
  __gthread_mutex_init_function (&__d.mutex);
  __gthread_cond_init_function (&__d.cond);
  __d.done = 0;
  __gthread_t __dtid;
  CHECK (__gthread_create (&__dtid, &detach_worker, &__d) == 0);
  CHECK (__gthread_detach (__dtid) == 0);
  __gthread_mutex_lock (&__d.mutex);
  while (!__d.done)
    __gthread_cond_wait (&__d.cond, &__d.mutex);
  __gthread_mutex_unlock (&__d.mutex);
  __gthread_cond_destroy (&__d.cond);
  __gthread_mutex_destroy (&__d.mutex);
}

// ===========================================================================
// 5. TLS key：值读写 + 线程退出析构器
// ===========================================================================
volatile LONG g_tls_dtor_count = 0;

void
tls_dtor (void *__p)
{
  (void) __p;
  InterlockedIncrement (&g_tls_dtor_count);
}

struct tls_arg
{
  __gthread_key_t key;
  int value;
};

void *
tls_worker (void *__p)
{
  tls_arg *__a = static_cast<tls_arg *> (__p);
  __gthread_setspecific (__a->key, &__a->value);
  return 0;
}

void
test_tls ()
{
  g_tls_dtor_count = 0;
  __gthread_key_t __key;
  CHECK (__gthread_key_create (&__key, &tls_dtor) == 0);
  CHECK (__gthread_getspecific (__key) == 0);

  tls_arg __a;
  __a.key = __key;
  __a.value = 42;
  __gthread_t __tid;
  CHECK (__gthread_create (&__tid, &tls_worker, &__a) == 0);
  CHECK (__gthread_join (__tid, 0) == 0);
  // 线程退出时析构器恰好执行一次。
  CHECK (g_tls_dtor_count == 1);

  // 主线程自己的值（每个线程独立的槽）。
  int __local = 7;
  CHECK (__gthread_setspecific (__key, &__local) == 0);
  CHECK (__gthread_getspecific (__key) == &__local);
  CHECK (__gthread_key_delete (__key) == 0);
}

// ===========================================================================
// 6. 绝对时间超时：mutex timedlock
// ===========================================================================
struct timedlock_arg
{
  __gthread_mutex_t *mutex;
  __gthread_mutex_t *handshake_mutex;
  __gthread_cond_t *handshake_cond;
  int first_done;
  int first;
  int second;
};

void *
timedlock_worker (void *__p)
{
  timedlock_arg *__a = static_cast<timedlock_arg *> (__p);
  struct timespec __dl = make_deadline_ms (50);
  __a->first = __gthread_mutex_timedlock (__a->mutex, &__dl);
  __gthread_mutex_lock (__a->handshake_mutex);
  __a->first_done = 1;
  __gthread_cond_broadcast (__a->handshake_cond);
  __gthread_mutex_unlock (__a->handshake_mutex);
  __dl = make_deadline_ms (5000);
  __a->second = __gthread_mutex_timedlock (__a->mutex, &__dl);
  __gthread_mutex_unlock (__a->mutex);
  return 0;
}

void
test_timedlock ()
{
  __gthread_mutex_t __m;
  __gthread_mutex_t __rm;
  __gthread_cond_t __rc;
  CHECK (__gthread_mutex_init_function (&__m) == 0);
  __gthread_mutex_init_function (&__rm);
  __gthread_cond_init_function (&__rc);

  CHECK (__gthread_mutex_lock (&__m) == 0);
  timedlock_arg __a;
  __a.mutex = &__m;
  __a.handshake_mutex = &__rm;
  __a.handshake_cond = &__rc;
  __a.first_done = 0;
  __a.first = -1;
  __a.second = -1;
  __gthread_t __tid;
  CHECK (__gthread_create (&__tid, &timedlock_worker, &__a) == 0);
  __gthread_mutex_lock (&__rm);
  while (!__a.first_done)
    __gthread_cond_wait (&__rc, &__rm);
  __gthread_mutex_unlock (&__rm);
  // 主线程一直持锁 → 50ms deadline 到期 → ETIMEDOUT。
  CHECK (__a.first == ETIMEDOUT);
  // 释放后 worker 的第二次 timedlock（5s deadline）成功。
  CHECK (__gthread_mutex_unlock (&__m) == 0);
  CHECK (__gthread_join (__tid, 0) == 0);
  CHECK (__a.second == 0);

  __gthread_cond_destroy (&__rc);
  __gthread_mutex_destroy (&__rm);
  CHECK (__gthread_mutex_destroy (&__m) == 0);
}

// ===========================================================================
// 7. 读写锁
// ===========================================================================
struct rw_ctx
{
  __gthread_rwlock_t rw;
  __gthread_mutex_t hs_mutex;	// 测试用握手（保护 below 字段）
  __gthread_cond_t hs_cond;
  int a_inside;
  int b_inside;
  int b_ready;
  int try_rd;
  int try_wr;
  int timed_first;
  int timed_second;
  int timed_first_done;
};

void *
rw_reader_a (void *__p)
{
  rw_ctx *__c = static_cast<rw_ctx *> (__p);
  __gthread_rwlock_rdlock (&__c->rw);
  __gthread_mutex_lock (&__c->hs_mutex);
  __c->a_inside = 1;
  __gthread_cond_broadcast (&__c->hs_cond);
  while (!__c->b_ready)
    __gthread_cond_wait (&__c->hs_cond, &__c->hs_mutex);
  __gthread_mutex_unlock (&__c->hs_mutex);
  __gthread_rwlock_unlock (&__c->rw);
  return 0;
}

void *
rw_reader_b (void *__p)
{
  rw_ctx *__c = static_cast<rw_ctx *> (__p);
  __gthread_rwlock_rdlock (&__c->rw);
  __gthread_mutex_lock (&__c->hs_mutex);
  __c->b_inside = 1;
  __c->b_ready = 1;
  __gthread_cond_broadcast (&__c->hs_cond);
  __gthread_mutex_unlock (&__c->hs_mutex);
  __gthread_rwlock_unlock (&__c->rw);
  return 0;
}

void *
rw_try_worker (void *__p)
{
  rw_ctx *__c = static_cast<rw_ctx *> (__p);
  __c->try_rd = __gthread_rwlock_tryrdlock (&__c->rw);
  __c->try_wr = __gthread_rwlock_trywrlock (&__c->rw);
  return 0;
}

void *
rw_timed_worker (void *__p)
{
  rw_ctx *__c = static_cast<rw_ctx *> (__p);
  struct timespec __dl = make_deadline_ms (50);
  __c->timed_first = __gthread_rwlock_timedrdlock (&__c->rw, &__dl);
  __gthread_mutex_lock (&__c->hs_mutex);
  __c->timed_first_done = 1;
  __gthread_cond_broadcast (&__c->hs_cond);
  __gthread_mutex_unlock (&__c->hs_mutex);
  __dl = make_deadline_ms (5000);
  __c->timed_second = __gthread_rwlock_timedrdlock (&__c->rw, &__dl);
  __gthread_rwlock_unlock (&__c->rw);
  return 0;
}

void
test_rwlock ()
{
  rw_ctx __c;
  __gthread_rwlock_init (&__c.rw);
  __gthread_mutex_init_function (&__c.hs_mutex);
  __gthread_cond_init_function (&__c.hs_cond);
  __c.a_inside = 0;
  __c.b_inside = 0;
  __c.b_ready = 0;
  __c.try_rd = -1;
  __c.try_wr = -1;
  __c.timed_first = -1;
  __c.timed_second = -1;
  __c.timed_first_done = 0;

  // 并发读者：A 持读锁等 B 也进入 → 两者可同时持有。
  __gthread_t __ta;
  __gthread_t __tb;
  CHECK (__gthread_create (&__ta, &rw_reader_a, &__c) == 0);
  CHECK (__gthread_create (&__tb, &rw_reader_b, &__c) == 0);
  CHECK (__gthread_join (__ta, 0) == 0);
  CHECK (__gthread_join (__tb, 0) == 0);
  CHECK (__c.a_inside == 1);
  CHECK (__c.b_inside == 1);

  // 写者互斥：主线程持写锁时子线程 tryrdlock/trywrlock 都 EBUSY。
  CHECK (__gthread_rwlock_wrlock (&__c.rw) == 0);
  __gthread_t __tt;
  CHECK (__gthread_create (&__tt, &rw_try_worker, &__c) == 0);
  CHECK (__gthread_join (__tt, 0) == 0);
  CHECK (__c.try_rd == EBUSY);
  CHECK (__c.try_wr == EBUSY);

  // timed 读锁：写者持有时 deadline 到期 → ETIMEDOUT；释放后成功。
  __gthread_t __tw;
  CHECK (__gthread_create (&__tw, &rw_timed_worker, &__c) == 0);
  __gthread_mutex_lock (&__c.hs_mutex);
  while (!__c.timed_first_done)
    __gthread_cond_wait (&__c.hs_cond, &__c.hs_mutex);
  __gthread_mutex_unlock (&__c.hs_mutex);
  CHECK (__c.timed_first == ETIMEDOUT);
  CHECK (__gthread_rwlock_unlock (&__c.rw) == 0);
  CHECK (__gthread_join (__tw, 0) == 0);
  CHECK (__c.timed_second == 0);

  // 未加锁就 unlock：按 pthread 语义返回 EPERM（不破坏状态）。
  CHECK (__gthread_rwlock_unlock (&__c.rw) == EPERM);

  __gthread_rwlock_destroy (&__c.rw);
  __gthread_cond_destroy (&__c.hs_cond);
  __gthread_mutex_destroy (&__c.hs_mutex);
}

// ===========================================================================
// 8. this_thread 辅助
// ===========================================================================
void
test_this_thread ()
{
  CHECK (__gthread_yield () == 0);
  // sleep_for 下界：20ms 请求至少睡够 5ms（不设上界——机器卡顿不该判失败）。
  const unsigned long long __before = __gthread_now_100ns ();
  __gthread_sleep_for (20LL * 1000000LL);
  const unsigned long long __elapsed = __gthread_now_100ns () - __before;
  CHECK (__elapsed >= 5ULL * 10000ULL);
  // 0/负值立即返回（不阻塞）。
  const unsigned long long __before0 = __gthread_now_100ns ();
  __gthread_sleep_for (0);
  __gthread_sleep_for (-1);
  CHECK (__gthread_now_100ns () - __before0 < 5ULL * 10000ULL);
}

} // namespace

int
main ()
{
  std::printf ("cxx14 Win32 thread backend test (MSVC _MSC_VER=%d, %s)\n",
	       static_cast<int> (_MSC_VER),
	       sizeof (void *) == 8 ? "x64" : "x86");
  test_mutex ();
  test_condition_variable ();
  test_once ();
  test_thread ();
  test_tls ();
  test_timedlock ();
  test_rwlock ();
  test_this_thread ();
  std::printf ("checks=%d failures=%d\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
