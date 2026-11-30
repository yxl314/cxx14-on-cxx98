// src/tests/atomic_test.cpp
// cxx14/atomic/atomic.hpp 的自测 TU（纯 C++98；GCC 与 Clang
// 都要能零告警编译运行）。
//
// 覆盖：
//   1) memory_order 枚举与 fence；
//   2) atomic<int> 单线程全部语义（load/store/exchange/CAS 成功与失败两路、
//      fetch_add/fetch_sub、前后缀 ++/--、+=/-=、operator T、operator=(T)）；
//   3) atomic<long> 100000 次递增 + 原子自由函数；
//   4) atomic<T*> 指针特化（含 fetch_add/fetch_sub 的 CAS 循环）；
//   5) atomic_flag 的 test_and_set/clear；
//   6) spinlock 的基本语义、__atomic_lock_guard 的作用域加锁、thread 互斥；
//   7) 三套后端原语（lock/sync/atomic，按宏可用性裁剪）直测；
//   8) detail::refcount_ops 的 add_ref_lock / increment / decrement_and_test；
//   9) pthread 多线程：4 线程 × 100000 次 fetch_add 结果正确。
//
// 三种后端路径都可重编重跑：
//   -DCXX14_FORCE_ATOMIC_BACKEND / -DCXX14_FORCE_SYNC_BACKEND /
//   -DCXX14_FORCE_LOCK_BACKEND

#include <cxx14/atomic/atomic.hpp>

#include <cstdio>
#include <pthread.h>

namespace
{

int g_checks = 0;
int g_failures = 0;

#define CXX14_CHECK(cond)                                                      \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_failures;                                                        \
        }                                                                      \
    }                                                                          \
  while (0)

// ---------------------------------------------------------------------------
// 1. 内存序枚举与栅栏
// ---------------------------------------------------------------------------
void
test_memory_order()
{
  CXX14_CHECK(cxx14::memory_order_relaxed != cxx14::memory_order_consume);
  CXX14_CHECK(cxx14::memory_order_consume != cxx14::memory_order_acquire);
  CXX14_CHECK(cxx14::memory_order_acquire != cxx14::memory_order_release);
  CXX14_CHECK(cxx14::memory_order_release != cxx14::memory_order_acq_rel);
  CXX14_CHECK(cxx14::memory_order_acq_rel != cxx14::memory_order_seq_cst);

  // 六档栅栏都要能调用；锁/sync 后端会按更强语义实现（弱序被接受）。
  cxx14::atomic_thread_fence(cxx14::memory_order_relaxed);
  cxx14::atomic_thread_fence(cxx14::memory_order_consume);
  cxx14::atomic_thread_fence(cxx14::memory_order_acquire);
  cxx14::atomic_thread_fence(cxx14::memory_order_release);
  cxx14::atomic_thread_fence(cxx14::memory_order_acq_rel);
  cxx14::atomic_thread_fence(cxx14::memory_order_seq_cst);
  cxx14::atomic_signal_fence(cxx14::memory_order_seq_cst);
}

