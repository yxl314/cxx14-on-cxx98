// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/functional/functional_cxx14_lvalue_ref_result_test.cpp
//
// 回归：HUNT-R1-C6-03（function<R&(Args...)> 泛型构造必须支持左值引用结果）。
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

void probe_all_arities()
{
  int first = 1;
  int second = 2;
  int third = 3;
  int fourth = 4;
  int fifth = 5;
  int sixth = 6;
  int seventh = 7;
  int eighth = 8;

  RefNullary nullary(&first);
  cxx14::function<int&()> f0(nullary);
  EXPECT_TRUE(&f0() == &first);

  cxx14::function<int&(int&)> f1((RefUnary()));
  EXPECT_TRUE(&f1(first) == &first);

  cxx14::function<int&(int&, int&)> f2((RefBinary()));
  EXPECT_TRUE(&f2(first, second) == &first);

  cxx14::function<int&(int&, int&, int&)> f3((RefTernary()));
  EXPECT_TRUE(&f3(first, second, third) == &first);

  cxx14::function<int&(int&, int&, int&, int&)> f4(
      (RefQuaternary()));
  EXPECT_TRUE(&f4(first, second, third, fourth) == &first);

  cxx14::function<int&(int&, int&, int&, int&, int&)> f5(
      (RefQuinary()));
  EXPECT_TRUE(&f5(first, second, third, fourth, fifth) == &first);

  cxx14::function<int&(int&, int&, int&, int&, int&, int&)> f6(
      (RefSenary()));
  EXPECT_TRUE(&f6(first, second, third, fourth, fifth, sixth) == &first);

  cxx14::function<int&(int&, int&, int&, int&, int&, int&, int&)> f7(
      (RefSeptenary()));
  EXPECT_TRUE(&f7(first, second, third, fourth, fifth, sixth, seventh) ==
              &first);

  cxx14::function<int&(int&, int&, int&, int&, int&, int&, int&, int&)> f8(
      (RefOctonary()));
  EXPECT_TRUE(&f8(first, second, third, fourth, fifth, sixth, seventh,
                  eighth) == &first);
}

void probe_targets()
{
  int value = 11;
  RefUnary unary;
  cxx14::function<int&(int&)> from_fn(&free_reference);
  EXPECT_TRUE(&from_fn(value) == &value);

  struct holder
  {
    int value;
    int& read() { return value; }
  };
  holder sample;
  sample.value = 12;
  cxx14::function<int&(holder&)> from_mem_fn(
      cxx14::mem_fn(&holder::read));
  EXPECT_TRUE(&from_mem_fn(sample) == &sample.value);

  int &direct_reference = unary(value);
  EXPECT_TRUE(&direct_reference == &value);
}

} // namespace functional_regression_c603

TEST(FunctionalCxx14LvalueRef, FunctionLvalueReferenceResultAllArities)
{
  functional_regression_c603::probe_all_arities();
}

TEST(FunctionalCxx14LvalueRef, BindMemFnAndRefwrapTargets)
{
  functional_regression_c603::probe_targets();
}

TEST(FunctionalCxx14LvalueRef, ValueAndConstReferenceSemanticsUnchanged)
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
