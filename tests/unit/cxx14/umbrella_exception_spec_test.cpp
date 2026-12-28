// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cerrno>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace
{

}

TEST(UmbrellaExceptionSpec, ExceptionPtrNonThrowingSurfaceRoundTrips)
{
  cxx14::exception_ptr empty;
  EXPECT_FALSE(empty);
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_TRUE(empty.CXX14_EXCEPTION_TYPE_CXA() == 0);
  EXPECT_FALSE(cxx14::current_exception());

  cxx14::exception_ptr failure
    = cxx14::make_exception_ptr(std::runtime_error("umbrella-spec"));
  EXPECT_TRUE(failure);
  EXPECT_TRUE(failure != 0);
  const std::type_info *failure_type = failure.CXX14_EXCEPTION_TYPE_CXA();
  ASSERT_TRUE(failure_type != 0);
  EXPECT_TRUE(*failure_type == typeid(std::runtime_error));

  cxx14::exception_ptr copy(failure);
  EXPECT_TRUE(copy == failure);
  EXPECT_FALSE(copy != failure);
  cxx14::exception_ptr assigned;
  assigned = failure;
  EXPECT_TRUE(assigned == failure);
  cxx14::exception_ptr &self = assigned;
  assigned = self;
  EXPECT_TRUE(assigned == failure);

  cxx14::exception_ptr other
    = cxx14::make_exception_ptr(std::logic_error("other-spec"));
  EXPECT_TRUE(other != failure);
  cxx14::exception_ptr swapped(failure);
  swapped.swap(other);
  EXPECT_TRUE(swapped != failure);
  EXPECT_TRUE(other == failure);
  swap(swapped, other);
  EXPECT_TRUE(swapped == failure);
  EXPECT_TRUE(other != failure);
  swap(swapped, other);
  EXPECT_TRUE(swapped != failure);
  EXPECT_TRUE(other == failure);

  cxx14::exception_ptr source
    = cxx14::make_exception_ptr(std::runtime_error("move-me"));
  cxx14::tag<cxx14::exception_ptr> source_tag(source);
  cxx14::exception_ptr moved(source_tag);
  EXPECT_TRUE(moved);
  EXPECT_FALSE(source);
  cxx14::exception_ptr target;
  target = cxx14::tag<cxx14::exception_ptr>(moved);
  EXPECT_TRUE(target);
  EXPECT_FALSE(moved);
  bool caught_after_move = false;
  try
    {
      cxx14::rethrow_exception(target);
    }
  catch (const std::runtime_error &caught)
    {
      caught_after_move = (std::string(caught.what()) == "move-me");
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught_after_move);

  cxx14::exception_ptr captured;
  try
    {
      throw std::runtime_error("current-me");
    }
  catch (const std::runtime_error &)
    {
      captured = cxx14::current_exception();
      EXPECT_TRUE(captured);
      const std::type_info *captured_type = captured.CXX14_EXCEPTION_TYPE_CXA();
      ASSERT_TRUE(captured_type != 0);
      EXPECT_TRUE(*captured_type == typeid(std::runtime_error));
    }
  EXPECT_TRUE(captured);
  EXPECT_FALSE(cxx14::current_exception());
}

TEST(UmbrellaExceptionSpec, ThrowingOperationsPropagateAsDeclared)
{
  cxx14::exception_ptr failure
    = cxx14::make_exception_ptr(std::runtime_error("rethrow-me"));
  bool rethrown = false;
  try
    {
      cxx14::rethrow_exception(failure);
    }
  catch (const std::runtime_error &caught)
    {
      rethrown = (std::string(caught.what()) == "rethrow-me");
    }
  catch (...)
    {
    }
  EXPECT_TRUE(rethrown);

  cxx14::thread t;
  EXPECT_FALSE(t.joinable());
  bool join_threw = false;
  try
    {
      t.join();
    }
  catch (const cxx14::system_error &caught)
    {
      join_threw = (caught.code().value() == EINVAL);
      EXPECT_STRNE("", caught.what());
    }
  catch (...)
    {
    }
  EXPECT_TRUE(join_threw);
  EXPECT_FALSE(t.joinable());

  cxx14::future<int> f;
  EXPECT_FALSE(f.valid());
  bool future_threw = false;
  try
    {
      (void)f.get();
    }
  catch (const cxx14::future_error &caught)
    {
      future_threw
        = (caught.code() == cxx14::make_error_code(cxx14::future_errc::no_state));
      EXPECT_STRNE("", caught.what());
    }
  catch (...)
    {
    }
  EXPECT_TRUE(future_threw);
  EXPECT_FALSE(f.valid());
}

TEST(UmbrellaExceptionSpec, NestedExceptionPreservesInnerException)
{
  bool outer_caught = false;
  bool nested_ptr_present = false;
  bool inner_via_rethrow_if_nested = false;
  bool inner_via_rethrow_nested = false;

  try
    {
      try
        {
          throw std::runtime_error("inner-umbrella");
        }
      catch (...)
        {
          cxx14::throw_with_nested(std::runtime_error("outer-umbrella"));
        }
    }
  catch (const std::runtime_error &outer)
    {
      outer_caught = (std::string(outer.what()) == "outer-umbrella");
      const cxx14::nested_exception *nested
        = dynamic_cast<const cxx14::nested_exception *>(&outer);
      if (nested != 0)
        {
          nested_ptr_present = (nested->nested_ptr() != 0);
          try
            {
              cxx14::rethrow_if_nested(outer);
            }
          catch (const std::runtime_error &inner)
            {
              inner_via_rethrow_if_nested
                = (std::string(inner.what()) == "inner-umbrella");
            }
          catch (...)
            {
            }
          try
            {
              nested->rethrow_nested();
            }
          catch (const std::runtime_error &inner)
            {
              inner_via_rethrow_nested
                = (std::string(inner.what()) == "inner-umbrella");
            }
          catch (...)
            {
            }
        }
    }
  catch (...)
    {
    }

  EXPECT_TRUE(outer_caught);
  EXPECT_TRUE(nested_ptr_present);
  EXPECT_TRUE(inner_via_rethrow_if_nested);
  EXPECT_TRUE(inner_via_rethrow_nested);
}

TEST(UmbrellaExceptionSpec, AggregatedModulesKeepThrowContract)
{
  cxx14::vector<int> values;
  values.push_back(7);
  EXPECT_EQ(7, values.at(0));
  bool out_of_range_threw = false;
  try
    {
      (void)values.at(2);
    }
  catch (const cxx14::out_of_range &)
    {
      out_of_range_threw = true;
    }
  catch (...)
    {
    }
  EXPECT_TRUE(out_of_range_threw);

  cxx14::function<void()> empty_function;
  bool bad_function_threw = false;
  try
    {
      empty_function();
    }
  catch (const cxx14::bad_function_call &)
    {
      bad_function_threw = true;
    }
  catch (...)
    {
    }
  EXPECT_TRUE(bad_function_threw);

  cxx14::weak_ptr<int> expired;
  bool bad_weak_threw = false;
  try
    {
      cxx14::shared_ptr<int> locked(expired);
      (void)locked;
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      bad_weak_threw = true;
    }
  catch (...)
    {
    }
  EXPECT_TRUE(bad_weak_threw);
}
