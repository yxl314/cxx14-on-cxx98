/* 覆盖率续补 TU（task-112）：模板实例化矩阵 + 状态机错误路径 + 超时/重试路径。
 * 全部并发握手用 mutex+condition_variable（Latch/Barrier），无 sleep 同步。
 * 标准依据：同各契约行（[thread]/[futures] 各条款）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

#include "concurrency_test_helpers.hpp"

using cxx14_test::Latch;
using cxx14_test::PredicateRef;
using cxx14_test::Barrier;

namespace
{

/* ---------- 通用可调用体（C++98：类函数对象需 result_type） ---------- */

struct Sum
{
  typedef int result_type;
  int operator()() const { return 0; }
  int operator()(int a) const { return a; }
  int operator()(int a, int b) const { return a + b; }
  int operator()(int a, int b, int c) const { return a + b + c; }
  int operator()(int a, int b, int c, int d) const { return a + b + c + d; }
  int operator()(int a, int b, int c, int d, int e) const
  { return a + b + c + d + e; }
  int operator()(int a, int b, int c, int d, int e, int f) const
  { return a + b + c + d + e + f; }
  int operator()(int a, int b, int c, int d, int e, int f, int g) const
  { return a + b + c + d + e + f + g; }
};

struct ThrowInt
{
  typedef int result_type;
  int operator()() const { throw std::runtime_error("int task boom"); }
  int operator()(int) const { throw std::runtime_error("int task boom"); }
};

struct ThrowVoid
{
  typedef void result_type;
  void operator()() const { throw std::runtime_error("void task boom"); }
};

struct ThrowRef
{
  typedef int &result_type;
  int *p;
  explicit ThrowRef(int *x) : p(x) { }
  int &operator()() const { throw std::runtime_error("ref task boom"); }
};

struct RefTask
{
  typedef int &result_type;
  int *p;
  explicit RefTask(int *x) : p(x) { }
  int &operator()() const { return *p; }
};

struct VoidOk
{
  typedef void result_type;
  int *calls;
  explicit VoidOk(int *c) : calls(c) { }
  void operator()() const { ++*calls; }
};

/* 让 call_once 的 callable 阻塞在 latches 上，制造“执行中 + 等待者”状态。 */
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
  void operator()() const { cxx14::call_once(*flag, *body); }
};

/* 持有 mutex 直到 release 的线程体。 */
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

struct HoldTimed
{
  cxx14::timed_mutex *m;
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

struct HoldRecursiveTimed
{
  cxx14::recursive_timed_mutex *m;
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

/* lock(...) 重试路径（确定性版，第三轮 Wave-3 覆盖确定化 task-213）：
 *
 * 原实现用「线程先 set entered 再 lock 全部；main 等 latch 后解锁最后一个」制造
 * 竞争，靠调度时序触发 retry 循环 —— v7 更快/负载不同时常首次 try_lock 即成功，
 * mutex.hpp:945-1049 的 retry 臂（while 回边 + 回滚 unlock 链）不被覆盖
 * （branch 593/607 flaky）。
 *
 * 确定性方案：自定义 Lockable 探针，try_lock() 首次必返回 false 并记录，第二次起
 * 返回 true。cxx14::lock(probe...) 的实现是
 *   while (true) { unique_lock first(l1); idx = try_lock(l2..ln);
 *                  if (idx == -1) { first.release(); return; } }
 * 因此只要让某个探针首次失败，就必然走一次「回滚 + while 重试」；对 2..8 元每个
 * 失败位置各跑一次，即可确定性覆盖全部 retry 臂（无 sleep/race）。保留原测试语义：
 * 验证 lock() 对「暂时不可锁定」对象的重试行为。 */
struct RetryProbe
{
  int _M_attempts;     /* try_lock 调用次数 */
  int _M_fail_next;    /* 非 0：下一次 try_lock 返回 false（模拟暂时被占用） */
  int _M_held;         /* 当前持有次数（lock/成功 try_lock 置位，unlock 清位） */
  int _M_lock_calls;
  int _M_unlock_calls;

  RetryProbe()
    : _M_attempts(0), _M_fail_next(0), _M_held(0),
      _M_lock_calls(0), _M_unlock_calls(0)
  { }

  void lock()
  {
    ++_M_lock_calls;
    ++_M_held;
  }

  void unlock()
  {
    ++_M_unlock_calls;
    --_M_held;
  }

