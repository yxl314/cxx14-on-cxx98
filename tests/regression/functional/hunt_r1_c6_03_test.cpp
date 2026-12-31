// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

namespace functional_regression_c603
{
struct RefNullary
{
  int* target;

  explicit RefNullary(int* __target) : target(__target) {}

  int& operator()() const { return *target; }
};

struct RefUnary
{
  int& operator()(int& __a1) const { return __a1; }
};

struct RefBinary
{
  int& operator()(int& __a1, int&) const { return __a1; }
};

struct RefTernary
{
  int& operator()(int& __a1, int&, int&) const { return __a1; }
};

struct RefQuaternary
{
  int& operator()(int& __a1, int&, int&, int&) const { return __a1; }
};

struct RefQuinary
{
  int& operator()(int& __a1, int&, int&, int&, int&) const { return __a1; }
};

struct RefSenary
{
  int& operator()(int& __a1, int&, int&, int&, int&, int&) const
  {
    return __a1;
  }
};

struct RefSeptenary
{
  int& operator()(int& __a1, int&, int&, int&, int&, int&, int&) const
  {
    return __a1;
  }
};

struct RefOctonary
{
  int& operator()(int& __a1, int&, int&, int&, int&, int&, int&, int&) const
  {
    return __a1;
  }
};

struct ConstRefUnary
{
  const int& operator()(const int& __a1) const { return __a1; }
};

struct ValueUnary
{
  int operator()(int __a1) const { return __a1 + 1; }
};

int& free_reference(int& __a1) { return __a1; }

int free_value(int __a1) { return __a1 + 1; }

struct Sample
{
  int value;

  Sample() : value(0) {}
};
}

namespace functional_regression_c603
{

}

TEST(FunctionalRegression, HuntR1C603FunctionPointerReferenceResult)
{
  int value = 1;
  cxx14::function<int&(int&)> from_pointer(&functional_regression_c603::free_reference);
  EXPECT_TRUE(&from_pointer(value) == &value);
}

TEST(FunctionalRegression, HuntR1C603ValueAndConstReferenceSemanticsUnchanged)
{
  const int const_value = 7;
  cxx14::function<const int&(const int&)> const_reference(
      (functional_regression_c603::ConstRefUnary()));
  EXPECT_TRUE(&const_reference(const_value) == &const_value);

  cxx14::function<int(int)> value_function(
      (functional_regression_c603::ValueUnary()));
  int argument = 41;
  EXPECT_EQ(42, value_function(argument));

  cxx14::function<long(int)> converted_function(
      (functional_regression_c603::ValueUnary()));
  EXPECT_EQ(42L, converted_function(argument));

  cxx14::function<int(int)> value_pointer(
      &functional_regression_c603::free_value);
  EXPECT_EQ(42, value_pointer(argument));
}
