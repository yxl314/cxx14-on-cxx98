// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <cstddef>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

using cxx14_test::Latch;
using cxx14_test::PredicateRef;

struct SingleWaiter
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  Latch *ready;
  Latch *done;
  bool *flag;

  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> __lk(*m);
    ready->set();
    while (!*flag)
      cv->wait(__lk);
    done->set();
  }
};

struct ManyWaiter
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  Latch *ready;
  bool *go;
  int *woken;

  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> __lk(*m);
    ready->set();
    while (!*go)
      cv->wait(__lk);
    ++*woken;
  }
};

class CustomLockable
{
public:
  explicit CustomLockable(cxx14::mutex &__m) : _M_mutex(&__m), _M_owned(false) { }

  void lock()
  {
    _M_mutex->lock();
    _M_owned = true;
  }

  void unlock()
  {
    _M_owned = false;
    _M_mutex->unlock();
  }

  bool owns() const { return _M_owned; }

private:
  CustomLockable(const CustomLockable &);
  CustomLockable &operator=(const CustomLockable &);

  cxx14::mutex *_M_mutex;
  bool _M_owned;
};

struct CustomWaiter
{
  cxx14::mutex *m;
  cxx14::condition_variable_any *cv;
  Latch *ready;
  Latch *done;
  bool *flag;

  void operator()() const
  {
    CustomLockable lock(*m);
    lock.lock();
    ready->set();
    while (!*flag)
      cv->wait(lock);
    EXPECT_TRUE(lock.owns());
    lock.unlock();
    done->set();
  }
};

struct AtExitBody
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  Latch *registered;

  void operator()() const
  {
    registered->wait();
    cxx14::unique_lock<cxx14::mutex> __lk(*m);
    cxx14::notify_all_at_thread_exit(*cv, cxx14::move(__lk));
  }
};

struct AtExitTwoBody
{
  cxx14::mutex *m1;
  cxx14::mutex *m2;
  cxx14::condition_variable *cv1;
  cxx14::condition_variable *cv2;
  Latch *registered;

  void operator()() const
  {
    registered->wait();
    {
      cxx14::unique_lock<cxx14::mutex> lk1(*m1);
      cxx14::notify_all_at_thread_exit(*cv1, cxx14::move(lk1));
    }
    cxx14::unique_lock<cxx14::mutex> lk2(*m2);
    cxx14::notify_all_at_thread_exit(*cv2, cxx14::move(lk2));
  }
};

struct Notifier
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  bool *flag;
  Latch *ready;

  void operator()() const
  {
    ready->wait();
    {
      cxx14::unique_lock<cxx14::mutex> __lk(*m);
      *flag = true;
    }
    cv->notify_one();
  }
};

struct PredicateWaiter
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  Latch *ready;
  Latch *done;
  bool *flag;

  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> __lk(*m);
    ready->set();
    cv->wait(__lk, PredicateRef(*flag));
    done->set();
  }
};

struct AnyPredicateWaiter
{
  cxx14::mutex *m;
  cxx14::condition_variable_any *cv;
  Latch *ready;
  Latch *done;
  bool *flag;

  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> __lk(*m);
    ready->set();
    cv->wait(__lk, PredicateRef(*flag));
    done->set();
  }
};

struct AnyNotifier
{
  cxx14::mutex *m;
  cxx14::condition_variable_any *cv;
  bool *flag;
  Latch *ready;

  void operator()() const
  {
    ready->wait();
    {
      cxx14::unique_lock<cxx14::mutex> __lk(*m);
      *flag = true;
    }
    cv->notify_one();
  }
};

}

TEST(ConditionVariable, WaitAndNotifyOne)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool flag = false;
  Latch ready;
  Latch done;
  SingleWaiter waiter = { &m, &cv, &ready, &done, &flag };

  cxx14::thread t(waiter);
  ready.wait();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    flag = true;
  }
  cv.notify_one();
  done.wait();
  t.join();
  EXPECT_TRUE(flag);
}

