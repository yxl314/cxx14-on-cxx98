/* 变异杀伤补强 TU（task-133）：用行为断言锁定实现细节。
 * 目标存活变异（recon A）：
 *  - future.hpp:592/614/621 _M_initialized 状态（_Result 未初始化/已初始化析构）
 *  - mutex.hpp:252 零时长 try_lock_for 边界
 *  - condition_variable.hpp:196/198 谓词 wait_until 的 timeout/成功路径
 *  - thread.hpp:208/367/371/375 thread::id 相等时序比较边界
 *  - shared_mutex.hpp:91..120 构造/加锁/try_lock 的 errno 与返回契约
 * 并发握手一律 mutex+condition_variable（无 sleep）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include "concurrency_test_helpers.hpp"

using cxx14_test::Latch;

namespace
{

/* 计数类型：锁定 _Result 的构造/析构次数（不读成员，避免未初始化析构 UB 崩溃）。 */
struct Counted
{
  static int ctor_count;
  static int dtor_count;
  int value;

  Counted() : value(0) { ++ctor_count; }
  explicit Counted(int v) : value(v) { ++ctor_count; }
  Counted(const Counted &other) : value(other.value) { ++ctor_count; }
  ~Counted() { ++dtor_count; }

  static void reset() { ctor_count = 0; dtor_count = 0; }
};

int Counted::ctor_count = 0;
int Counted::dtor_count = 0;

struct ReturnCounted
{
  typedef Counted result_type;
  Counted operator()() const { return Counted(7); }
};

struct Zero
{
  typedef int result_type;
  int operator()() const { return 11; }
};

struct EmptyTask
{
  typedef Counted result_type;
  Counted operator()() const { return Counted(1); }
};

/* ------------------ condition_variable 谓词唤醒矩阵 ------------------ */

struct PredHandshake
{
  int *calls;
  Latch *first_call;
  Latch *second_call;
  bool operator()()
  {
    ++*calls;
    if (*calls == 1)
      first_call->set();
    else if (*calls == 2)
      second_call->set();
    return *calls >= 3;
  }
};

struct NotifyTwice
{
  cxx14::condition_variable *cv;
  cxx14::mutex *m;
  Latch *first_call;
  Latch *second_call;
  void operator()() const
  {
    first_call->wait();
    { cxx14::unique_lock<cxx14::mutex> lk(*m); } /* 确保 waiter 已进入 wait */
    cv->notify_one();
    second_call->wait();
    { cxx14::unique_lock<cxx14::mutex> lk(*m); }
    cv->notify_one();
  }
};

} // namespace

/* ============ 1. future/_Result 初始化状态（concurrency-003/004/006） ============ */

TEST(MutationKill, UninitializedResultNeverDestroysValue)
{
  /* concurrency-003：_Result() 默认 _M_initialized(true) 变异 → 未 set 的
   * 结果析构会对未初始化存储调用 _Res 析构（dtor 计数凭空 +1）。 */
  Counted::reset();
  {
    cxx14::packaged_task<Counted()> task((EmptyTask())); /* 构造后不调用 */
    (void)task;
  }
  EXPECT_EQ(Counted::ctor_count, Counted::dtor_count)
      << "未初始化的 _Result 不应析构任何 _Res 对象";

  Counted::reset();
  {
    /* deferred 状态同样持有 _Result，未 get 就销毁 */
    cxx14::future<Counted> f =
        cxx14::async(cxx14::launch::deferred, EmptyTask());
    (void)f;
  }
  EXPECT_EQ(Counted::ctor_count, Counted::dtor_count)
      << "deferred 未执行时 _Result 不得析构 _Res";
}

TEST(MutationKill, SetResultConstRefPathDestroysValue)
{
  /* concurrency-004：_M_set(const _Res&) 的 _M_initialized=true 变异 → 已构造
   * 结果不析构（构造/析构计数不守恒）。覆盖 _Task_setter 写入路径。 */
  Counted::reset();
  {
    cxx14::packaged_task<Counted()> task((ReturnCounted()));
    cxx14::future<Counted> f = task.get_future();
    task();
    Counted got = f.get();
    EXPECT_EQ(7, got.value);
  }
  EXPECT_EQ(Counted::ctor_count, Counted::dtor_count)
      << "_M_set(const _Res&) 后状态析构必须销毁结果对象";
}

