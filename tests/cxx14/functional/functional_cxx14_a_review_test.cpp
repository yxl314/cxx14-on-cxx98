// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional · C++14 标准模式测试（1.0.7 A 复审）：函数对象 / reference_wrapper /
// mem_fn / function / hash 与 std 对拍。
//
// 对拍口径：同一表达式/同一实参下 cxx14::<对象> 与 std::<对象> 的可观察结果
// （值、返回类型、公开 typedef、可调用面）一致。分类行来源：
// docs/API分析/api-surface/classification/meta-extensions.csv 的 functional A 行。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；旧编译器
// 不注册本目录（tests/cxx14/README.md）。只经公开聚合头。

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>

namespace
{

template <typename A, typename B>
struct same_type : ::std::false_type
{
};

template <typename A>
struct same_type<A, A> : ::std::true_type
{
};

// 可调用面探测：H 能否以 T 调用（C++14 表达式 SFINAE）。
template <typename H, typename T, typename = void>
struct is_callable : ::std::false_type
{
};

template <typename H, typename T>
struct is_callable<
    H, T,
    decltype(void(::std::declval<H>()(::std::declval<T>())))>
    : ::std::true_type
{
};

// is_transparent 嵌套标记探测。
template <typename T, typename = void>
struct has_is_transparent : ::std::false_type
{
};

template <typename T>
struct has_is_transparent<
    T, decltype(void(static_cast<typename T::is_transparent*>(0)))>
    : ::std::true_type
{
};

struct PlainClass
{
  int value;
};

struct ConvertibleToSizeT
{
  operator ::std::size_t() const { return 5; }
};

enum PlainEnum
{
  plain_enum_a = 0,
  plain_enum_b = 4
};

int free_function(int value) { return value + 1; }

struct StatefulFunctor
{
  int base;
  explicit StatefulFunctor(int b) : base(b) {}
  int operator()(int value) const { return base + value; }
};

// 无 result_type、返回非 void 的类可调用体：1.0.8 B 收口 BUG-108-META-01
// 的弱结果类型边界（cxx14 侧返回 void；std 侧返回真实结果——B 类近似，
// 不做值对拍，只锁 cxx14 侧“可调用 + void”契约）。
struct WeakResultFunctor
{
  int* calls;
  explicit WeakResultFunctor(int* c) : calls(c) {}
  int operator()(int value) const
  {
    ++*calls;
    return value * 2;
  }
};

} // namespace

// A 复审：非透明算术/位/比较/逻辑函数对象——值语义与公开 typedef 与 std 一致。
TEST(FunctionalCxx14AReview, NonTransparentFunctionObjectsMatchStd)
{
  EXPECT_EQ(cxx14::plus<int>()(2, 3), std::plus<int>()(2, 3));
  EXPECT_EQ(cxx14::minus<int>()(2, 3), std::minus<int>()(2, 3));
  EXPECT_EQ(cxx14::multiplies<int>()(2, 3), std::multiplies<int>()(2, 3));
  EXPECT_EQ(cxx14::divides<int>()(7, 2), std::divides<int>()(7, 2));
  EXPECT_EQ(cxx14::modulus<int>()(7, 3), std::modulus<int>()(7, 3));
  EXPECT_EQ(cxx14::negate<int>()(5), std::negate<int>()(5));
  EXPECT_EQ(cxx14::bit_and<unsigned>()(6u, 3u),
            std::bit_and<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_or<unsigned>()(6u, 3u),
            std::bit_or<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_xor<unsigned>()(6u, 3u),
            std::bit_xor<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_not<unsigned>()(6u), std::bit_not<unsigned>()(6u));
  EXPECT_EQ(cxx14::equal_to<int>()(1, 1), std::equal_to<int>()(1, 1));
  EXPECT_EQ(cxx14::not_equal_to<int>()(1, 2), std::not_equal_to<int>()(1, 2));
  EXPECT_EQ(cxx14::greater<int>()(2, 1), std::greater<int>()(2, 1));
  EXPECT_EQ(cxx14::greater_equal<int>()(2, 2),
            std::greater_equal<int>()(2, 2));
  EXPECT_EQ(cxx14::less<int>()(1, 2), std::less<int>()(1, 2));
  EXPECT_EQ(cxx14::less_equal<int>()(2, 1), std::less_equal<int>()(2, 1));
  EXPECT_EQ(cxx14::logical_and<bool>()(true, false),
            std::logical_and<bool>()(true, false));
  EXPECT_EQ(cxx14::logical_or<bool>()(true, false),
            std::logical_or<bool>()(true, false));
  EXPECT_EQ(cxx14::logical_not<bool>()(true),
            std::logical_not<bool>()(true));

  // C++14 公开 typedef（[arithmetic.operations] 等以 unary_function/
  // binary_function 基类给出的 first/second_argument_type、result_type）。
  EXPECT_TRUE((same_type<cxx14::plus<int>::first_argument_type,
                         std::plus<int>::first_argument_type>::value));
  EXPECT_TRUE((same_type<cxx14::plus<int>::second_argument_type,
                         std::plus<int>::second_argument_type>::value));
  EXPECT_TRUE((same_type<cxx14::plus<int>::result_type,
                         std::plus<int>::result_type>::value));
  EXPECT_TRUE((same_type<cxx14::bit_not<int>::argument_type,
                         std::bit_not<int>::argument_type>::value));
  EXPECT_TRUE((same_type<cxx14::bit_not<int>::result_type,
                         std::bit_not<int>::result_type>::value));
}

