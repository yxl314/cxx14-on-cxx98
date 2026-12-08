/* 覆盖率决策点收口 TU（task-71）：concurrency 决策点分支臂 + future_category
 * 消息 switch 臂。只补可测试的真实语义路径；平台/EH 专属条目由 lead 分类登记。
 * 标准依据：docs/test-contract/concurrency.md 各契约行（[futures]/[thread]/[thread.mutex]）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

namespace
{

int add8(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7)
{
  return a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7;
}

int quick_task()
{
  return 1;
}

struct QuickTask
{
  typedef int result_type;
  int operator()() const { return 2; }
};

} // namespace

/* future_category::message 的 switch 各 case 臂（future.hpp:166）。 */
TEST(ConcurrencyCoverageDecisions, FutureCategoryMessageArms)
{
  const cxx14::error_category& cat = cxx14::future_category();
  EXPECT_EQ(cat.message(1), std::string("future already retrieved"));
  EXPECT_EQ(cat.message(2), std::string("promise already satisfied"));
  EXPECT_EQ(cat.message(3), std::string("no state"));
  EXPECT_EQ(cat.message(4), std::string("broken promise"));
  EXPECT_EQ(cat.message(99), std::string("unknown future error"));
}

/* async(launch::async) future 未 get/wait 即析构 → _Join_thread::operator()
 * 的 joinable() 真臂（future.hpp:1915）。 */
TEST(ConcurrencyCoverageDecisions, AsyncFutureDestructorJoinsThread)
{
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, quick_task);
    ASSERT_TRUE(f.valid());
  }
  {
    QuickTask task;
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, task);
    ASSERT_TRUE(f.valid());
  }
  SUCCEED();
}

/* async 8 参重载的 policy 判定（future.hpp:3750）：async 位清零走 deferred
 * 状态；async 位置位走线程状态。两者与 !__state 双臂（future.hpp:3764）。 */
TEST(ConcurrencyCoverageDecisions, AsyncPolicyAndEightArgs)
{
  cxx14::future<int> deferred = cxx14::async(
      cxx14::launch::deferred, add8, 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_TRUE(deferred.wait_for(cxx14::chrono::milliseconds(1)) ==
              cxx14::future_status::deferred);
  EXPECT_EQ(deferred.get(), 36);

  cxx14::future<int> async = cxx14::async(
      cxx14::launch::async, add8, 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(async.get(), 36);

  cxx14::future<int> combined = cxx14::async(
      cxx14::launch::async | cxx14::launch::deferred, add8, 1, 2, 3, 4, 5, 6,
      7, 8);
  EXPECT_EQ(combined.get(), 36);
}

/* timed_mutex::try_lock_for 的非正相对超时臂（mutex.hpp:256）：按 try_lock 语义
 * 只尝试一次，不等待。 */
TEST(ConcurrencyCoverageDecisions, TimedMutexNonPositiveDuration)
{
  cxx14::timed_mutex m;
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(0)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::microseconds(-1)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
  m.unlock();
  cxx14::recursive_timed_mutex rm;
  EXPECT_TRUE(rm.try_lock_for(cxx14::chrono::milliseconds(0)));
  rm.unlock();
  EXPECT_TRUE(rm.try_lock_for(cxx14::chrono::microseconds(-1)));
  rm.unlock();
  EXPECT_TRUE(rm.try_lock_for(cxx14::chrono::milliseconds(1)));
  rm.unlock();
  /* 不同 duration 类型的实例化面（milli/micro/nano/seconds） */
  cxx14::timed_mutex m2;
  EXPECT_TRUE(m2.try_lock_for(cxx14::chrono::nanoseconds(0)));
  m2.unlock();
  EXPECT_TRUE(m2.try_lock_for(cxx14::chrono::seconds(0)));
  m2.unlock();
  EXPECT_TRUE(m2.try_lock_for(cxx14::chrono::duration<int, cxx14::milli>(1)));
  m2.unlock();
}

/* shared_timed_mutex::try_lock_shared 的 EBUSY 臂（shared_mutex.hpp:149）：
 * 写者持锁时共享 try_lock 必须返回 false。 */
TEST(ConcurrencyCoverageDecisions, SharedMutexTryLockSharedBusy)
{
  cxx14::shared_timed_mutex m;
  m.lock();
  EXPECT_FALSE(m.try_lock_shared());
  m.unlock();
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
}

/* shared_lock tag 移动赋值在已持锁对象上的 unlock 臂（shared_mutex.hpp:330）。 */
TEST(ConcurrencyCoverageDecisions, SharedLockMoveAssignOwning)
{
  cxx14::shared_timed_mutex m;
  cxx14::shared_lock<cxx14::shared_timed_mutex> a(m);
  EXPECT_TRUE(a.owns_lock());
  cxx14::shared_lock<cxx14::shared_timed_mutex> b(m, cxx14::defer_lock);
  /* 已持锁对象被移动赋值 → 先 unlock（shared_mutex.hpp:330 真臂） */
  a = cxx14::move(b);
  EXPECT_FALSE(a.owns_lock());
  cxx14::shared_lock<cxx14::shared_timed_mutex> c(m, cxx14::defer_lock);
  cxx14::shared_lock<cxx14::shared_timed_mutex> d(m, cxx14::defer_lock);
  EXPECT_FALSE(c.owns_lock());
  c = cxx14::move(d);
  EXPECT_FALSE(c.owns_lock());
}