TEST(MutationKill, SetResultTagPathDestroysValue)
{
  /* concurrency-006：_M_set(const tag<_Res>&) 的 _M_initialized=true 变异。
   * 覆盖 promise::set_value(cxx14::move(x)) 的 tag setter 路径。 */
  Counted::reset();
  {
    cxx14::promise<Counted> p;
    cxx14::future<Counted> f = p.get_future();
    Counted local(9);
    p.set_value(cxx14::move(local));
    EXPECT_EQ(9, f.get().value);
  }
  EXPECT_EQ(Counted::ctor_count, Counted::dtor_count)
      << "_M_set(tag) 后状态析构必须销毁结果对象";
}

/* ============ 2. 零时长 try_lock_for 边界（concurrency-009） ============ */

TEST(MutationKill, ZeroDurationTryLockForStillAttemptsOnce)
{
  /* mutex.hpp:252 `__rel <= zero()` 改 `<` 后，0 时长走绝对超时路径 → 空闲锁
   * 也返回 false（错误）。标准语义：非正相对时长 = 只尝试一次（等同 try_lock）。 */
  cxx14::timed_mutex tm;
  EXPECT_TRUE(tm.try_lock_for(cxx14::chrono::milliseconds(0)))
      << "0ms try_lock_for 对空闲锁必须成功（只尝试一次）";
  tm.unlock();

  cxx14::recursive_timed_mutex rtm;
  EXPECT_TRUE(rtm.try_lock_for(cxx14::chrono::milliseconds(0)));
  rtm.unlock();
}

/* ============ 3. 谓词 wait_until 的 timeout/成功分支（concurrency-015/016） ============ */

TEST(MutationKill, PredicateWaitUntilLoopsOnWakeupUntilTrue)
{
  /* concurrency-015（==→!=）与 -016（return true→false）：
   * 谓词前两次为假（被 notify 唤醒但条件未满足时必须继续循环，而不是直接
   * 返回 __p()）；第三次为真 → 必须返回 true。 */
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  int calls = 0;
  Latch first_call;
  Latch second_call;
  PredHandshake pred = { &calls, &first_call, &second_call };
  NotifyTwice notifier = { &cv, &m, &first_call, &second_call };
  cxx14::thread t(notifier);
  bool result = cv.wait_for(lk, cxx14::chrono::seconds(10), pred);
  t.join();
  EXPECT_TRUE(result) << "谓词最终为真时必须返回 true（不得提前返回 false）";
  EXPECT_GE(calls, 3);
  EXPECT_TRUE(lk.owns_lock());
}

TEST(MutationKill, PredicateAlreadyTrueReturnsTrueImmediately)
{
  /* concurrency-016 的成功返回路径：谓词入口即真 → 直接 return true */
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  bool flag = true;
  EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::milliseconds(1),
                          cxx14_test::PredicateRef(flag)));
  EXPECT_TRUE(cv.wait_until(lk, cxx14::chrono::steady_clock::now(),
                            cxx14_test::PredicateRef(flag)));
}

TEST(MutationKill, PredicateTimeoutReturnsFalse)
{
  /* concurrency-015 的 timeout 分支：超时后谓词仍假 → 返回 false */
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  bool flag = false;
  EXPECT_FALSE(cv.wait_for(lk, cxx14::chrono::milliseconds(1),
                           cxx14_test::PredicateRef(flag)));
}

/* ============ 4. thread::id 相等时序比较边界（concurrency-023/026/027/028） ============ */