TEST(ConditionVariable, WaitPredicateAndNotify)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool flag = false;
  Latch ready;
  Latch done;

  PredicateWaiter waiter = { &m, &cv, &ready, &done, &flag };

  cxx14::thread t(waiter);
  ready.wait();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    flag = true;
  }
  cv.notify_one();
  done.wait();
  t.join();
  EXPECT_TRUE(flag);
}

TEST(ConditionVariable, WaitForTimesOutWithoutNotify)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_for(lk, cxx14::chrono::milliseconds(1)));
  EXPECT_TRUE(lk.owns_lock());
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_for(lk, cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_for(lk, cxx14::chrono::milliseconds(-1)));
}

TEST(ConditionVariable, WaitUntilWithArbitraryClockTimesOut)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_until(lk, cxx14::chrono::steady_clock::now()));
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_until(lk, cxx14::chrono::system_clock::now()));
  EXPECT_TRUE(lk.owns_lock());
}

TEST(ConditionVariable, WaitForReturnsNoTimeoutWhenNotified)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool flag = false;
  Latch ready;
  Notifier notifier = { &m, &cv, &flag, &ready };
  cxx14::thread t(notifier);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    ready.set();
    EXPECT_EQ(cxx14::cv_status::no_timeout,
              cv.wait_for(lk, cxx14::chrono::seconds(30)));
    EXPECT_TRUE(lk.owns_lock());
  }
  t.join();
  EXPECT_TRUE(flag);
}

TEST(ConditionVariable, WaitUntilReturnsNoTimeoutWhenNotified)
{
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    bool flag = false;
    Latch ready;
    Notifier notifier = { &m, &cv, &flag, &ready };
    cxx14::thread t(notifier);
    {
      cxx14::unique_lock<cxx14::mutex> lk(m);
      ready.set();
      EXPECT_EQ(cxx14::cv_status::no_timeout,
                cv.wait_until(lk, cxx14::chrono::system_clock::now()
                                    + cxx14::chrono::seconds(30)));
      EXPECT_TRUE(lk.owns_lock());
    }
    t.join();
    EXPECT_TRUE(flag);
  }
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    bool flag = false;
    Latch ready;
    Notifier notifier = { &m, &cv, &flag, &ready };
    cxx14::thread t(notifier);
    {
      cxx14::unique_lock<cxx14::mutex> lk(m);
      ready.set();
      EXPECT_EQ(cxx14::cv_status::no_timeout,
                cv.wait_until(lk, cxx14::chrono::steady_clock::now()
                                    + cxx14::chrono::seconds(30)));
      EXPECT_TRUE(lk.owns_lock());
    }
    t.join();
    EXPECT_TRUE(flag);
  }
}

TEST(ConditionVariable, WaitForPredicateTrueAndFalse)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  bool flag = true;
  EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::milliseconds(0),
                          PredicateRef(flag)));
  flag = false;
  EXPECT_FALSE(cv.wait_for(lk, cxx14::chrono::milliseconds(1),
                           PredicateRef(flag)));
  EXPECT_FALSE(cv.wait_until(lk, cxx14::chrono::steady_clock::now(),
                             PredicateRef(flag)));
  EXPECT_TRUE(lk.owns_lock());
}

TEST(ConditionVariable, WaitUntilPredicateWhenNotified)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool flag = false;
  Latch ready;
  Notifier notifier = { &m, &cv, &flag, &ready };
  cxx14::thread t(notifier);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    ready.set();
    EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::seconds(30),
                            PredicateRef(flag)));
  }
  t.join();
  EXPECT_TRUE(flag);
}

