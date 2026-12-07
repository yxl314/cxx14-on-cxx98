/* future / promise 契约测试（值/引用/void 三形态 + 错误路径 + 异常传播 +
 * 等待族 wait/wait_for/wait_until + tag 载体移动/交换）。
 * 标准依据：[futures.unique_future] 30.6.6、[futures.promise] 30.6.6.4、
 *           [futures.state] 30.6.4、[futures.errors] 30.6.5、
 *           [futures.shared_future] 30.6.7（share 来源）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

namespace
{

bool code_is(const cxx14::future_error &e, cxx14::future_errc errc)
{
  return e.code() == cxx14::make_error_code(errc);
}

struct ThrowOnCopy
{
  int v;
  ThrowOnCopy() : v(0) { }
  explicit ThrowOnCopy(int x) : v(x) { }
  ThrowOnCopy(const ThrowOnCopy &) { throw 99; }
};

} // namespace

TEST(PromiseFuture, ValueRoundTrip)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value(42);
  f.wait();
  EXPECT_EQ(42, f.get());
  EXPECT_FALSE(f.valid()); /* future::get 之后状态被释放 */
}

TEST(PromiseFuture, SetValueAfterGetFutureAndWaitFor)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_until(cxx14::chrono::steady_clock::now()));
  p.set_value(7);
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(7, f.get());
}

TEST(PromiseFuture, SecondGetThrowsNoState)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(1);
  EXPECT_EQ(1, f.get());
  try
    {
      f.get();
      FAIL() << "第二次 get 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::no_state));
    }
}

TEST(PromiseFuture, InvalidFutureOperationsThrow)
{
  cxx14::future<int> f;
  EXPECT_FALSE(f.valid());
  EXPECT_THROW(f.wait(), cxx14::future_error);
  EXPECT_THROW(f.get(), cxx14::future_error);
  EXPECT_THROW(f.wait_for(cxx14::chrono::milliseconds(1)),
               cxx14::future_error);

  cxx14::future<int> f2;
  try
    {
      f2.get();
      FAIL();
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::no_state));
    }
}

TEST(PromiseFuture, GetFutureTwiceThrowsFutureAlreadyRetrieved)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  try
    {
      cxx14::future<int> again = p.get_future();
      FAIL() << "第二次 get_future 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::future_already_retrieved));
    }
  p.set_value(3);
  EXPECT_EQ(3, f.get());
}

TEST(PromiseFuture, SetValueTwiceThrowsPromiseAlreadySatisfied)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(1);
  try
    {
      p.set_value(2);
      FAIL() << "第二次 set_value 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::promise_already_satisfied));
    }
  EXPECT_EQ(1, f.get());
}

TEST(PromiseFuture, DestructedPromiseBreaksFuture)
{
  cxx14::future<int> f;
  {
    cxx14::promise<int> p;
    f = p.get_future();
  }
  try
    {
      f.get();
      FAIL() << "promise 未 set_value 被析构 → get 必须抛 broken_promise";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

TEST(PromiseFuture, SetExceptionPropagatesOriginalType)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  try
    {
      throw std::runtime_error("boom");
    }
  catch (...)
    {
      p.set_exception(cxx14::current_exception());
    }
  EXPECT_THROW(f.get(), std::runtime_error);
}

TEST(PromiseFuture, SetExceptionTwiceThrows)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  try
    {
      throw std::runtime_error("one");
    }
  catch (...)
    {
      p.set_exception(cxx14::current_exception());
    }
  try
    {
      throw std::runtime_error("two");
    }
  catch (...)
    {
      try
        {
          p.set_exception(cxx14::current_exception());
          FAIL() << "第二次 set_exception 必须抛 future_error";
        }
      catch (const cxx14::future_error &e)
        {
          EXPECT_TRUE(code_is(e, cxx14::future_errc::promise_already_satisfied));
        }
    }
  EXPECT_THROW(f.get(), std::runtime_error);
}

TEST(PromiseFuture, ReferenceForm)
{
  cxx14::promise<int &> p;
  cxx14::future<int &> f = p.get_future();
  int value = 5;
  p.set_value(value);
  int &got = f.get();
  EXPECT_EQ(&value, &got);
}

