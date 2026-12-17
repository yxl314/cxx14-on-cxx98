// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/error/hunt_r1_c7_01_test.cpp
//
// 回归：HUNT-R1-C7-01 —— `exception_ptr` 与空指针常量比较曾二义
// （ambiguous overload）：__safe_bool 同时是转换来源（operator __safe_bool）
// 与转换目标（非 explicit 的 exception_ptr(__safe_bool) 构造），`p == 0`
// 在内建成员指针比较与库 operator==(exception_ptr, exception_ptr) 之间无
// 更优候选。契约 #7 承诺 `p == 0` 可编译且语义为空判断。
// 本用例断言 0/NULL 四种方向可编译且 = 空判断，并与 `!p`、`bool`、
// `== exception_ptr()` 的既有语义保持一致。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cstddef>

// REGRESSION: HUNT-R1-C7-01
TEST(ErrorRegression, HuntR1C701ExceptionPtrNullComparison)
{
  cxx14::exception_ptr empty;
  cxx14::exception_ptr nonnull = cxx14::make_exception_ptr(7);

  // 空值：p == 0 / 0 == p 为真，p != 0 / 0 != p 为假。
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  EXPECT_FALSE(0 != empty);

  // 非空值：相反。
  EXPECT_FALSE(nonnull == 0);
  EXPECT_FALSE(0 == nonnull);
  EXPECT_TRUE(nonnull != 0);
  EXPECT_TRUE(0 != nonnull);

  // NULL（C++98 空指针常量）形态，四方向。
  EXPECT_TRUE(empty == NULL);
  EXPECT_TRUE(NULL == empty);
  EXPECT_FALSE(empty != NULL);
  EXPECT_FALSE(NULL != empty);
  EXPECT_FALSE(nonnull == NULL);
  EXPECT_FALSE(NULL == nonnull);
  EXPECT_TRUE(nonnull != NULL);
  EXPECT_TRUE(NULL != nonnull);

  // 与 !p / bool / == exception_ptr() 的既有语义一致（回归基线）。
  EXPECT_EQ(!empty, empty == 0);
  EXPECT_EQ(!nonnull, nonnull == 0);
  EXPECT_EQ(static_cast<bool>(empty), empty != 0);
  EXPECT_EQ(static_cast<bool>(nonnull), nonnull != 0);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_FALSE(nonnull == cxx14::exception_ptr());
  EXPECT_TRUE(nonnull != cxx14::exception_ptr());
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!nonnull);

  // 空比较是纯观察：与同一异常对象的另一个持有者仍相等。
  cxx14::exception_ptr nonnull_copy(nonnull);
  EXPECT_TRUE(nonnull == nonnull_copy);
  EXPECT_FALSE(nonnull_copy == 0);
  EXPECT_TRUE(nonnull_copy != 0);
}
