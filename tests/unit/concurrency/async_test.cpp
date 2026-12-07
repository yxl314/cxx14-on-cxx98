/* async 契约测试（launch::async/deferred/组合策略、参数传递、结果与异常传播、
 * 线程归属、future_status::deferred）。
 * 标准依据：[futures.async] 30.6.8。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

namespace
{

bool same_thread(const cxx14::thread::id &a, const cxx14::thread::id &b)
{
  return a == b;
}

struct RecordThread
{
  typedef bool result_type;
  cxx14::thread::id *out;
  explicit RecordThread(cxx14::thread::id *p) : out(p) { }
  bool operator()() const
  {
    *out = cxx14::this_thread::get_id();
    return true;
  }
};

struct ReturnInt
{
  typedef int result_type;
  int v;
  explicit ReturnInt(int x) : v(x) { }
  int operator()() const { return v; }
};

struct AddThree
{
  typedef int result_type;
  int operator()(int a, int b, int c) const { return a + b + c; }
};

struct VoidMark
{
  typedef void result_type;
  bool *flag;
  explicit VoidMark(bool *p) : flag(p) { }
  void operator()() const { *flag = true; }
};

struct ThrowAsync
{
  typedef void result_type;
  void operator()() const { throw std::runtime_error("async boom"); }
};

struct NoResultType
{
  /* 故意不加 result_type：验证 C++98 result_of 边界（B 类，见契约）。 */
};

} // namespace

TEST(Async, LaunchAsyncRunsOnAnotherThread)
{
  cxx14::thread::id worker_id;
  RecordThread body(&worker_id);
  cxx14::future<bool> f = cxx14::async(cxx14::launch::async, body);
  EXPECT_TRUE(f.get());
  EXPECT_FALSE(same_thread(worker_id, cxx14::this_thread::get_id()));
}

TEST(Async, DefaultPolicyProducesResult)
{
  cxx14::future<int> f = cxx14::async(ReturnInt(21));
  EXPECT_EQ(21, f.get());
}

TEST(Async, DeferredDoesNotRunUntilGet)
{
  bool ran = false;
  VoidMark body(&ran);
  cxx14::future<void> f = cxx14::async(cxx14::launch::deferred, body);
  EXPECT_FALSE(ran);
  EXPECT_FALSE(f.valid() == false);
  EXPECT_EQ(cxx14::future_status::deferred,
            f.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::future_status::deferred,
            f.wait_until(cxx14::chrono::steady_clock::now()));
  EXPECT_FALSE(ran);
  f.get(); /* deferred：get 在调用线程执行 */
  EXPECT_TRUE(ran);
}

TEST(Async, DeferredRunsOnCallingThread)
{
  cxx14::thread::id worker_id;
  RecordThread body(&worker_id);
  cxx14::future<bool> f = cxx14::async(cxx14::launch::deferred, body);
  EXPECT_EQ(cxx14::future_status::deferred,
            f.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_TRUE(f.get());
  EXPECT_TRUE(same_thread(worker_id, cxx14::this_thread::get_id()));
}

TEST(Async, AsyncOrDeferredPolicyWorks)
{
  cxx14::future<int> f =
      cxx14::async(cxx14::launch::async | cxx14::launch::deferred, ReturnInt(9));
  EXPECT_EQ(9, f.get());
}

TEST(Async, PassesArguments)
{
  cxx14::future<int> f = cxx14::async(AddThree(), 1, 2, 3);
  EXPECT_EQ(6, f.get());
}

TEST(Async, ArgumentFormsWithPolicy)
{
  cxx14::future<int> f = cxx14::async(cxx14::launch::async, AddThree(), 4, 5, 6);
  EXPECT_EQ(15, f.get());
}

TEST(Async, ExceptionPropagatesThroughGet)
{
  cxx14::future<void> f = cxx14::async(cxx14::launch::async, ThrowAsync());
  EXPECT_THROW(f.get(), std::runtime_error);
}

TEST(Async, VoidResultAndReadyStatus)
{
  bool ran = false;
  VoidMark body(&ran);
  cxx14::future<void> f = cxx14::async(cxx14::launch::async, body);
  f.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_for(cxx14::chrono::milliseconds(10)));
  EXPECT_TRUE(ran);
  EXPECT_NO_THROW(f.get());
}

TEST(Async, DestroyAsyncFutureWithoutGetJoinsThread)
{
  /* 未 get 的 launch::async future 析构必须等待/回收线程（不能泄漏线程）。 */
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, ReturnInt(1));
    EXPECT_TRUE(f.valid());
  } /* ~future：共享状态析构 → _Async_state 线程 join */
  SUCCEED();
}

TEST(Async, WaitOnAsyncFuture)
{
  cxx14::future<int> f = cxx14::async(cxx14::launch::async, ReturnInt(3));
  f.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_for(cxx14::chrono::milliseconds(100)));
  EXPECT_EQ(3, f.get());
}

TEST(Async, DestroyDeferredFutureWithoutGet)
{
  bool ran = false;
  {
    cxx14::future<void> f = cxx14::async(cxx14::launch::deferred, VoidMark(&ran));
    EXPECT_FALSE(ran);
  }
  EXPECT_FALSE(ran); /* deferred 未 get 不执行 */
}

TEST(Async, DeferredWithArguments)
{
  cxx14::future<int> f =
      cxx14::async(cxx14::launch::deferred, AddThree(), 1, 2, 4);
  EXPECT_EQ(cxx14::future_status::deferred,
            f.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(7, f.get());
}

TEST(Async, DefaultPolicyWithArguments)
{
  cxx14::future<int> f = cxx14::async(AddThree(), 2, 3, 4);
  EXPECT_EQ(9, f.get());
}