  bool try_lock()
  {
    ++_M_attempts;
    if (_M_fail_next != 0)
      {
        _M_fail_next = 0;
        return false;
      }
    ++_M_held;
    return true;
  }
};

/* lock() 实参展开（2..8 元；与 cxx14::lock 的定长重载一一对应） */
#define CXX14_LOCK_RETRY_ARGS_2 , __ps[1]
#define CXX14_LOCK_RETRY_ARGS_3 , __ps[1], __ps[2]
#define CXX14_LOCK_RETRY_ARGS_4 , __ps[1], __ps[2], __ps[3]
#define CXX14_LOCK_RETRY_ARGS_5 , __ps[1], __ps[2], __ps[3], __ps[4]
#define CXX14_LOCK_RETRY_ARGS_6 , __ps[1], __ps[2], __ps[3], __ps[4], __ps[5]
#define CXX14_LOCK_RETRY_ARGS_7 , __ps[1], __ps[2], __ps[3], __ps[4], __ps[5], __ps[6]
#define CXX14_LOCK_RETRY_ARGS_8 , __ps[1], __ps[2], __ps[3], __ps[4], __ps[5], __ps[6], __ps[7]
#undef CXX14_LOCK_ARGS_2
#undef CXX14_LOCK_ARGS_3
#undef CXX14_LOCK_ARGS_4
#undef CXX14_LOCK_ARGS_5
#undef CXX14_LOCK_ARGS_6
#undef CXX14_LOCK_ARGS_7
#undef CXX14_LOCK_ARGS_8

/* “等待期间就绪”触发体：先在 condvar 上登记已开始等待，再 set_value。 */
struct LateSetter
{
  cxx14::promise<int> *p;
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  bool *started;
  void operator()() const
  {
    {
      cxx14::unique_lock<cxx14::mutex> lk(*m);
      *started = true;
      cv->notify_one();
    }
    (*p).set_value(7);
  }
};

} // namespace

/* ============================================================
 * A. future/promise 状态机错误路径矩阵（值/引用/void 三形态）
 * ============================================================ */

TEST(CoverageFill, PromiseStateMachineAllShapes)
{
  /* 值形态：重复 get / 重复 wait / get_future 两次 / 重复 set_value / broken */
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    p.set_value(1);
    f.wait();
    f.wait();
    EXPECT_EQ(1, f.get());
    EXPECT_THROW(f.get(), cxx14::future_error);
    EXPECT_THROW(f.wait(), cxx14::future_error);
  }
  {
    cxx14::promise<int> p;
    p.get_future();
    EXPECT_THROW(p.get_future(), cxx14::future_error);
  }
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    p.set_value(2);
    EXPECT_THROW(p.set_value(3), cxx14::future_error);
    EXPECT_EQ(2, f.get());
  }
  /* 引用形态 */
  {
    int x = 5;
    cxx14::promise<int &> p;
    cxx14::future<int &> f = p.get_future();
    p.set_value(x);
    f.wait();
    EXPECT_EQ(&x, &f.get());
    EXPECT_THROW(f.get(), cxx14::future_error);
  }
  {
    cxx14::promise<int &> p;
    p.get_future();
    EXPECT_THROW(p.get_future(), cxx14::future_error);
  }
  /* void 形态 */
  {
    cxx14::promise<void> p;
    cxx14::future<void> f = p.get_future();
    p.set_value();
    f.wait();
    EXPECT_NO_THROW(f.get());
    EXPECT_THROW(f.get(), cxx14::future_error);
  }
  {
    cxx14::promise<void> p;
    cxx14::future<void> f = p.get_future();
    p.set_value();
    EXPECT_THROW(p.set_value(), cxx14::future_error);
    EXPECT_NO_THROW(f.get());
  }
}

TEST(CoverageFill, PromiseBreakPromiseUseCountBranches)
{
  /* use_count()==1（未取 future）→ 析构不做 broken_promise */
  {
    cxx14::promise<int> p;
    (void)p;
  }
  {
    cxx14::promise<void> p;
    (void)p;
  }
  /* 取走 future 后析构 → broken_promise；先 wait 后 get 也得 broken */
  {
    cxx14::future<int> f;
    {
      cxx14::promise<int> p;
      f = p.get_future();
    }
    EXPECT_NO_THROW(f.wait()); /* broken_promise 使状态 ready；get 才重抛 */
    EXPECT_THROW(f.get(), cxx14::future_error);
  }
  {
    cxx14::future<void> f;
    {
      cxx14::promise<void> p;
      f = p.get_future();
    }
    EXPECT_THROW(f.get(), cxx14::future_error);
  }
  {
    cxx14::future<int &> f;
    {
      cxx14::promise<int &> p;
      f = p.get_future();
    }
    EXPECT_THROW(f.get(), cxx14::future_error);
  }
}

