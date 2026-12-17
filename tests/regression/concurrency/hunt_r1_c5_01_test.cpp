// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/concurrency/hunt_r1_c5_01_test.cpp
//
// 回归：HUNT-R1-C5-01 —— `future_errc` 是「struct + 未命名 enum」模拟的
// scoped enum，枚举值 `future_errc::xxx` 的实际类型是 future_errc::_enum；
// is_error_code_enum 只特化在包装 struct 上时，error_code 的模板枚举构造/
// 赋值/比较（按 is_error_code_enum<_ErrorCodeEnum> 做 SFINAE）全部不成立，
// 标准惯用写法 `error_code ec = future_errc::x;` / `ec == future_errc::x`
// 不可编译。本用例断言枚举值类型被 trait 认可，且 error_code 的标准惯用
// 构造/赋值/比较/future_error 捕获路径全部可用、语义与 std 一致。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/error/error.hpp>

#include <string>

// REGRESSION: HUNT-R1-C5-01
TEST(ConcurrencyRegression, HuntR1C501FutureErrcErrorCodeInterop)
{
  // ① error_code ec = future_errc::x（模板枚举构造）。
  cxx14::error_code ec = cxx14::future_errc::broken_promise;
  EXPECT_EQ(4, ec.value());
  EXPECT_STREQ("future", ec.category().name());
  EXPECT_STREQ("broken promise", ec.message().c_str());
  EXPECT_TRUE(&ec.category() == &cxx14::future_category());

  // ② ec == future_errc::x / ec != future_errc::x（与枚举值比较）。
  EXPECT_TRUE(ec == cxx14::future_errc::broken_promise);
  EXPECT_FALSE(ec == cxx14::future_errc::no_state);
  EXPECT_TRUE(ec != cxx14::future_errc::no_state);
  EXPECT_FALSE(ec != cxx14::future_errc::broken_promise);

  // ③ 赋值形式（error_code::operator=(枚举值)）。
  cxx14::error_code assigned;
  assigned = cxx14::future_errc::no_state;
  EXPECT_EQ(3, assigned.value());
  EXPECT_TRUE(assigned == cxx14::future_errc::no_state);
  EXPECT_TRUE(assigned != cxx14::future_errc::future_already_retrieved);

  // 四值全部可经枚举值构造，值与消息与契约表一致。
  const cxx14::error_code retrieved = cxx14::future_errc::future_already_retrieved;
  const cxx14::error_code satisfied =
      cxx14::future_errc::promise_already_satisfied;
  EXPECT_EQ(1, retrieved.value());
  EXPECT_EQ(2, satisfied.value());
  EXPECT_STREQ("future already retrieved", retrieved.message().c_str());
  EXPECT_STREQ("promise already satisfied", satisfied.message().c_str());

  // ④ trait：枚举值类型本身被认可（与 error 模块 errc 的约定一致）；
  //    包装类型特化保留（既有单元测试断言）。
  EXPECT_TRUE((cxx14::is_error_code_enum<cxx14::future_errc::_enum>::value));
  EXPECT_TRUE((cxx14::is_error_code_enum<cxx14::future_errc>::value));

  // ⑤ 工厂函数与枚举值构造是同一错误码。
  EXPECT_TRUE(cxx14::make_error_code(cxx14::future_errc::no_state) == assigned);
  EXPECT_TRUE(cxx14::make_error_code(cxx14::future_errc::no_state) ==
              cxx14::future_errc::no_state);

  // ⑥ catch (future_error&) 中按标准惯用写法比较错误码。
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