// A 复审：透明比较/逻辑特化——空实参拼写 `<>` 与混合类型调用/短路语义与 std
// 一致；is_transparent 标记存在（类型身份只要求同一实现内部自洽）。
TEST(FunctionalCxx14AReview, TransparentSpecializationsMatchStd)
{
  EXPECT_EQ(cxx14::less<>()(1, 2), std::less<>()(1, 2));
  EXPECT_EQ(cxx14::less<>()(2.5, 1), std::less<>()(2.5, 1));
  EXPECT_EQ(cxx14::greater<>()(2.5, 1), std::greater<>()(2.5, 1));
  EXPECT_EQ(cxx14::equal_to<>()(1, 1.0), std::equal_to<>()(1, 1.0));
  EXPECT_EQ(cxx14::not_equal_to<>()(1, 2.0), std::not_equal_to<>()(1, 2.0));
  EXPECT_EQ(cxx14::less_equal<>()(1, 2.0), std::less_equal<>()(1, 2.0));
  EXPECT_EQ(cxx14::greater_equal<>()(2.0, 2), std::greater_equal<>()(2.0, 2));
  EXPECT_EQ(cxx14::logical_and<>()(1, 2), std::logical_and<>()(1, 2));
  EXPECT_EQ(cxx14::logical_and<>()(1, 0), std::logical_and<>()(1, 0));
  EXPECT_EQ(cxx14::logical_or<>()(0, 2), std::logical_or<>()(0, 2));
  EXPECT_EQ(cxx14::logical_not<>()(0), std::logical_not<>()(0));

  // C++14 透明特化的 is_transparent 标记（供有序容器异构查找 SFINAE）。
  EXPECT_TRUE(has_is_transparent<cxx14::less<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::greater<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::equal_to<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::not_equal_to<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::less_equal<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::greater_equal<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::logical_and<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::logical_or<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::logical_not<> >::value);
  EXPECT_FALSE(has_is_transparent<cxx14::less<int> >::value);
}

// A 复审：reference_wrapper/ref/cref——get、转换、ref 解包、函数引用。
TEST(FunctionalCxx14AReview, ReferenceWrapperMatchesStd)
{
  int value = 5;
  cxx14::reference_wrapper<int> cxx14_ref = cxx14::ref(value);
  std::reference_wrapper<int> std_ref = std::ref(value);
  EXPECT_EQ(cxx14_ref.get(), std_ref.get());
  EXPECT_TRUE((same_type<cxx14::reference_wrapper<int>::type,
                         std::reference_wrapper<int>::type>::value));

  // ref(reference_wrapper) 解包到底层对象。
  cxx14::reference_wrapper<int> unwrapped = cxx14::ref(cxx14_ref);
  EXPECT_EQ(&unwrapped.get(), &value);

  // 转换函数返回 T&，可写回被引用对象。
  int& raw = cxx14_ref;
  raw = 9;
  EXPECT_EQ(value, 9);

  // cref 保持 const 引用。
  const int const_value = 3;
  cxx14::reference_wrapper<const int> const_ref = cxx14::cref(const_value);
  EXPECT_EQ(&const_ref.get(), &const_value);

  // 函数引用。
  cxx14::reference_wrapper<int(int)> function_ref = cxx14::ref(free_function);
  std::reference_wrapper<int(int)> std_function_ref =
      std::ref(free_function);
  EXPECT_EQ(function_ref(41), std_function_ref(41));
}