TEST(CoverageFill, PromiseThrowingSetterMatrix)
{
  /* set_exception 在引用/void 形态、以及异常类型传播 */
  {
    cxx14::promise<int &> p;
    cxx14::future<int &> f = p.get_future();
    try
      {
        throw std::runtime_error("ref err");
      }
    catch (...)
      {
        p.set_exception(cxx14::current_exception());
      }
    EXPECT_THROW(f.get(), std::runtime_error);
  }
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    try
      {
        throw 42;
      }
    catch (...)
      {
        p.set_exception(cxx14::current_exception());
      }
    try
      {
        f.get();
        FAIL();
      }
    catch (int v)
      {
        EXPECT_EQ(42, v);
      }
  }
}

TEST(CoverageFill, SharedFutureInvalidAndMovedShapes)
{
  cxx14::shared_future<int> empty;
  EXPECT_THROW(empty.get(), cxx14::future_error);
  EXPECT_THROW(empty.wait(), cxx14::future_error);
  EXPECT_THROW(empty.wait_for(cxx14::chrono::milliseconds(1)),
               cxx14::future_error);

  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf(cxx14::move(f));
  cxx14::shared_future<int> sf2;
  sf2 = sf; /* copy assign 共享状态 */
  p.set_value(9);
  EXPECT_EQ(9, sf.get());
  EXPECT_EQ(9, sf2.get());
}

/* ============================================================
 * B. packaged_task 状态机矩阵（int 返回 0..7 元 + reset + 异常 + 未取 future）
 * ============================================================ */

