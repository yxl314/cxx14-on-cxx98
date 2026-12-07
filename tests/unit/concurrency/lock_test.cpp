/* lock_guard / unique_lock / 锁标签 / lock() / try_lock() 契约测试。
 * 标准依据：[thread.lock.guard] 30.4.2、[thread.lock.unique] 30.4.3、
 *           [thread.lock.unique.cons]、[thread.lock.unique.mod]、
 *           [thread.lock.algorithm] 30.4.4。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include "concurrency_test_helpers.hpp"

namespace
{

void hold_mutex(cxx14::mutex *m, cxx14_test::Latch *acquired,
                cxx14_test::Latch *release)
{
  m->lock();
  acquired->set();
  release->wait();
  m->unlock();
}

void hold_timed(cxx14::timed_mutex *m, cxx14_test::Latch *acquired,
                cxx14_test::Latch *release)
{
  m->lock();
  acquired->set();
  release->wait();
  m->unlock();
}

/* 逆序请求两把 mutex 的线程体：std::lock 保证不互锁。 */
struct LockTwoOpposite
{
  cxx14::mutex *a;
  cxx14::mutex *b;
  cxx14_test::Barrier *barrier;
  int *completed;
  cxx14::mutex *count_mutex;

  void operator()() const
  {
    barrier->arrive_and_wait();
    cxx14::lock(*a, *b);
    a->unlock();
    b->unlock();
    cxx14::lock_guard<cxx14::mutex> g(*count_mutex);
    ++*completed;
  }
};

} // namespace

