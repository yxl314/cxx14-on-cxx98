// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// packaged_task 单元测试：R(Args...) 构造/operator()/valid/get_future/reset/
// tag 移动/swap、0~7 元实参、异常经 future 传播、未调用析构 broken_promise、
// move-only 可调用体（tag 载体 0~8 元）、无 result_type 依赖。
//
// 契约行：docs/test-contract/concurrency.md #18。
// 全部单线程执行，无 sleep/调度依赖。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/move/move.hpp>

#include <stdexcept>

namespace
{

bool code_is(const cxx14::future_error &__e, cxx14::future_errc __errc)
{
  return __e.code() == cxx14::make_error_code(__errc);
}

// 有状态可调用体：每次调用自增并返回当前值（验证 operator() 调用的是存储体本身）。
struct Counter
{
  typedef int result_type;
  int n;
  Counter() : n(0) { }
  int operator()() { return ++n; }
};

// 累计写回 *out 的 0~7 元可调用体。
struct AddressOut
{
  typedef void result_type;
  int *out;
  explicit AddressOut(int *__p) : out(__p) { }
  void operator()() const { *out = 1; }
  void operator()(int __a1) const { *out = __a1; }
  void operator()(int __a1, int __a2) const { *out = __a1 + __a2; }
  void operator()(int __a1, int __a2, int __a3) const
  { *out = __a1 + __a2 + __a3; }
  void operator()(int __a1, int __a2, int __a3, int __a4) const
  { *out = __a1 + __a2 + __a3 + __a4; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5,
                  int __a6) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5 + __a6; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5,
                  int __a6, int __a7) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5,
                  int __a6, int __a7, int __a8) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8; }
};

struct ThrowTask
{
  typedef void result_type;
  void operator()() const { throw std::runtime_error("task boom"); }
};

// 非 void 结果形态的抛异常任务：覆盖非 void _Task_setter 的 catch 分支。
struct ThrowIntTask
{
  typedef int result_type;
  int operator()() const { throw std::runtime_error("task int boom"); }
};

struct BumpTask
{
  typedef void result_type;
  int *p;
  void operator()() const { ++*p; }
};

// 非 void 返回、不提供 result_type 的函数对象（结果类型由签名 int() 给出）。
struct NoResultTypeInt
{
  int *sink;
  explicit NoResultTypeInt(int *__p) : sink(__p) { }
  int operator()() const { return ++*sink; }
};

struct NoResultTypeVoid
{
  int *sink;
  explicit NoResultTypeVoid(int *__p) : sink(__p) { }
  int operator()() const { return ++*sink; }   // 签名 void()：返回值被丢弃
};

struct MemberCarrier
{
  int value;
  int data;
  MemberCarrier() : value(0), data(7) { }
  void bump() { ++value; }
  int read() const { return value; }
};

// move-only 可调用体（0~8 元）：只提供 tag 移动构造。
struct MoveOnlyTask
{
  int *sink;

  explicit MoveOnlyTask(int *__s) : sink(__s) { }
  MoveOnlyTask(const cxx14::tag<MoveOnlyTask> &__t) : sink(__t.get().sink) { }

  int operator()() { return ++*sink; }
  int operator()(int __a1) { return *sink += __a1; }
  int operator()(int __a1, int __a2) { return *sink += __a1 + __a2; }
  int operator()(int __a1, int __a2, int __a3)
  { return *sink += __a1 + __a2 + __a3; }
  int operator()(int __a1, int __a2, int __a3, int __a4)
  { return *sink += __a1 + __a2 + __a3 + __a4; }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5)
  { return *sink += __a1 + __a2 + __a3 + __a4 + __a5; }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6)
  { return *sink += __a1 + __a2 + __a3 + __a4 + __a5 + __a6; }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7)
  { return *sink += __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7; }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7, int __a8)
  { return *sink += __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8; }

private:
  MoveOnlyTask(const MoveOnlyTask &);
  MoveOnlyTask &operator=(const MoveOnlyTask &);
};

} // namespace

// CONTRACT: concurrency:18
// operator() 调用存储的可调用体（非副本）：首次返回 1，reset 后同一状态返回 2。
TEST(PackagedTask, OperatorCallsStoredCallable)
{
  cxx14::packaged_task<int()> task((Counter()));
  EXPECT_TRUE(task.valid());
  task();
  EXPECT_EQ(1, task.get_future().get());

  task.reset();
  EXPECT_TRUE(task.valid());
  task();
  EXPECT_EQ(2, task.get_future().get());
}

// CONTRACT: concurrency:18
// get_future 取结果通道；调用后 get 得到结果。
TEST(PackagedTask, GetFutureThenInvoke)
{
  cxx14::packaged_task<int()> task((Counter()));
  cxx14::future<int> f = task.get_future();
  EXPECT_TRUE(f.valid());
  task();
  EXPECT_EQ(1, f.get());
}