TEST(CoverageFill, PackagedTaskIntReturnArityMatrixWithReset)
{
  Sum body;
  cxx14::packaged_task<int()> t0(body);
  t0();
  EXPECT_EQ(0, t0.get_future().get());
  t0.reset();
  t0();
  EXPECT_EQ(0, t0.get_future().get());

#define CXX14_PT_RESET_CASE(N)                                                \
  {                                                                           \
    cxx14::packaged_task<int(CXX14_PT_PARAMS_##N)> t(body);                   \
    cxx14::future<int> f = t.get_future();                                    \
    t(CXX14_PT_ARGS_##N);                                                     \
    EXPECT_EQ(CXX14_PT_EXPECT_##N, f.get());                                  \
    t.reset();                                                                \
    cxx14::future<int> f2 = t.get_future();                                   \
    t(CXX14_PT_ARGS_##N);                                                     \
    EXPECT_EQ(CXX14_PT_EXPECT_##N, f2.get());                                 \
  }
#define CXX14_PT_PARAMS_1 int
#define CXX14_PT_PARAMS_2 int, int
#define CXX14_PT_PARAMS_3 int, int, int
#define CXX14_PT_PARAMS_4 int, int, int, int
#define CXX14_PT_PARAMS_5 int, int, int, int, int
#define CXX14_PT_PARAMS_6 int, int, int, int, int, int
#define CXX14_PT_PARAMS_7 int, int, int, int, int, int, int
#define CXX14_PT_ARGS_1 1
#define CXX14_PT_ARGS_2 1, 2
#define CXX14_PT_ARGS_3 1, 2, 3
#define CXX14_PT_ARGS_4 1, 2, 3, 4
#define CXX14_PT_ARGS_5 1, 2, 3, 4, 5
#define CXX14_PT_ARGS_6 1, 2, 3, 4, 5, 6
#define CXX14_PT_ARGS_7 1, 2, 3, 4, 5, 6, 7
#define CXX14_PT_EXPECT_1 1
#define CXX14_PT_EXPECT_2 3
#define CXX14_PT_EXPECT_3 6
#define CXX14_PT_EXPECT_4 10
#define CXX14_PT_EXPECT_5 15
#define CXX14_PT_EXPECT_6 21
#define CXX14_PT_EXPECT_7 28
  CXX14_PT_RESET_CASE(1)
  CXX14_PT_RESET_CASE(2)
  CXX14_PT_RESET_CASE(3)
  CXX14_PT_RESET_CASE(4)
  CXX14_PT_RESET_CASE(5)
  CXX14_PT_RESET_CASE(6)
  CXX14_PT_RESET_CASE(7)
#undef CXX14_PT_EXPECT_7
#undef CXX14_PT_EXPECT_6
#undef CXX14_PT_EXPECT_5
#undef CXX14_PT_RESET_CASE
}

TEST(CoverageFill, PackagedTaskThrowingAllReturnShapes)
{
  {
    cxx14::packaged_task<int()> t((ThrowInt()));
    cxx14::future<int> f = t.get_future();
    t();
    EXPECT_THROW(f.get(), std::runtime_error);
  }
  {
    cxx14::packaged_task<void()> t((ThrowVoid()));
    cxx14::future<void> f = t.get_future();
    t();
    EXPECT_THROW(f.get(), std::runtime_error);
  }
  {
    int storage = 3;
    cxx14::packaged_task<int &()> t((RefTask(&storage)));
    cxx14::future<int &> f = t.get_future();
    t();
    int &r = f.get();
    EXPECT_EQ(&storage, &r);
  }
  {
    int storage = 0;
    cxx14::packaged_task<int &()> t((ThrowRef(&storage)));
    cxx14::future<int &> f = t.get_future();
    t();
    EXPECT_THROW(f.get(), std::runtime_error);
  }
}

TEST(CoverageFill, PackagedTaskWithoutFutureBreakPromise)
{
  /* 未取 future 就析构：use_count()==1 → 不写 broken_promise */
  {
    cxx14::packaged_task<int()> t((Sum()));
    t();
  }
  /* 取了 future 未调用就析构 → broken_promise */
  {
    cxx14::future<int> f;
    {
      cxx14::packaged_task<int(int)> t((Sum()));
      f = t.get_future();
    }
    EXPECT_THROW(f.get(), cxx14::future_error);
  }
  /* 默认构造 packaged_task：valid=false，reset/get_future 抛 no_state */
  {
    cxx14::packaged_task<int()> t;
    EXPECT_FALSE(t.valid());
    EXPECT_THROW(t.get_future(), cxx14::future_error);
    EXPECT_THROW(t.reset(), cxx14::future_error);
  }
}

/* ============================================================
 * C. async 矩阵：deferred 4..7 元 + 各元数析构未 get（线程 join）+ 异常形态
 * ============================================================ */

TEST(CoverageFill, AsyncDeferredArityFourToSeven)
{
  Sum body;
  int a = 1, b = 2, c = 3, d = 4, e = 5, f = 6, g = 7;
  cxx14::future<int> f4 = cxx14::async(cxx14::launch::deferred, body, a, b, c, d);
  EXPECT_EQ(10, f4.get());
  cxx14::future<int> f5 =
      cxx14::async(cxx14::launch::deferred, body, a, b, c, d, e);
  EXPECT_EQ(15, f5.get());
  cxx14::future<int> f6 =
      cxx14::async(cxx14::launch::deferred, body, a, b, c, d, e, f);
  EXPECT_EQ(21, f6.get());
  cxx14::future<int> f7 =
      cxx14::async(cxx14::launch::deferred, body, a, b, c, d, e, f, g);
  EXPECT_EQ(28, f7.get());
}

TEST(CoverageFill, AsyncDestroyWithoutGetJoinsThread)
{
  Sum body;
  int a = 1, b = 2, c = 3, d = 4, e = 5, f = 6, g = 7;
  { cxx14::future<int> x = cxx14::async(cxx14::launch::async, body); }
  { cxx14::future<int> x = cxx14::async(cxx14::launch::async, body, a); }
  { cxx14::future<int> x = cxx14::async(cxx14::launch::async, body, a, b); }
  {
    cxx14::future<int> x =
        cxx14::async(cxx14::launch::async, body, a, b, c);
  }
  {
    cxx14::future<int> x =
        cxx14::async(cxx14::launch::async, body, a, b, c, d);
  }
  {
    cxx14::future<int> x =
        cxx14::async(cxx14::launch::async, body, a, b, c, d, e);
  }
  {
    cxx14::future<int> x =
        cxx14::async(cxx14::launch::async, body, a, b, c, d, e, f);
  }
  {
    cxx14::future<int> x =
        cxx14::async(cxx14::launch::async, body, a, b, c, d, e, f, g);
  }
}

TEST(CoverageFill, AsyncPolicyBranchesForHighArity)
{
  Sum body;
  int a = 1;
  /* 组合策略（any）：async 分支成功；再各元数走一次组合策略 */
  cxx14::future<int> f0 = cxx14::async(
      cxx14::launch::async | cxx14::launch::deferred, body);
  EXPECT_EQ(0, f0.get());
  cxx14::future<int> f1 = cxx14::async(
      cxx14::launch::async | cxx14::launch::deferred, body, a);
  EXPECT_EQ(1, f1.get());
  /* deferred 的 wait 族：future_status::deferred */
  cxx14::future<int> fd =
      cxx14::async(cxx14::launch::deferred, body, 1, 2, 3, 4);
  EXPECT_EQ(cxx14::future_status::deferred,
            fd.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::future_status::deferred,
            fd.wait_until(cxx14::chrono::steady_clock::now()));
  fd.wait(); /* deferred：wait 无副作用 */
  EXPECT_EQ(10, fd.get());
}

TEST(CoverageFill, AsyncThrowingAllReturnShapes)
{
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, ThrowInt());
    EXPECT_THROW(f.get(), std::runtime_error);
  }
  {
    cxx14::future<void> f = cxx14::async(cxx14::launch::async, ThrowVoid());
    EXPECT_THROW(f.get(), std::runtime_error);
  }
  {
    int storage = 1;
    cxx14::future<int &> f =
        cxx14::async(cxx14::launch::async, RefTask(&storage));
    EXPECT_EQ(&storage, &f.get());
  }
}

/* ============================================================
 * D. “wait 期间就绪”分支（future.hpp:673/677/693/698）
 * 握手：waiter 先在 cv 上登记 started，setter 收到后才 set_value（无 sleep）。
 * ============================================================ */

TEST(CoverageFill, WaitForCompletesWhileWaiting)
{
  for (int iter = 0; iter < 100; ++iter)
    {
      cxx14::promise<int> p;
      cxx14::future<int> f = p.get_future();
      cxx14::mutex m;
      cxx14::condition_variable cv;
      bool started = false;
      LateSetter setter = { &p, &m, &cv, &started };
      cxx14::thread t(setter);
      {
        cxx14::unique_lock<cxx14::mutex> lk(m);
        while (!started)
          cv.wait(lk);
      }
      cxx14::future_status st = f.wait_for(cxx14::chrono::seconds(5));
      EXPECT_EQ(cxx14::future_status::ready, st);
      EXPECT_EQ(7, f.get());
      t.join();
    }
}

TEST(CoverageFill, WaitUntilCompletesWhileWaiting)
{
  for (int iter = 0; iter < 100; ++iter)
    {
      cxx14::promise<int> p;
      cxx14::future<int> f = p.get_future();
      cxx14::mutex m;
      cxx14::condition_variable cv;
      bool started = false;
      LateSetter setter = { &p, &m, &cv, &started };
      cxx14::thread t(setter);
      {
        cxx14::unique_lock<cxx14::mutex> lk(m);
        while (!started)
          cv.wait(lk);
      }
      cxx14::future_status st =
          f.wait_until(cxx14::chrono::system_clock::now()
                       + cxx14::chrono::seconds(5));
      EXPECT_EQ(cxx14::future_status::ready, st);
      EXPECT_EQ(7, f.get());
      t.join();
    }
}

/* ============================================================
 * E. mutex：try_lock 自由函数失败位置矩阵 2..8 元 + lock 重试路径
 * ============================================================ */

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

TEST(CoverageFill, TryLockFailureIndexMatrix)
{
  CXX14_TRY_FAIL_CASE(2, 0, cxx14::try_lock(ms[0], ms[1]))
  CXX14_TRY_FAIL_CASE(2, 1, cxx14::try_lock(ms[0], ms[1]))
  CXX14_TRY_FAIL_CASE(3, 0, cxx14::try_lock(ms[0], ms[1], ms[2]))
  CXX14_TRY_FAIL_CASE(3, 1, cxx14::try_lock(ms[0], ms[1], ms[2]))
  CXX14_TRY_FAIL_CASE(3, 2, cxx14::try_lock(ms[0], ms[1], ms[2]))
  CXX14_TRY_FAIL_CASE(4, 0, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3]))
  CXX14_TRY_FAIL_CASE(4, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3]))
  CXX14_TRY_FAIL_CASE(4, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3]))
  CXX14_TRY_FAIL_CASE(4, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3]))
  CXX14_TRY_FAIL_CASE(5, 0, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]))
  CXX14_TRY_FAIL_CASE(5, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]))
  CXX14_TRY_FAIL_CASE(5, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]))
  CXX14_TRY_FAIL_CASE(5, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]))
  CXX14_TRY_FAIL_CASE(5, 4, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4]))
  CXX14_TRY_FAIL_CASE(6, 0, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(6, 1, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(6, 2, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(6, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(6, 4, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(6, 5, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5]))
  CXX14_TRY_FAIL_CASE(7, 0, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6]))
  CXX14_TRY_FAIL_CASE(7, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6]))
  CXX14_TRY_FAIL_CASE(7, 6, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6]))
  CXX14_TRY_FAIL_CASE(8, 0, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6], ms[7]))
  CXX14_TRY_FAIL_CASE(8, 3, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6], ms[7]))
  CXX14_TRY_FAIL_CASE(8, 4, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6], ms[7]))
  CXX14_TRY_FAIL_CASE(8, 7, cxx14::try_lock(ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], ms[6], ms[7]))
}
#undef CXX14_TRY_FAIL_CASE

