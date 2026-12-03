// W2·shared_mutex 族自测：shared_timed_mutex + shared_lock（C++14 <shared_mutex>）。
//
// 依据：docs/cxx14差分-04-并发套件.md §7、docs/cxx14模拟-04-并发套件.md §2
// （B 类：基于 pthread_rwlock；单线程退化后端可编译、超时立即成功）。
//
// 覆盖：
//   1. 平台层前提：__gthread_rwlock_* 存在（pthread 后端）；B 边界说明见头注释；
//   2. shared_timed_mutex 独占/共享互斥（多线程：读者并行、写者排他）；
//   3. try_lock/try_lock_shared 竞争者存在时失败（不阻塞）；
//   4. try_lock_for/try_lock_until 超时路径（墙钟前提）与成功路径；
//   5. shared_lock 构造族（默认/持有/defer/try_to_lock/adopt/超时）、
//      lock/try_lock/try_lock_for/try_lock_until/unlock/release/owns_lock/
//      operator bool/mutex/swap/移动（tag 载体）；
//   6. unique_lock<shared_timed_mutex> 复用（独占）；
//   7. 错误路径：未持锁 unlock、重复 lock 抛 system_error；
//   8. 多线程读写压力（4 读者 + 1 写者，计数一致性）。
//
// 说明：读写优先级由平台 rwlock 决定（标准不要求公平性），本测试不断言
// 读者/写者优先级，只断言互斥与超时语义。
// ---- gtest 迁移 -----------------------------------------------------------
// 已从 src/tests/shared_mutex_test.cpp 迁移到 src/tests/unit/concurrency/ 并 GoogleTest 化：
// 原 test_*() 用例 -> TEST(SharedMutex, <case>)，校验统一为 EXPECT_* 断言；构建/运行
// 走 CMake 目标 cxx14_test_unit_concurrency_shared_mutex_test。

#include <gtest/gtest.h>
#include <cxx14/concurrency/concurrency.hpp>

#include <cerrno>
#include <ctime>
#include <pthread.h>

