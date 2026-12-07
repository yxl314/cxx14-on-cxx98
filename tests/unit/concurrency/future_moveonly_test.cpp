/* A-R4-COMPOSITE-002/003：packaged_task / async 支持 move-only 可调用体。
 *
 * C++14 标准对可调用体 F 的要求是 MoveConstructible（[futures.task]/
 * [futures.async]）；C++98 用 cxx14 移动协议 F(const cxx14::tag<F>&) 表达。
 * 修复前 packaged_task 只有 `explicit packaged_task(const _Fn&)` 构造、
 * async 全族只有 `const _Fn&` 重载：cxx14::move(fn)（tag 载体）被当成
 * “可调用体类型”存成 reference_wrapper<tag<F>>，result_of 没有 type →
 * 编译期硬错。修复后 tag 就地移动进共享状态携带的绑定对象（不拷贝）；
 * packaged_task::reset() 也以 cxx14::move 重建共享状态（与 GCC 6.4 C++14
 * _M_reset 的 std::move(_M_impl._M_fn) 同口径）。
 *
 * 标准依据：[futures.task] 30.6.9、[futures.async] 30.6.8。
 * std C++14 双构建对照：probe/round4/composite/min/
 *   a002_packaged_task_moveonly_callable.cpp（std 15 / cxx14 15）
 *   a003_async_moveonly_callable.cpp（std 105 / cxx14 105）
 * 注：packaged_task/async 的结果类型仍由 result_of 弱结果类型给出，类函数
 * 对象需提供 result_type（契约 #18/#19 的 B 边界不变）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

namespace
{

/* move-only 0 元任务体：tag 移动构造搬走堆上的状态，拷贝构造私有。 */
struct MoveOnlyTask0
{
  int *p;
  int *sink;
  typedef int result_type;

  MoveOnlyTask0(int v, int *s) : p(new int(v)), sink(s) { }
  ~MoveOnlyTask0() { delete p; }

  MoveOnlyTask0(const cxx14::tag<MoveOnlyTask0> &t)
      : p(t.get().p), sink(t.get().sink)
  {
    t.get().p = 0;
    t.get().sink = 0;
  }

  int operator()() { *sink += *p; return *p * 10; }

private:
  MoveOnlyTask0(const MoveOnlyTask0 &);
  MoveOnlyTask0 &operator=(const MoveOnlyTask0 &);
};

/* move-only 1 元任务体。 */
struct MoveOnlyTask1
{
  int *p;
  typedef int result_type;

  explicit MoveOnlyTask1(int v) : p(new int(v)) { }
  ~MoveOnlyTask1() { delete p; }

  MoveOnlyTask1(const cxx14::tag<MoveOnlyTask1> &t) : p(t.get().p)
  { t.get().p = 0; }

  int operator()(int x) const { return x + *p; }

private:
  MoveOnlyTask1(const MoveOnlyTask1 &);
  MoveOnlyTask1 &operator=(const MoveOnlyTask1 &);
};

/* move-only 2 元任务体。 */
struct MoveOnlyTask2
{
  int *p;
  typedef int result_type;

  explicit MoveOnlyTask2(int v) : p(new int(v)) { }
  ~MoveOnlyTask2() { delete p; }

  MoveOnlyTask2(const cxx14::tag<MoveOnlyTask2> &t) : p(t.get().p)
  { t.get().p = 0; }

  int operator()(int x, int y) const { return x + y + *p; }

private:
  MoveOnlyTask2(const MoveOnlyTask2 &);
  MoveOnlyTask2 &operator=(const MoveOnlyTask2 &);
};

/* 带状态（自增计数）的 move-only 任务体：验证 reset() 以移动方式保留状态
 * （GCC 6.4 C++14 _M_reset 用 std::move(_M_impl._M_fn) 重建共享状态）。 */
struct MoveOnlyCounter
{
  int *p;
  typedef int result_type;

  explicit MoveOnlyCounter(int v) : p(new int(v)) { }
  ~MoveOnlyCounter() { delete p; }

  MoveOnlyCounter(const cxx14::tag<MoveOnlyCounter> &t) : p(t.get().p)
  { t.get().p = 0; }

  int operator()() { return ++*p; }

private:
  MoveOnlyCounter(const MoveOnlyCounter &);
  MoveOnlyCounter &operator=(const MoveOnlyCounter &);
};

/* 普通可拷贝、提供 result_type 的对照可调用体。 */
struct CopyableAddOne
{
  typedef int result_type;
  int operator()(int x) const { return x + 1; }
};

} // namespace

/* ---------------------------------------------------------------------------
 * packaged_task：tag 载体构造（A-R4-COMPOSITE-002）
 * ------------------------------------------------------------------------- */
