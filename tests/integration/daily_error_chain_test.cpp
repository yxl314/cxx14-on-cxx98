// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstring>
#include <stdexcept>
#include <string>

namespace
{

void system_error_into_promise(cxx14::promise<void> *promise)
{
  try
    {
      const cxx14::error_code code =
        cxx14::make_error_code(cxx14::errc::invalid_argument);
      throw cxx14::system_error(code, "worker context");
    }
  catch (...)
    {
      promise->set_exception(cxx14::current_exception());
    }
}

void nested_error_into_promise(cxx14::promise<void> *promise)
{
  try
    {
      try
        {
          try
            {
              throw std::runtime_error("leaf");
            }
          catch (...)
            {
              cxx14::throw_with_nested(std::logic_error("middle"));
            }
        }
      catch (...)
        {
          cxx14::throw_with_nested(std::domain_error("top"));
        }
    }
  catch (...)
    {
      promise->set_exception(cxx14::current_exception());
    }
}

}

TEST(DailyErrorChain, SystemErrorPropagatesAcrossThreadThroughFuture)
{
  cxx14::promise<void> promise;
  cxx14::future<void> result = promise.get_future();

  cxx14::thread worker(&system_error_into_promise, &promise);

  bool caught = false;
  try
    {
      result.get();
    }
  catch (const cxx14::system_error &error)
    {
      caught = true;
      const cxx14::error_code expected =
        cxx14::make_error_code(cxx14::errc::invalid_argument);

      EXPECT_EQ(expected.value(), error.code().value());
      EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument),
                error.code().value());
      EXPECT_TRUE(error.code().category() == cxx14::generic_category());
      EXPECT_TRUE(error.code() == expected);
      EXPECT_TRUE(error.code()
                  == cxx14::make_error_condition(cxx14::errc::invalid_argument));

      const std::string what(error.what());
      EXPECT_EQ(0u, what.find("worker context"));
      EXPECT_EQ(std::string("worker context: ") + error.code().message(), what);

      const std::runtime_error &as_runtime_error = error;
      EXPECT_STREQ(error.what(), as_runtime_error.what());
    }
  EXPECT_TRUE(caught);

  const cxx14::exception_ptr empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  const cxx14::exception_ptr wrapped =
    cxx14::make_exception_ptr(std::runtime_error("wrapped"));
  EXPECT_TRUE(static_cast<bool>(wrapped));
  const cxx14::exception_ptr wrapped_copy(wrapped);
  EXPECT_TRUE(static_cast<bool>(wrapped_copy));
  bool wrapped_caught = false;
  try
    {
      cxx14::rethrow_exception(wrapped);
    }
  catch (const std::runtime_error &error)
    {
      wrapped_caught = true;
      EXPECT_STREQ("wrapped", error.what());
    }
  EXPECT_TRUE(wrapped_caught);

  worker.join();
  EXPECT_FALSE(worker.joinable());
  EXPECT_FALSE(result.valid());
}

TEST(DailyErrorChain, NestedExceptionChainCrossesThreadAndUnwinds)
{
  cxx14::promise<void> promise;
  cxx14::future<void> result = promise.get_future();
  cxx14::thread worker(&nested_error_into_promise, &promise);

  bool top_caught = false;
  bool middle_caught = false;
  bool leaf_caught = false;

  try
    {
      result.get();
    }
  catch (const std::domain_error &top)
    {
      top_caught = true;
      EXPECT_STREQ("top", top.what());
      try
        {
          cxx14::rethrow_if_nested(top);
        }
      catch (const std::logic_error &middle)
        {
          middle_caught = true;
          EXPECT_STREQ("middle", middle.what());
          try
            {
              cxx14::rethrow_if_nested(middle);
            }
          catch (const std::runtime_error &leaf)
            {
              leaf_caught = true;
              EXPECT_STREQ("leaf", leaf.what());
            }
        }
    }
  EXPECT_TRUE(top_caught);
  EXPECT_TRUE(middle_caught);
  EXPECT_TRUE(leaf_caught);

  worker.join();
}

TEST(DailyErrorChain, ErrorCodeCategoriesAndComparisons)
{
  cxx14::error_code default_code;
  EXPECT_EQ(0, default_code.value());
  EXPECT_TRUE(default_code.category() == cxx14::system_category());
  EXPECT_FALSE(static_cast<bool>(default_code));

  cxx14::error_condition default_condition;
  EXPECT_EQ(0, default_condition.value());
  EXPECT_TRUE(default_condition.category() == cxx14::generic_category());
  EXPECT_FALSE(static_cast<bool>(default_condition));

  EXPECT_TRUE(&cxx14::generic_category() == &cxx14::generic_category());
  EXPECT_TRUE(&cxx14::system_category() == &cxx14::system_category());
  EXPECT_STREQ("generic", cxx14::generic_category().name());
  EXPECT_STREQ("system", cxx14::system_category().name());
  EXPECT_FALSE(cxx14::generic_category() == cxx14::system_category());

  const cxx14::error_code code =
    cxx14::make_error_code(cxx14::errc::io_error);
  const cxx14::error_condition condition =
    cxx14::make_error_condition(cxx14::errc::io_error);
  EXPECT_EQ(static_cast<int>(cxx14::errc::io_error), code.value());
  EXPECT_TRUE(code.category() == cxx14::generic_category());
  EXPECT_TRUE(static_cast<bool>(code));
  EXPECT_FALSE(code.message().empty());

  EXPECT_TRUE(code == condition);
  EXPECT_FALSE(code != condition);
  EXPECT_TRUE(code == cxx14::make_error_code(cxx14::errc::io_error));
  EXPECT_FALSE(code == cxx14::make_error_code(cxx14::errc::invalid_argument));
  EXPECT_TRUE(code != cxx14::make_error_condition(cxx14::errc::invalid_argument));
  EXPECT_TRUE(condition == cxx14::make_error_condition(cxx14::errc::io_error));
  EXPECT_TRUE(condition
              == cxx14::error_condition(static_cast<int>(cxx14::errc::io_error),
                                        cxx14::generic_category()));

  cxx14::error_code cleared(code);
  EXPECT_TRUE(cleared == code);
  cleared.clear();
  EXPECT_EQ(0, cleared.value());
  EXPECT_TRUE(cleared.category() == cxx14::system_category());
  EXPECT_FALSE(static_cast<bool>(cleared));

  EXPECT_FALSE((cxx14::is_error_code_enum<cxx14::errc::_enum>::value));
  EXPECT_TRUE((cxx14::is_error_condition_enum<cxx14::errc::_enum>::value));
  EXPECT_FALSE((cxx14::is_error_code_enum<int>::value));
  EXPECT_FALSE((cxx14::is_error_condition_enum<int>::value));
}