// ---------------------------------------------------------------------------
// 2. atomic<int> 单线程语义
// ---------------------------------------------------------------------------
void
test_atomic_int()
{
  CXX14_CHECK(sizeof(cxx14::atomic<int>) == sizeof(int));

  cxx14::atomic<int> a(1);
  CXX14_CHECK(a.load() == 1);

  a.store(5);
  CXX14_CHECK(a.load() == 5);

  CXX14_CHECK(a.exchange(7) == 5);
  CXX14_CHECK(a.load() == 7);

  // compare_exchange 失败路：expected 被更新为当前值
  int expected = 1;
  CXX14_CHECK(!a.compare_exchange_strong(expected, 9));
  CXX14_CHECK(expected == 7);
  CXX14_CHECK(a.load() == 7);

  // compare_exchange 成功路
  expected = 7;
  CXX14_CHECK(a.compare_exchange_strong(expected, 9));
  CXX14_CHECK(a.load() == 9);

  // weak 版本同样覆盖失败/成功两路
  expected = 100;
  CXX14_CHECK(!a.compare_exchange_weak(expected, 0));
  CXX14_CHECK(expected == 9);
  expected = 9;
  CXX14_CHECK(a.compare_exchange_weak(expected, 10));
  CXX14_CHECK(a.load() == 10);

  // fetch_add/fetch_sub 返回旧值（C++11 语义）
  CXX14_CHECK(a.fetch_add(5) == 10);
  CXX14_CHECK(a.load() == 15);
  CXX14_CHECK(a.fetch_sub(3) == 15);
  CXX14_CHECK(a.load() == 12);

  // 前后缀 ++/--
  CXX14_CHECK(++a == 13);
  CXX14_CHECK(a.load() == 13);
  CXX14_CHECK(a++ == 13);
  CXX14_CHECK(a.load() == 14);
  CXX14_CHECK(--a == 13);
  CXX14_CHECK(a-- == 13);
  CXX14_CHECK(a.load() == 12);

  // += / -=
  CXX14_CHECK((a += 8) == 20);
  CXX14_CHECK(a.load() == 20);
  CXX14_CHECK((a -= 5) == 15);
  CXX14_CHECK(a.load() == 15);

  // operator T() 与 operator=(T)
  int implicit = a;
  CXX14_CHECK(implicit == 15);
  a = 3;
  CXX14_CHECK(a.load() == 3);

  // 带显式 memory_order 的重载
  a.store(42, cxx14::memory_order_relaxed);
  CXX14_CHECK(a.load(cxx14::memory_order_acquire) == 42);
  CXX14_CHECK(a.exchange(43, cxx14::memory_order_acq_rel) == 42);
  expected = 43;
  CXX14_CHECK(a.compare_exchange_strong(
    expected, 44, cxx14::memory_order_acq_rel, cxx14::memory_order_acquire));
  CXX14_CHECK(a.load() == 44);
  expected = 9;
  CXX14_CHECK(!a.compare_exchange_weak(
    expected, 45, cxx14::memory_order_release, cxx14::memory_order_relaxed));
  CXX14_CHECK(expected == 44);
  CXX14_CHECK(a.load() == 44);
}

// ---------------------------------------------------------------------------
// 3. atomic<long> 单线程 100000 次递增 + <atomic> 风格自由函数
// ---------------------------------------------------------------------------
void
test_atomic_long_and_free_functions()
{
  cxx14::atomic<long> counter(0);
  for (int i = 0; i < 100000; ++i)
    counter.fetch_add(1);
  CXX14_CHECK(counter.load() == 100000L);

  std::printf("info: atomic<long>::is_lock_free() = %d, sizeof(long) = %d\n",
              counter.is_lock_free() ? 1 : 0,
              static_cast<int>(sizeof(long)));

  CXX14_CHECK(cxx14::atomic_load(&counter) == 100000L);
  cxx14::atomic_store(&counter, 7L);
  CXX14_CHECK(cxx14::atomic_load_explicit(&counter, cxx14::memory_order_seq_cst)
              == 7L);
  CXX14_CHECK(cxx14::atomic_exchange(&counter, 8L) == 7L);
  CXX14_CHECK(cxx14::atomic_load(&counter) == 8L);

  long expected = 8L;
  CXX14_CHECK(cxx14::atomic_compare_exchange_strong(&counter, &expected, 9L));
  CXX14_CHECK(cxx14::atomic_load(&counter) == 9L);

  expected = 8L;
  CXX14_CHECK(!cxx14::atomic_compare_exchange_weak(&counter, &expected, 10L));
  CXX14_CHECK(expected == 9L);
}

