// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/error/error.hpp>

#include <string>

TEST(ConcurrencyRegression, HuntR1C501FutureErrcErrorCodeInterop)
{
  cxx14::error_code ec = cxx14::future_errc::broken_promise;
  EXPECT_EQ(4, ec.value());
  EXPECT_STREQ("future", ec.category().name());
  EXPECT_STREQ("broken promise", ec.message().c_str());
  EXPECT_TRUE(&ec.category() == &cxx14::future_category());

  EXPECT_TRUE(ec == cxx14::future_errc::broken_promise);
  EXPECT_FALSE(ec == cxx14::future_errc::no_state);
  EXPECT_TRUE(ec != cxx14::future_errc::no_state);
  EXPECT_FALSE(ec != cxx14::future_errc::broken_promise);

  cxx14::error_code assigned;
  assigned = cxx14::future_errc::no_state;
  EXPECT_EQ(3, assigned.value());
  EXPECT_TRUE(assigned == cxx14::future_errc::no_state);
  EXPECT_TRUE(assigned != cxx14::future_errc::future_already_retrieved);

  const cxx14::error_code retrieved = cxx14::future_errc::future_already_retrieved;
  const cxx14::error_code satisfied =
      cxx14::future_errc::promise_already_satisfied;
  EXPECT_EQ(1, retrieved.value());
  EXPECT_EQ(2, satisfied.value());
  EXPECT_STREQ("future already retrieved", retrieved.message().c_str());
  EXPECT_STREQ("promise already satisfied", satisfied.message().c_str());

  EXPECT_TRUE((cxx14::is_error_code_enum<cxx14::future_errc::_enum>::value));
  EXPECT_TRUE((cxx14::is_error_code_enum<cxx14::future_errc>::value));

  EXPECT_TRUE(cxx14::make_error_code(cxx14::future_errc::no_state) == assigned);
  EXPECT_TRUE(cxx14::make_error_code(cxx14::future_errc::no_state) ==
              cxx14::future_errc::no_state);

  bool caught = false;
  try
    {
      throw cxx14::future_error(
          cxx14::make_error_code(cxx14::future_errc::promise_already_satisfied));
    }
  catch (const cxx14::future_error &error)
    {
      caught = (error.code() == cxx14::future_errc::promise_already_satisfied);
      EXPECT_FALSE(error.code() == cxx14::future_errc::broken_promise);
    }
  EXPECT_TRUE(caught);
}