// CONTRACT: concurrency:18
// get_future 第二次抛 future_error(future_already_retrieved)。
TEST(PackagedTask, GetFutureTwiceThrows)
{
  cxx14::packaged_task<int()> task((Counter()));
  task.get_future();
  try
    {
      task.get_future();
      FAIL() << "第二次 get_future 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::future_already_retrieved));
    }
}

// CONTRACT: concurrency:18
// 0~7 元签名：operator()(args...) 把实参传给可调用体。
TEST(PackagedTask, ZeroToSevenArguments)
{
  int out = 0;
  AddressOut body(&out);

  cxx14::packaged_task<void()> t0(body);
  t0();
  EXPECT_EQ(1, out);

  cxx14::packaged_task<void(int)> t1(body);
  t1(2);
  EXPECT_EQ(2, out);
  t1.reset();
  t1(3);
  EXPECT_EQ(3, out);

  cxx14::packaged_task<void(int, int)> t2(body);
  t2(2, 3);
  EXPECT_EQ(5, out);
  t2.reset();
  t2(1, 1);
  EXPECT_EQ(2, out);

  cxx14::packaged_task<void(int, int, int)> t3(body);
  t3(1, 2, 3);
  EXPECT_EQ(6, out);
  t3.reset();
  t3(2, 2, 2);
  EXPECT_EQ(6, out);

  cxx14::packaged_task<void(int, int, int, int)> t4(body);
  t4(1, 2, 3, 4);
  EXPECT_EQ(10, out);
  t4.reset();
  t4(1, 1, 1, 1);
  EXPECT_EQ(4, out);

  cxx14::packaged_task<void(int, int, int, int, int)> t5(body);
  t5(1, 2, 3, 4, 5);
  EXPECT_EQ(15, out);
  t5.reset();
  t5(2, 2, 2, 2, 2);
  EXPECT_EQ(10, out);

  cxx14::packaged_task<void(int, int, int, int, int, int)> t6(body);
  t6(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, out);
  t6.reset();
  t6(3, 3, 3, 3, 3, 3);
  EXPECT_EQ(18, out);

  cxx14::packaged_task<void(int, int, int, int, int, int, int)> t7(body);
  t7(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, out);
  t7.reset();
  t7(4, 4, 4, 4, 4, 4, 4);
  EXPECT_EQ(28, out);

  cxx14::packaged_task<void(int, int, int, int, int, int, int, int)> t8(body);
  t8(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, out);
  t8.reset();
  t8(1, 1, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(8, out);
}

// CONTRACT: concurrency:18
// 重复调用抛 promise_already_satisfied，且不再调用可调用体。
TEST(PackagedTask, SecondInvokeThrowsAndDoesNotRun)
{
  int counter = 0;
  BumpTask bump;
  bump.p = &counter;
  cxx14::packaged_task<void()> task(bump);
  task();
  EXPECT_EQ(1, counter);
  try
    {
      task();
      FAIL() << "第二次调用必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::promise_already_satisfied));
    }
  EXPECT_EQ(1, counter);
}

// CONTRACT: concurrency:18
// 可调用体抛出的异常经 future 传播（get 重抛原类型）。
TEST(PackagedTask, ExceptionPropagatesThroughFuture)
{
  cxx14::packaged_task<void()> task((ThrowTask()));
  cxx14::future<void> f = task.get_future();
  task();
  EXPECT_THROW(f.get(), std::runtime_error);
}

// CONTRACT: concurrency:18
// 非 void 结果形态的异常传播：异常在结果存储 setter 的 catch 分支被捕获并存入。
TEST(PackagedTask, NonVoidExceptionPropagatesThroughFuture)
{
  cxx14::packaged_task<int()> task((ThrowIntTask()));
  cxx14::future<int> f = task.get_future();
  task();
  EXPECT_THROW(f.get(), std::runtime_error);
}

// CONTRACT: concurrency:18
// 未调用即析构：future::get 抛 broken_promise。
TEST(PackagedTask, DestructWithoutInvokeBreaksFuture)
{
  cxx14::future<void> f;
  {
    int unused = 0;
    BumpTask bump;
    bump.p = &unused;
    cxx14::packaged_task<void()> task(bump);
    cxx14::future<void> temp = task.get_future();
    f = cxx14::move(temp); // 1.0.8：拷贝赋值已封印，转移用 tag 赋值
  }
  try
    {
      f.get();
      FAIL() << "packaged_task 未调用即析构 → get 必须抛 broken_promise";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

// CONTRACT: concurrency:18
// CONTRACT: concurrency:26
// tag 移动构造 / 移动赋值 / 成员 swap / 自由 swap。
TEST(PackagedTask, TagMoveSwapAndReset)
{
  cxx14::packaged_task<int()> task((Counter()));
  cxx14::packaged_task<int()> moved(cxx14::move(task));
  EXPECT_FALSE(task.valid());
  EXPECT_TRUE(moved.valid());

  cxx14::packaged_task<int()> assigned;
  EXPECT_FALSE(assigned.valid());
  assigned = cxx14::move(moved);
  EXPECT_FALSE(moved.valid());
  EXPECT_TRUE(assigned.valid());
  cxx14::future<int> f = assigned.get_future();
  assigned();
  EXPECT_EQ(1, f.get());

  // reset 后可重新 get_future 并获得新状态。
  assigned.reset();
  EXPECT_TRUE(assigned.valid());
  cxx14::future<int> f2 = assigned.get_future();
  assigned();
  EXPECT_EQ(2, f2.get());

  // swap / 自由 swap。
  cxx14::packaged_task<int()> empty;
  assigned.swap(empty);
  EXPECT_FALSE(assigned.valid());
  EXPECT_TRUE(empty.valid());
  cxx14::swap(assigned, empty);
  EXPECT_TRUE(assigned.valid());
  EXPECT_FALSE(empty.valid());
  assigned.reset();   // 丢弃未取走的 future，避免 broken_promise 影响后续
}

// CONTRACT: concurrency:18
// move-only 可调用体（tag 载体）：0~8 元构造后执行；reset 以 tag 移动重建状态。
TEST(PackagedTask, MoveOnlyCallableTagConstructorZeroToEightArgs)
{
  int sink = 0;
  {
    MoveOnlyTask fn(&sink);
    cxx14::packaged_task<int()> task(cxx14::move(fn));
    task();
    EXPECT_EQ(1, task.get_future().get());
    task.reset();
    task();
    EXPECT_EQ(2, task.get_future().get());
  }
  {
    MoveOnlyTask fn(&sink);
    cxx14::packaged_task<int(int)> task(cxx14::move(fn));
    task(1);
    EXPECT_EQ(3, task.get_future().get());
  }
  {
    MoveOnlyTask fn(&sink);
    cxx14::packaged_task<int(int, int)> task(cxx14::move(fn));
    task(1, 2);
    EXPECT_EQ(6, task.get_future().get());
  }
  {
    MoveOnlyTask fn(&sink);
    cxx14::packaged_task<int(int, int, int)> task(cxx14::move(fn));
    task(1, 2, 3);
    EXPECT_EQ(12, task.get_future().get());
  }
  {
    MoveOnlyTask fn(&sink);
    cxx14::packaged_task<int(int, int, int, int)> task(cxx14::move(fn));
    task(1, 2, 3, 4);
    EXPECT_EQ(22, task.get_future().get());
  }
  {
    MoveOnlyTask fn(&sink);
    cxx14::packaged_task<int(int, int, int, int, int)> task(cxx14::move(fn));
    task(1, 2, 3, 4, 5);
    EXPECT_EQ(37, task.get_future().get());
  }
  {
    MoveOnlyTask fn(&sink);
    cxx14::packaged_task<int(int, int, int, int, int, int)>
      task(cxx14::move(fn));
    task(1, 2, 3, 4, 5, 6);
    EXPECT_EQ(58, task.get_future().get());
  }
  {
    MoveOnlyTask fn(&sink);
    cxx14::packaged_task<int(int, int, int, int, int, int, int)>
      task(cxx14::move(fn));
    task(1, 2, 3, 4, 5, 6, 7);
    EXPECT_EQ(86, task.get_future().get());
  }
  {
    MoveOnlyTask fn(&sink);
    cxx14::packaged_task<int(int, int, int, int, int, int, int, int)>
      task(cxx14::move(fn));
    task(1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(122, task.get_future().get());
  }
}

// CONTRACT: concurrency:18
// v8.1 起不要求 result_type：结果类型由签名给出，无 result_type 的类函数对象可用。
TEST(PackagedTask, NoResultTypeRequired)
{
  int sink = 0;
  NoResultTypeInt f(&sink);
  cxx14::packaged_task<int()> task_int(f);
  task_int();
  EXPECT_EQ(1, task_int.get_future().get());
  EXPECT_EQ(1, sink);

  int sink2 = 0;
  NoResultTypeVoid g(&sink2);
  cxx14::packaged_task<void()> task_void(g);
  task_void();
  EXPECT_NO_THROW(task_void.get_future().get());
  EXPECT_EQ(1, sink2);
}

// CONTRACT: concurrency:18
// 成员函数指针 / 成员数据指针作为可调用体：按 INVOKE 语义分派。
TEST(PackagedTask, MemberPointerCallables)
{
  MemberCarrier c;
  // 成员指针要求对象实参，经 packaged_task 签名承载对象指针。
  cxx14::packaged_task<void(MemberCarrier *)> call(&MemberCarrier::bump);
  call(&c);
  EXPECT_EQ(1, c.value);

  // 成员数据指针作为可调用体：INVOKE(PMD, obj) 的结果按签名复制进结果状态。
  MemberCarrier c2;
  c2.data = 42;
  cxx14::packaged_task<int(MemberCarrier *)> data_task(&MemberCarrier::data);
  cxx14::future<int> df = data_task.get_future();
  data_task(&c2);
  EXPECT_EQ(42, df.get());
}