TEST(PromiseFuture, VoidForm)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value();
  f.get();
  EXPECT_FALSE(f.valid());
}

TEST(PromiseFuture, VoidBrokenPromise)
{
  cxx14::future<void> f;
  {
    cxx14::promise<void> p;
    f = p.get_future();
  }
  try
    {
      f.get();
      FAIL();
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

TEST(PromiseFuture, MoveConstructAndAssignFuture)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::future<int> f2(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(f2.valid());

  cxx14::future<int> f3;
  f3 = cxx14::move(f2);
  EXPECT_FALSE(f2.valid());
  EXPECT_TRUE(f3.valid());

  p.set_value(9);
  EXPECT_EQ(9, f3.get());
}

TEST(PromiseFuture, SwapFutures)
{
  cxx14::promise<int> p1;
  cxx14::promise<int> p2;
  cxx14::future<int> f1 = p1.get_future();
  cxx14::future<int> f2 = p2.get_future();
  f1.swap(f2);
  cxx14::swap(f1, f2); /* 自由 swap：交换回来 */
  p1.set_value(11);
  p2.set_value(22);
  EXPECT_EQ(11, f1.get());
  EXPECT_EQ(22, f2.get());
}

TEST(PromiseFuture, MoveConstructAndAssignPromise)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::promise<int> p2(cxx14::move(p));
  p2.set_value(13);
  EXPECT_EQ(13, f.get());

  cxx14::promise<int> p3;
  cxx14::future<int> f3 = p3.get_future();
  cxx14::promise<int> p4;
  p4 = cxx14::move(p3);
  p4.set_value(17);
  EXPECT_EQ(17, f3.get());
}

TEST(PromiseFuture, SwapPromises)
{
  cxx14::promise<int> p1;
  cxx14::promise<int> p2;
  cxx14::future<int> f1 = p1.get_future();
  cxx14::future<int> f2 = p2.get_future();
  p1.swap(p2);
  p1.set_value(1);
  p2.set_value(2);
  EXPECT_EQ(2, f1.get()); /* p1 的共享状态已换给 p2 */
  EXPECT_EQ(1, f2.get());
}

TEST(PromiseFuture, ReferenceAndVoidMoveForms)
{
  cxx14::promise<int &> pr;
  cxx14::future<int &> fr = pr.get_future();
  cxx14::promise<int &> pr2(cxx14::move(pr));
  int x = 3;
  pr2.set_value(x);
  EXPECT_EQ(&x, &fr.get());

  cxx14::promise<void> pv;
  cxx14::future<void> fv = pv.get_future();
  cxx14::promise<void> pv2;
  pv2 = cxx14::move(pv);
  pv2.set_value();
  EXPECT_NO_THROW(fv.get());
}

TEST(PromiseFuture, CopyConstructorTransfersStateForCxx98Returns)
{
  /* B 类边界（头注释文档化）：C++14 future 不可拷贝；C++98 无法依赖
   * return-by-value 的移动构造，故按 auto_ptr 风格实现拷贝构造/拷贝赋值 =
   * 转移共享状态（源变 invalid）。验证文档化语义。 */
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::future<int> g(f);
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(g.valid());
  p.set_value(19);
  EXPECT_EQ(19, g.get());
}

TEST(PromiseFuture, ThrowingCopyAbandonsStateButDoesNotCrash)
{
  /* 与 std/GCC 6.4 一致：promise::set_value 拷贝结果对象抛异常时异常原样
   * 传播（共享状态保持未就绪）；promise 析构后 future 得到 broken_promise。
   * 该行为已用 std::promise 差分探针核对（两侧 escaped=1）。 */
  cxx14::future<ThrowOnCopy> f;
  {
    cxx14::promise<ThrowOnCopy> p;
    f = p.get_future();
    ThrowOnCopy value(5);
    EXPECT_THROW(p.set_value(value), int);
  }
  try
    {
      f.get();
      FAIL() << "state 未就绪且 promise 已析构 → 必须抛 broken_promise";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}
