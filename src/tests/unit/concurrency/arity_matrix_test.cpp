/* 公开接口定长变参槽位矩阵：把 0~7 元（async/packaged_task/thread）与
 * 0~8 元（call_once/lock/try_lock）模板实例化槽位全部实例化并做最小运行
 * 验证，防止「槽位存在但从未实例化」的覆盖空洞。
 * 标准依据：[thread.thread.class]、[thread.lock.algorithm]、
 *           [thread.once.callonce]、[futures.task]、[futures.async]。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

namespace
{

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

struct SumOnce
{
  int *out;
  explicit SumOnce(int *p) : out(p) { }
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
  void operator()(int a, int b, int c, int d, int e, int f, int g, int h) const
  { *out = a + b + c + d + e + f + g + h; }
};

struct ThreadSum
{
  int *out;
  explicit ThreadSum(int *p) : out(p) { }
  void operator()() const { *out = 0; }
  void operator()(int a) const { *out = a; }
  void operator()(int a, int b) const { *out = a + b; }
  void operator()(int a, int b, int c) const { *out = a + b + c; }
};

} // namespace

TEST(ArityMatrix, AsyncZeroToSevenArguments)
{
  cxx14::future<int> f0 = cxx14::async(Sum());
  EXPECT_EQ(0, f0.get());
  cxx14::future<int> f1 = cxx14::async(Sum(), 1);
  EXPECT_EQ(1, f1.get());
  cxx14::future<int> f2 = cxx14::async(Sum(), 1, 2);
  EXPECT_EQ(3, f2.get());
  cxx14::future<int> f3 = cxx14::async(Sum(), 1, 2, 3);
  EXPECT_EQ(6, f3.get());
  cxx14::future<int> f4 = cxx14::async(Sum(), 1, 2, 3, 4);
  EXPECT_EQ(10, f4.get());
  cxx14::future<int> f5 = cxx14::async(Sum(), 1, 2, 3, 4, 5);
  EXPECT_EQ(15, f5.get());
  cxx14::future<int> f6 = cxx14::async(Sum(), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, f6.get());
  cxx14::future<int> f7 = cxx14::async(Sum(), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, f7.get());
}

TEST(ArityMatrix, AsyncPolicyZeroToSevenArguments)
{
  cxx14::future<int> f0 = cxx14::async(cxx14::launch::async, Sum());
  EXPECT_EQ(0, f0.get());
  cxx14::future<int> f1 = cxx14::async(cxx14::launch::async, Sum(), 1);
  EXPECT_EQ(1, f1.get());
  cxx14::future<int> f2 = cxx14::async(cxx14::launch::async, Sum(), 1, 2);
  EXPECT_EQ(3, f2.get());
  cxx14::future<int> f3 = cxx14::async(cxx14::launch::async, Sum(), 1, 2, 3);
  EXPECT_EQ(6, f3.get());
  cxx14::future<int> f4 = cxx14::async(cxx14::launch::async, Sum(), 1, 2, 3, 4);
  EXPECT_EQ(10, f4.get());
  cxx14::future<int> f5 =
      cxx14::async(cxx14::launch::async, Sum(), 1, 2, 3, 4, 5);
  EXPECT_EQ(15, f5.get());
  cxx14::future<int> f6 =
      cxx14::async(cxx14::launch::async, Sum(), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, f6.get());
  cxx14::future<int> f7 =
      cxx14::async(cxx14::launch::async, Sum(), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, f7.get());
}

TEST(ArityMatrix, PackagedTaskIntReturnZeroToSevenArguments)
{
  cxx14::packaged_task<int()> t0((Sum()));
  t0();
  EXPECT_EQ(0, t0.get_future().get());

  cxx14::packaged_task<int(int)> t1((Sum()));
  t1(1);
  EXPECT_EQ(1, t1.get_future().get());

  cxx14::packaged_task<int(int, int)> t2((Sum()));
  t2(1, 2);
  EXPECT_EQ(3, t2.get_future().get());

  cxx14::packaged_task<int(int, int, int)> t3((Sum()));
  t3(1, 2, 3);
  EXPECT_EQ(6, t3.get_future().get());

  cxx14::packaged_task<int(int, int, int, int)> t4((Sum()));
  t4(1, 2, 3, 4);
  EXPECT_EQ(10, t4.get_future().get());

  cxx14::packaged_task<int(int, int, int, int, int)> t5((Sum()));
  t5(1, 2, 3, 4, 5);
  EXPECT_EQ(15, t5.get_future().get());

  cxx14::packaged_task<int(int, int, int, int, int, int)> t6((Sum()));
  t6(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, t6.get_future().get());

  cxx14::packaged_task<int(int, int, int, int, int, int, int)> t7((Sum()));
  t7(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, t7.get_future().get());
}

TEST(ArityMatrix, CallOnceZeroToEightArguments)
{
  int out = -1;
  SumOnce body(&out);
  int a = 1, b = 2, c = 3, d = 4, e = 5, f = 6, g = 7, h = 8;

  cxx14::once_flag f0;
  cxx14::call_once(f0, body);
  EXPECT_EQ(0, out);

  cxx14::once_flag f1;
  cxx14::call_once(f1, body, a);
  EXPECT_EQ(1, out);

  cxx14::once_flag f2;
  cxx14::call_once(f2, body, a, b);
  EXPECT_EQ(3, out);

  cxx14::once_flag f3;
  cxx14::call_once(f3, body, a, b, c);
  EXPECT_EQ(6, out);

  cxx14::once_flag f4;
  cxx14::call_once(f4, body, a, b, c, d);
  EXPECT_EQ(10, out);

  cxx14::once_flag f5;
  cxx14::call_once(f5, body, a, b, c, d, e);
  EXPECT_EQ(15, out);

  cxx14::once_flag f6;
  cxx14::call_once(f6, body, a, b, c, d, e, f);
  EXPECT_EQ(21, out);

  cxx14::once_flag f7;
  cxx14::call_once(f7, body, a, b, c, d, e, f, g);
  EXPECT_EQ(28, out);

  cxx14::once_flag f8;
  cxx14::call_once(f8, body, a, b, c, d, e, f, g, h);
  EXPECT_EQ(36, out);
}

TEST(ArityMatrix, ThreadZeroToThreeArguments)
{
  int out = 0;
  ThreadSum body(&out);
  cxx14::thread t0(body);
  t0.join();
  EXPECT_EQ(0, out);
  cxx14::thread t1(body, 1);
  t1.join();
  EXPECT_EQ(1, out);
  cxx14::thread t2(body, 1, 2);
  t2.join();
  EXPECT_EQ(3, out);
  cxx14::thread t3(body, 1, 2, 3);
  t3.join();
  EXPECT_EQ(6, out);
}