// ---------------------------------------------------------------------------
// 4. atomic<T*> 指针特化
// ---------------------------------------------------------------------------
void
test_atomic_pointer()
{
  CXX14_CHECK(sizeof(cxx14::atomic<int *>) == sizeof(int *));

  int values[4] = { 10, 20, 30, 40 };
  cxx14::atomic<int *> p(&values[0]);
  CXX14_CHECK(p.load() == &values[0]);

  p.store(&values[1]);
  CXX14_CHECK(p.load() == &values[1]);
  CXX14_CHECK(p.exchange(&values[2]) == &values[1]);
  CXX14_CHECK(p.load() == &values[2]);

  // compare_exchange 失败路：expected 被更新
  int *expected = &values[0];
  CXX14_CHECK(!p.compare_exchange_strong(expected, &values[3]));
  CXX14_CHECK(expected == &values[2]);
  CXX14_CHECK(p.load() == &values[2]);

  // compare_exchange 成功路
  expected = &values[2];
  CXX14_CHECK(p.compare_exchange_strong(expected, &values[3]));
  CXX14_CHECK(p.load() == &values[3]);

  // fetch_add/fetch_sub 走 CAS 循环，返回旧指针
  CXX14_CHECK(p.fetch_add(1) == &values[3]);
  CXX14_CHECK(p.fetch_sub(2) == &values[4]); // 旧值：&values[3] + 1
  CXX14_CHECK(p.load() == &values[2]);

  CXX14_CHECK(++p == &values[3]);
  CXX14_CHECK(p-- == &values[3]);
  CXX14_CHECK(p.load() == &values[2]);
  CXX14_CHECK((p += 1) == &values[3]);
  CXX14_CHECK((p -= 2) == &values[1]);

  int *implicit = p;
  CXX14_CHECK(implicit == &values[1]);
  p = &values[0];
  CXX14_CHECK(p.load() == &values[0]);

  // void* 形制：只做 load/store/CAS
  cxx14::atomic<void *> vp(static_cast<void *>(0));
  CXX14_CHECK(vp.load() == static_cast<void *>(0));
  void *raw = &values[0];
  vp.store(raw);
  CXX14_CHECK(vp.load() == raw);
  void *raw_expected = raw;
  CXX14_CHECK(vp.compare_exchange_strong(raw_expected, static_cast<void *>(0)));
  CXX14_CHECK(vp.load() == static_cast<void *>(0));
}

// ---------------------------------------------------------------------------
// 5. atomic_flag
// ---------------------------------------------------------------------------
void
test_atomic_flag()
{
  cxx14::atomic_flag flag;
  CXX14_CHECK(!flag.test_and_set()); // 首次置位：旧值为 false
  CXX14_CHECK(flag.test_and_set());  // 已置位
  flag.clear();
  CXX14_CHECK(!flag.test_and_set());
  flag.clear();
  CXX14_CHECK(!flag.test_and_set(cxx14::memory_order_acq_rel));
  flag.clear(cxx14::memory_order_release);
  CXX14_CHECK(!flag.test_and_set(cxx14::memory_order_seq_cst));

  // 自由函数形式
  cxx14::atomic_flag free_flag;
  CXX14_CHECK(!cxx14::atomic_flag_test_and_set(&free_flag));
  CXX14_CHECK(cxx14::atomic_flag_test_and_set(&free_flag));
  cxx14::atomic_flag_clear(&free_flag);
  CXX14_CHECK(!cxx14::atomic_flag_test_and_set(&free_flag));
  cxx14::atomic_flag_clear(&free_flag);
}

// ---------------------------------------------------------------------------
// 6. spinlock / __atomic_lock_guard
// ---------------------------------------------------------------------------
void
test_spinlock_basic()
{
  cxx14::spinlock lock;
  CXX14_CHECK(lock.try_lock());
  CXX14_CHECK(!lock.try_lock());
  lock.unlock();

  {
    cxx14::__atomic_lock_guard<cxx14::spinlock> guard(lock);
    CXX14_CHECK(!lock.try_lock());
  }
  CXX14_CHECK(lock.try_lock());
  lock.unlock();
}