/* 每个失败位置跑一次（覆盖该位置的回滚链 + while 回边），再跑一次「首轮全部
 * 失败」的多级回滚链。断言：lock() 返回时每个探针恰好持有一次、lock/unlock 对称。 */
#define CXX14_LOCK_RETRY_CASE(N)                                              \
  {                                                                           \
    for (int __pos = 1; __pos < (N); ++__pos)                                 \
      {                                                                       \
        RetryProbe __ps[(N)];                                                 \
        __ps[__pos]._M_fail_next = 1;                                         \
        cxx14::lock(__ps[0] CXX14_LOCK_RETRY_ARGS_##N);                       \
        EXPECT_EQ(1, __ps[0]._M_held);                                        \
        EXPECT_GE(__ps[0]._M_lock_calls, 1);                                  \
        EXPECT_EQ(__ps[0]._M_lock_calls - 1, __ps[0]._M_unlock_calls)         \
            << "首参由 unique_lock 持有并在成功后 release";                   \
        for (int __i = 1; __i < (N); ++__i)                                  \
          EXPECT_EQ(1, __ps[__i]._M_held);                                    \
        EXPECT_GE(__ps[__pos]._M_attempts, 2)                                 \
            << "失败位置的探针必须重试";                                      \
        EXPECT_EQ(0, __ps[__pos]._M_fail_next);                               \
      }                                                                       \
    {                                                                         \
      RetryProbe __ps[(N)];                                                   \
      for (int __i = 1; __i < (N); ++__i) __ps[__i]._M_fail_next = 1;        \
      cxx14::lock(__ps[0] CXX14_LOCK_RETRY_ARGS_##N);                         \
      EXPECT_EQ(1, __ps[0]._M_held);                                          \
      EXPECT_GE(__ps[0]._M_lock_calls, 1);                                    \
      EXPECT_EQ(__ps[0]._M_lock_calls - 1, __ps[0]._M_unlock_calls);         \
      for (int __i = 1; __i < (N); ++__i)                                     \
        EXPECT_EQ(1, __ps[__i]._M_held);                                      \
    }                                                                         \
  }

/* future.hpp:697/698（`_M_complete_async(); return ready;`）只在「wait 期间由
 * 其它线程置 ready」时经过：value 必须先于 wait 进入 futex 等待。这里用
 * Latch（mutex+condition_variable，本文件既有握手设施，见文件头约定）放行
 * 工作线程，再用有界本地自旋（不共享任何变量）放宽竞态窗口，循环多次确保
 * 覆盖该就绪路径。
 * 修复（HUNT-CONCURRENCY-001）：原实现用 `volatile int *go` 跨线程自旋闩锁，
 * volatile 不是 C++ 内存模型同步原语，TSan 报 data race；改为 Latch 后无共享
 * 非原子读写。 */
struct ReadyWhileWaitingSetter
{
  cxx14::promise<int> *p;
  Latch *go;
  void operator()() const
  {
    go->wait();
    for (volatile int i = 0; i < 20000; ++i) { } /* 本地延时，无跨线程共享 */
    p->set_value(7);
  }
};

TEST(CoverageFill, WaitReadyWhileWaiting)
{
  int ready = 0;
  for (int iter = 0; iter < 300; ++iter)
    {
      cxx14::promise<int> p;
      cxx14::future<int> f = p.get_future();
      Latch go;
      ReadyWhileWaitingSetter setter = { &p, &go };
      cxx14::thread t(setter);
      go.set();
      cxx14::future_status st = f.wait_for(cxx14::chrono::seconds(30));
      if (st == cxx14::future_status::ready)
        {
          ++ready;
          EXPECT_EQ(7, f.get());
        }
      t.join();
    }
  EXPECT_GT(ready, 0);
  // wait_until 走独立的 _M_wait_until_impl 就绪分支（future.hpp:697/698 同源）
  for (int iter = 0; iter < 100; ++iter)
    {
      cxx14::promise<int> p;
      cxx14::future<int> f = p.get_future();
      Latch go;
      ReadyWhileWaitingSetter setter = { &p, &go };
      cxx14::thread t(setter);
      go.set();
      cxx14::future_status st =
          f.wait_until(cxx14::chrono::steady_clock::now()
                       + cxx14::chrono::seconds(30));
      if (st == cxx14::future_status::ready)
        {
          EXPECT_EQ(7, f.get());
        }
      t.join();
    }
}

TEST(CoverageFill, LockFreeFunctionRetryPaths)
{
  CXX14_LOCK_RETRY_CASE(2)
  CXX14_LOCK_RETRY_CASE(3)
  CXX14_LOCK_RETRY_CASE(4)
  CXX14_LOCK_RETRY_CASE(5)
  CXX14_LOCK_RETRY_CASE(6)
  CXX14_LOCK_RETRY_CASE(7)
  CXX14_LOCK_RETRY_CASE(8)
}
#undef CXX14_LOCK_RETRY_CASE

/* ============================================================
 * F. unique_lock/shared_lock 误用矩阵 + timed 0/负 duration 分支
 * ============================================================ */

TEST(CoverageFill, UniqueLockMisuseMatrix)
{
  cxx14::mutex m;
  /* 未关联 mutex 的锁：lock/try_lock/unlock 各错误路径 */
  {
    cxx14::unique_lock<cxx14::mutex> empty;
    EXPECT_THROW(empty.lock(), cxx14::system_error);
    EXPECT_THROW(empty.try_lock(), cxx14::system_error);
    EXPECT_THROW(empty.unlock(), cxx14::system_error);
  }
  /* 已持有：lock/try_lock 抛 deadlock_would_occur；未持有：unlock 抛 */
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_THROW(lk.lock(), cxx14::system_error);
    EXPECT_THROW(lk.try_lock(), cxx14::system_error);
  }
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, cxx14::defer_lock);
    EXPECT_THROW(lk.unlock(), cxx14::system_error);
    EXPECT_TRUE(lk.try_lock());
  }
  /* timed mutex + unique_lock：device 为空时的 try_lock_for/until 路径 */
  {
    cxx14::unique_lock<cxx14::timed_mutex> empty;
    EXPECT_THROW(empty.try_lock_for(cxx14::chrono::milliseconds(1)),
                 cxx14::system_error);
    EXPECT_THROW(empty.try_lock_until(cxx14::chrono::steady_clock::now()),
                 cxx14::system_error);
  }
  /* 已持有 timed mutex：try_lock_for/until 抛 */
  {
    cxx14::timed_mutex tm;
    cxx14::unique_lock<cxx14::timed_mutex> lk(tm);
    EXPECT_THROW(lk.try_lock_for(cxx14::chrono::milliseconds(1)),
                 cxx14::system_error);
    EXPECT_THROW(lk.try_lock_until(cxx14::chrono::steady_clock::now()),
                 cxx14::system_error);
  }
}

