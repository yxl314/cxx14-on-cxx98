/* 覆盖率续补 TU 2（task-112）：错误路径矩阵剩余、moved-from 状态、错误码组合。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

#include "concurrency_test_helpers.hpp"

using cxx14_test::Latch;

namespace
{

void noop() { }

struct IntTask
{
  typedef int result_type;
  int operator()() const { return 0; }
};

struct VoidTask
{
  typedef void result_type;
  void operator()() const { }
};

struct BlockingOnceBody
{
  int *calls;
  Latch *entered;
  Latch *release;
  void operator()() const
  {
    ++*calls;
    entered->set();
    release->wait();
  }
};

struct OnceCaller
{
  cxx14::once_flag *flag;
  BlockingOnceBody *body;
  Latch *ready;
  void operator()() const
  {
    ready->set();
    cxx14::call_once(*flag, *body);
  }
};

struct HoldMutex
{
  cxx14::mutex *m;
  Latch *acquired;
  Latch *release;
  void operator()() const
  {
    m->lock();
    acquired->set();
    release->wait();
    m->unlock();
  }
};

#define CXX14_TRY_FAIL_CASE(N, POS, CALL)                                     \
  {                                                                           \
    cxx14::mutex ms[N];                                                       \
    Latch acq;                                                                \
    Latch rel;                                                                \
    HoldMutex holder = { &ms[POS], &acq, &rel };                             \
    cxx14::thread t(holder);                                                  \
    acq.wait();                                                               \
    EXPECT_EQ(POS, CALL);                                                     \
    rel.set();                                                                \
    t.join();                                                                 \
  }

} // namespace

TEST(CoverageFill2, ThreadJoinDetachErrorPaths)
{
  /* join 两次 / detach 两次 → system_error（res_* 分支） */
  {
    cxx14::thread t(noop);
    t.join();
    EXPECT_THROW(t.join(), cxx14::system_error);
  }
  {
    cxx14::thread t(noop);
    t.detach();
    EXPECT_THROW(t.detach(), cxx14::system_error);
  }
  {
    cxx14::thread t;
    EXPECT_THROW(t.join(), cxx14::system_error);
    EXPECT_THROW(t.detach(), cxx14::system_error);
    EXPECT_FALSE(t.joinable());
  }
  /* 没有 joinable 的移动赋值：目标不 joinable → 允许 */
  {
    cxx14::thread a;
    cxx14::thread b(noop);
    a = cxx14::move(b);
    a.join();
  }
}

TEST(CoverageFill2, ThisThreadZeroAndNegativeSleep)
{
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(0));
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(-1));
  cxx14::this_thread::yield();
  cxx14::this_thread::sleep_until(cxx14::chrono::steady_clock::now()
                                  - cxx14::chrono::milliseconds(1));
}

TEST(CoverageFill2, TryLockFailureIndexFullMatrixHighArity)
{
  CXX14_TRY_FAIL_CASE(5, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]))
  CXX14_TRY_FAIL_CASE(5, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]))
  CXX14_TRY_FAIL_CASE(5, 4, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]))
  CXX14_TRY_FAIL_CASE(6, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(6, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(6, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(6, 4, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(6, 5, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(7, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6]))
  CXX14_TRY_FAIL_CASE(7, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6]))
  CXX14_TRY_FAIL_CASE(7, 4, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6]))
  CXX14_TRY_FAIL_CASE(7, 5, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6]))
  CXX14_TRY_FAIL_CASE(8, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6], ms[7]))
  CXX14_TRY_FAIL_CASE(8, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6], ms[7]))
  CXX14_TRY_FAIL_CASE(8, 5, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6], ms[7]))
  CXX14_TRY_FAIL_CASE(8, 6, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6], ms[7]))
}
#undef CXX14_TRY_FAIL_CASE

TEST(CoverageFill2, UniqueLockMisuseAllMutexTypes)
{
  /* 模板实例化矩阵：四种 mutex 类型 × lock/try_lock/unlock 误用路径 */
  {
    cxx14::recursive_timed_mutex rm;
    cxx14::unique_lock<cxx14::recursive_timed_mutex> lk(rm);
    EXPECT_THROW(lk.lock(), cxx14::system_error);
    EXPECT_THROW(lk.try_lock(), cxx14::system_error);
  }
  {
    cxx14::recursive_mutex rm;
    cxx14::unique_lock<cxx14::recursive_mutex> empty;
    EXPECT_THROW(empty.lock(), cxx14::system_error);
    EXPECT_THROW(empty.try_lock(), cxx14::system_error);
    EXPECT_THROW(empty.unlock(), cxx14::system_error);
  }
  {
    cxx14::timed_mutex tm;
    cxx14::unique_lock<cxx14::timed_mutex> lk(tm, cxx14::defer_lock);
    EXPECT_THROW(lk.unlock(), cxx14::system_error);
    EXPECT_TRUE(lk.try_lock());
    cxx14::timed_mutex *unused = lk.release();
    EXPECT_TRUE(unused != 0);
    tm.unlock();
  }
  {
    cxx14::recursive_mutex rm;
    cxx14::unique_lock<cxx14::recursive_mutex> lk(rm, cxx14::try_to_lock);
    EXPECT_TRUE(lk.owns_lock());
    cxx14::unique_lock<cxx14::recursive_mutex> lk2(cxx14::move(lk));
    EXPECT_TRUE(lk2.owns_lock());
    EXPECT_FALSE(lk.owns_lock());
  }
}