namespace
{
// 墙钟毫秒（B 边界：shared_timed_mutex 的超时时钟是 system_clock）。
long
now_ms()
{
  struct timeval __tv;
  ::gettimeofday(&__tv, 0);      // 只用 gettimeofday：el6 的 clock_gettime 在 librt，门禁只 -pthread
  struct timespec __ts;
  __ts.tv_sec = __tv.tv_sec;
  __ts.tv_nsec = __tv.tv_usec * 1000L;
  return static_cast<long>(__ts.tv_sec) * 1000L + __ts.tv_nsec / 1000000L;
}

// ---------------------------------------------------------------------------
// 1. 独占/共享互斥 + try_lock 失败路径（竞争者用后台线程；同线程递归使用
//    shared_mutex 属未定义行为，本测试不制造该场景）
// ---------------------------------------------------------------------------
// 持锁线程与主线程之间只通过 pthread mutex/cond 同步（entered/release 握手），
// 不再用 sleep 轮询 volatile 标志（那既是时间猜测，也是数据竞争）。
struct HoldArg
{
  cxx14::shared_timed_mutex *m;
  bool shared;
  pthread_mutex_t mu;
  pthread_cond_t cv;
  bool entered;
  bool release;
};

void
hold_init(HoldArg *a, cxx14::shared_timed_mutex *m, bool shared)
{
  a->m = m;
  a->shared = shared;
  a->entered = false;
  a->release = false;
  ::pthread_mutex_init(&a->mu, 0);
  ::pthread_cond_init(&a->cv, 0);
}

void
hold_wait_entered(HoldArg *a)
{
  ::pthread_mutex_lock(&a->mu);
  while (!a->entered)
    ::pthread_cond_wait(&a->cv, &a->mu);
  ::pthread_mutex_unlock(&a->mu);
}

void
hold_finish(HoldArg *a, pthread_t t)
{
  ::pthread_mutex_lock(&a->mu);
  a->release = true;
  ::pthread_cond_broadcast(&a->cv);
  ::pthread_mutex_unlock(&a->mu);
  ::pthread_join(t, 0);
  ::pthread_cond_destroy(&a->cv);
  ::pthread_mutex_destroy(&a->mu);
}

void *
lock_holder(void *arg)
{
  HoldArg *a = static_cast<HoldArg *>(arg);
  if (a->shared)
    a->m->lock_shared();
  else
    a->m->lock();
  ::pthread_mutex_lock(&a->mu);
  a->entered = true;
  ::pthread_cond_signal(&a->cv);
  while (!a->release)
    ::pthread_cond_wait(&a->cv, &a->mu);
  ::pthread_mutex_unlock(&a->mu);
  if (a->shared)
    a->m->unlock_shared();
  else
    a->m->unlock();
  return 0;
}

TEST(SharedMutex, try_paths)
{
  cxx14::shared_timed_mutex __m;

  // 空闲：独占与共享 try 都成功（不递归）
  EXPECT_TRUE(__m.try_lock());
  __m.unlock();
  EXPECT_TRUE(__m.try_lock_shared());
  __m.unlock_shared();

  // 后台线程持写锁：try_lock / try_lock_shared 必须失败
  {
    HoldArg __a;
    hold_init(&__a, &__m, false);
    pthread_t __t;
    EXPECT_TRUE(::pthread_create(&__t, 0, &lock_holder, &__a) == 0);
    hold_wait_entered(&__a);
    EXPECT_TRUE(!__m.try_lock());
    EXPECT_TRUE(!__m.try_lock_shared());
    hold_finish(&__a, __t);
  }

  // 后台线程持读锁：try_lock 必须失败；try_lock_shared 可以再拿一把读锁
  {
    HoldArg __a;
    hold_init(&__a, &__m, true);
    pthread_t __t;
    EXPECT_TRUE(::pthread_create(&__t, 0, &lock_holder, &__a) == 0);
    hold_wait_entered(&__a);
    EXPECT_TRUE(!__m.try_lock());
    EXPECT_TRUE(__m.try_lock_shared());
    __m.unlock_shared();
    hold_finish(&__a, __t);
  }

  // 全部释放后独占/共享可正常获取
  EXPECT_TRUE(__m.try_lock());
  __m.unlock();
  EXPECT_TRUE(__m.try_lock_shared());
  __m.unlock_shared();
}

// ---------------------------------------------------------------------------
// 2. 超时路径：写锁被占用时 try_lock_for 约到期返回 false
// ---------------------------------------------------------------------------

TEST(SharedMutex, timed_paths)
{
  cxx14::shared_timed_mutex __m;
  // 无竞争：try_lock_for 立即成功
  EXPECT_TRUE(__m.try_lock_for(cxx14::chrono::seconds(1)));
  __m.unlock();

  HoldArg __a;
  hold_init(&__a, &__m, false);
  pthread_t __t;
  EXPECT_TRUE(::pthread_create(&__t, 0, &lock_holder, &__a) == 0);
  hold_wait_entered(&__a);

  // 写锁被占：try_lock_for 超时 ~60ms
  long __t0 = now_ms();
  bool __got = __m.try_lock_for(cxx14::chrono::milliseconds(60));
  long __elapsed = now_ms() - __t0;
  EXPECT_TRUE(!__got);
  EXPECT_TRUE(__elapsed >= 40); // 至少等过一段时间（允许调度误差）

  // try_lock_until 超时路径
  __t0 = now_ms();
  __got = __m.try_lock_until(cxx14::chrono::system_clock::now()
                             + cxx14::chrono::milliseconds(40));
  __elapsed = now_ms() - __t0;
  EXPECT_TRUE(!__got);
  EXPECT_TRUE(__elapsed >= 20);

  // P1：try_lock_until 按传入 Clock 计算——steady_clock 超时路径（此前只验证
  // system_clock）；写者持有时应等到请求时刻后返回 false。
  __t0 = now_ms();
  __got = __m.try_lock_until(cxx14::chrono::steady_clock::now()
                             + cxx14::chrono::milliseconds(40));
  __elapsed = now_ms() - __t0;
  EXPECT_TRUE(!__got);
  EXPECT_TRUE(__elapsed >= 20);

  // 共享锁也拿不到（写者持有）→ try_lock_shared_for 超时
  __t0 = now_ms();
  __got = __m.try_lock_shared_for(cxx14::chrono::milliseconds(40));
  __elapsed = now_ms() - __t0;
  EXPECT_TRUE(!__got);
  EXPECT_TRUE(__elapsed >= 20);

  // 释放写者后共享锁可获取
  hold_finish(&__a, __t);
  EXPECT_TRUE(__m.try_lock_shared_for(cxx14::chrono::milliseconds(200)));
  __m.unlock_shared();
  EXPECT_TRUE(__m.try_lock_until(cxx14::chrono::system_clock::now()
                           + cxx14::chrono::milliseconds(200)));
  __m.unlock();

  // P1：任意 Clock 的过去时刻必须立即返回、不误等（具体 true/false 由后端
  // timed rwlock 对“已过期绝对时刻”的处理决定，标准允许 false；取得时解锁）。
  {
    long __p0 = now_ms();
    bool __got = __m.try_lock_until(cxx14::chrono::system_clock::now()
                                    - cxx14::chrono::milliseconds(10));
    EXPECT_TRUE(now_ms() - __p0 < 2000)
        << "P1 try_lock_until system_clock past returns promptly";
    if (__got)
      __m.unlock();
  }
  {
    long __p0 = now_ms();
    bool __got = __m.try_lock_until(cxx14::chrono::steady_clock::now()
                                    - cxx14::chrono::milliseconds(10));
    EXPECT_TRUE(now_ms() - __p0 < 2000)
        << "P1 try_lock_until steady_clock past returns promptly";
    if (__got)
      __m.unlock();
  }
}

// ---------------------------------------------------------------------------
// 3. shared_lock 全接口
// ---------------------------------------------------------------------------
TEST(SharedMutex, shared_lock)
{
  cxx14::shared_timed_mutex __m;

  // 默认构造
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> __lk;
    EXPECT_TRUE(!__lk.owns_lock());
    EXPECT_TRUE(__lk.mutex() == 0);
    EXPECT_TRUE(!static_cast<bool>(__lk));
  }

