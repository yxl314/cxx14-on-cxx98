// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 锁封装与锁算法单元测试：锁标签、lock_guard、unique_lock（全部构造/成员/误用）、
// lock()/try_lock() 2..8 元算法与死锁避免。
//
// 契约行：docs/test-contract/concurrency.md #6 / #7 / #8 / #9 / #26。
// 竞争场景由后台线程确定性持锁（OtherThreadHolds / OtherThreadTryLock）或可注入
// 失败的 Lockable 探针（RetryProbe）构造，无 sleep 计时、无调度时序依赖。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <cstddef>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

using cxx14_test::OtherThreadHolds;
using cxx14_test::OtherThreadTryLock;
using cxx14_test::RetryProbe;

// lock(...) 的实参展开（2..8 元，与定长重载一一对应）。
#define LOCK_RETRY_ARGS_2 , __ps[1]
#define LOCK_RETRY_ARGS_3 , __ps[1], __ps[2]
#define LOCK_RETRY_ARGS_4 , __ps[1], __ps[2], __ps[3]
#define LOCK_RETRY_ARGS_5 , __ps[1], __ps[2], __ps[3], __ps[4]
#define LOCK_RETRY_ARGS_6 , __ps[1], __ps[2], __ps[3], __ps[4], __ps[5]
#define LOCK_RETRY_ARGS_7 , __ps[1], __ps[2], __ps[3], __ps[4], __ps[5], __ps[6]
#define LOCK_RETRY_ARGS_8 , __ps[1], __ps[2], __ps[3], __ps[4], __ps[5], __ps[6], __ps[7]

// try_lock(...) 失败下标用例：让后台线程确定性持有 ms[POS]。
#define TRY_FAIL_CASE(N, POS, CALL)                                     \
  do                                                                          \
    {                                                                         \
      cxx14::mutex ms[N];                                                     \
      {                                                                       \
        OtherThreadHolds<cxx14::mutex> holder(ms[POS]);                       \
        EXPECT_EQ(POS, CALL);                                                 \
        for (int __i = 0; __i < (N); ++__i)                                   \
          if (__i != (POS))                                                   \
            {                                                                 \
              EXPECT_TRUE(ms[__i].try_lock())                                 \
                  << "失败位置之前取得的锁必须被回滚释放";                    \
              ms[__i].unlock();                                               \
            }                                                                 \
      }                                                                       \
      for (int __i = 0; __i < (N); ++__i)                                     \
        {                                                                     \
          EXPECT_TRUE(ms[__i].try_lock());                                    \
          ms[__i].unlock();                                                   \
        }                                                                     \
    }                                                                         \
  while (0)

