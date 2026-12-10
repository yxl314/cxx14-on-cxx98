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

// REGRESSION: HUNT-R1-C6-03
TEST(FunctionalRegression, HuntR1C603FunctionLvalueReferenceResultAllArities)
{
  int first = 1;
  int second = 2;
  int third = 3;
  int fourth = 4;
  int fifth = 5;
  int sixth = 6;
  int seventh = 7;
  int eighth = 8;

  // 0 元：泛型构造（类可调用体）必须可用并保留引用。
  functional_regression_c603::RefNullary ref_nullary(&first);
  cxx14::function<int&()> f0(ref_nullary);
  EXPECT_TRUE(&f0() == &first);
  f0() = 10;
  EXPECT_EQ(10, first);

  // 1~8 元：同一探针逐元复制，全部档位都必须接受左值引用结果。
  cxx14::function<int&(int&)> f1((functional_regression_c603::RefUnary()));
  EXPECT_TRUE(&f1(first) == &first);

  cxx14::function<int&(int&, int&)> f2(
      (functional_regression_c603::RefBinary()));
  EXPECT_TRUE(&f2(first, second) == &first);

  cxx14::function<int&(int&, int&, int&)> f3(
      (functional_regression_c603::RefTernary()));
  EXPECT_TRUE(&f3(first, second, third) == &first);

  cxx14::function<int&(int&, int&, int&, int&)> f4(
      (functional_regression_c603::RefQuaternary()));
  EXPECT_TRUE(&f4(first, second, third, fourth) == &first);

  cxx14::function<int&(int&, int&, int&, int&, int&)> f5(
      (functional_regression_c603::RefQuinary()));
  EXPECT_TRUE(&f5(first, second, third, fourth, fifth) == &first);

  cxx14::function<int&(int&, int&, int&, int&, int&, int&)> f6(
      (functional_regression_c603::RefSenary()));
  EXPECT_TRUE(&f6(first, second, third, fourth, fifth, sixth) == &first);

  cxx14::function<int&(int&, int&, int&, int&, int&, int&, int&)> f7(
      (functional_regression_c603::RefSeptenary()));
  EXPECT_TRUE(&f7(first, second, third, fourth, fifth, sixth, seventh) ==
              &first);

  cxx14::function<int&(int&, int&, int&, int&, int&, int&, int&, int&)> f8(
      (functional_regression_c603::RefOctonary()));
  EXPECT_TRUE(&f8(first, second, third, fourth, fifth, sixth, seventh, eighth) ==
              &first);
}

// REGRESSION: HUNT-R1-C6-03
TEST(FunctionalRegression, HuntR1C603BindMemFnAndRefwrapTargets)
{
  int value = 1;
  functional_regression_c603::Sample sample;
  sample.value = 9;

  // bind(&C::m, _1) 返回 int&：std 合法程序必须可存入 function<int&(...)>。
  cxx14::function<int&(functional_regression_c603::Sample&)> from_bind(
      cxx14::bind(&functional_regression_c603::Sample::value,
                  cxx14::placeholders::_1));
  EXPECT_TRUE(&from_bind(sample) == &sample.value);
  from_bind(sample) = 21;
  EXPECT_EQ(21, sample.value);

  // mem_fn(&C::m) 同族。
  cxx14::function<int&(functional_regression_c603::Sample&)> from_mem_fn(
      cxx14::mem_fn(&functional_regression_c603::Sample::value));
  EXPECT_TRUE(&from_mem_fn(sample) == &sample.value);

  // reference_wrapper 目标（form 2：解引用后调用）。
  functional_regression_c603::RefUnary ref_unary;
  cxx14::function<int&(int&)> from_refwrap(cxx14::ref(ref_unary));
  EXPECT_TRUE(&from_refwrap(value) == &value);
  from_refwrap(value) = 5;
  EXPECT_EQ(5, value);

  // bind<R&> 结果（_Bind_result 返回左值引用）同族。
  cxx14::function<int&(int&)> from_bind_result(
      cxx14::bind<int&>((functional_regression_c603::RefUnary()),
                        cxx14::placeholders::_1));
  EXPECT_TRUE(&from_bind_result(value) == &value);

  // 函数指针专用构造入口的行为一致（修复前只有本入口可用）。
  cxx14::function<int&(int&)> from_pointer(
      &functional_regression_c603::free_reference);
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
