// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// condition_variable / condition_variable_any / cv_status / notify_all_at_thread_exit
// 单元测试。
//
// 契约行：docs/test-contract/concurrency.md #11 / #12 / #13 / #14。
// 所有等待/通知都用 mutex + condition_variable 握手保证确定：
// 等待方先持有互斥量并发出“已就绪”信号，通知方随后必须先取得同一互斥量才能改状态，
// 因此通知不可能发生在等待方进入 wait 之前（无丢失唤醒、无 sleep 计时）。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <cstddef>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

using cxx14_test::Latch;
using cxx14_test::PredicateRef;

// 单 waiter：持锁 -> 发信号 -> 在 cv 上等待条件成立 -> 计数。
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

// 多 waiter：每个 waiter 用独立闩锁报告“已就绪”，唤醒后统一计数。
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

// 自定义 BasicLockable（只要求 lock/unlock），用于 condition_variable_any。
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
    lock.unlock();   // wait 返回时已重新持锁；线程结束前必须释放，否则 mutex 析构时仍被持有
    done->set();
  }
};

// notify_all_at_thread_exit：先持锁、注册退出通知，线程返回时解锁并广播。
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

// 同一线程注册两个退出通知：覆盖退出链的遍历（节点按 LIFO 回调）。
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
    // 第二个注册使用另一个互斥量/条件变量（同一线程的退出链有两个节点）。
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

// cv 谓词等待者（谓词只读 *flag，std::condition_variable 的谓词在持锁下求值）。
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

// condition_variable_any 谓词等待者 / 通知者。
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

} // namespace

// CONTRACT: concurrency:11
// wait + notify_one：等待期间互斥量被释放（通知方因此能取得锁并改状态），
// 唤醒后 wait 返回时重新持有锁。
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

// CONTRACT: concurrency:11
// wait(lock, pred)：谓词版本直接等到谓词为真返回，不暴露虚假唤醒。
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

// CONTRACT: concurrency:11
// wait_for：无通知时应返回 cv_status::timeout（不伪造 no_timeout）。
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

// CONTRACT: concurrency:11
// wait_until 按传入 Clock 判定：已过去的绝对时刻返回 timeout（steady/system 两种时钟）。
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

// CONTRACT: concurrency:11
// 被通知时 wait_for 返回 no_timeout（长超时只作上界，不参与断言结果）。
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

// CONTRACT: concurrency:11
// 被通知时 wait_until（任意时钟）返回 no_timeout。
TEST(ConditionVariable, WaitUntilReturnsNoTimeoutWhenNotified)
{
  // system_clock 时间点。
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
  // steady_clock 时间点。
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

// CONTRACT: concurrency:11
// wait_for(lock, pred)：谓词为真返回 true；谓词超时仍假返回 false。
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

// CONTRACT: concurrency:11
// wait_until(lock, pred)：被通知后谓词为真返回 true。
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

// CONTRACT: concurrency:11
// notify_all 唤醒全部等待者；等待者阻塞期间不持有互斥量，唤醒后重新持有。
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

// CONTRACT: concurrency:11
// native_handle：返回平台条件变量句柄（非空指针）。
TEST(ConditionVariable, NativeHandleIsNonNull)
{
  cxx14::condition_variable cv;
  EXPECT_TRUE(cv.native_handle() != 0);
}

// CONTRACT: concurrency:12
// condition_variable_any + unique_lock<mutex>：谓词等待/通知语义与 cv 一致。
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

  // 再用独立通知线程验证一次（覆盖 notify_one 的加锁路径）。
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

// CONTRACT: concurrency:12
// condition_variable_any 支持任意 BasicLockable：自定义锁的 lock/unlock 被调用，
// 等待期间释放锁、返回前重新加锁。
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

// CONTRACT: concurrency:12
// condition_variable_any 定时等待：超时返回 timeout；谓词版超时返回 false。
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

// CONTRACT: concurrency:12
// condition_variable_any 定时等待被通知：返回 no_timeout / 谓词版 true。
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

// CONTRACT: concurrency:13
// cv_status：no_timeout/timeout 两个不同的可比较值；struct+enum 模拟保留可隐式转 int
// 的文档化差异。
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

// CONTRACT: concurrency:14
// notify_all_at_thread_exit：通知发生在线程退出阶段（等待方在注册线程返回后才被
// 解锁并唤醒）；等待方被唤醒后重新持有互斥量。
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
    // 等待方先持锁并进入 wait（释放 m），退出线程才能取得 m 注册退出通知。
    cv.wait(lk);
    EXPECT_TRUE(lk.owns_lock());
  }
  t.join();
}

// CONTRACT: concurrency:14
// 同一线程可注册多个退出通知：退出时按链逐个解锁并广播。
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
    // 退出线程注册链为 LIFO：先解锁/通知 cv2，再解锁/通知 cv1。
    cv1.wait(lk);
    EXPECT_TRUE(lk.owns_lock());
  }
  t.join();
  // 第二个互斥量同样在退出时被解锁：现在可立即取得。
  EXPECT_TRUE(m2.try_lock());
  m2.unlock();
}