TEST(LockGuard, LocksOnConstructionAndUnlocksOnDestruction)
{
  cxx14::mutex m;
  {
    cxx14::lock_guard<cxx14::mutex> g(m);
    EXPECT_FALSE(m.try_lock()); /* 同一线程重入非递归 mutex 是 UB，改用其它线程验证 */
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(LockGuard, AdoptLockDoesNotRelock)
{
  cxx14::mutex m;
  m.lock();
  {
    cxx14::lock_guard<cxx14::mutex> g(m, cxx14::adopt_lock);
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(UniqueLock, DefaultAndMutexConstructors)
{
  cxx14::unique_lock<cxx14::mutex> empty;
  EXPECT_FALSE(empty.owns_lock());
  EXPECT_TRUE(!empty);
  EXPECT_TRUE(empty.mutex() == 0);

  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  EXPECT_TRUE(lk.owns_lock());
  EXPECT_TRUE(static_cast<bool>(lk));
  EXPECT_TRUE(lk.mutex() == &m);
  lk.unlock();
  EXPECT_FALSE(lk.owns_lock());
  lk.lock();
  EXPECT_TRUE(lk.owns_lock());
}

TEST(UniqueLock, DeferAndTryToLockTags)
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> deferred(m, cxx14::defer_lock);
  EXPECT_FALSE(deferred.owns_lock());
  EXPECT_TRUE(deferred.try_lock());
  deferred.unlock();

  cxx14::unique_lock<cxx14::mutex> tried(m, cxx14::try_to_lock);
  EXPECT_TRUE(tried.owns_lock());
  tried.unlock();
}

TEST(UniqueLock, TryToLockFailsWhenHeldByOtherThread)
{
  cxx14::mutex m;
  cxx14_test::Latch acquired;
  cxx14_test::Latch release;
  cxx14::thread t(hold_mutex, &m, &acquired, &release);
  acquired.wait();
  {
    cxx14::unique_lock<cxx14::mutex> tried(m, cxx14::try_to_lock);
    EXPECT_FALSE(tried.owns_lock());
  }
  release.set();
  t.join();
}

TEST(UniqueLock, AdoptLockTag)
{
  cxx14::mutex m;
  m.lock();
  {
    cxx14::unique_lock<cxx14::mutex> adopted(m, cxx14::adopt_lock);
    EXPECT_TRUE(adopted.owns_lock());
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(UniqueLock, TimedConstructors)
{
  cxx14::timed_mutex tm;
  {
    cxx14::unique_lock<cxx14::timed_mutex> lk(tm, cxx14::chrono::milliseconds(5));
    EXPECT_TRUE(lk.owns_lock());
  }
  {
    cxx14::unique_lock<cxx14::timed_mutex> lk(
        tm, cxx14::chrono::steady_clock::now() + cxx14::chrono::milliseconds(5));
    EXPECT_TRUE(lk.owns_lock());
  }
}

TEST(UniqueLock, TryLockForAndUntilMembers)
{
  cxx14::timed_mutex tm;
  cxx14::unique_lock<cxx14::timed_mutex> lk(tm, cxx14::defer_lock);
  EXPECT_TRUE(lk.try_lock());
  lk.unlock();
  EXPECT_TRUE(lk.try_lock_for(cxx14::chrono::milliseconds(1)));
  lk.unlock();
  EXPECT_TRUE(lk.try_lock_until(cxx14::chrono::steady_clock::now()
                                + cxx14::chrono::milliseconds(1)));
}

TEST(UniqueLock, TryLockTimesOutWhenHeldElsewhere)
{
  cxx14::timed_mutex tm;
  cxx14_test::Latch acquired;
  cxx14_test::Latch release;
  cxx14::thread t(hold_timed, &tm, &acquired, &release);
  acquired.wait();
  {
    cxx14::unique_lock<cxx14::timed_mutex> lk(tm, cxx14::defer_lock);
    EXPECT_FALSE(lk.try_lock_for(cxx14::chrono::milliseconds(1)));
    EXPECT_FALSE(lk.try_lock_until(cxx14::chrono::steady_clock::now()
                                   + cxx14::chrono::milliseconds(1)));
  }
  release.set();
  t.join();
}

TEST(UniqueLock, MoveConstructAndMoveAssign)
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> a(m);
  cxx14::unique_lock<cxx14::mutex> b(cxx14::move(a));
  EXPECT_FALSE(a.owns_lock());
  EXPECT_TRUE(b.owns_lock());

  cxx14::unique_lock<cxx14::mutex> c;
  EXPECT_FALSE(c.owns_lock());
  c = cxx14::move(b);
  EXPECT_FALSE(b.owns_lock());
  EXPECT_TRUE(c.owns_lock());
  c.unlock();
}

TEST(UniqueLock, MoveAssignUnlocksPreviousMutex)
{
  cxx14::mutex m1;
  cxx14::mutex m2;
  cxx14::unique_lock<cxx14::mutex> a(m1);
  cxx14::unique_lock<cxx14::mutex> b(m2);
  a = cxx14::move(b);
  EXPECT_TRUE(a.owns_lock());
  EXPECT_TRUE(a.mutex() == &m2);
  EXPECT_TRUE(m1.try_lock()); /* m1 已被释放 */
  m1.unlock();
  a.unlock();
}

TEST(UniqueLock, ReleaseDoesNotUnlock)
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  cxx14::mutex *raw = lk.release();
  EXPECT_TRUE(raw == &m);
  EXPECT_FALSE(lk.owns_lock());
  EXPECT_TRUE(lk.mutex() == 0);
  EXPECT_FALSE(m.try_lock()); /* 仍被调用方持有 */
  m.unlock();
}

TEST(UniqueLock, SwapAndFreeSwap)
{
  cxx14::mutex m1;
  cxx14::mutex m2;
  cxx14::unique_lock<cxx14::mutex> a(m1);
  cxx14::unique_lock<cxx14::mutex> b(m2);
  a.swap(b);
  EXPECT_TRUE(a.mutex() == &m2);
  EXPECT_TRUE(b.mutex() == &m1);
  cxx14::swap(a, b);
  EXPECT_TRUE(a.mutex() == &m1);
  a.unlock();
  b.unlock();
}

TEST(LockAlgorithm, LockTwoToEightMutexes)
{
  cxx14::mutex m2[2];
  cxx14::lock(m2[0], m2[1]);
  m2[0].unlock();
  m2[1].unlock();

  cxx14::mutex m3[3];
  cxx14::lock(m3[0], m3[1], m3[2]);
  for (int i = 0; i < 3; ++i) m3[i].unlock();

  cxx14::mutex m4[4];
  cxx14::lock(m4[0], m4[1], m4[2], m4[3]);
  for (int i = 0; i < 4; ++i) m4[i].unlock();

  cxx14::mutex m5[5];
  cxx14::lock(m5[0], m5[1], m5[2], m5[3], m5[4]);
  for (int i = 0; i < 5; ++i) m5[i].unlock();

  cxx14::mutex m6[6];
  cxx14::lock(m6[0], m6[1], m6[2], m6[3], m6[4], m6[5]);
  for (int i = 0; i < 6; ++i) m6[i].unlock();

  cxx14::mutex m7[7];
  cxx14::lock(m7[0], m7[1], m7[2], m7[3], m7[4], m7[5], m7[6]);
  for (int i = 0; i < 7; ++i) m7[i].unlock();

  cxx14::mutex m8[8];
  cxx14::lock(m8[0], m8[1], m8[2], m8[3], m8[4], m8[5], m8[6], m8[7]);
  for (int i = 0; i < 8; ++i) m8[i].unlock();
}

TEST(LockAlgorithm, TryLockTwoToEightMutexes)
{
  cxx14::mutex m2[2];
  EXPECT_EQ(-1, cxx14::try_lock(m2[0], m2[1]));
  m2[0].unlock();
  m2[1].unlock();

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

TEST(LockAlgorithm, TryLockReturnsFailedIndex)
{
  cxx14::mutex m[3];
  cxx14_test::Latch acquired;
  cxx14_test::Latch release;
  cxx14::thread t(hold_mutex, &m[1], &acquired, &release);
  acquired.wait();
  EXPECT_EQ(1, cxx14::try_lock(m[0], m[1], m[2]));
  /* 失败时已获得的锁必须被释放：m[0] 当前可被本线程再次获取 */
  EXPECT_TRUE(m[0].try_lock());
  m[0].unlock();
  release.set();
  t.join();
}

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

TEST(UniqueLock, MisuseThrowsSystemError)
{
  /* 标准 [thread.lock.unique.mod]：已持有锁时 lock()/try_lock() 抛
   * resource_deadlock_would_occur；未持有时 unlock() 抛 operation_not_permitted。 */
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  EXPECT_THROW(lk.lock(), cxx14::system_error);
  EXPECT_THROW(lk.try_lock(), cxx14::system_error);

  cxx14::unique_lock<cxx14::mutex> empty;
  EXPECT_THROW(empty.unlock(), cxx14::system_error);

  cxx14::unique_lock<cxx14::mutex> deferred(m, cxx14::defer_lock);
  EXPECT_THROW(deferred.unlock(), cxx14::system_error);

  bool deadlock_code = false;
  try
    {
      lk.lock();
    }
  catch (const cxx14::system_error &e)
    {
      deadlock_code =
          (e.code() == cxx14::errc::resource_deadlock_would_occur);
    }
  EXPECT_TRUE(deadlock_code);

  bool not_permitted = false;
  try
    {
      empty.unlock();
    }
  catch (const cxx14::system_error &e)
    {
      not_permitted =
          (e.code() == cxx14::errc::operation_not_permitted);
    }
  EXPECT_TRUE(not_permitted);
}