TEST(CoverageFill, TimedMutexZeroAndNegativeDurations)
{
  cxx14::timed_mutex m;
  Latch acq;
  Latch rel;
  HoldTimed holder = { &m, &acq, &rel };
  cxx14::thread t(holder);
  acq.wait();
  /* 0/负 duration 直接走 try_lock_once 分支 */
  EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(0)));
  EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(-5)));
  EXPECT_FALSE(m.try_lock_until(cxx14::chrono::steady_clock::now()));
  rel.set();
  t.join();

  cxx14::recursive_timed_mutex rm;
  Latch acq2;
  Latch rel2;
  HoldRecursiveTimed holder2 = { &rm, &acq2, &rel2 };
  cxx14::thread t2(holder2);
  acq2.wait();
  EXPECT_FALSE(rm.try_lock_for(cxx14::chrono::milliseconds(0)));
  EXPECT_FALSE(rm.try_lock_for(cxx14::chrono::milliseconds(-5)));
  EXPECT_FALSE(rm.try_lock_until(cxx14::chrono::steady_clock::now()));
  rel2.set();
  t2.join();
}

TEST(CoverageFill, CallOnceWaiterPath)
{
  /* 一个 caller 执行中（阻塞在 latch），另一个 caller 在 cond 上等待 → 
     call_once 状态机等待分支 + 唤醒分支。 */
  cxx14::once_flag flag;
  int calls = 0;
  Latch entered;
  Latch release;
  BlockingOnceBody body;
  body.calls = &calls;
  body.entered = &entered;
  body.release = &release;
  OnceCaller caller;
  caller.flag = &flag;
  caller.body = &body;
  cxx14::thread t1(caller);
  entered.wait();
  cxx14::thread t2(caller);
  release.set();
  t1.join();
  t2.join();
  EXPECT_EQ(1, calls);
}