TEST(ConditionVariable, NotifyAllWakesAllWaiters)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool go = false;
  int woken = 0;
  Latch ready[4];
  ManyWaiter bodies[4] = {
    { &m, &cv, &ready[0], &go, &woken },
    { &m, &cv, &ready[1], &go, &woken },
    { &m, &cv, &ready[2], &go, &woken },
    { &m, &cv, &ready[3], &go, &woken }
  };

  cxx14::thread t0(bodies[0]);
  cxx14::thread t1(bodies[1]);
  cxx14::thread t2(bodies[2]);
  cxx14::thread t3(bodies[3]);
  for (int i = 0; i < 4; ++i)
    ready[i].wait();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    go = true;
  }
  cv.notify_all();
  t0.join();
  t1.join();
  t2.join();
  t3.join();
  EXPECT_EQ(4, woken);
}

TEST(ConditionVariable, NativeHandleIsNonNull)
{
  cxx14::condition_variable cv;
  EXPECT_TRUE(cv.native_handle() != 0);
}

TEST(ConditionVariableAny, PredicateWaitAndNotify)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  bool flag = false;
  Latch ready;
  Latch done;

  AnyPredicateWaiter waiter = { &m, &cv, &ready, &done, &flag };
  AnyNotifier notifier = { &m, &cv, &flag, &ready };

  cxx14::thread t(waiter);
  ready.wait();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    flag = true;
  }
  cv.notify_one();
  done.wait();
  t.join();
  EXPECT_TRUE(flag);

  cxx14::condition_variable_any cv2;
  bool flag2 = false;
  Latch ready2;
  AnyNotifier notifier2 = { &m, &cv2, &flag2, &ready2 };
  cxx14::thread t2(notifier2);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    ready2.set();
    EXPECT_TRUE(cv2.wait_for(lk, cxx14::chrono::seconds(30),
                             PredicateRef(flag2)));
  }
  t2.join();
  EXPECT_TRUE(flag2);
  (void) notifier;
}

TEST(ConditionVariableAny, WorksWithCustomBasicLockable)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  bool flag = false;
  Latch ready;
  Latch done;
  CustomWaiter waiter = { &m, &cv, &ready, &done, &flag };

  cxx14::thread t(waiter);
  ready.wait();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    flag = true;
  }
  cv.notify_one();
  done.wait();
  t.join();
  EXPECT_TRUE(flag);
}

TEST(ConditionVariableAny, TimedWaitTimeoutAndPredicate)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_for(lk, cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_until(lk, cxx14::chrono::steady_clock::now()));
  bool flag = true;
  EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::milliseconds(0),
                          PredicateRef(flag)));
  flag = false;
  EXPECT_FALSE(cv.wait_for(lk, cxx14::chrono::milliseconds(1),
                           PredicateRef(flag)));
  EXPECT_FALSE(cv.wait_until(lk, cxx14::chrono::system_clock::now(),
                             PredicateRef(flag)));
}

TEST(ConditionVariableAny, TimedWaitNotified)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  bool flag = false;
  Latch ready;
  AnyNotifier notifier = { &m, &cv, &flag, &ready };
  cxx14::thread t(notifier);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    ready.set();
    EXPECT_EQ(cxx14::cv_status::no_timeout,
              cv.wait_for(lk, cxx14::chrono::seconds(30)));
    EXPECT_TRUE(lk.owns_lock());
  }
  t.join();
  EXPECT_TRUE(flag);
}

namespace
{

struct clock_failure
{
};

struct throwing_clock
{
  typedef cxx14::chrono::nanoseconds duration;
  typedef cxx14::chrono::time_point<throwing_clock> time_point;

  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  static int& call_index()
  {
    static int value = 0;
    return value;
  }
  static long& second_now()
  {
    static long value = 0;
    return value;
  }
  static time_point now()
  {
    if (armed()) throw clock_failure();
    const int index = call_index()++;
    const long value = index == 0 ? 0L : second_now();
    return time_point(duration(value));
  }
  static const bool is_steady = false;
};

struct clock_notifier
{
  cxx14::condition_variable_any* condition;
  cxx14::atomic<bool>* done;