// A 复审：mem_fn——成员函数/成员数据（返回引用可赋值）/指针/ref_wrapper/
// shared_ptr/unique_ptr 的调用效果与 std 一致。
TEST(FunctionalCxx14AReview, MemFnMatchesStd)
{
  struct Widget
  {
    int value;
    int get() const { return value; }
    int add(int x) const { return value + x; }
  };

  Widget widget;
  widget.value = 11;
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(widget),
            std::mem_fn(&Widget::get)(widget));
  EXPECT_EQ(cxx14::mem_fn(&Widget::add)(widget, 4),
            std::mem_fn(&Widget::add)(widget, 4));
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(&widget),
            std::mem_fn(&Widget::get)(&widget));
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(cxx14::ref(widget)),
            std::mem_fn(&Widget::get)(std::ref(widget)));

  // 成员数据指针返回可赋值引用。
  cxx14::mem_fn(&Widget::value)(widget) = 21;
  EXPECT_EQ(widget.value, 21);

  // 智能指针载体（INVOKE 的 *_ptr 规则）。
  cxx14::shared_ptr<Widget> shared(new Widget());
  shared->value = 33;
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(shared),
            std::mem_fn(&Widget::get)(shared));
  cxx14::unique_ptr<Widget> unique(new Widget());
  unique->value = 44;
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(unique),
            std::mem_fn(&Widget::get)(unique));
}

// A 复审：function——空态/bad_function_call、调用、target/target_type、深拷贝、
// 拷贝赋值、swap（成员与非成员）、固定元数 0/1/8 的接口面。
TEST(FunctionalCxx14AReview, FunctionMatchesStd)
{
  cxx14::function<int(int)> empty;
  std::function<int(int)> std_empty;
  EXPECT_FALSE(empty);
  EXPECT_FALSE(std_empty);
  EXPECT_THROW(empty(1), cxx14::bad_function_call);
  EXPECT_THROW(std_empty(1), std::bad_function_call);

  cxx14::function<int(int)> function_object(StatefulFunctor(10));
  std::function<int(int)> std_function_object(StatefulFunctor(10));
  EXPECT_EQ(function_object(5), std_function_object(5));
  EXPECT_TRUE(function_object.target<StatefulFunctor>() != 0);
  EXPECT_EQ(function_object.target_type() == typeid(StatefulFunctor),
            std_function_object.target_type() ==
                typeid(StatefulFunctor));

  // 拷贝是深拷贝：改一个不影响另一个。
  cxx14::function<int(int)> copy(function_object);
  function_object = StatefulFunctor(30);
  EXPECT_EQ(function_object(5), 35);
  EXPECT_EQ(copy(5), 15);

  // 拷贝赋值与 swap。
  copy = function_object;
  EXPECT_EQ(copy(5), 35);
  cxx14::function<int(int)> first(StatefulFunctor(1));
  cxx14::function<int(int)> second(StatefulFunctor(2));
  first.swap(second);
  EXPECT_EQ(first(0), 2);
  EXPECT_EQ(second(0), 1);
  cxx14::swap(first, second);
  EXPECT_EQ(first(0), 1);
  EXPECT_EQ(second(0), 2);

  // 固定元数接口：0 元与 8 元。
  cxx14::function<int()> nullary;
  EXPECT_FALSE(nullary);
  struct Eight
  {
    int operator()(int a, int b, int c, int d, int e, int f, int g,
                   int h) const
    {
      return a + b + c + d + e + f + g + h;
    }
  };
  cxx14::function<int(int, int, int, int, int, int, int, int)> eight(
      (Eight()));
  std::function<int(int, int, int, int, int, int, int, int)> std_eight(
      (Eight()));
  EXPECT_EQ(eight(1, 2, 3, 4, 5, 6, 7, 8),
            std_eight(1, 2, 3, 4, 5, 6, 7, 8));
}

