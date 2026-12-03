/* once_flag / call_once 契约测试。
 * 标准依据：[thread.once] 30.4.5（once_flag/call_once，含 INVOKE 语义、
 *           异常后可重试、多线程只执行一次）。
 * 回归焦点：BUG-CONCURRENCY-002 —— call_once 必须接受右值实参。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include "concurrency_test_helpers.hpp"

namespace
{

int g_calls = 0;
int g_attempts = 0;
bool g_first_should_throw = false;

void count_call() { ++g_calls; }

void throw_then_count()
{
  ++g_attempts;
  if (g_first_should_throw)
    {
      g_first_should_throw = false;
      throw 7;
    }
  ++g_calls;
}

struct AddInto
{
  int *out;
  explicit AddInto(int *p) : out(p) { }
  void operator()() const { *out = 0; }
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

struct IncrementByOne
{
  int *p;
  void operator()() const { ++*p; }
};

struct IncrementOnce
{
  int *calls;
  void operator()() const { ++*calls; }
};

/* 线程体：真正并发地调用 call_once。 */
struct OnceInvoker
{
  cxx14::once_flag *flag;
  IncrementOnce *body;
  cxx14_test::Latch *start;
  void operator()() const
  {
    start->wait();
    cxx14::call_once(*flag, *body);
  }
};

} // namespace

TEST(CallOnce, RunsOnceForSingleThread)
{
  cxx14::once_flag flag;
  int local = 0;
  IncrementByOne f = { &local };
  cxx14::call_once(flag, f);
  EXPECT_EQ(1, local);
  cxx14::call_once(flag, f);
  cxx14::call_once(flag, f);
  EXPECT_EQ(1, local);
}

TEST(CallOnce, AcceptsZeroToSevenArguments)
{
  /* 0~7 元 callable+args 定长重载（C++14 变参的 C++98 载体）。 */
  int out = -1;
  AddInto add(&out);

  cxx14::once_flag f0;
  cxx14::call_once(f0, add);
  EXPECT_EQ(0, out);

  int a1 = 1;
  cxx14::once_flag f1;
  cxx14::call_once(f1, add, a1);
  EXPECT_EQ(1, out);

  int a2 = 2;
  cxx14::once_flag f2;
  cxx14::call_once(f2, add, a1, a2);
  EXPECT_EQ(3, out);

  int a3 = 3;
  cxx14::once_flag f3;
  cxx14::call_once(f3, add, a1, a2, a3);
  EXPECT_EQ(6, out);

  int a4 = 4;
  cxx14::once_flag f4;
  cxx14::call_once(f4, add, a1, a2, a3, a4);
  EXPECT_EQ(10, out);

  int a5 = 5;
  cxx14::once_flag f5;
  cxx14::call_once(f5, add, a1, a2, a3, a4, a5);
  EXPECT_EQ(15, out);

  int a6 = 6;
  cxx14::once_flag f6;
  cxx14::call_once(f6, add, a1, a2, a3, a4, a5, a6);
  EXPECT_EQ(21, out);

  int a7 = 7;
  cxx14::once_flag f7;
  cxx14::call_once(f7, add, a1, a2, a3, a4, a5, a6, a7);
  EXPECT_EQ(28, out);
}

TEST(CallOnce, AcceptsRvalueArgumentsRegression)
{
  /* BUG-CONCURRENCY-002 回归：C++14 实参按完美转发传递，字面量/右值合法。
   * 修复前只有 `_A1&` 重载 → 右值实参无法绑定，编译失败。 */
  int out = 0;
  AddInto add(&out);

  cxx14::once_flag flag1;
  cxx14::call_once(flag1, add, 42);
  EXPECT_EQ(42, out);

  cxx14::once_flag flag2;
  cxx14::call_once(flag2, add, 1, 2);
  EXPECT_EQ(3, out);

  cxx14::once_flag flag3;
  cxx14::call_once(flag3, add, 1, 2, 3);
  EXPECT_EQ(6, out);

  cxx14::once_flag flag4;
  cxx14::call_once(flag4, add, 1, 2, 3, 4);
  EXPECT_EQ(10, out);

  cxx14::once_flag flag5;
  cxx14::call_once(flag5, add, 1, 2, 3, 4, 5);
  EXPECT_EQ(15, out);

  cxx14::once_flag flag6;
  cxx14::call_once(flag6, add, 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, out);

  cxx14::once_flag flag7;
  cxx14::call_once(flag7, add, 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, out);
}

TEST(CallOnce, ExceptionRollsBackAndAllowsRetry)
{
  /* 标准 [thread.once.callonce]：若 callable 抛异常，异常传播给调用者，
   * 且后续调用应重试（once_flag 不被标记为已完成）。 */
  cxx14::once_flag flag;
  g_calls = 0;
  g_attempts = 0;
  g_first_should_throw = true;
  EXPECT_THROW(cxx14::call_once(flag, throw_then_count), int);
  EXPECT_EQ(1, g_attempts);
  EXPECT_EQ(0, g_calls);
  EXPECT_NO_THROW(cxx14::call_once(flag, throw_then_count));
  EXPECT_EQ(2, g_attempts);
  EXPECT_EQ(1, g_calls);
  EXPECT_NO_THROW(cxx14::call_once(flag, throw_then_count));
  EXPECT_EQ(2, g_attempts); /* 已成功，不再调用 */
}

TEST(CallOnce, ConcurrentCallRunsExactlyOnce)
{
  cxx14::once_flag flag;
  int calls = 0;
  IncrementOnce body;
  body.calls = &calls;
  cxx14_test::Latch start;
  OnceInvoker invoker;
  invoker.flag = &flag;
  invoker.body = &body;
  invoker.start = &start;
  cxx14::thread t0(invoker);
  cxx14::thread t1(invoker);
  cxx14::thread t2(invoker);
  cxx14::thread t3(invoker);
  cxx14::thread t4(invoker);
  cxx14::thread t5(invoker);
  cxx14::thread t6(invoker);
  cxx14::thread t7(invoker);
  start.set(); /* 8 个线程同时起跑抢 call_once */
  cxx14::call_once(flag, body);
  t0.join();
  t1.join();
  t2.join();
  t3.join();
  t4.join();
  t5.join();
  t6.join();
  t7.join();
  EXPECT_EQ(1, calls);
}