  void operator()() const
  {
    while (!done->load())
      {
        condition->notify_one();
        cxx14::this_thread::yield();
      }
  }
};

struct relock_failure
{
};

struct throwing_relock
{
  bool armed;

  void lock()
  {
    if (armed) throw relock_failure();
  }
  void unlock() { }
};

void run_clock_timeout()
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  throwing_clock::armed() = false;
  throwing_clock::call_index() = 0;
  throwing_clock::second_now() = 0;
  const throwing_clock::time_point deadline(
      cxx14::chrono::nanoseconds(1000000L));
  const cxx14::cv_status status = cv.wait_until(lk, deadline);
  EXPECT_EQ(cxx14::cv_status::timeout, status);
  EXPECT_TRUE(lk.owns_lock());
}

void run_clock_wait(long second_now_value)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  throwing_clock::armed() = false;
  throwing_clock::call_index() = 0;
  throwing_clock::second_now() = second_now_value;
  cxx14::atomic<bool> done(false);
  clock_notifier notifier = { &cv, &done };
  cxx14::thread worker(notifier);
  const throwing_clock::time_point deadline(
      cxx14::chrono::nanoseconds(1000000000L));
  const cxx14::cv_status status = cv.wait_until(lk, deadline);
  done.store(true);
  worker.join();
  if (second_now_value < 1000000000L)
    EXPECT_EQ(cxx14::cv_status::no_timeout, status);
  else
    EXPECT_EQ(cxx14::cv_status::timeout, status);
  EXPECT_TRUE(lk.owns_lock());
}

}

TEST(ConditionVariableAny, TimedWaitRestoresLockWhenClockThrows)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  EXPECT_TRUE(lk.owns_lock());
  throwing_clock::armed() = true;
  EXPECT_THROW(cv.wait_until(lk, throwing_clock::time_point()),
               clock_failure);
  throwing_clock::armed() = false;
  EXPECT_TRUE(lk.owns_lock());
  EXPECT_TRUE(lk.mutex() == &m);
}

TEST(ConditionVariableAny, TimedWaitClockOutcomeBranches)
{
  run_clock_wait(0L);
  run_clock_wait(2000000000L);
  run_clock_timeout();
}

TEST(ConditionVariableAny, TimedWaitRethrowsClockFailureWhenRelockFails)
{
  cxx14::condition_variable_any cv;
  throwing_relock lock = { true };
  throwing_clock::armed() = true;
  EXPECT_THROW(cv.wait_until(lock, throwing_clock::time_point()),
               clock_failure);
  throwing_clock::armed() = false;
}

TEST(CvStatus, EnumeratorsDistinctAndIntConvertible)
{
  const cxx14::cv_status no_timeout = cxx14::cv_status::no_timeout;
  const cxx14::cv_status timeout = cxx14::cv_status::timeout;
  EXPECT_TRUE(no_timeout == cxx14::cv_status::no_timeout);
  EXPECT_TRUE(timeout == cxx14::cv_status::timeout);
  EXPECT_FALSE(no_timeout == timeout);
  const int as_int = timeout;
  const int no_timeout_int = no_timeout;
  EXPECT_NE(no_timeout_int, as_int);
}

TEST(NotifyAllAtThreadExit, WakesWaiterWhenThreadExits)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  Latch registered;
  AtExitBody body = { &m, &cv, &registered };

  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    registered.set();
    cv.wait(lk);
    EXPECT_TRUE(lk.owns_lock());
  }
  t.join();
}

TEST(NotifyAllAtThreadExit, MultipleRegistrationsPerThread)
{
  cxx14::mutex m1;
  cxx14::mutex m2;
  cxx14::condition_variable cv1;
  cxx14::condition_variable cv2;
  Latch registered;
  AtExitTwoBody body = { &m1, &m2, &cv1, &cv2, &registered };

  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m1);
    registered.set();
    cv1.wait(lk);
    EXPECT_TRUE(lk.owns_lock());
  }
  t.join();
  EXPECT_TRUE(m2.try_lock());
  m2.unlock();
}
