/* shared_future 契约测试（形状：值/引用/void；拷贝共享、多次 get、share 来源）。
 * 标准依据：[futures.shared_future] 30.6.7、[futures.unique_future] share。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

namespace
{

bool code_is(const cxx14::future_error &e, cxx14::future_errc errc)
{
  return e.code() == cxx14::make_error_code(errc);
}

} // namespace

TEST(SharedFuture, FromSharedFutureIsCopyableAndGettableManyTimes)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(sf.valid());

  p.set_value(42);
  const int &r1 = sf.get();
  const int &r2 = sf.get();
  EXPECT_EQ(42, r1);
  EXPECT_EQ(&r1, &r2);

  cxx14::shared_future<int> copy(sf);
  EXPECT_EQ(42, copy.get());
  copy.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            copy.wait_for(cxx14::chrono::milliseconds(1)));
}

TEST(SharedFuture, DefaultAndInvalidSemantics)
{
  cxx14::shared_future<int> sf;
  EXPECT_FALSE(sf.valid());
  EXPECT_THROW(sf.get(), cxx14::future_error);
  EXPECT_THROW(sf.wait(), cxx14::future_error);
  try
    {
      sf.get();
      FAIL();
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::no_state));
    }
}

TEST(SharedFuture, BrokenPromisePropagates)
{
  cxx14::shared_future<int> sf;
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    sf = cxx14::shared_future<int>(cxx14::move(f));
  }
  try
    {
      sf.get();
      FAIL();
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

TEST(SharedFuture, ShareFromFuture)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf = f.share();
  EXPECT_FALSE(f.valid());
  p.set_value(5);
  EXPECT_EQ(5, sf.get());
  EXPECT_EQ(5, sf.get());
}

TEST(SharedFuture, ReferenceForm)
{
  cxx14::promise<int &> p;
  cxx14::future<int &> f = p.get_future();
  cxx14::shared_future<int &> sf(cxx14::move(f));
  int value = 8;
  p.set_value(value);
  int &got = sf.get();
  EXPECT_EQ(&value, &got);
  EXPECT_EQ(&value, &sf.get());
}

TEST(SharedFuture, VoidForm)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  cxx14::shared_future<void> sf(cxx14::move(f));
  p.set_value();
  EXPECT_NO_THROW(sf.get());
  EXPECT_NO_THROW(sf.get());
}

TEST(SharedFuture, ExceptionPropagatesOnEveryGet)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf(cxx14::move(f));
  try
    {
      throw std::runtime_error("shared boom");
    }
  catch (...)
    {
      p.set_exception(cxx14::current_exception());
    }
  EXPECT_THROW(sf.get(), std::runtime_error);
  EXPECT_THROW(sf.get(), std::runtime_error);
}

TEST(SharedFuture, MoveAndSwapForms)
{
  cxx14::promise<int> p1;
  cxx14::promise<int> p2;
  cxx14::future<int> f1 = p1.get_future();
  cxx14::future<int> f2 = p2.get_future();
  cxx14::shared_future<int> s1(cxx14::move(f1));
  cxx14::shared_future<int> s2(cxx14::move(f2));

  cxx14::shared_future<int> moved(cxx14::move(s1));
  EXPECT_FALSE(s1.valid());
  EXPECT_TRUE(moved.valid());

  cxx14::shared_future<int> assigned;
  assigned = cxx14::move(moved);
  EXPECT_TRUE(assigned.valid());

  s2.swap(assigned);
  cxx14::swap(s2, assigned);
  p1.set_value(31); /* f1 → p1 的共享状态，经两次 swap 回到 assigned */
  p2.set_value(32); /* f2 → p2 的共享状态，回到 s2 */
  EXPECT_EQ(32, s2.get());
  EXPECT_EQ(31, assigned.get());
}

TEST(SharedFuture, CopyAssignmentSharesState)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> a(cxx14::move(f));
  cxx14::shared_future<int> b;
  b = a;
  p.set_value(77);
  EXPECT_EQ(77, a.get());
  EXPECT_EQ(77, b.get());
}
