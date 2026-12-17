// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/functional/hunt_r1_c6_03_test.cpp
//
// 回归：HUNT-R1-C6-03（function<R&(Args...)> 泛型构造的 Lvalue-Callable 探针把
// 左值引用结果当值）。
//
// 缺陷：Lvalue-Callable 探针用 `CXX14_TYPEOF(调用) + is_convertible` 判定结果到
// R 的转换；GNU/Clang 的 `CXX14_TYPEOF`（__typeof__）按 C 语义剥掉引用，于是
// `is_convertible<int, int&>` 为假 → 类可调用体 / bind 结果 / mem_fn 结果 /
// reference_wrapper 的合法 `function<T&(Args...)>` 构造被拒（仅函数指针入口
// 可用，行为不一致）。
// 修复：稳定探针档改用 `_Lvalue_callable_sink<_R>::_S_take(结果)` 形参绑定判定
// （保留左值引用结果；右值结果仍不能绑非 const 左值引用形参）。按值返回的语义
// 不变，非法组合（如 int& 结果型接收 int 返回值）仍在重载决议阶段被拒绝。
//
// 回归锁：0~8 元 functor 的 R& 构造与调用、bind/mem_fn/reference_wrapper 目标、
// 函数指针入口一致性、const R& 与按值返回语义不变。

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

// 分派：稳定探针档（GCC>=5 / Clang / MSVC）验证 function<R&> 泛型构造全部可用；
// 旧编译器（GCC 4.4.x classic 档）按 B 类平台边界只能提供函数指针入口（库的
// Lvalue-Callable 探针在该档退化为旧判定，见 CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE）。
// 用「类型依赖的模板体」实现条件实例化：未选中的分支不被实例化，避免在旧编译器
// 上把不支持的构造写进硬错误（tests 禁 #if 条件分支）。
namespace functional_regression_c603
{
struct stable_probe_tag
{
  typedef RefNullary ref_nullary;
  typedef RefUnary ref_unary;
  typedef RefBinary ref_binary;
  typedef RefTernary ref_ternary;
  typedef RefQuaternary ref_quaternary;
  typedef RefQuinary ref_quinary;
  typedef RefSenary ref_senary;
  typedef RefSeptenary ref_septenary;
  typedef RefOctonary ref_octonary;
  typedef Sample sample_type;
};

struct classic_probe_tag
{
};

template <int V>
struct probe_switch;

template <>
struct probe_switch<0>
{
  typedef classic_probe_tag type;
};

template <>
struct probe_switch<1>
{
  typedef stable_probe_tag type;
};

inline void dispatch_all_arities(classic_probe_tag)
{
  // B 类边界：classic 档只保证函数指针入口（与修复前唯一可用入口一致）。
  int value = 1;
  cxx14::function<int&(int&)> from_pointer(&free_reference);
  EXPECT_TRUE(&from_pointer(value) == &value);
}

template <class Tag>
void dispatch_all_arities(Tag)
{
  int first = 1;
  int second = 2;
  int third = 3;
  int fourth = 4;
  int fifth = 5;
  int sixth = 6;
  int seventh = 7;
  int eighth = 8;

  typename Tag::ref_nullary nullary(&first);
  cxx14::function<int&()> f0(nullary);
  EXPECT_TRUE(&f0() == &first);

  cxx14::function<int&(int&)> f1((typename Tag::ref_unary()));
  EXPECT_TRUE(&f1(first) == &first);

  cxx14::function<int&(int&, int&)> f2((typename Tag::ref_binary()));
  EXPECT_TRUE(&f2(first, second) == &first);

  cxx14::function<int&(int&, int&, int&)> f3((typename Tag::ref_ternary()));
  EXPECT_TRUE(&f3(first, second, third) == &first);

  cxx14::function<int&(int&, int&, int&, int&)> f4(
      (typename Tag::ref_quaternary()));
  EXPECT_TRUE(&f4(first, second, third, fourth) == &first);

  cxx14::function<int&(int&, int&, int&, int&, int&)> f5(
      (typename Tag::ref_quinary()));
  EXPECT_TRUE(&f5(first, second, third, fourth, fifth) == &first);

  cxx14::function<int&(int&, int&, int&, int&, int&, int&)> f6(
      (typename Tag::ref_senary()));
  EXPECT_TRUE(&f6(first, second, third, fourth, fifth, sixth) == &first);

  cxx14::function<int&(int&, int&, int&, int&, int&, int&, int&)> f7(
      (typename Tag::ref_septenary()));
  EXPECT_TRUE(&f7(first, second, third, fourth, fifth, sixth, seventh) ==
              &first);

  cxx14::function<int&(int&, int&, int&, int&, int&, int&, int&, int&)> f8(
      (typename Tag::ref_octonary()));
  EXPECT_TRUE(&f8(first, second, third, fourth, fifth, sixth, seventh,
                  eighth) == &first);
}

inline void dispatch_targets(classic_probe_tag)
{
  // B 类边界：classic 档覆盖函数指针入口；bind/mem_fn/refwrap 的 R& 目标
  // 依赖稳定探针（见上）。
}

template <class Tag>
void dispatch_targets(Tag)
{
  int value = 1;
  typename Tag::sample_type sample;
  sample.value = 9;

  cxx14::function<int&(typename Tag::sample_type&)> from_bind(
      cxx14::bind(&Tag::sample_type::value, cxx14::placeholders::_1));
  EXPECT_TRUE(&from_bind(sample) == &sample.value);

  cxx14::function<int&(typename Tag::sample_type&)> from_mem_fn(
      cxx14::mem_fn(&Tag::sample_type::value));
  EXPECT_TRUE(&from_mem_fn(sample) == &sample.value);

  typename Tag::ref_unary ref_unary;
  cxx14::function<int&(int&)> from_refwrap(cxx14::ref(ref_unary));
  EXPECT_TRUE(&from_refwrap(value) == &value);

  cxx14::function<int&(int&)> from_bind_result(
      cxx14::bind<int&>((typename Tag::ref_unary()),
                        cxx14::placeholders::_1));
  EXPECT_TRUE(&from_bind_result(value) == &value);

  cxx14::function<int&(int&)> from_pointer(&free_reference);
  EXPECT_TRUE(&from_pointer(value) == &value);
}

} // namespace functional_regression_c603

// REGRESSION: HUNT-R1-C6-03
TEST(FunctionalRegression, HuntR1C603FunctionLvalueReferenceResultAllArities)
{
  functional_regression_c603::dispatch_all_arities(
      functional_regression_c603::probe_switch<
          CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE>::type());
}

// REGRESSION: HUNT-R1-C6-03
TEST(FunctionalRegression, HuntR1C603BindMemFnAndRefwrapTargets)
{
  functional_regression_c603::dispatch_targets(
      functional_regression_c603::probe_switch<
          CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE>::type());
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
