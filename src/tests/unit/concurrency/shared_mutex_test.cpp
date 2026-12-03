/* shared_timed_mutex / shared_lock 契约测试（C++14 <shared_mutex>）。
 * 标准依据：[thread.sharedmutex.requirements] 30.4.1.3、[thread.sharedtimedmutex.class]
 * 30.4.1.4、[thread.lock.shared] 30.4.3.1。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include "concurrency_test_helpers.hpp"

namespace
{

void hold_shared(cxx14::shared_timed_mutex *m, cxx14_test::Latch *acquired,
                 cxx14_test::Latch *release)
{
  m->lock_shared();
  acquired->set();
  release->wait();
  m->unlock_shared();
}

void hold_exclusive(cxx14::shared_timed_mutex *m, cxx14_test::Latch *acquired,
                    cxx14_test::Latch *release)
{
  m->lock();
  acquired->set();
  release->wait();
  m->unlock();
}

/* 两个读者同时持共享锁；barrier 保证两者确实同时持有。 */
struct ConcurrentReader
{
  cxx14::shared_timed_mutex *m;
  cxx14_test::Barrier *barrier;
  int *concurrent;
  cxx14::mutex *count_mutex;

  void operator()() const
  {
    m->lock_shared();
    {
      cxx14::lock_guard<cxx14::mutex> g(*count_mutex);
      ++*concurrent;
    }
    barrier->arrive_and_wait();
    {
      cxx14::lock_guard<cxx14::mutex> g(*count_mutex);
      --*concurrent;
    }
    m->unlock_shared();
  }
};

} // namespace

TEST(SharedTimedMutex, ExclusiveLockAndTryLock)
{
  cxx14::shared_timed_mutex m;
  m.lock();
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::steady_clock::now()
                               + cxx14::chrono::milliseconds(1)));
  m.unlock();
}

TEST(SharedTimedMutex, SharedLockAndTryLockShared)
{
  cxx14::shared_timed_mutex m;
  m.lock_shared();
  m.lock_shared(); /* 递归共享持有 */
  m.unlock_shared();
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared_for(cxx14::chrono::milliseconds(1)));
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared_until(cxx14::chrono::steady_clock::now()
                                      + cxx14::chrono::milliseconds(1)));
  m.unlock_shared();
}

TEST(SharedTimedMutex, ExclusiveTryFailsWhileSharedHeldElsewhere)
{
  cxx14::shared_timed_mutex m;
  cxx14_test::Latch acquired;
  cxx14_test::Latch release;
  cxx14::thread t(hold_shared, &m, &acquired, &release);
  acquired.wait();
  EXPECT_FALSE(m.try_lock());
  EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(2)));
  release.set();
  t.join();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(SharedTimedMutex, SharedTryFailsWhileExclusiveHeldElsewhere)
{
  cxx14::shared_timed_mutex m;
  cxx14_test::Latch acquired;
  cxx14_test::Latch release;
  cxx14::thread t(hold_exclusive, &m, &acquired, &release);
  acquired.wait();
  EXPECT_FALSE(m.try_lock_shared());
  EXPECT_FALSE(m.try_lock_shared_for(cxx14::chrono::milliseconds(2)));
  release.set();
  t.join();
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
}

TEST(SharedLock, DefaultAndConstructors)
{
  cxx14::shared_lock<cxx14::shared_timed_mutex> empty;
  EXPECT_FALSE(empty.owns_lock());
  EXPECT_TRUE(empty.mutex() == 0);

  cxx14::shared_timed_mutex m;
  cxx14::shared_lock<cxx14::shared_timed_mutex> lk(m);
  EXPECT_TRUE(lk.owns_lock());
  EXPECT_TRUE(lk.mutex() == &m);
  lk.unlock();
  EXPECT_FALSE(lk.owns_lock());
  lk.lock();
  EXPECT_TRUE(lk.owns_lock());

  cxx14::shared_lock<cxx14::shared_timed_mutex> deferred(m,
                                                         cxx14::defer_lock);
  EXPECT_FALSE(deferred.owns_lock());
  EXPECT_TRUE(deferred.try_lock());

  cxx14::shared_timed_mutex m2;
  cxx14::shared_lock<cxx14::shared_timed_mutex> tried(m2, cxx14::try_to_lock);
  EXPECT_TRUE(tried.owns_lock());

  cxx14::shared_timed_mutex m3;
  m3.lock_shared();
  cxx14::shared_lock<cxx14::shared_timed_mutex> adopted(m3, cxx14::adopt_lock);
  EXPECT_TRUE(adopted.owns_lock());
}