// lock(...) 重试路径：自定义 Lockable 的 try_lock 首次失败，必然经过回滚与重试。
#define LOCK_RETRY_CASE(N)                                              \
  do                                                                          \
    {                                                                         \
      for (int __pos = 1; __pos < (N); ++__pos)                               \
        {                                                                     \
          RetryProbe __ps[(N)];                                               \
          __ps[__pos].fail_next = 1;                                          \
          cxx14::lock(__ps[0] LOCK_RETRY_ARGS_##N);                     \
          for (int __i = 0; __i < (N); ++__i)                                 \
            EXPECT_EQ(1, __ps[__i].held);                                     \
          EXPECT_GE(__ps[__pos].attempts, 2)                                  \
              << "失败位置的探针必须被重试";                                  \
          EXPECT_EQ(__ps[0].lock_calls - 1, __ps[0].unlock_calls)             \
              << "首参由 unique_lock 持有并在成功后 release";                 \
          for (int __i = 0; __i < (N); ++__i)                                 \
            __ps[__i].unlock();                                               \
        }                                                                     \
      RetryProbe __ps[(N)];                                                   \
      for (int __i = 1; __i < (N); ++__i)                                     \
        __ps[__i].fail_next = 1;                                              \
      cxx14::lock(__ps[0] LOCK_RETRY_ARGS_##N);                         \
      for (int __i = 0; __i < (N); ++__i)                                     \
        EXPECT_EQ(1, __ps[__i].held);                                         \
      EXPECT_EQ(__ps[0].lock_calls - 1, __ps[0].unlock_calls);                \
      for (int __i = 0; __i < (N); ++__i)                                     \
        __ps[__i].unlock();                                                   \
    }                                                                         \
  while (0)

struct LockTwoOpposite
{
  cxx14::mutex *first;
  cxx14::mutex *second;
  cxx14_test::Barrier *gate;
  int *completed;
  cxx14::mutex *count_mutex;

  void operator()() const
  {
    gate->arrive_and_wait();
    cxx14::lock(*first, *second);
    {
      cxx14::lock_guard<cxx14::mutex> __lk(*count_mutex);
      ++*completed;
    }
    second->unlock();
    first->unlock();
  }
};

} // namespace

// CONTRACT: concurrency:8
// 锁标签是普通可构造/可拷贝的值类型，用于选择构造语义。
TEST(LockTag, TagsAreValueTypes)
{
  cxx14::defer_lock_t defer = cxx14::defer_lock;
  cxx14::try_to_lock_t try_to = cxx14::try_to_lock;
  cxx14::adopt_lock_t adopt = cxx14::adopt_lock;
  (void) defer;
  (void) try_to;
  (void) adopt;

  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> d(m, cxx14::defer_lock);
  EXPECT_FALSE(d.owns_lock());

  // adopt_lock 的前提是调用方已持有互斥量；先加锁再接管，析构负责解锁。
  m.lock();
  {
    cxx14::unique_lock<cxx14::mutex> a(m, cxx14::adopt_lock);
    EXPECT_TRUE(a.owns_lock());
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

// CONTRACT: concurrency:6
// lock_guard 构造加锁（其他线程 try_lock 必失败）、析构解锁。
TEST(LockGuard, LocksOnConstructionUnlocksOnDestruction)
{
  cxx14::mutex m;
  {
    cxx14::lock_guard<cxx14::mutex> guard(m);
    OtherThreadTryLock<cxx14::mutex> probe(m);
    EXPECT_FALSE(probe.got());
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

// CONTRACT: concurrency:6
// lock_guard(adopt_lock)：调用方已持锁，构造不再加锁、析构负责解锁。
TEST(LockGuard, AdoptLockDoesNotRelock)
{
  cxx14::mutex m;
  m.lock();
  {
    cxx14::lock_guard<cxx14::mutex> guard(m, cxx14::adopt_lock);
    OtherThreadTryLock<cxx14::mutex> probe(m);
    EXPECT_FALSE(probe.got());
  }
  // guard 析构已解锁：可再次获取。
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

// CONTRACT: concurrency:7
// unique_lock 默认构造：无关联 mutex、不持有；mutex 构造：持有。
TEST(UniqueLock, DefaultAndMutexConstructors)
{
  cxx14::unique_lock<cxx14::mutex> empty;
  EXPECT_FALSE(empty.owns_lock());
  EXPECT_TRUE(empty.mutex() == 0);
  EXPECT_FALSE(empty);

  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  EXPECT_TRUE(lk.owns_lock());
  EXPECT_TRUE(lk.mutex() == &m);
  EXPECT_TRUE(lk);
  lk.unlock();
  EXPECT_FALSE(lk.owns_lock());
}

// CONTRACT: concurrency:7
// defer_lock / try_to_lock 构造：defer 不加锁；try_to_lock 按竞争结果设置 owns。
TEST(UniqueLock, DeferAndTryToLockConstructors)
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> defer(m, cxx14::defer_lock);
  EXPECT_FALSE(defer.owns_lock());
  EXPECT_TRUE(defer.mutex() == &m);

  cxx14::unique_lock<cxx14::mutex> attempt(m, cxx14::try_to_lock);
  EXPECT_TRUE(attempt.owns_lock());
  attempt.unlock();

  {
    OtherThreadHolds<cxx14::mutex> holder(m);
    cxx14::unique_lock<cxx14::mutex> blocked(m, cxx14::try_to_lock);
    EXPECT_FALSE(blocked.owns_lock());
  }
}

// CONTRACT: concurrency:7
// adopt_lock 构造：假定已持有；不重复加锁；析构释放。
TEST(UniqueLock, AdoptLockConstructor)
{
  cxx14::mutex m;
  m.lock();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, cxx14::adopt_lock);
    EXPECT_TRUE(lk.owns_lock());
    EXPECT_TRUE(lk.mutex() == &m);
    OtherThreadTryLock<cxx14::mutex> probe(m);
    EXPECT_FALSE(probe.got());
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

// CONTRACT: concurrency:7
// 定时构造（duration / time_point）：无竞争时成功取得，竞争时失败。
TEST(UniqueLock, TimedConstructors)
{
  cxx14::timed_mutex m;
  {
    cxx14::unique_lock<cxx14::timed_mutex>
      by_duration(m, cxx14::chrono::milliseconds(1));
    EXPECT_TRUE(by_duration.owns_lock());
  }
  {
    cxx14::unique_lock<cxx14::timed_mutex>
      by_time_point(m, cxx14::chrono::steady_clock::now()
                       + cxx14::chrono::milliseconds(1));
    EXPECT_TRUE(by_time_point.owns_lock());
  }
  {
    OtherThreadHolds<cxx14::timed_mutex> holder(m);
    cxx14::unique_lock<cxx14::timed_mutex>
      blocked(m, cxx14::chrono::milliseconds(1));
    EXPECT_FALSE(blocked.owns_lock());
    cxx14::unique_lock<cxx14::timed_mutex>
      blocked_until(m, cxx14::chrono::steady_clock::now()
                       + cxx14::chrono::milliseconds(1));
    EXPECT_FALSE(blocked_until.owns_lock());
  }
}

// CONTRACT: concurrency:7
// try_lock_for / try_lock_until 成员：deferred 锁无竞争成功、有竞争失败。
TEST(UniqueLock, TryLockForAndUntilMembers)
{
  cxx14::timed_mutex m;
  cxx14::unique_lock<cxx14::timed_mutex> lk(m, cxx14::defer_lock);
  EXPECT_TRUE(lk.try_lock_for(cxx14::chrono::milliseconds(1)));
  EXPECT_TRUE(lk.owns_lock());
  lk.unlock();
  EXPECT_TRUE(lk.try_lock_until(cxx14::chrono::steady_clock::now()
                                + cxx14::chrono::milliseconds(1)));
  EXPECT_TRUE(lk.owns_lock());
  lk.unlock();
  {
    OtherThreadHolds<cxx14::timed_mutex> holder(m);
    EXPECT_FALSE(lk.try_lock_for(cxx14::chrono::milliseconds(1)));
    EXPECT_FALSE(lk.owns_lock());
    EXPECT_FALSE(lk.try_lock_until(cxx14::chrono::steady_clock::now()
                                   + cxx14::chrono::milliseconds(1)));
    EXPECT_FALSE(lk.owns_lock());
  }
}

// CONTRACT: concurrency:7
// CONTRACT: concurrency:26
// tag 移动构造 / 移动赋值：所有权与 mutex 指针随之转移，源不再持有。
TEST(UniqueLock, TagMoveConstructionAndAssignment)
{
  cxx14::mutex m1;
  cxx14::mutex m2;
  cxx14::unique_lock<cxx14::mutex> a(m1);
  cxx14::unique_lock<cxx14::mutex> b(cxx14::move(a));
  EXPECT_FALSE(a.owns_lock());
  EXPECT_TRUE(a.mutex() == 0);
  EXPECT_TRUE(b.owns_lock());
  EXPECT_TRUE(b.mutex() == &m1);
  b.unlock();

  cxx14::unique_lock<cxx14::mutex> c(m1);
  cxx14::unique_lock<cxx14::mutex> d(m2);
  d = cxx14::move(c);       // 移动赋值：先释放 d 原持有的 m2

  // 移动赋值到未持有任何锁的目标（不执行 unlock 分支）。
  cxx14::unique_lock<cxx14::mutex> target;
  cxx14::unique_lock<cxx14::mutex> source(m2);
  target = cxx14::move(source);
  EXPECT_FALSE(source.owns_lock());
  EXPECT_TRUE(target.owns_lock());
  EXPECT_TRUE(target.mutex() == &m2);
  target.unlock();
  EXPECT_FALSE(c.owns_lock());
  EXPECT_TRUE(d.owns_lock());
  EXPECT_TRUE(d.mutex() == &m1);
  d.unlock();

  // 被换下的 m2 已由移动赋值释放。
  EXPECT_TRUE(m2.try_lock());
  m2.unlock();
}

// CONTRACT: concurrency:7
// release()：放弃所有权但不解锁；之后可手工 unlock。
TEST(UniqueLock, ReleaseDoesNotUnlock)
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  cxx14::mutex *released = lk.release();
  EXPECT_TRUE(released == &m);
  EXPECT_FALSE(lk.owns_lock());
  EXPECT_TRUE(lk.mutex() == 0);
  // 互斥量仍处于锁定状态：由 release 的接收者负责解锁。
  OtherThreadTryLock<cxx14::mutex> probe(m);
  EXPECT_FALSE(probe.got());
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

// CONTRACT: concurrency:7
// CONTRACT: concurrency:26
// 成员 swap 与自由 swap：交换 mutex 指针与 owns 状态。
TEST(UniqueLock, SwapAndFreeSwap)
{
  cxx14::mutex m1;
  cxx14::mutex m2;
  cxx14::unique_lock<cxx14::mutex> a(m1);
  cxx14::unique_lock<cxx14::mutex> b(m2);
  a.swap(b);
  EXPECT_TRUE(a.mutex() == &m2);
  EXPECT_TRUE(b.mutex() == &m1);

  cxx14::unique_lock<cxx14::mutex> c(m1, cxx14::defer_lock);
  cxx14::swap(a, c);
  EXPECT_TRUE(a.mutex() == &m1);
  EXPECT_FALSE(a.owns_lock());
  EXPECT_TRUE(c.mutex() == &m2);
  EXPECT_TRUE(c.owns_lock());
  c.unlock();
  b.unlock();
}

// CONTRACT: concurrency:7
// unique_lock 误用矩阵：未关联 mutex 与已持有状态下的错误路径抛 system_error，
// 且错误码与 errc 语义等价。
TEST(UniqueLock, MisuseThrowsSystemError)
{
  cxx14::unique_lock<cxx14::mutex> empty;
  EXPECT_THROW(empty.lock(), cxx14::system_error);
  EXPECT_THROW(empty.try_lock(), cxx14::system_error);
  EXPECT_THROW(empty.unlock(), cxx14::system_error);

  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  EXPECT_THROW(lk.lock(), cxx14::system_error);
  EXPECT_THROW(lk.try_lock(), cxx14::system_error);

  cxx14::unique_lock<cxx14::mutex> deferred(m, cxx14::defer_lock);
  EXPECT_THROW(deferred.unlock(), cxx14::system_error);
  // 合法路径：deferred 锁上的 lock()/try_lock() 成功并置 owns（用独立互斥量，
  // 避免与上面仍被 lk 持有的 m 竞争）。
  cxx14::mutex m_deferred;
  cxx14::unique_lock<cxx14::mutex> deferred2(m_deferred, cxx14::defer_lock);
  deferred2.lock();
  EXPECT_TRUE(deferred2.owns_lock());
  deferred2.unlock();
  EXPECT_TRUE(deferred2.try_lock());
  EXPECT_TRUE(deferred2.owns_lock());
  deferred2.unlock();

  // 定时成员在无关联 mutex / 已持有时的错误路径。
  cxx14::unique_lock<cxx14::timed_mutex> empty_timed;
  EXPECT_THROW(empty_timed.try_lock_for(cxx14::chrono::milliseconds(0)),
               cxx14::system_error);
  EXPECT_THROW(empty_timed.try_lock_until(cxx14::chrono::steady_clock::now()),
               cxx14::system_error);
  cxx14::timed_mutex tm;
  cxx14::unique_lock<cxx14::timed_mutex> timed(tm);
  EXPECT_THROW(timed.try_lock_for(cxx14::chrono::milliseconds(0)),
               cxx14::system_error);
  EXPECT_THROW(timed.try_lock_until(cxx14::chrono::steady_clock::now()),
               cxx14::system_error);

  // 错误码等价性（code 与 errc 比较）。
  try
    {
      lk.lock();
      FAIL() << "已持有时 lock() 必须抛 system_error";
    }
  catch (const cxx14::system_error &e)
    {
      EXPECT_TRUE(e.code() == cxx14::errc::resource_deadlock_would_occur);
    }
  try
    {
      empty.unlock();
      FAIL() << "未持有时 unlock() 必须抛 system_error";
    }
  catch (const cxx14::system_error &e)
    {
      EXPECT_TRUE(e.code() == cxx14::errc::operation_not_permitted);
    }
}

// CONTRACT: concurrency:7
// unique_lock 可包装任意 BasicLockable（以 4 种标准互斥量各实例化一次）。
TEST(UniqueLock, WorksWithAllMutexFamilies)
{
  cxx14::mutex m1;
  cxx14::recursive_mutex m2;
  cxx14::timed_mutex m3;
  cxx14::recursive_timed_mutex m4;

  cxx14::unique_lock<cxx14::mutex> l1(m1);
  cxx14::unique_lock<cxx14::recursive_mutex> l2(m2);
  cxx14::unique_lock<cxx14::timed_mutex> l3(m3);
  cxx14::unique_lock<cxx14::recursive_timed_mutex> l4(m4);
  EXPECT_TRUE(l1.owns_lock());
  EXPECT_TRUE(l2.owns_lock());
  EXPECT_TRUE(l3.owns_lock());
  EXPECT_TRUE(l4.owns_lock());
}

// CONTRACT: concurrency:9
// lock(...) 2..8 元：全部取得后已被当前线程持有（异线程 try_lock 必失败），逐把解锁。
TEST(LockAlgorithm, LockTwoToEightMutexes)
{
  cxx14::mutex m2[2];
  cxx14::lock(m2[0], m2[1]);
  for (int i = 0; i < 2; ++i)
    {
      OtherThreadTryLock<cxx14::mutex> probe(m2[i]);
      EXPECT_FALSE(probe.got())
          << "lock 后 m2[" << i << "] 应已被当前线程持有";
    }
  for (int i = 0; i < 2; ++i)
    {
      m2[i].unlock();
    }
  for (int i = 0; i < 2; ++i)
    {
      EXPECT_TRUE(m2[i].try_lock())
          << "unlock 后 m2[" << i << "] 应可重新获取";
      m2[i].unlock();
    }

  cxx14::mutex m3[3];
  cxx14::lock(m3[0], m3[1], m3[2]);
  for (int i = 0; i < 3; ++i)
    {
      OtherThreadTryLock<cxx14::mutex> probe(m3[i]);
      EXPECT_FALSE(probe.got())
          << "lock 后 m3[" << i << "] 应已被当前线程持有";
    }
  for (int i = 0; i < 3; ++i)
    {
      m3[i].unlock();
    }
  for (int i = 0; i < 3; ++i)
    {
      EXPECT_TRUE(m3[i].try_lock())
          << "unlock 后 m3[" << i << "] 应可重新获取";
      m3[i].unlock();
    }

  cxx14::mutex m4[4];
  cxx14::lock(m4[0], m4[1], m4[2], m4[3]);
  for (int i = 0; i < 4; ++i)
    {
      OtherThreadTryLock<cxx14::mutex> probe(m4[i]);
      EXPECT_FALSE(probe.got())
          << "lock 后 m4[" << i << "] 应已被当前线程持有";
    }
  for (int i = 0; i < 4; ++i)
    {
      m4[i].unlock();
    }
  for (int i = 0; i < 4; ++i)
    {
      EXPECT_TRUE(m4[i].try_lock())
          << "unlock 后 m4[" << i << "] 应可重新获取";
      m4[i].unlock();
    }

  cxx14::mutex m5[5];
  cxx14::lock(m5[0], m5[1], m5[2], m5[3], m5[4]);
  for (int i = 0; i < 5; ++i)
    {
      OtherThreadTryLock<cxx14::mutex> probe(m5[i]);
      EXPECT_FALSE(probe.got())
          << "lock 后 m5[" << i << "] 应已被当前线程持有";
    }
  for (int i = 0; i < 5; ++i)
    {
      m5[i].unlock();
    }
  for (int i = 0; i < 5; ++i)
    {
      EXPECT_TRUE(m5[i].try_lock())
          << "unlock 后 m5[" << i << "] 应可重新获取";
      m5[i].unlock();
    }

  cxx14::mutex m6[6];
  cxx14::lock(m6[0], m6[1], m6[2], m6[3], m6[4], m6[5]);
  for (int i = 0; i < 6; ++i)
    {
      OtherThreadTryLock<cxx14::mutex> probe(m6[i]);
      EXPECT_FALSE(probe.got())
          << "lock 后 m6[" << i << "] 应已被当前线程持有";
    }
  for (int i = 0; i < 6; ++i)
    {
      m6[i].unlock();
    }
  for (int i = 0; i < 6; ++i)
    {
      EXPECT_TRUE(m6[i].try_lock())
          << "unlock 后 m6[" << i << "] 应可重新获取";
      m6[i].unlock();
    }

  cxx14::mutex m7[7];
  cxx14::lock(m7[0], m7[1], m7[2], m7[3], m7[4], m7[5], m7[6]);
  for (int i = 0; i < 7; ++i)
    {
      OtherThreadTryLock<cxx14::mutex> probe(m7[i]);
      EXPECT_FALSE(probe.got())
          << "lock 后 m7[" << i << "] 应已被当前线程持有";
    }
  for (int i = 0; i < 7; ++i)
    {
      m7[i].unlock();
    }
  for (int i = 0; i < 7; ++i)
    {
      EXPECT_TRUE(m7[i].try_lock())
          << "unlock 后 m7[" << i << "] 应可重新获取";
      m7[i].unlock();
    }

  cxx14::mutex m8[8];
  cxx14::lock(m8[0], m8[1], m8[2], m8[3], m8[4], m8[5], m8[6], m8[7]);
  for (int i = 0; i < 8; ++i)
    {
      OtherThreadTryLock<cxx14::mutex> probe(m8[i]);
      EXPECT_FALSE(probe.got())
          << "lock 后 m8[" << i << "] 应已被当前线程持有";
    }
  for (int i = 0; i < 8; ++i)
    {
      m8[i].unlock();
    }
  for (int i = 0; i < 8; ++i)
    {
      EXPECT_TRUE(m8[i].try_lock())
          << "unlock 后 m8[" << i << "] 应可重新获取";
      m8[i].unlock();
    }
}

// CONTRACT: concurrency:9
// try_lock(...) 2..8 元：全部成功返回 -1，且全部处于持有状态。
TEST(LockAlgorithm, TryLockTwoToEightSucceeds)
{
  cxx14::mutex m2[2];
  EXPECT_EQ(-1, cxx14::try_lock(m2[0], m2[1]));
  for (int i = 0; i < 2; ++i) m2[i].unlock();

  cxx14::mutex m3[3];
  EXPECT_EQ(-1, cxx14::try_lock(m3[0], m3[1], m3[2]));
  for (int i = 0; i < 3; ++i) m3[i].unlock();

  cxx14::mutex m4[4];
  EXPECT_EQ(-1, cxx14::try_lock(m4[0], m4[1], m4[2], m4[3]));
  for (int i = 0; i < 4; ++i) m4[i].unlock();

  cxx14::mutex m5[5];
  EXPECT_EQ(-1, cxx14::try_lock(m5[0], m5[1], m5[2], m5[3], m5[4]));
  for (int i = 0; i < 5; ++i) m5[i].unlock();

  cxx14::mutex m6[6];
  EXPECT_EQ(-1, cxx14::try_lock(m6[0], m6[1], m6[2], m6[3], m6[4], m6[5]));
  for (int i = 0; i < 6; ++i) m6[i].unlock();

  cxx14::mutex m7[7];
  EXPECT_EQ(-1, cxx14::try_lock(m7[0], m7[1], m7[2], m7[3], m7[4], m7[5],
                                m7[6]));
  for (int i = 0; i < 7; ++i) m7[i].unlock();

  cxx14::mutex m8[8];
  EXPECT_EQ(-1, cxx14::try_lock(m8[0], m8[1], m8[2], m8[3], m8[4], m8[5],
                                m8[6], m8[7]));
  for (int i = 0; i < 8; ++i) m8[i].unlock();
}

// CONTRACT: concurrency:9
// try_lock(...) 失败下标矩阵：每个失败位置返回对应下标，且此前取得的锁全部回滚。
TEST(LockAlgorithm, TryLockFailureIndexMatrix)
{
  TRY_FAIL_CASE(2, 0, cxx14::try_lock(ms[0], ms[1]));
  TRY_FAIL_CASE(2, 1, cxx14::try_lock(ms[0], ms[1]));

  TRY_FAIL_CASE(3, 0, cxx14::try_lock(ms[0], ms[1], ms[2]));
  TRY_FAIL_CASE(3, 1, cxx14::try_lock(ms[0], ms[1], ms[2]));
  TRY_FAIL_CASE(3, 2, cxx14::try_lock(ms[0], ms[1], ms[2]));

  TRY_FAIL_CASE(4, 0, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3]));
  TRY_FAIL_CASE(4, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3]));
  TRY_FAIL_CASE(4, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3]));
  TRY_FAIL_CASE(4, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3]));

  TRY_FAIL_CASE(5, 0,
                       cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]));
  TRY_FAIL_CASE(5, 1,
                       cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]));
  TRY_FAIL_CASE(5, 2,
                       cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]));
  TRY_FAIL_CASE(5, 3,
                       cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]));
  TRY_FAIL_CASE(5, 4,
                       cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]));

  TRY_FAIL_CASE(6, 0, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5]));
  TRY_FAIL_CASE(6, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5]));
  TRY_FAIL_CASE(6, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5]));
  TRY_FAIL_CASE(6, 4, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5]));
  TRY_FAIL_CASE(6, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5]));
  TRY_FAIL_CASE(6, 5, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5]));

  TRY_FAIL_CASE(7, 0, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6]));
  TRY_FAIL_CASE(7, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6]));
  TRY_FAIL_CASE(7, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6]));
  TRY_FAIL_CASE(7, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6]));
  TRY_FAIL_CASE(7, 5, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6]));
  TRY_FAIL_CASE(7, 4, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6]));
  TRY_FAIL_CASE(7, 6, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6]));

  TRY_FAIL_CASE(8, 0, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6], ms[7]));
  TRY_FAIL_CASE(8, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6], ms[7]));
  TRY_FAIL_CASE(8, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6], ms[7]));
  TRY_FAIL_CASE(8, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6], ms[7]));
  TRY_FAIL_CASE(8, 5, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6], ms[7]));
  TRY_FAIL_CASE(8, 6, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6], ms[7]));
  TRY_FAIL_CASE(8, 4, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6], ms[7]));
  TRY_FAIL_CASE(8, 7, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3],
                                             ms[4], ms[5], ms[6], ms[7]));
}