/* ============================================================
 * G. condition_variable 矩阵：谓词超时/任意时钟/二次 at_thread_exit
 * ============================================================ */

struct AtExitBody2
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  bool *ready;
  int *which;
  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    *ready = true;
    *which = 2;
    cxx14::notify_all_at_thread_exit(*cv, cxx14::move(lk));
  }
};

TEST(CoverageFill, ConditionVariableTimeoutAndClockMatrix)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  bool flag = false;
  /* 谓词立即为真：no_timeout 返回 true */
  flag = true;
  EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::milliseconds(1), PredicateRef(flag)));
  flag = false;
  /* 谓词过期仍假：返回 false（覆盖 __p() 超时分支） */
  EXPECT_FALSE(cv.wait_for(lk, cxx14::chrono::milliseconds(1),
                           PredicateRef(flag)));
  EXPECT_FALSE(cv.wait_until(lk, cxx14::chrono::steady_clock::now(),
                             PredicateRef(flag)));
  /* 无谓词 wait_until 未来/过去两种 cv_status */
  EXPECT_EQ(cxx14::cv_status::timeout,
            cv.wait_until(lk, cxx14::chrono::system_clock::now()));
  cxx14::condition_variable_any cva;
  EXPECT_FALSE(cva.wait_for(lk, cxx14::chrono::milliseconds(1),
                            PredicateRef(flag)));
  EXPECT_FALSE(cva.wait_until(lk, cxx14::chrono::system_clock::now(),
                              PredicateRef(flag)));
  EXPECT_EQ(cxx14::cv_status::timeout,
            cva.wait_for(lk, cxx14::chrono::milliseconds(1)));
}