// ---------------------------------------------------------------------------
// 7. 三套后端原语直测
// ---------------------------------------------------------------------------
template <typename Ops>
void
exercise_ops_backend(const char *name)
{
  int value = 0;
  Ops::store(&value, 5, cxx14::memory_order_seq_cst);
  CXX14_CHECK(value == 5);
  CXX14_CHECK(Ops::load(&value, cxx14::memory_order_acquire) == 5);

  CXX14_CHECK(Ops::exchange(&value, 6, cxx14::memory_order_seq_cst) == 5);
  CXX14_CHECK(value == 6);

  int expected = 6;
  CXX14_CHECK(Ops::compare_exchange(&value,
                                    expected,
                                    7,
                                    cxx14::memory_order_acq_rel,
                                    cxx14::memory_order_relaxed));
  CXX14_CHECK(value == 7);

  expected = 100;
  CXX14_CHECK(!Ops::compare_exchange(&value,
                                     expected,
                                     8,
                                     cxx14::memory_order_acq_rel,
                                     cxx14::memory_order_relaxed));
  CXX14_CHECK(expected == 7);
  CXX14_CHECK(value == 7);

  CXX14_CHECK(Ops::fetch_add(&value, 3, cxx14::memory_order_seq_cst) == 7);
  CXX14_CHECK(value == 10);
  CXX14_CHECK(Ops::fetch_sub(&value, 4, cxx14::memory_order_seq_cst) == 10);
  CXX14_CHECK(value == 6);

  std::printf("info: backend %s ok\n", name);
}

void
test_detail_backends()
{
  typedef cxx14::detail::atomic_ops<cxx14::detail::atomic_backend_lock, int>
    lock_ops;
  exercise_ops_backend<lock_ops>("lock");

#if CXX14_HAS_SYNC_BUILTINS
  typedef cxx14::detail::atomic_ops<cxx14::detail::atomic_backend_sync, int>
    sync_ops;
  exercise_ops_backend<sync_ops>("sync");
#endif

#if CXX14_HAS_ATOMIC_BUILTINS
  typedef cxx14::detail::atomic_ops<cxx14::detail::atomic_backend_atomic, int>
    atomic_ops_type;
  exercise_ops_backend<atomic_ops_type>("atomic");
#endif
}

// ---------------------------------------------------------------------------
// 8. 引用计数底层接口（shared_ptr 控制块用）
// ---------------------------------------------------------------------------
void
test_refcount_ops()
{
  typedef cxx14::detail::refcount_ops<int> rc;

  // add_ref_lock：非 0 才 +1
  int count = 2;
  CXX14_CHECK(rc::add_ref_lock(&count));
  CXX14_CHECK(count == 3);
  rc::increment(&count);
  CXX14_CHECK(count == 4);
  CXX14_CHECK(rc::load(&count) == 4);

  // 递减且未归零
  CXX14_CHECK(!rc::decrement_and_test(&count));
  CXX14_CHECK(count == 3);
  CXX14_CHECK(rc::load_relaxed(&count) == 3);

  // add_ref_lock：为 0 时失败且不修改计数
  int zero = 0;
  CXX14_CHECK(!rc::add_ref_lock(&zero));
  CXX14_CHECK(zero == 0);

  // 递减到 0 返回 true
  int last = 1;
  CXX14_CHECK(rc::decrement_and_test(&last));
  CXX14_CHECK(last == 0);

  // 连续 add_ref_lock：模拟 weak_ptr::lock 的成功路径
  int wcount = 1;
  for (int i = 0; i < 100; ++i)
    CXX14_CHECK(rc::add_ref_lock(&wcount));
  CXX14_CHECK(wcount == 101);
}

// ---------------------------------------------------------------------------
// 9. pthread 多线程测试
// ---------------------------------------------------------------------------
struct CounterJob
{
  cxx14::atomic<long> *counter;
  int iterations;
};

void *
counter_worker(void *arg)
{
  CounterJob *job = static_cast<CounterJob *>(arg);
  for (int i = 0; i < job->iterations; ++i)
    job->counter->fetch_add(1);
  return 0;
}

void
test_threaded_counter()
{
  enum
  {
    thread_count = 4,
    iterations = 100000
  };

  cxx14::atomic<long> counter(0);
  CounterJob job;
  job.counter = &counter;
  job.iterations = iterations;

  pthread_t threads[thread_count];
  int created = 0;
  for (int i = 0; i < thread_count; ++i)
    {
      int rc = pthread_create(&threads[i], 0, &counter_worker, &job);
      CXX14_CHECK(rc == 0);
      if (rc != 0)
        break;
      ++created;
    }
  for (int i = 0; i < created; ++i)
    CXX14_CHECK(pthread_join(threads[i], 0) == 0);

  const long expected = static_cast<long>(thread_count) * iterations;
  CXX14_CHECK(counter.load() == expected);
  std::printf("info: %d threads x %d fetch_add -> %ld (expected %ld)\n",
              static_cast<int>(thread_count),
              static_cast<int>(iterations),
              counter.load(),
              expected);
}

