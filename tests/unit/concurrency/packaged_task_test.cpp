/* packaged_task 契约测试（0~8 元签名、valid/get_future/reset/operator()、
 * 异常传播、析构 broken_promise、tag 载体移动）。
 * 标准依据：[futures.task] 30.6.9、[futures.task.members]。
 * 回归焦点：BUG-CONCURRENCY-001 —— operator() 必须调用**原可调用体**
 * （修复前按值拷贝调用 → reset() 后有状态函数对象状态丢失）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

namespace
{

bool code_is(const cxx14::future_error &e, cxx14::future_errc errc)
{
  return e.code() == cxx14::make_error_code(errc);
}

/* 有状态可调用体：每次调用自增并返回当前值。 */
struct Counter
{
  typedef int result_type;
  int n;
  Counter() : n(0) { }
  int operator()() { return ++n; }
};

struct AddressOut
{
  typedef void result_type;
  int *out;
  explicit AddressOut(int *p) : out(p) { }
  void operator()() const { *out = 1; }
  void operator()(int a) const { *out = a; }
  void operator()(int a, int b) const { *out = a + b; }
  void operator()(int a, int b, int c) const { *out = a + b + c; }
  void operator()(int a, int b, int c, int d) const { *out = a + b + c + d; }
  void operator()(int a, int b, int c, int d, int e) const
  { *out = a + b + c + d + e; }
  void operator()(int a, int b, int c, int d, int e, int f) const
  { *out = a + b + c + d + e + f; }
  void operator()(int a, int b, int c, int d, int e, int f, int g) const
  { *out = a + b + c + d + e + f + g; }
};

struct ThrowTask
{
  typedef void result_type;
  void operator()() const { throw std::runtime_error("task boom"); }
};

struct BumpTask
{
  typedef void result_type;
  int *p;
  void operator()() const { ++*p; }
};

struct BumpTaskHolder
{
  BumpTask bump;
  explicit BumpTaskHolder(int *p) { bump.p = p; }
};

} // namespace

TEST(PackagedTask, OperatorCallsStoredCallableNotACopyRegression)
{
  /* BUG-CONCURRENCY-001 回归：首次调用后存储的函数对象状态应保留，
   * reset() 再调用得到 2（而非副本语义的 1）。 */
  cxx14::packaged_task<int()> task((Counter()));
  EXPECT_TRUE(task.valid());

  task();
  EXPECT_EQ(1, task.get_future().get());

  task.reset();
  EXPECT_TRUE(task.valid());
  task();
  EXPECT_EQ(2, task.get_future().get());
}

TEST(PackagedTask, FutureAndInvokeOrder)
{
  cxx14::packaged_task<int()> task((Counter()));
  cxx14::future<int> f = task.get_future();
  EXPECT_TRUE(f.valid());
  task();
  EXPECT_EQ(1, f.get());
}

TEST(PackagedTask, GetFutureTwiceThrows)
{
  cxx14::packaged_task<int()> task((Counter()));
  task.get_future();
  try
    {
      task.get_future();
      FAIL();
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::future_already_retrieved));
    }
}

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
  t2(3, 4);
  EXPECT_EQ(7, out);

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
}

TEST(PackagedTask, SecondInvokeThrowsPromiseAlreadySatisfied)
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
  EXPECT_EQ(1, counter); /* 抛异常时不得再调用可调用体 */
}

TEST(PackagedTask, ExceptionPropagatesThroughFuture)
{
  cxx14::packaged_task<void()> task((ThrowTask()));
  cxx14::future<void> f = task.get_future();
  task();
  EXPECT_THROW(f.get(), std::runtime_error);
}

TEST(PackagedTask, DestructWithoutInvokeBreaksFuture)
{
  cxx14::future<void> f;
  {
    BumpTask bump;
    bump.p = 0;
    cxx14::packaged_task<void()> task(bump);
    f = task.get_future();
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

TEST(PackagedTask, MoveConstructAndAssign)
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
}

TEST(PackagedTask, SwapAndResetAfterInvoke)
{
  cxx14::packaged_task<int()> a((Counter()));
  cxx14::packaged_task<int()> b;
  a.swap(b);
  EXPECT_FALSE(a.valid());
  EXPECT_TRUE(b.valid());
  cxx14::swap(a, b);
  EXPECT_TRUE(a.valid());
  cxx14::future<int> f1 = a.get_future();
  a();
  EXPECT_EQ(1, f1.get());
  a.reset();
  EXPECT_TRUE(a.valid());
  cxx14::future<int> f2 = a.get_future();
  a();
  EXPECT_EQ(2, f2.get());
}

TEST(PackagedTask, ResetRestoresFutureRetrieval)
{
  cxx14::packaged_task<int()> task((Counter()));
  task.get_future();
  task.reset();
  cxx14::future<int> f = task.get_future(); /* reset 后允许再次 get_future */
  task();                                   /* 新 callable 状态 n=0 → 1 */
  EXPECT_EQ(1, f.get());
}