TEST(CoverageFill, NotifyAllAtThreadExitSecondInstance)
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready = false;
  int which = 0;
  AtExitBody2 body = { &m, &cv, &ready, &which };
  cxx14::thread t(body);
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::seconds(10),
                            PredicateRef(ready)));
  }
  t.join();
  EXPECT_EQ(2, which);
}

/* ============================================================
 * H. shared_mutex/shared_lock 状态矩阵
 * ============================================================ */

/* GCC 15 对 shared_lock 析构内联出的 pthread_rwlock_unlock 报 -Wnonnull 假阳性
 * （误用矩阵故意在空 device 上调用成员；运行时由 system_error 兜底）。测试侧
 * 抑制该诊断，保证合并基线 0 告警；clang 不产生该告警，不加 pragma。 */
/* GCC >= 11 的 -Wnonnull 假阳性才需要抑制；更老 GCC 不支持该 diagnostic
 * pragma 选项（g++4.4.7 报 -Wpragmas；g++5.4 不产生该告警），故按版本门控
 * （HUNT-CONCURRENCY-003）。 */
#if defined(__GNUC__) && !defined(__clang__) && (__GNUC__ >= 11)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wnonnull"
#endif

/* 默认构造（不拥有任何 mutex）的 shared_lock 误用路径：故意进入
 * "无 device" 的防御分支（shared_lock 无 device 时 lock/try_lock 抛
 * system_error）。GCC11 -O3 会把解锁/定时加锁内联后推断出 native_handle==0，
 * 对 pthread_* 报 -Wnonnull 静态假阳性；这里通过 noinline 工厂把对象构造
 * 藏到优化边界之后，使编译器无法静态证明句柄为空，从根上消除假阳性
 * （A/C 类登记，见 task-145 报告）。 */
#if defined(__GNUC__) && !defined(__clang__)
__attribute__((noinline))
#endif
static cxx14::shared_lock<cxx14::shared_timed_mutex> *
MakeNonOwningSharedLock()
{
  return new cxx14::shared_lock<cxx14::shared_timed_mutex>();
}

static void ExerciseNonOwningSharedLock()
{
  cxx14::shared_lock<cxx14::shared_timed_mutex> *empty =
      MakeNonOwningSharedLock();
  EXPECT_THROW(empty->try_lock_for(cxx14::chrono::milliseconds(1)),
               cxx14::system_error);
  EXPECT_THROW(empty->try_lock_until(cxx14::chrono::steady_clock::now()),
               cxx14::system_error);
  delete empty;
}

TEST(CoverageFill, SharedLockMisuseMatrix)
{
  cxx14::shared_timed_mutex m;
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> empty;
    EXPECT_THROW(empty.unlock(), cxx14::system_error);
    EXPECT_THROW(empty.try_lock(), cxx14::system_error); /* 无 device 抛 */
    EXPECT_THROW(empty.lock(), cxx14::system_error);
  }
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> lk(m);
    EXPECT_THROW(lk.lock(), cxx14::system_error);
    EXPECT_THROW(lk.try_lock(), cxx14::system_error);
  }
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> lk(m, cxx14::defer_lock);
    EXPECT_THROW(lk.unlock(), cxx14::system_error);
    EXPECT_TRUE(lk.try_lock());
  }
  ExerciseNonOwningSharedLock();
}
#if defined(__GNUC__) && !defined(__clang__) && (__GNUC__ >= 11)
#pragma GCC diagnostic pop
#endif

struct HoldSharedExclusive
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

TEST(CoverageFill, SharedTimedMutexTimedPaths)
{
  cxx14::shared_timed_mutex m;
  /* 未来/过去 deadline 的 timed lock 两方向 */
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::steady_clock::now()
                               + cxx14::chrono::milliseconds(100)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_shared_until(cxx14::chrono::steady_clock::now()
                                      + cxx14::chrono::milliseconds(100)));
  m.unlock_shared();
  /* 竞争：另一线程持排它锁，共享 timed lock 超时 */
  {
    cxx14::shared_timed_mutex blocked;
    Latch acq;
    Latch rel;
    HoldSharedExclusive holder = { &blocked, &acq, &rel };
    cxx14::thread t(holder);
    acq.wait();
    EXPECT_FALSE(blocked.try_lock_shared_for(cxx14::chrono::milliseconds(1)));
    EXPECT_FALSE(blocked.try_lock_shared_until(
        cxx14::chrono::steady_clock::now() + cxx14::chrono::milliseconds(1)));
    rel.set();
    t.join();
  }
}