struct LockedCounterJob
{
  cxx14::spinlock *lock;
  long *counter;
  int iterations;
};

void *
locked_counter_worker(void *arg)
{
  LockedCounterJob *job = static_cast<LockedCounterJob *>(arg);
  for (int i = 0; i < job->iterations; ++i)
    {
      cxx14::__atomic_lock_guard<cxx14::spinlock> guard(*job->lock);
      ++(*job->counter);
    }
  return 0;
}

void
test_spinlock_mutual_exclusion()
{
  enum
  {
    thread_count = 4,
    iterations = 50000
  };

  cxx14::spinlock lock;
  long counter = 0;
  LockedCounterJob job;
  job.lock = &lock;
  job.counter = &counter;
  job.iterations = iterations;

  pthread_t threads[thread_count];
  int created = 0;
  for (int i = 0; i < thread_count; ++i)
    {
      int rc = pthread_create(&threads[i], 0, &locked_counter_worker, &job);
      CXX14_CHECK(rc == 0);
      if (rc != 0)
        break;
      ++created;
    }
  for (int i = 0; i < created; ++i)
    CXX14_CHECK(pthread_join(threads[i], 0) == 0);

  const long expected = static_cast<long>(thread_count) * iterations;
  CXX14_CHECK(counter == expected);
  std::printf("info: spinlock 互斥 %d threads x %d -> %ld (expected %ld)\n",
              static_cast<int>(thread_count),
              static_cast<int>(iterations),
              counter,
              expected);
}

struct FlagCounterJob
{
  cxx14::atomic_flag *flag;
  long *counter;
  int iterations;
};

void *
flag_counter_worker(void *arg)
{
  FlagCounterJob *job = static_cast<FlagCounterJob *>(arg);
  for (int i = 0; i < job->iterations; ++i)
    {
      while (job->flag->test_and_set())
        {
        }
      ++(*job->counter);
      job->flag->clear();
    }
  return 0;
}

void
test_atomic_flag_spin()
{
  enum
  {
    thread_count = 2,
    iterations = 20000
  };

  cxx14::atomic_flag flag;
  long counter = 0;
  FlagCounterJob job;
  job.flag = &flag;
  job.counter = &counter;
  job.iterations = iterations;

  pthread_t threads[thread_count];
  int created = 0;
  for (int i = 0; i < thread_count; ++i)
    {
      int rc = pthread_create(&threads[i], 0, &flag_counter_worker, &job);
      CXX14_CHECK(rc == 0);
      if (rc != 0)
        break;
      ++created;
    }
  for (int i = 0; i < created; ++i)
    CXX14_CHECK(pthread_join(threads[i], 0) == 0);

  const long expected = static_cast<long>(thread_count) * iterations;
  CXX14_CHECK(counter == expected);
  std::printf("info: atomic_flag 自旋 %d threads x %d -> %ld (expected %ld)\n",
              static_cast<int>(thread_count),
              static_cast<int>(iterations),
              counter,
              expected);
}

} // namespace

int
main()
{
  std::printf("== cxx14 atomic_test (C++98) ==\n");
  std::printf("info: CXX14_HAS_ATOMIC_BUILTINS=%d CXX14_HAS_SYNC_BUILTINS=%d "
              "CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE=%d CXX14_ATOMIC_BACKEND=%d\n",
              CXX14_HAS_ATOMIC_BUILTINS,
              CXX14_HAS_SYNC_BUILTINS,
              CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE,
              CXX14_ATOMIC_BACKEND);

  test_memory_order();
  test_atomic_int();
  test_atomic_long_and_free_functions();
  test_atomic_pointer();
  test_atomic_flag();
  test_spinlock_basic();
  test_detail_backends();
  test_refcount_ops();
  test_threaded_counter();
  test_spinlock_mutual_exclusion();
  test_atomic_flag_spin();

  std::printf("== %d checks, %d failures ==\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