// A 复审：hash 主模板可用域与 std 一致（非枚举/非整型类类型不可调用；枚举/
// 整型可用），且整型/浮点/指针特化的可移植语义一致（相等→同值、0/-0 同值）。
TEST(FunctionalCxx14AReview, HashUsabilityAndSemanticsMatchStd)
{
  EXPECT_EQ((is_callable<cxx14::hash<int>, int>::value),
            (is_callable<std::hash<int>, int>::value));
  // C++14 基线（LWG 2148）要求 std::hash 支持枚举；旧 libstdc++ 5.4 未实现，
  // 其 std::hash<PlainEnum> 不可调用。cxx14 一律支持枚举 hash；仅当宿主 std
  // 支持时才做等值对拍（现代 libstdc++/libc++/MSVC 均支持）。
  EXPECT_TRUE((is_callable<cxx14::hash<PlainEnum>, PlainEnum>::value));
  if (is_callable<std::hash<PlainEnum>, PlainEnum>::value)
    {
      EXPECT_EQ((is_callable<cxx14::hash<PlainEnum>, PlainEnum>::value),
                (is_callable<std::hash<PlainEnum>, PlainEnum>::value));
    }
  EXPECT_EQ((is_callable<cxx14::hash<ConvertibleToSizeT>,
                         ConvertibleToSizeT>::value),
            (is_callable<std::hash<ConvertibleToSizeT>,
                         ConvertibleToSizeT>::value));
  EXPECT_EQ((is_callable<cxx14::hash<PlainClass>, PlainClass>::value),
            (is_callable<std::hash<PlainClass>, PlainClass>::value));
  EXPECT_EQ((is_callable<cxx14::hash<long long>, long long>::value),
            (is_callable<std::hash<long long>, long long>::value));

  // 标准只规定相等对象同值：比较“同值”而非具体数值。
  EXPECT_TRUE(cxx14::hash<int>()(42) == cxx14::hash<int>()(42));
  EXPECT_TRUE(cxx14::hash<PlainEnum>()(plain_enum_b) ==
              cxx14::hash<PlainEnum>()(plain_enum_b));
  EXPECT_EQ((cxx14::hash<double>()(0.0) == cxx14::hash<double>()(-0.0)),
            (std::hash<double>()(0.0) == std::hash<double>()(-0.0)));
  int target = 0;
  EXPECT_TRUE(cxx14::hash<int*>()(&target) == cxx14::hash<int*>()(&target));
}

// 1.0.8 B 收口 BUG-108-META-01（弱结果类型）：无 result_type 的类可调用体经
// cxx14::invoke / reference_wrapper::operator() 调用时返回 void（调用执行、
// 结果丢弃），与 std 的返回真实结果不同属已登记 B 类边界；此前是模板体内
// “return 非 void 值” 的硬错误（0~8 元全档不可用）。
TEST(FunctionalCxx14BReview, WeakResultTargetIsCallableWithVoidResult)
{
  int calls = 0;
  WeakResultFunctor functor(&calls);
  int argument = 3;

  static_assert(::std::is_same<decltype(cxx14::invoke(functor, argument)),
                               void>::value,
                "weak-result invoke must return void per B contract");
  static_assert(
      ::std::is_same<decltype(cxx14::ref(functor)(argument)), void>::value,
      "weak-result reference_wrapper call must return void per B contract");

  cxx14::invoke(functor, argument);
  cxx14::ref(functor)(argument);
  EXPECT_EQ(2, calls);

  // 对照：std 的同形态返回真实结果（只记录差异，不做等价断言）。
  static_assert(
      !::std::is_same<decltype(::std::ref(functor)(argument)), void>::value,
      "std reference_wrapper returns the real weak result");
}
