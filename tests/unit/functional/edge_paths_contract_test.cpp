// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

struct bind_failure
{
};

struct other_unary
{
  int operator()(int value) const { return value - 1; }
};

struct other_binary
{
  int operator()(int lhs, int rhs) const { return lhs - rhs; }
};

int accept_throwing(const functional_test::ThrowingCopy& value)
{
  return value.value;
}

int accept_throwing_two(const functional_test::ThrowingCopy&, int)
{
  return 0;
}

struct throwing_tag_functor
{
  typedef int result_type;

  static bool& armed()
  {
    static bool value = false;
    return value;
  }

  int value;
  explicit throwing_tag_functor(int value_value = 0) : value(value_value) { }
  throwing_tag_functor(const cxx14::tag<throwing_tag_functor>& other)
    : value(other.get().value)
  {
    if (armed()) throw bind_failure();
  }
  int operator()() const { return value; }
};

void check_null_pointer_construction()
{
  cxx14::function<int()> nullary((int (*)())0);
  EXPECT_FALSE(nullary);
  EXPECT_TRUE(nullary.target<int (*)()>() == 0);

  cxx14::function<int(int)> unary((int (*)(int))0);
  EXPECT_FALSE(unary);
  EXPECT_TRUE(unary.target<int (*)(int)>() == 0);

  cxx14::function<int(int, int)> binary((int (*)(int, int))0);
  EXPECT_FALSE(binary);
  EXPECT_TRUE(binary.target<int (*)(int, int)>() == 0);

  cxx14::function<int()> live(functional_test::free_nullary);
  EXPECT_TRUE(live);
  EXPECT_EQ(11, live());
}

void check_target_short_circuit_branches()
{
  cxx14::function<int(int)> empty;
  EXPECT_TRUE(empty.target<functional_test::Unary>() == 0);
  EXPECT_TRUE(empty.target<other_unary>() == 0);

  cxx14::function<int(int)> unary = functional_test::Unary();
  EXPECT_TRUE(unary.target<functional_test::Unary>() != 0);
  EXPECT_TRUE(unary.target<other_unary>() == 0);
  cxx14::function<int(int)> other = other_unary();
  EXPECT_TRUE(other.target<functional_test::Unary>() == 0);
  EXPECT_TRUE(other.target<other_unary>() != 0);
  const cxx14::function<int(int)>& const_unary = unary;
  EXPECT_TRUE(const_unary.target<functional_test::Unary>() != 0);
  EXPECT_TRUE(const_unary.target<other_unary>() == 0);

  cxx14::function<int(int, int)> empty_binary;
  EXPECT_TRUE(empty_binary.target<functional_test::Binary>() == 0);
  EXPECT_TRUE(empty_binary.target<other_binary>() == 0);
  cxx14::function<int(int, int)> binary = functional_test::Binary();
  EXPECT_TRUE(binary.target<functional_test::Binary>() != 0);
  EXPECT_TRUE(binary.target<other_binary>() == 0);
  cxx14::function<int(int, int)> other_binary_function = other_binary();
  EXPECT_TRUE(other_binary_function.target<functional_test::Binary>() == 0);
  EXPECT_TRUE(other_binary_function.target<other_binary>() != 0);
}

void check_bind_exception_cleanup()
{
  functional_test::ThrowingCopy::armed() = true;
  EXPECT_THROW(cxx14::bind(&accept_throwing,
                           functional_test::ThrowingCopy(1)),
               functional_test::test_exception);
  functional_test::ThrowingCopy::armed() = false;
  int ignored = 4;
  EXPECT_EQ(4, cxx14::bind(&functional_test::free_sum1, ignored)());
  EXPECT_EQ(0, cxx14::bind(&accept_throwing_two,
                           functional_test::ThrowingCopy(3), ignored)());

  throwing_tag_functor tagged(7);
  throwing_tag_functor::armed() = true;
  EXPECT_THROW(cxx14::bind(cxx14::move(tagged)), bind_failure);
  EXPECT_THROW(cxx14::bind(cxx14::move(tagged), 3), bind_failure);
  throwing_tag_functor::armed() = false;

  throwing_tag_functor live(9);
  cxx14::_Bind<throwing_tag_functor()> binder(cxx14::bind(cxx14::move(live)));
  EXPECT_EQ(9, binder());
}

}

TEST(FunctionalEdgeContract, NullPointerFunctionConstruction)
{
  check_null_pointer_construction();
}

TEST(FunctionalEdgeContract, TargetShortCircuitBranches)
{
  check_target_short_circuit_branches();
}

TEST(FunctionalEdgeContract, BindExceptionCleanup)
{
  check_bind_exception_cleanup();
}