// CONTRACT: concurrency:9
// lock(...) 重试路径：暂时不可锁定对象必须被重试直到全部取得（2..8 元）。
TEST(LockAlgorithm, LockRetriesUntilAllAcquired)
{
  LOCK_RETRY_CASE(2);
  LOCK_RETRY_CASE(3);
  LOCK_RETRY_CASE(4);
  LOCK_RETRY_CASE(5);
  LOCK_RETRY_CASE(6);
  LOCK_RETRY_CASE(7);
  LOCK_RETRY_CASE(8);
}

// CONTRACT: concurrency:9
// 死锁避免：两个线程以相反顺序 lock(m1, m2) / lock(m2, m1) 都能完成。
TEST(LockAlgorithm, DeadlockAvoidanceOppositeOrder)
{
  cxx14::mutex m1;
  cxx14::mutex m2;
  cxx14::mutex count_mutex;
  int completed = 0;
  cxx14_test::Barrier barrier(2);

  LockTwoOpposite body1 = { &m1, &m2, &barrier, &completed, &count_mutex };
  LockTwoOpposite body2 = { &m2, &m1, &barrier, &completed, &count_mutex };
  cxx14::thread t1(body1);
  cxx14::thread t2(body2);
  t1.join();
  t2.join();
  EXPECT_EQ(2, completed);
}