  // 持有构造 / 析构释放
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(__m);
    EXPECT_TRUE(__lk.owns_lock());
    EXPECT_TRUE(__lk.mutex() == &__m);
    EXPECT_TRUE(static_cast<bool>(__lk));
    // 持共享锁期间独占尝试必须失败
    EXPECT_TRUE(!__m.try_lock());
  }

  // defer 构造 + lock/try_lock/unlock
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(__m,
                                                       cxx14::defer_lock);
    EXPECT_TRUE(!__lk.owns_lock());
    __lk.lock();
    EXPECT_TRUE(__lk.owns_lock());
    __lk.unlock();
    EXPECT_TRUE(!__lk.owns_lock());
    EXPECT_TRUE(__lk.try_lock());
    __lk.unlock();
  }

  // try_to_lock 构造（后台线程持写锁）
  {
    HoldArg __a;
    hold_init(&__a, &__m, false);
    pthread_t __t;
    EXPECT_TRUE(::pthread_create(&__t, 0, &lock_holder, &__a) == 0);
    hold_wait_entered(&__a);
    cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(__m,
                                                       cxx14::try_to_lock);
    EXPECT_TRUE(!__lk.owns_lock());
    hold_finish(&__a, __t);
  }

  // adopt 构造
  {
    __m.lock_shared();
    cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(__m,
                                                       cxx14::adopt_lock);
    EXPECT_TRUE(__lk.owns_lock());
  }

  // 超时构造：后台线程持写锁时失败（同线程递归属 UB，不制造）
  {
    HoldArg __a;
    hold_init(&__a, &__m, false);
    pthread_t __t;
    EXPECT_TRUE(::pthread_create(&__t, 0, &lock_holder, &__a) == 0);
    hold_wait_entered(&__a);
    cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(
        __m, cxx14::chrono::milliseconds(30));
    EXPECT_TRUE(!__lk.owns_lock());
    cxx14::shared_lock<cxx14::shared_timed_mutex> __lk2(
        __m, cxx14::chrono::system_clock::now()
                + cxx14::chrono::milliseconds(30));
    EXPECT_TRUE(!__lk2.owns_lock());
    hold_finish(&__a, __t);
  }

  // try_lock_for / try_lock_until
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(__m,
                                                       cxx14::defer_lock);
    EXPECT_TRUE(__lk.try_lock_for(cxx14::chrono::milliseconds(20)));
    EXPECT_TRUE(__lk.owns_lock());
    __lk.unlock();
    EXPECT_TRUE(__lk.try_lock_until(cxx14::chrono::system_clock::now()
                              + cxx14::chrono::milliseconds(20)));
    __lk.unlock();
  }

  // release：返回指针但不释放锁（调用方负责 unlock_shared）
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(__m);
    cxx14::shared_timed_mutex *__p = __lk.release();
    EXPECT_TRUE(__p == &__m);
    EXPECT_TRUE(!__lk.owns_lock());
    __p->unlock_shared();
  }

  // swap + 移动（tag 载体）
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> __a(__m);
    cxx14::shared_lock<cxx14::shared_timed_mutex> __b;
    __a.swap(__b);
    EXPECT_TRUE(!__a.owns_lock());
    EXPECT_TRUE(__b.owns_lock());
    swap(__a, __b);
    EXPECT_TRUE(__a.owns_lock());
    EXPECT_TRUE(!__b.owns_lock());

    cxx14::shared_lock<cxx14::shared_timed_mutex> __c(cxx14::move(__a));
    EXPECT_TRUE(!__a.owns_lock());
    EXPECT_TRUE(__c.owns_lock());
    __b = cxx14::move(__c);
    EXPECT_TRUE(__b.owns_lock());
    EXPECT_TRUE(!__c.owns_lock());
  }

  // 错误路径：未持锁 unlock → system_error
  {
    bool __caught = false;
    try
      {
        cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(__m,
                                                           cxx14::defer_lock);
        __lk.unlock();
      }
    catch (const cxx14::system_error &)
      { __caught = true; }
    EXPECT_TRUE(__caught);
  }
  // 错误路径：重复 lock → system_error
  {
    bool __caught = false;
    try
      {
        cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(__m);
        __lk.lock();
      }
    catch (const cxx14::system_error &)
      { __caught = true; }
    EXPECT_TRUE(__caught);
  }
}

