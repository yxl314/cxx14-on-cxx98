// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <exception>
#include <future>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

struct final_counter final
{
  typedef int result_type;

  int *value;

  explicit final_counter(int *v) : value(v) {}
  int operator()() const { return ++*value; }
};
struct callable_base
{
  virtual ~callable_base() {}
  virtual int operator()() = 0;
};
struct final_poly_callable final : callable_base
{
  typedef int result_type;

  int *value;

  explicit final_poly_callable(int *v) : value(v) {}
  int operator()() override { return ++*value; }
};
int g_user_future_error_dtors = 0;

class user_future_error final : public cxx14::future_error
{
public:
  explicit user_future_error(cxx14::error_code ec) : cxx14::future_error(ec) {}

  ~user_future_error() noexcept override { ++g_user_future_error_dtors; }

  const char *what() const noexcept override { return "user future error"; }
};
int g_user_category_dtors = 0;

class user_error_category final : public cxx14::error_category
{
public:
  user_error_category() {}
  ~user_error_category() noexcept override { ++g_user_category_dtors; }

  const char *name() const noexcept override { return "user-errc"; }

  std::string message(int value) const override
  {
    return "user:" + std::to_string(value);
  }
};
TEST(ConcurrencyOverrideFinal, PublicPolymorphicSurfaceMatchesStd)
{
  const cxx14::future_error fe(
      cxx14::make_error_code(cxx14::future_errc::broken_promise));
  const std::type_info &fi = typeid(fe);
  EXPECT_TRUE(fi == typeid(cxx14::future_error));
  EXPECT_FALSE(fi == typeid(std::logic_error));
  EXPECT_FALSE(typeid(cxx14::error_category) ==
               typeid(cxx14::future_error));

  const cxx14::error_category &cat = cxx14::future_category();
  EXPECT_EQ(&cat, &cxx14::future_category());
  EXPECT_STREQ(cat.name(), "future");
  EXPECT_FALSE(cat.message(1).empty());
  EXPECT_FALSE(cat.message(99).empty());
}

TEST(ConcurrencyOverrideFinal, FutureErrorVirtualDispatchAndBrokenPromise)
{
  cxx14::future_error err(
      cxx14::make_error_code(cxx14::future_errc::broken_promise));
  cxx14::future_error &base_ref = err;
  const std::logic_error &logic_ref = err;
  const std::exception &std_ref = err;

  EXPECT_EQ(&std_ref, static_cast<const std::exception *>(&base_ref));
  EXPECT_STREQ(base_ref.what(), std_ref.what());
  EXPECT_STREQ(logic_ref.what(), std_ref.what());
  EXPECT_TRUE(std::string(std_ref.what()).find("std::future_error: ") == 0);
  EXPECT_EQ(err.code(),
            cxx14::make_error_code(cxx14::future_errc::broken_promise));
  EXPECT_EQ(&err.code().category(), &cxx14::future_category());

  bool caught_logic = false;
  try
    {
      throw cxx14::future_error(
          cxx14::make_error_code(cxx14::future_errc::no_state));
    }
  catch (const std::logic_error &e)
    {
      caught_logic = true;
      EXPECT_STREQ(e.what(), "std::future_error: no state");
    }
  catch (...)
    {
      ADD_FAILURE() << "future_error 未按 logic_error 捕获";
    }
  EXPECT_TRUE(caught_logic);

  cxx14::promise<int> *p = new cxx14::promise<int>();
  cxx14::future<int> f = p->get_future();
  delete p;
  bool caught_future = false;
  try
    {
      (void)f.get();
    }
  catch (const cxx14::future_error &e)
    {
      caught_future = true;
      EXPECT_EQ(e.code(),
                cxx14::make_error_code(cxx14::future_errc::broken_promise));
      EXPECT_EQ(&e.code().category(), &cxx14::future_category());
    }
  catch (...)
    {
      ADD_FAILURE() << "broken_promise 应抛 cxx14::future_error";
    }
  EXPECT_TRUE(caught_future);
}

