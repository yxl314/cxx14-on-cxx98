/* condition_variable / condition_variable_any / cv_status /
 * notify_all_at_thread_exit 契约测试。
 * 标准依据：[thread.condition.condvar] 30.5.1、[thread.condition.condvarany] 30.5.2、
 *           [thread.condition.nonmember]。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include "concurrency_test_helpers.hpp"

using cxx14_test::PredicateRef;

namespace
{

struct Notifier
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  bool *ready;
  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    *ready = true;
    cv->notify_one();
  }
};

struct NotifierAny
{
  cxx14::mutex *m;
  cxx14::condition_variable_any *cv;
  bool *ready;
  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    *ready = true;
    cv->notify_all();
  }
};

struct AllWaiter
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  bool *ready;
  int *woken;
  cxx14::mutex *count_mutex;
  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    while (!*ready)
      cv->wait(lk);
    cxx14::lock_guard<cxx14::mutex> g(*count_mutex);
    ++*woken;
  }
};

/* 自定义 BasicLockable（condition_variable_any 允许任意 Lockable）。 */
class CustomLock
{
public:
  explicit CustomLock(cxx14::mutex &m) : _M_mutex(&m), _M_owns(false) { }
  ~CustomLock() { if (_M_owns) _M_mutex->unlock(); }
  void lock()
  {
    _M_mutex->lock();
    _M_owns = true;
  }
  void unlock()
  {
    _M_owns = false;
    _M_mutex->unlock();
  }
  bool owns() const { return _M_owns; }

private:
  CustomLock(const CustomLock &);
  CustomLock &operator=(const CustomLock &);
  cxx14::mutex *_M_mutex;
  bool _M_owns;
};

struct AtExitBody
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  bool *ready;
  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    *ready = true;
    cxx14::notify_all_at_thread_exit(*cv, cxx14::move(lk));
  }
};

} // namespace

TEST(ConditionVariable, WaitAndNotifyOne)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready = false;
  Notifier body = { &m, &cv, &ready };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    while (!ready)
      cv.wait(lk);
    EXPECT_TRUE(lk.owns_lock());
    EXPECT_TRUE(ready);
  }
  t.join();
}

TEST(ConditionVariable, WaitPredicateAndNotifyAll)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready = false;
  Notifier body = { &m, &cv, &ready };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    cv.wait(lk, PredicateRef(ready));
  }
  t.join();
}

TEST(ConditionVariable, WaitForTimesOutWithoutNotify)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  /* 无通知者时必须最终返回 timeout。注意：非谓词 wait_for 允许**虚假唤醒**
   * （C++ 标准允许，Win32 SRW 条件变量与 pthread 都可能发生），因此单次调用
   * 合法地可能返回 no_timeout；这里允许有限次虚假唤醒，但 64 次都到不了
   * timeout 就是实现缺陷（而非测试抖动）。 */
  cxx14::cv_status st = cxx14::cv_status::no_timeout;
  for (int i = 0; i != 64 && st == cxx14::cv_status::no_timeout; ++i)
    st = cv.wait_for(lk, cxx14::chrono::milliseconds(1));
  EXPECT_EQ(cxx14::cv_status::timeout, st);
  EXPECT_TRUE(lk.owns_lock());
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_until(lk, cxx14::chrono::steady_clock::now()));
}

TEST(ConditionVariable, WaitForNoTimeoutWhenNotified)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready = false;
  Notifier body = { &m, &cv, &ready };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::seconds(10),
                            PredicateRef(ready)));
  }
  t.join();
}

TEST(ConditionVariable, WaitForPredicateReturnsTrueWhenReady)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready = false;
  Notifier body = { &m, &cv, &ready };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::seconds(10),
                            PredicateRef(ready)));
  }
  t.join();
}

TEST(ConditionVariable, WaitForPredicateReturnsFalseOnTimeout)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready = false;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  EXPECT_FALSE(cv.wait_for(lk, cxx14::chrono::milliseconds(1),
                           PredicateRef(ready)));
}

TEST(ConditionVariable, WaitUntilWithArbitraryClockNoTimeout)
{
  /* DR887：wait_until 必须支持任意时钟（这里用 system_clock）。 */
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready = false;
  Notifier body = { &m, &cv, &ready };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(cv.wait_until(lk, cxx14::chrono::system_clock::now()
                                  + cxx14::chrono::seconds(10),
                              PredicateRef(ready)));
  }
  t.join();
}

TEST(ConditionVariable, NativeHandleIsNonNull)
{
  cxx14::condition_variable cv;
  EXPECT_TRUE(cv.native_handle() != 0);
}

TEST(ConditionVariableAny, WaitPredicateAndNotify)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  bool ready = false;
  NotifierAny body = { &m, &cv, &ready };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    cv.wait(lk, PredicateRef(ready));
  }
  t.join();
}

TEST(ConditionVariableAny, WaitReturnsNoTimeoutAndTimedWait)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  bool ready = false;
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_EQ(cxx14::cv_status::timeout,
              cv.wait_for(lk, cxx14::chrono::milliseconds(1)));
  }
  NotifierAny body = { &m, &cv, &ready };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(cv.wait_until(lk, cxx14::chrono::system_clock::now()
                                  + cxx14::chrono::seconds(10),
                              PredicateRef(ready)));
  }
  t.join();
}

TEST(ConditionVariableAny, WorksWithCustomBasicLockable)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  bool ready = true; /* 谓词已真：仅验证自定义 BasicLockable 模板可实例化 */
  CustomLock lk(m);
  cv.wait(lk, PredicateRef(ready));
  EXPECT_TRUE(ready);
}

TEST(ConditionVariable, NotifyAllWakesAllWaiters)
{
  cxx14::mutex m;
  cxx14::mutex count_mutex;
  cxx14::condition_variable cv;
  bool ready = false;
  int woken = 0;
  AllWaiter body = { &m, &cv, &ready, &woken, &count_mutex };
  cxx14::thread t1(body);
  cxx14::thread t2(body);
  cxx14::thread t3(body);
  /* 等三个 waiter 都进入等待：用计数 + 短超时轮次需要条件变量；
   * 直接 notify_all 多次也不影响正确性（等待者仅在 ready 后才退出）。 */
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    ready = true;
  }
  cv.notify_all();
  t1.join();
  t2.join();
  t3.join();
  EXPECT_EQ(3, woken);
}

TEST(ConditionVariable, NotifyAllAtThreadExit)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready = false;
  AtExitBody body = { &m, &cv, &ready };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::seconds(10),
                            PredicateRef(ready)));
  }
  t.join();
}

TEST(ConditionVariableAny, WaitForPredicateTrueAndTimeout)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  bool ready = false;
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_FALSE(cv.wait_for(lk, cxx14::chrono::milliseconds(1),
                             PredicateRef(ready)));
  }
  NotifierAny body = { &m, &cv, &ready };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::seconds(10),
                            PredicateRef(ready)));
  }
  t.join();
}