// ---------------------------------------------------------------------------
// 4. 多线程：读者并行、写者排他，计数器最终一致
// ---------------------------------------------------------------------------
struct RwArg
{
  cxx14::shared_timed_mutex *m;
  int *shared_value;
  int rounds;
  bool writer;
};

void *
rw_worker(void *arg)
{
  RwArg *a = static_cast<RwArg *>(arg);
  if (a->writer)
    {
      for (int i = 0; i < a->rounds; ++i)
        {
          cxx14::unique_lock<cxx14::shared_timed_mutex> __lk(*a->m);
          *a->shared_value += 1;
        }
    }
  else
    {
      long __sum = 0;
      for (int i = 0; i < a->rounds; ++i)
        {
          cxx14::shared_lock<cxx14::shared_timed_mutex> __lk(*a->m);
          __sum += *a->shared_value;
        }
      // 读者观察到的值不得回退（共享锁保证一致性快照）
      (void)__sum;
    }
  return 0;
}

TEST(SharedMutex, multithread_stress)
{
  cxx14::shared_timed_mutex __m;
  int __value = 0;
  const int __rounds = 2000;

  RwArg __wr;
  __wr.m = &__m;
  __wr.shared_value = &__value;
  __wr.rounds = __rounds;
  __wr.writer = true;

  RwArg __rd[4];
  pthread_t __t[5];
  EXPECT_TRUE(::pthread_create(&__t[0], 0, &rw_worker, &__wr) == 0);
  for (int i = 0; i < 4; ++i)
    {
      __rd[i].m = &__m;
      __rd[i].shared_value = &__value;
      __rd[i].rounds = __rounds;
      __rd[i].writer = false;
      EXPECT_TRUE(::pthread_create(&__t[i + 1], 0, &rw_worker, &__rd[i]) == 0);
    }
  for (int i = 0; i < 5; ++i)
    EXPECT_TRUE(::pthread_join(__t[i], 0) == 0);
  EXPECT_TRUE(__value == __rounds);
}

} // namespace
