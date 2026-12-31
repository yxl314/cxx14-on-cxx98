// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <string>

namespace
{

typedef ::std::exception host_exception;
typedef ::std::bad_exception host_bad_exception;

struct user_exception : public cxx14::exception
{
  virtual const char *what() const throw() { return "user exception"; }
};

int g_terminate_exit_code = 0;

void terminate_handler_exits_with_code()
{
  std::exit(g_terminate_exit_code);
}

void terminate_through_custom_handler()
{
  cxx14::set_terminate(&terminate_handler_exits_with_code);
  cxx14::terminate();
}

}

TEST(ErrorSmoke, ExceptionAliasIsHostException)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::exception, host_exception>::value));

  user_exception error;
  cxx14::exception *base = &error;
  EXPECT_STREQ("user exception", base->what());

  try
    {
      throw user_exception();
    }
  catch (const cxx14::exception &caught)
    {
      EXPECT_STREQ("user exception", caught.what());
    }
}

TEST(ErrorSmoke, BadExceptionAliasIsHostBadException)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::bad_exception, host_bad_exception>::value));

  try
    {
      throw cxx14::bad_exception();
    }
  catch (const cxx14::bad_exception &caught)
    {
      EXPECT_TRUE(caught.what() != 0);
    }
}

TEST(ErrorSmoke, SetTerminateRoundTrip)
{
  cxx14::terminate_handler installed = &terminate_handler_exits_with_code;
  cxx14::terminate_handler previous = cxx14::set_terminate(installed);

  EXPECT_TRUE(cxx14::set_terminate(installed) == installed);
  EXPECT_TRUE(cxx14::set_terminate(previous) == installed);
}

TEST(ErrorSmoke, TerminateInvokesCurrentHandler)
{
  cxx14::terminate_handler previous = cxx14::set_terminate(&terminate_handler_exits_with_code);
  g_terminate_exit_code = 7;

  EXPECT_EXIT(cxx14::terminate(), ::testing::ExitedWithCode(7), "");

  cxx14::set_terminate(previous);
}

TEST(ErrorSmoke, AggregationHeaderWorks)
{
  cxx14::exception_ptr pointer = cxx14::make_exception_ptr(3);
  EXPECT_FALSE(!pointer);
  EXPECT_TRUE(cxx14::current_exception() == cxx14::exception_ptr());
  cxx14::nested_exception nested;
  EXPECT_FALSE(nested.nested_ptr());
  try
    {
      cxx14::throw_with_nested(4);
    }
  catch (int value)
    {
      EXPECT_EQ(4, value);
    }
  cxx14::rethrow_if_nested(5);

  EXPECT_STREQ("generic", cxx14::generic_category().name());
  EXPECT_STREQ("system", cxx14::system_category().name());
  EXPECT_TRUE((cxx14::is_error_condition_enum<cxx14::errc::_enum>::value));
  EXPECT_FALSE((cxx14::is_error_code_enum<cxx14::errc::_enum>::value));

  cxx14::error_code code = cxx14::make_error_code(cxx14::errc::invalid_argument);
  cxx14::error_condition condition = cxx14::make_error_condition(cxx14::errc::invalid_argument);
  EXPECT_TRUE(code == condition);
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), code.value());
  EXPECT_TRUE(code != cxx14::error_code());
  EXPECT_FALSE(code < code);

  cxx14::system_error error(code);
  EXPECT_EQ(code.value(), error.code().value());
  try
    {
      cxx14::__throw_out_of_range("smoke");
    }
  catch (const std::out_of_range &)
    { }
  try
    {
      cxx14::__throw_system_error(static_cast<int>(cxx14::errc::invalid_argument));
    }
  catch (const cxx14::system_error &caught)
    {
      EXPECT_EQ(code.value(), caught.code().value());
    }

  cxx14::terminate_handler handler = &terminate_through_custom_handler;
  EXPECT_TRUE(handler != 0);
}