TEST(FutureMoveOnly, PackagedTaskFromMoveOnlyCallableZeroArg)
{
  int sink = 0;
  MoveOnlyTask0 fn(7, &sink);
  cxx14::packaged_task<int()> pt(cxx14::move(fn));
  cxx14::future<int> fu = pt.get_future();
  EXPECT_TRUE(pt.valid());
  pt();
  EXPECT_EQ(70, fu.get());
  EXPECT_EQ(7, sink);
}

TEST(FutureMoveOnly, PackagedTaskFromMoveOnlyCallableOneArg)
{
  MoveOnlyTask1 fn(10);
  cxx14::packaged_task<int(int)> pt(cxx14::move(fn));
  cxx14::future<int> fu = pt.get_future();
  pt(5);
  EXPECT_EQ(15, fu.get());
}

TEST(FutureMoveOnly, PackagedTaskFromMoveOnlyCallableTwoArgs)
{
  MoveOnlyTask2 fn(100);
  cxx14::packaged_task<int(int, int)> pt(cxx14::move(fn));
  cxx14::future<int> fu = pt.get_future();
  pt(2, 3);
  EXPECT_EQ(105, fu.get());
}

/* reset()：以 tag 移动重建共享状态（move-only 任务体不拷贝），且存储的
 * 可调用体状态随移动保留（Counter 从 1 续到 2，而不是重新开始）。 */
TEST(FutureMoveOnly, PackagedTaskResetMovesMoveOnlyCallable)
{
  MoveOnlyCounter fn(0);
  cxx14::packaged_task<int()> pt(cxx14::move(fn));

  cxx14::future<int> fu1 = pt.get_future();
  pt();
  EXPECT_EQ(1, fu1.get());
  EXPECT_TRUE(pt.valid());

  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt();
  EXPECT_EQ(2, fu2.get());
}

/* packaged_task 自身的 tag 移动构造/赋值仍然走非模板移动入口（不能被新的
 * 可调用体 tag 构造抢走）：移动后源无效、目标可用。 */
TEST(FutureMoveOnly, PackagedTaskTagMoveCtorStillPreferred)
{
  MoveOnlyTask1 fn(3);
  cxx14::packaged_task<int(int)> pt(cxx14::move(fn));
  cxx14::future<int> fu = pt.get_future();

  cxx14::packaged_task<int(int)> pt2(cxx14::move(pt));
  EXPECT_TRUE(pt2.valid());
  EXPECT_FALSE(pt.valid());
  pt2(4);
  EXPECT_EQ(7, fu.get());
}

/* ---------------------------------------------------------------------------
 * async：tag 载体重载（A-R4-COMPOSITE-003，0/1/2 元）
 * ------------------------------------------------------------------------- */
TEST(FutureMoveOnly, AsyncLaunchAsyncFromMoveOnlyCallableZeroArg)
{
  int sink = 0;
  {
    MoveOnlyTask0 fn(5, &sink);
    cxx14::future<int> fu = cxx14::async(cxx14::launch::async,
                                        cxx14::move(fn));
    EXPECT_EQ(50, fu.get());
  }
  EXPECT_EQ(5, sink);
}

TEST(FutureMoveOnly, AsyncLaunchAsyncFromMoveOnlyCallableOneArg)
{
  MoveOnlyTask1 fn(100);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async,
                                      cxx14::move(fn), 5);
  EXPECT_EQ(105, fu.get());
}

TEST(FutureMoveOnly, AsyncLaunchAsyncFromMoveOnlyCallableTwoArgs)
{
  MoveOnlyTask2 fn(1000);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async,
                                      cxx14::move(fn), 2, 3);
  EXPECT_EQ(1005, fu.get());
}

/* deferred：任务体在 get() 所在线程执行，结果一致。 */
TEST(FutureMoveOnly, AsyncDeferredFromMoveOnlyCallable)
{
  MoveOnlyTask1 fn(20);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred,
                                      cxx14::move(fn), 1);
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(21, fu.get());
}

/* 默认策略（无 policy）tag 重载：两分支（async 线程 / deferred）都返回正确值。 */
TEST(FutureMoveOnly, AsyncDefaultPolicyFromMoveOnlyCallable)
{
  MoveOnlyTask1 fn(7);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 30);
  EXPECT_EQ(37, fu.get());
}

TEST(FutureMoveOnly, AsyncDefaultPolicyFromMoveOnlyCallableTwoArgs)
{
  MoveOnlyTask2 fn(1);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 2, 3);
  EXPECT_EQ(6, fu.get());
}

/* 普通（可拷贝、有 result_type）可调用体的 async 既有入口不受 tag 重载影响。 */
TEST(FutureMoveOnly, AsyncCopyableCallableStillWorks)
{
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async,
                                      CopyableAddOne(), 41);
  EXPECT_EQ(42, fu.get());
}