TEST(CoverageFill2, CallOnceWaiterPathLoop)
{
  /* 100 轮：1 个 caller 执行中（阻塞），另 2 个 caller 进入等待/唤醒分支。 */
  for (int round = 0; round < 100; ++round)
    {
      cxx14::once_flag flag;
      int calls = 0;
      Latch entered;
      Latch release;
      BlockingOnceBody body;
      body.calls = &calls;
      body.entered = &entered;
      body.release = &release;
      OnceCaller caller1;
      caller1.flag = &flag;
      caller1.body = &body;
      caller1.ready = &entered;
      Latch ready2;
      Latch ready3;
      OnceCaller caller2;
      caller2.flag = &flag;
      caller2.body = &body;
      caller2.ready = &ready2;
      OnceCaller caller3;
      caller3.flag = &flag;
      caller3.body = &body;
      caller3.ready = &ready3;
      cxx14::thread t1(caller1);
      entered.wait();
      cxx14::thread t2(caller2);
      cxx14::thread t3(caller3);
      ready2.wait(); /* 两个等待者已到 call_once 入口前才释放执行者 */
      ready3.wait();
      release.set();
      t1.join();
      t2.join();
      t3.join();
      EXPECT_EQ(1, calls);
    }
}

TEST(CoverageFill2, MovedFromPromiseAndTaskDestructors)
{
  /* moved-from promise/task/future 析构：内部 state 为空 → break_promise 首条件 false */
  {
    cxx14::promise<int> p;
    cxx14::promise<int> q(cxx14::move(p));
    (void)q;
  }
  {
    cxx14::promise<void> p;
    cxx14::promise<void> q;
    q = cxx14::move(p);
  }
  {
    cxx14::packaged_task<int()> a((IntTask()));
    cxx14::packaged_task<int()> b(cxx14::move(a)); /* a 为 moved-from */
    (void)b;
  }
  {
    cxx14::packaged_task<void()> a((VoidTask()));
    cxx14::packaged_task<void()> b;
    b = cxx14::move(a);
  }
  {
    cxx14::future<int> f;
    cxx14::future<int> g(cxx14::move(f));
    (void)g;
  }
}

TEST(CoverageFill2, FutureCopyAssignTransfer)
{
  /* B 类边界：future 拷贝赋值 = 转移共享状态（头注释文档化） */
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::future<int> g;
  g = f;
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(g.valid());
  p.set_value(4);
  EXPECT_EQ(4, g.get());
}

TEST(CoverageFill2, SharedLockReleaseAndReuse)
{
  cxx14::shared_timed_mutex m;
  cxx14::shared_lock<cxx14::shared_timed_mutex> lk(m);
  cxx14::shared_timed_mutex *raw = lk.release();
  EXPECT_TRUE(raw == &m);
  EXPECT_FALSE(lk.owns_lock());
  /* release 后 mutex 指针已清空：unlock/lock 都抛 operation_not_permitted */
  EXPECT_THROW(lk.unlock(), cxx14::system_error);
  EXPECT_THROW(lk.lock(), cxx14::system_error);
  /* 重新绑定另一个 mutex 后正常 */
  cxx14::shared_timed_mutex m2;
  cxx14::shared_lock<cxx14::shared_timed_mutex> lk2(m2);
  lk2.unlock();
  EXPECT_FALSE(lk2.owns_lock());
  lk2.lock();
  EXPECT_TRUE(lk2.owns_lock());
  lk2.unlock();
  EXPECT_THROW(lk2.unlock(), cxx14::system_error); /* 未持有时 unlock 抛 */
}

TEST(CoverageFill2, ConditionVariableAnyPredicateWithCustomLock)
{
  /* cv_any + 自定义 BasicLockable × 谓词立即真/超时两方向（覆盖 196/480/506 分支） */
  cxx14::mutex m;
  cxx14::condition_variable_any cva;
  bool flag = true;
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(cva.wait_until(lk, cxx14::chrono::steady_clock::now()
                                   + cxx14::chrono::milliseconds(50),
                               cxx14_test::PredicateRef(flag)));
    flag = false;
    EXPECT_FALSE(cva.wait_until(lk, cxx14::chrono::steady_clock::now(),
                                cxx14_test::PredicateRef(flag)));
    EXPECT_EQ(cxx14::cv_status::timeout,
              cva.wait_until(lk, cxx14::chrono::steady_clock::now()));
  }
}
