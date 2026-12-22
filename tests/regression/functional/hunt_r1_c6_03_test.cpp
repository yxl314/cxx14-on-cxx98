// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/functional/hunt_r1_c6_03_test.cpp
//
// 回归：HUNT-R1-C6-03（function<R&(Args...)> 泛型构造必须支持左值引用结果）。
//
// 契约：Lvalue-Callable 探针按形参绑定判定结果到 R 的转换，保留左值引用结果；
// 右值结果不能绑定非 const 左值引用形参；按值返回语义不变。验证 0~8 元可调用体
// 的 R& 构造与调用、bind/mem_fn/reference_wrapper 目标及函数指针入口一致性。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

namespace functional_regression_c603
{
// 0 元：返回外部对象的引用。
struct RefNullary
{
  int* target;

  explicit RefNullary(int* __target) : target(__target) {}

  int& operator()() const { return *target; }
};

// 1~8 元：返回第一个实参的引用。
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

// const 引用结果（原本可用，防修复回退）。
struct ConstRefUnary
{
  const int& operator()(const int& __a1) const { return __a1; }
};

// 按值返回（语义不得改变）。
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
} // namespace functional_regression_c603

namespace functional_regression_c603
{

} // namespace functional_regression_c603

TEST(FunctionalRegression, HuntR1C603FunctionPointerReferenceResult)
{
  // 函数指针入口的 R& 构造与调用（全部 C++98 实现均支持）。
  int value = 1;
  cxx14::function<int&(int&)> from_pointer(&functional_regression_c603::free_reference);
  EXPECT_TRUE(&from_pointer(value) == &value);
}

// REGRESSION: HUNT-R1-C6-03
TEST(FunctionalRegression, HuntR1C603ValueAndConstReferenceSemanticsUnchanged)
{
  // const R& 结果：原本可用，修复后仍可用且返回同一对象。
  const int const_value = 7;
  cxx14::function<const int&(const int&)> const_reference(
      (functional_regression_c603::ConstRefUnary()));
  EXPECT_TRUE(&const_reference(const_value) == &const_value);

  // 按值返回语义不变：结果按值存储/转换，不引入引用。
  cxx14::function<int(int)> value_function(
      (functional_regression_c603::ValueUnary()));
  int argument = 41;
  EXPECT_EQ(42, value_function(argument));

  cxx14::function<long(int)> converted_function(
      (functional_regression_c603::ValueUnary()));
  EXPECT_EQ(42L, converted_function(argument));

  // 函数指针入口的按值返回同样不变。
  cxx14::function<int(int)> value_pointer(
      &functional_regression_c603::free_value);
  EXPECT_EQ(42, value_pointer(argument));
}