TEST(ConcurrencyOverrideFinal, UserDerivedFutureErrorFinalDispatchAndDeletion)
{
  const int before = g_user_future_error_dtors;
  user_future_error err(
      cxx14::make_error_code(cxx14::future_errc::promise_already_satisfied));

  const cxx14::future_error &fref = err;
  const std::logic_error &lref = err;
  const std::exception &eref = err;
  EXPECT_STREQ(fref.what(), "user future error");
  EXPECT_STREQ(lref.what(), "user future error");
  EXPECT_STREQ(eref.what(), "user future error");
  EXPECT_EQ(fref.code(),
            cxx14::make_error_code(cxx14::future_errc::promise_already_satisfied));
  EXPECT_TRUE(typeid(fref) == typeid(user_future_error));

  std::exception *heap = new user_future_error(
      cxx14::make_error_code(cxx14::future_errc::future_already_retrieved));
  EXPECT_EQ(before, g_user_future_error_dtors);
  delete heap;
  EXPECT_EQ(before + 1, g_user_future_error_dtors);

  cxx14::future_error *heap2 = new user_future_error(
      cxx14::make_error_code(cxx14::future_errc::no_state));
  delete heap2;
  EXPECT_EQ(before + 2, g_user_future_error_dtors);

  bool caught = false;
  try
    {
      throw user_future_error(
          cxx14::make_error_code(cxx14::future_errc::broken_promise));
    }
  catch (const std::exception &e)
    {
      caught = true;
      EXPECT_STREQ(e.what(), "user future error");
    }
  catch (...)
    {
      ADD_FAILURE() << "派生 future_error 未按 std::exception 捕获";
    }
  EXPECT_TRUE(caught);
}

TEST(ConcurrencyOverrideFinal, UserErrorCategoryFinalDispatchAndDeletion)
{
  const int before = g_user_category_dtors;
  user_error_category cat;
  const cxx14::error_code ec(7, cat);
  EXPECT_EQ(&ec.category(), &cat);
  EXPECT_STREQ(ec.category().name(), "user-errc");
  EXPECT_EQ(ec.message(), "user:7");

  const cxx14::error_category &cat_ref = ec.category();
  EXPECT_STREQ(cat_ref.name(), "user-errc");
  EXPECT_EQ(cat_ref.message(7), "user:7");
  EXPECT_EQ(cat_ref.default_error_condition(7).value(), 7);
  EXPECT_EQ(&cat_ref.default_error_condition(7).category(), &cat);

  cxx14::future_error err(ec);
  EXPECT_EQ(err.code(), ec);
  EXPECT_EQ(&err.code().category(), &cat);
  EXPECT_TRUE(std::string(err.what()).find("user:7") != std::string::npos);

  cxx14::error_category *heap = new user_error_category();
  EXPECT_EQ(before, g_user_category_dtors);
  delete heap;
  EXPECT_EQ(before + 1, g_user_category_dtors);
}

TEST(ConcurrencyOverrideFinal, FinalCallablesAcrossConcurrencyPaths)
{
  int n1 = 0;
  cxx14::thread t1{final_counter(&n1)};
  t1.join();
  EXPECT_EQ(n1, 1);

  int n2 = 0;
  cxx14::once_flag once;
  cxx14::call_once(once, final_counter(&n2));
  cxx14::call_once(once, final_counter(&n2));
  EXPECT_EQ(n2, 1);

  int n3 = 0;
  cxx14::packaged_task<int()> task3{final_counter(&n3)};
  cxx14::future<int> f3 = task3.get_future();
  task3();
  EXPECT_EQ(f3.get(), 1);

  int n4 = 0;
  cxx14::future<int> f4 = cxx14::async(final_counter(&n4));
  EXPECT_EQ(f4.get(), 1);

  int n5 = 0;
  cxx14::thread t5{final_poly_callable(&n5)};
  t5.join();
  EXPECT_EQ(n5, 1);

  int n6 = 0;
  cxx14::packaged_task<int()> task6{final_poly_callable(&n6)};
  cxx14::future<int> f6 = task6.get_future();
  task6();
  EXPECT_EQ(f6.get(), 1);

  int n7 = 0;
  cxx14::future<int> f7 = cxx14::async(final_poly_callable(&n7));
  EXPECT_EQ(f7.get(), 1);
}

}
