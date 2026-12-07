/* mutex / recursive_mutex / timed_mutex / recursive_timed_mutex 契约测试。
 * 标准依据：[thread.mutex.requirements]、[thread.mutex.class] 30.4.1、
 *           [thread.mutex.recursive]、[thread.timedmutex.class]、
 *           [thread.timedmutex.recursive]。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include "concurrency_test_helpers.hpp"

namespace
{

void lock_and_wait(cxx14::mutex *m, cxx14_test::Latch *acquired,
                   cxx14_test::Latch *release)
{
  m->lock();
  acquired->set();
  release->wait();
  m->unlock();
}

void lock_and_wait_timed(cxx14::timed_mutex *m, cxx14_test::Latch *acquired,
                         cxx14_test::Latch *release)
{
  m->lock();
  acquired->set();
  release->wait();
  m->unlock();
}

void lock_and_wait_recursive(cxx14::recursive_mutex *m,
                             cxx14_test::Latch *acquired,
                             cxx14_test::Latch *release)
{
  m->lock();
  acquired->set();
  release->wait();
  m->unlock();
}

} // namespace

TEST(Mutex, LockUnlockAndNativeHandle)
{
  cxx14::mutex m;
  m.lock();
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
  EXPECT_TRUE(m.native_handle() != 0);
}

TEST(Mutex, TryLockContendedFromOtherThread)
{
  cxx14::mutex m;
  cxx14_test::Latch acquired;
  cxx14_test::Latch release;
  cxx14::thread t(lock_and_wait, &m, &acquired, &release);
  acquired.wait();
  EXPECT_FALSE(m.try_lock());
  release.set();
  t.join();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(RecursiveMutex, RecursiveLockAndTryLock)
{
  cxx14::recursive_mutex m;
  m.lock();
  m.lock();
  EXPECT_TRUE(m.try_lock()); /* 递归 mutex 在已持有时 try_lock 成功 */
  m.unlock();
  m.unlock();
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
  EXPECT_TRUE(m.native_handle() != 0);
}

TEST(RecursiveMutex, ContendedFromOtherThread)
{
  cxx14::recursive_mutex m;
  cxx14_test::Latch acquired;
  cxx14_test::Latch release;
  cxx14::thread t(lock_and_wait_recursive, &m, &acquired, &release);
  acquired.wait();
  EXPECT_FALSE(m.try_lock());
  release.set();
  t.join();
}

TEST(TimedMutex, TryLockForAndTryLockUntil)
{
  cxx14::timed_mutex m;
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::steady_clock::now()
                               + cxx14::chrono::milliseconds(1)));
  m.unlock();
  EXPECT_TRUE(m.native_handle() != 0);
}

TEST(TimedMutex, TimedLockTimesOutWhileHeldElsewhere)
{
  cxx14::timed_mutex m;
  cxx14_test::Latch acquired;
  cxx14_test::Latch release;
  cxx14::thread t(lock_and_wait_timed, &m, &acquired, &release);
  acquired.wait();
  EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(2)));
  EXPECT_FALSE(m.try_lock_until(cxx14::chrono::steady_clock::now()
                                + cxx14::chrono::milliseconds(2)));
  release.set();
  t.join();
}

TEST(RecursiveTimedMutex, RecursiveAndTimedOperations)
{
  cxx14::recursive_timed_mutex m;
  m.lock();
  m.lock();
  EXPECT_TRUE(m.try_lock());
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
  m.unlock();
  m.unlock();
  m.unlock();
  m.unlock();
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::steady_clock::now()
                               + cxx14::chrono::milliseconds(1)));
  m.unlock();
  EXPECT_TRUE(m.native_handle() != 0);

}
