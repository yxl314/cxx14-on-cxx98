// tests/regression/functional/hunt_r1_c6_01_test.cpp
//
// 回归：HUNT-R1-C6-01（reference_wrapper 构造缺失右值/const 门禁）。
//
// 缺陷：构造可绑定临时对象（悬垂指针，ASan stack-use-after-scope）与非 const
// 目标类型的 const 左值（const_cast 写 const 对象）；std 在编译期拒绝两者。
// 修复：C++98 下用「只绑定左值的 `_Up&` 构造形参 + 同型/派生 + cv 不增门禁」
// 表达 C++14 [refwrap] 的 `reference_wrapper(_Tp&&) = delete` 与
// `reference_wrapper<T>(const T&)` 拒绝；ref(const T&) 经模板推导返回
// reference_wrapper<const T>，cref 的 const 左值路径保留。
//
// 非法面（临时量 / const 左值直接构造 reference_wrapper<T>）是编译期拒绝，
// gtest 无法表达；证据见修复报告的本地编译探针。本文件锁定合法面不回归
// （修复不得改变 ref/cref 既有合法用法与引用语义）。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

namespace functional_regression_c601
{
template <typename _A, typename _B>
struct same_type
{
  enum
  {
    value = 0
  };
};

template <typename _A>
struct same_type<_A, _A>
{
  enum
  {
    value = 1
  };
};

struct Widget
{
  int value;

  Widget() : value(0) {}
  explicit Widget(int __v) : value(__v) {}
};

struct Unary
{
  typedef int result_type;

  int operator()(int __x) const { return __x + 1; }
};

inline int free_unary(int __x) { return __x + 1; }

// 重载 operator& 的诱饵类型：wrapper 必须绕过它取真实地址（契约 #18）。
struct OddAddress
{
  int value;

  OddAddress() : value(0) {}

  OddAddress* operator&() { return 0; }
};
} // namespace functional_regression_c601

// REGRESSION: HUNT-R1-C6-01
TEST(FunctionalRegression, HuntR1C601ReferenceWrapperLvalueSemantics)
{
  int value = 5;
  cxx14::reference_wrapper<int> wrapper(value);

  // 引用语义：get()/隐式转换与原对象是同一实体。
  EXPECT_TRUE(&wrapper.get() == &value);
  int& implicit = wrapper;
  EXPECT_TRUE(&implicit == &value);

  // 双向写回。
  wrapper.get() = 7;
  EXPECT_EQ(7, value);
  value = 9;
  EXPECT_EQ(9, wrapper.get());

  // const wrapper 仍返回可写 T&（被引用对象本身不 const）。
  const cxx14::reference_wrapper<int> const_wrapper(value);
  const_wrapper.get() = 11;
  EXPECT_EQ(11, value);

  // 拷贝构造/拷贝赋值保持同一引用；type 嵌套名。
  cxx14::reference_wrapper<int> copy(wrapper);
  cxx14::reference_wrapper<int> assigned(value);
  assigned = wrapper;
  EXPECT_TRUE(&copy.get() == &value);
  EXPECT_TRUE(&assigned.get() == &value);
  EXPECT_TRUE((functional_regression_c601::same_type<
                   int, cxx14::reference_wrapper<int>::type>::value != 0));
}

// REGRESSION: HUNT-R1-C6-01
TEST(FunctionalRegression, HuntR1C601ConstLvalueAndCrefPath)
{
  const int const_value = 4;

  // cref 的 const 左值路径（修复后必须仍可用）：
  // reference_wrapper<const T> 由 const 左值构造。
  cxx14::reference_wrapper<const int> read_only = cxx14::cref(const_value);
  EXPECT_TRUE(&read_only.get() == &const_value);
  EXPECT_EQ(4, read_only.get());
  EXPECT_TRUE((functional_regression_c601::same_type<
                   const int, cxx14::reference_wrapper<const int>::type>::
                   value != 0));

  // 直接构造 reference_wrapper<const T> 于 const 左值（std 合法面）。
  cxx14::reference_wrapper<const int> direct(const_value);
  EXPECT_TRUE(&direct.get() == &const_value);

  // cref(非 const 左值) 同样得到 reference_wrapper<const T>，且同一对象。
  int value = 6;
  cxx14::reference_wrapper<const int> from_mutable = cxx14::cref(value);
  EXPECT_TRUE(&from_mutable.get() == &value);

  // wrapper 实参去重：cref(wrapper) 取底层对象的 const 引用。
  cxx14::reference_wrapper<int> plain = cxx14::ref(value);
  cxx14::reference_wrapper<const int> cref_of_wrapper = cxx14::cref(plain);
  EXPECT_TRUE(&cref_of_wrapper.get() == &value);

  // const 对象本身（非 const 目标类型）的 cref 路径：const Wrapper<const T>
  // 引用语义仍成立（读路径）。
  const functional_regression_c601::Widget const_widget(8);
  cxx14::reference_wrapper<const functional_regression_c601::Widget>
      widget_wrapper = cxx14::cref(const_widget);
  EXPECT_EQ(8, widget_wrapper.get().value);
  EXPECT_TRUE(&widget_wrapper.get() == &const_widget);
}