TEST(SharedLock, TimedConstructionAndTryLockMembers)
{
  cxx14::shared_timed_mutex m;
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> lk(
        m, cxx14::chrono::milliseconds(5));
    EXPECT_TRUE(lk.owns_lock());
  }
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> lk(
        m, cxx14::chrono::steady_clock::now() + cxx14::chrono::milliseconds(5));
    EXPECT_TRUE(lk.owns_lock());
  }
  cxx14::shared_lock<cxx14::shared_timed_mutex> lk(m, cxx14::defer_lock);
  EXPECT_TRUE(lk.try_lock());
  lk.unlock();
  EXPECT_TRUE(lk.try_lock_for(cxx14::chrono::milliseconds(1)));
  lk.unlock();
  EXPECT_TRUE(lk.try_lock_until(cxx14::chrono::steady_clock::now()
                                + cxx14::chrono::milliseconds(1)));
}

TEST(SharedLock, TryLockFailsWhenExclusiveHeldElsewhere)
{
  cxx14::shared_timed_mutex m;
  cxx14_test::Latch acquired;
  cxx14_test::Latch release;
  cxx14::thread t(hold_exclusive, &m, &acquired, &release);
  acquired.wait();
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> lk(m, cxx14::try_to_lock);
    EXPECT_FALSE(lk.owns_lock());
  }
  release.set();
  t.join();
}

TEST(SharedLock, ReleaseDoesNotUnlock)
{
  cxx14::shared_timed_mutex m;
  cxx14::shared_lock<cxx14::shared_timed_mutex> lk(m);
  cxx14::shared_timed_mutex *raw = lk.release();
  EXPECT_TRUE(raw == &m);
  EXPECT_FALSE(lk.owns_lock());
  EXPECT_FALSE(m.try_lock()); /* 共享锁仍被持有 */
  m.unlock_shared();
}

TEST(SharedLock, MoveAndSwapForms)
{
  cxx14::shared_timed_mutex m1;
  cxx14::shared_timed_mutex m2;
  cxx14::shared_lock<cxx14::shared_timed_mutex> a(m1);
  cxx14::shared_lock<cxx14::shared_timed_mutex> b(cxx14::move(a));
  EXPECT_FALSE(a.owns_lock());
  EXPECT_TRUE(b.owns_lock());
  b.unlock();

  cxx14::shared_lock<cxx14::shared_timed_mutex> c(m2);
  cxx14::shared_lock<cxx14::shared_timed_mutex> d;
  d = cxx14::move(c);
  EXPECT_TRUE(d.owns_lock());
  EXPECT_TRUE(d.mutex() == &m2);

  cxx14::shared_lock<cxx14::shared_timed_mutex> e(m1);
  d.swap(e);
  cxx14::swap(d, e);
  EXPECT_TRUE(d.mutex() == &m2);
  EXPECT_TRUE(e.mutex() == &m1);
  d.unlock();
  e.unlock();
}

TEST(SharedLock, ConcurrentReadersAreAllowed)
{
  /* 读读并发：两个线程同时持共享锁做计数，互不阻塞；用握手确认同时持有。 */
  cxx14::shared_timed_mutex m;
  cxx14_test::Barrier barrier(2);
  int concurrent = 0;
  cxx14::mutex count_mutex;

  ConcurrentReader body = { &m, &barrier, &concurrent, &count_mutex };
  cxx14::thread t1(body);
  cxx14::thread t2(body);
  t1.join();
  t2.join();
  EXPECT_EQ(0, concurrent);
}