TEST(MutationKill, ThreadIdEqualRelationalMatrix)
{
  cxx14::thread::id a;
  cxx14::thread::id b;
  ASSERT_TRUE(a == b);
  /* 相等 id 的严格弱序边界：< 假、> 假、<= 真、>= 真。
   * 实现中 <=/>/>= 由 < 组合（! (y<x) 等），把 < 改成 <= 会破坏这些边界。 */
  EXPECT_FALSE(a < b);
  EXPECT_FALSE(b < a);
  EXPECT_FALSE(a > b);
  EXPECT_FALSE(b > a);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(a >= b);
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);

  cxx14::thread::id self1 = cxx14::this_thread::get_id();
  cxx14::thread::id self2 = cxx14::this_thread::get_id();
  ASSERT_TRUE(self1 == self2);
  EXPECT_FALSE(self1 < self2);
  EXPECT_FALSE(self1 > self2);
  EXPECT_TRUE(self1 <= self2);
  EXPECT_TRUE(self1 >= self2);
  EXPECT_EQ(cxx14::hash<cxx14::thread::id>()(self1),
            cxx14::hash<cxx14::thread::id>()(self2));
}

/* ============ 5. future 状态机（补充显式断言，覆盖 recon P0 清单） ============ */

TEST(MutationKill, FutureStateMachineLifecycle)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());
  /* 初始未就绪：wait_for(0) 超时 */
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_for(cxx14::chrono::milliseconds(0)));
  p.set_value(5);
  /* 就绪后 wait_for(0) 立即 ready，且值可见 */
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::future_status::ready, f.wait_until(
      cxx14::chrono::steady_clock::now()));
  EXPECT_EQ(5, f.get());
  EXPECT_FALSE(f.valid());
  EXPECT_THROW(f.get(), cxx14::future_error);
  EXPECT_THROW(f.wait(), cxx14::future_error);
}

TEST(MutationKill, PromiseDoubleSetThrowsFutureError)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(1);
  EXPECT_THROW(p.set_value(2), cxx14::future_error);
  EXPECT_THROW(p.set_exception(cxx14::exception_ptr()),
               cxx14::future_error);
  EXPECT_EQ(1, f.get());
}

TEST(MutationKill, AsyncDeferredVersusAsyncStatus)
{
  /* deferred：wait_for/wait_until 返回 deferred，get 才执行 */
  cxx14::future<int> d =
      cxx14::async(cxx14::launch::deferred, Zero());
  EXPECT_EQ(cxx14::future_status::deferred,
            d.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::future_status::deferred,
            d.wait_until(cxx14::chrono::steady_clock::now()));
  EXPECT_EQ(11, d.get());
  EXPECT_FALSE(d.valid());

  /* async：线程执行，最终 ready */
  cxx14::future<int> a = cxx14::async(cxx14::launch::async, Zero());
  EXPECT_EQ(cxx14::future_status::ready,
            a.wait_for(cxx14::chrono::seconds(10)));
  EXPECT_EQ(11, a.get());
  EXPECT_FALSE(a.valid());
}

/* ============ 6. shared_mutex 构造/加锁/try_lock 返回契约（concurrency-029..035） ============ */

TEST(MutationKill, SharedTimedMutexReturnContracts)
{
  cxx14::shared_timed_mutex m;
  /* 构造 normal path 后：排它 try_lock 空闲成功 / 释放在其它线程持有时失败 */
  EXPECT_TRUE(m.try_lock());
  m.unlock();
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared());
  EXPECT_FALSE(m.try_lock()); /* 读锁持有时写 try_lock 必须返回 false（EBUSY 分支） */
  m.unlock_shared();

}

/* 简单 worker：持排它锁直到 release（C++98 局部类型不能作模板实参，放命名空间） */
namespace
{
struct HoldExclusive
{
  cxx14::shared_timed_mutex *m;
  Latch *acq;
  Latch *rel;
  void operator()() const
  {
    m->lock();
    acq->set();
    rel->wait();
    m->unlock();
  }
};
} // namespace

TEST(MutationKill, SharedTimedMutexContentionTryLock)
{
  cxx14::shared_timed_mutex m;
  Latch acq;
  Latch rel;
  HoldExclusive holder = { &m, &acq, &rel };
  cxx14::thread t(holder);
  acq.wait();
  EXPECT_FALSE(m.try_lock());        /* EBUSY 分支：返回 false（034/035） */
  EXPECT_FALSE(m.try_lock_shared()); /* 写锁持有时读 try_lock 失败 */
  rel.set();
  t.join();
  EXPECT_TRUE(m.try_lock());         /* 成功分支返回 true（035） */
  m.unlock();
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
}