// REGRESSION: HUNT-R1-C6-01
TEST(FunctionalRegression, HuntR1C601RefOfConstLvalueReturnsConstWrapper)
{
  const int const_value = 8;

  // ref(const T&) 必须返回 reference_wrapper<const T>：若返回
  // reference_wrapper<int> 则下一行无法编译（二者无隐式转换）。
  cxx14::reference_wrapper<const int> wrapped = cxx14::ref(const_value);
  EXPECT_TRUE(&wrapped.get() == &const_value);
  EXPECT_TRUE((functional_regression_c601::same_type<
                   const int, cxx14::reference_wrapper<const int>::type>::
                   value != 0));

  // 非 const 左值的 ref 仍是可写 reference_wrapper<T>。
  int value = 3;
  cxx14::reference_wrapper<int> mutable_wrapped = cxx14::ref(value);
  EXPECT_TRUE(&mutable_wrapped.get() == &value);
  mutable_wrapped.get() = 4;
  EXPECT_EQ(4, value);
}

// REGRESSION: HUNT-R1-C6-01
TEST(FunctionalRegression, HuntR1C601CallableFunctionAndMemberTargets)
{
  // 函数左值：ref 包装函数类型，调用语义不变。
  cxx14::reference_wrapper<int(int)> function_wrapper =
      cxx14::ref(functional_regression_c601::free_unary);
  int argument = 5;
  EXPECT_EQ(6, function_wrapper(argument));

  // const 函数对象经 cref 包装后仍可调用（const 档目标）。
  const functional_regression_c601::Unary const_unary;
  cxx14::reference_wrapper<const functional_regression_c601::Unary>
      cref_unary = cxx14::cref(const_unary);
  int unary_argument = 1;
  EXPECT_EQ(2, cref_unary(unary_argument));

  // 成员数据指针目标：按 INVOKE 返回对象 cv 合并后的引用。
  int functional_regression_c601::Widget::*member =
      &functional_regression_c601::Widget::value;
  cxx14::reference_wrapper<int functional_regression_c601::Widget::*> pmd =
      cxx14::ref(member);
  functional_regression_c601::Widget widget(7);
  int& member_reference = pmd(widget);
  EXPECT_TRUE(&member_reference == &widget.value);
  member_reference = 12;
  EXPECT_EQ(12, widget.value);

  // 重载 operator& 的类型：wrapper 必须取真实地址（不取诱饵）。
  functional_regression_c601::OddAddress odd;
  odd.value = 1;
  EXPECT_TRUE(odd.operator&() == 0);
  cxx14::reference_wrapper<functional_regression_c601::OddAddress> odd_wrapper(
      odd);
  EXPECT_TRUE(&odd_wrapper.get().value == &odd.value);
  odd_wrapper.get().value = 2;
  EXPECT_EQ(2, odd.value);
}

// REGRESSION: HUNT-R1-C6-01
TEST(FunctionalRegression, HuntR1C601ConstructibilityGate)
{
  // 缺陷的可观察面（编译期构造性）：修复前三种非法构造均为 true
  // （临时量 → 悬垂引用；const 左值 → const_cast 写 const 对象），与 std 相反。
  // 修复后与 C++14 [refwrap] 一致：只有「左值 + cv 不增」的构造合法。
  EXPECT_FALSE((cxx14::is_constructible<
                   cxx14::reference_wrapper<int>, int>::value != 0));
  EXPECT_FALSE((cxx14::is_constructible<
                   cxx14::reference_wrapper<int>, const int&>::value != 0));
  EXPECT_FALSE((cxx14::is_constructible<
                   cxx14::reference_wrapper<const int>, int>::value != 0));

  // 合法面（门禁不得过紧）：非 const 左值、const 左值的 cref 路径。
  EXPECT_TRUE((cxx14::is_constructible<
                  cxx14::reference_wrapper<int>, int&>::value != 0));
  EXPECT_TRUE((cxx14::is_constructible<
                  cxx14::reference_wrapper<const int>, const int&>::value !=
              0));

  // const 左值 → 非 const wrapper 同时被 ref 的模板推导语义排除
  // （ref 返回 reference_wrapper<const T>，见上面的 ref(const T&) 用例）。
}
