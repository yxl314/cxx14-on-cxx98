// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/unit/functional/member_typedefs_test.cpp
//
// functional · 1.1.10「类型/成员/模板属性」C++98 载体回归（不依赖 std oracle）：
//   * function<R(Args...)>：1 元 argument_type、2 元 first/second_argument_type、
//     result_type；0 元/≥3 元不泄漏（契约 #61；C++98 档同样成立，避免只在
//     C++14 变参路径修复）；
//   * reference_wrapper<T>：type/argument_type/first/second_argument_type 与
//     类嵌套 typedef 检测（契约 #62）；PMD 的 result_type=R& 属已登记 B（#65）；
//   * 函数对象成员 typedef/透明缺失/identity 扩展；占位符与 bind 表达式 trait；
//   * 运行期冒烟：别名声明与基本调用。
//
// 仅包含公开聚合头；C++98 严格档编译（-std=c++98 -pedantic-errors）。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

template <typename T>
struct strip_ref
{
  typedef T type;
};

template <typename T>
struct strip_ref<T&>
{
  typedef T type;
};

// C++98 可用的成员 typedef 探测（对 result_type 为引用的情况先剥引用，
// 避免 typename U::result_type* 对引用类型形成非法指针）。
template <typename T>
struct has_result_type
{
  typedef char yes[1];
  typedef char no[2];
  template <typename U>
  static yes& test(typename strip_ref<typename U::result_type>::type*);
  template <typename U>
  static no& test(...);
  static const bool value = sizeof(test<T>(0)) == sizeof(yes);
};

template <typename T>
struct has_argument_type
{
  typedef char yes[1];
  typedef char no[2];
  template <typename U>
  static yes& test(typename strip_ref<typename U::argument_type>::type*);
  template <typename U>
  static no& test(...);
  static const bool value = sizeof(test<T>(0)) == sizeof(yes);
};

template <typename T>
struct has_first_argument_type
{
  typedef char yes[1];
  typedef char no[2];
  template <typename U>
  static yes& test(typename strip_ref<typename U::first_argument_type>::type*);
  template <typename U>
  static no& test(...);
  static const bool value = sizeof(test<T>(0)) == sizeof(yes);
};

template <typename T>
struct has_second_argument_type
{
  typedef char yes[1];
  typedef char no[2];
  template <typename U>
  static yes& test(typename strip_ref<typename U::second_argument_type>::type*);
  template <typename U>
  static no& test(...);
  static const bool value = sizeof(test<T>(0)) == sizeof(yes);
};

template <typename T>
struct has_is_transparent
{
  typedef char yes[1];
  typedef char no[2];
  template <typename U>
  static yes& test(typename strip_ref<typename U::is_transparent>::type*);
  template <typename U>
  static no& test(...);
  static const bool value = sizeof(test<T>(0)) == sizeof(yes);
};

// C++98 调试构建（-O0）下 gtest 断言会 odr-use 这些 static const bool 成员，
// 需提供类外定义；-O2 内联后不暴露该链接需求。
template <typename T>
const bool has_result_type<T>::value;
template <typename T>
const bool has_argument_type<T>::value;
template <typename T>
const bool has_first_argument_type<T>::value;
template <typename T>
const bool has_second_argument_type<T>::value;
template <typename T>
const bool has_is_transparent<T>::value;

struct Sample
{
  int f0() const { return 0; }
  int f1(int x) { return x; }
  int f2(int x, long y) { return x + static_cast<int>(y); }
  int data;
};

struct NestedAll
{
  typedef int result_type;
  typedef short argument_type;
  typedef long first_argument_type;
  typedef unsigned second_argument_type;
};

struct NestedArgumentOnly
{
  typedef short argument_type;
};

struct Plain
{
  int value;
};

typedef cxx14::function<void()> fn0_t;
typedef cxx14::function<int(int)> fn1_t;
typedef cxx14::function<int(int, long)> fn2_t;
typedef cxx14::function<int(int, long, short)> fn3_t;
typedef cxx14::function<int&(int&)> fnref_t;
typedef cxx14::function<void(int)> fnvoid_t;

typedef cxx14::reference_wrapper<int(int)> rw1_t;
typedef cxx14::reference_wrapper<int(int, long)> rw2_t;
typedef cxx14::reference_wrapper<int(int, long, short)> rw3_t;
typedef cxx14::reference_wrapper<int(*)(int)> rwfp1_t;
typedef cxx14::reference_wrapper<int(*)(int, long)> rwfp2_t;
typedef cxx14::reference_wrapper<int (Sample::*)() const> rwpmf0_t;
typedef cxx14::reference_wrapper<int (Sample::*)(int)> rwpmf1_t;
typedef cxx14::reference_wrapper<int Sample::*> rwpmd_t;
typedef cxx14::reference_wrapper<NestedAll> rw_nested_all_t;
typedef cxx14::reference_wrapper<NestedArgumentOnly> rw_nested_arg_t;
typedef cxx14::reference_wrapper<Plain> rw_plain_t;

int add_pair(int a, long b)
{
  return a + static_cast<int>(b);
}

} // namespace

// ---- function 成员 typedef（C++98 载体） ----
TEST(FunctionalMemberTypedefs, FunctionTypedefsInCxx98Mode)
{
  EXPECT_TRUE((cxx14::is_same<fn0_t::result_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<fn1_t::result_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<fn1_t::argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<fn2_t::result_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<fn2_t::first_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<fn2_t::second_argument_type, long>::value));
  EXPECT_TRUE((cxx14::is_same<fnref_t::result_type, int&>::value));
  EXPECT_TRUE((cxx14::is_same<fnref_t::argument_type, int&>::value));
  EXPECT_TRUE((cxx14::is_same<fnvoid_t::result_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<fnvoid_t::argument_type, int>::value));
  EXPECT_FALSE((has_argument_type<fn0_t>::value));
  EXPECT_FALSE((has_first_argument_type<fn0_t>::value));
  EXPECT_FALSE((has_argument_type<fn3_t>::value));
  EXPECT_FALSE((has_first_argument_type<fn3_t>::value));
  EXPECT_FALSE((has_second_argument_type<fn3_t>::value));
  EXPECT_FALSE((has_first_argument_type<fn1_t>::value));
  EXPECT_FALSE((has_second_argument_type<fn1_t>::value));
  EXPECT_TRUE((has_result_type<fn3_t>::value));
}

// ---- reference_wrapper 成员 typedef（C++98 载体） ----
TEST(FunctionalMemberTypedefs, ReferenceWrapperTypedefsInCxx98Mode)
{
  EXPECT_TRUE((cxx14::is_same<rw1_t::type, int(int)>::value));
  EXPECT_TRUE((cxx14::is_same<rw1_t::result_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rw1_t::argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rw2_t::result_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rw2_t::first_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rw2_t::second_argument_type, long>::value));
  EXPECT_FALSE((has_argument_type<rw2_t>::value));
  EXPECT_FALSE((has_first_argument_type<rw1_t>::value));
  EXPECT_FALSE((has_second_argument_type<rw1_t>::value));
  // 3 元函数类型：弱结果类型仍给 result_type，但不给 argument/first/second。
  EXPECT_TRUE((has_result_type<rw3_t>::value));
  EXPECT_TRUE((cxx14::is_same<rw3_t::result_type, int>::value));
  EXPECT_FALSE((has_argument_type<rw3_t>::value));
  EXPECT_FALSE((has_first_argument_type<rw3_t>::value));
  EXPECT_FALSE((has_second_argument_type<rw3_t>::value));
  EXPECT_TRUE((cxx14::is_same<rwfp1_t::result_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rwfp1_t::argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rwfp2_t::first_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rwfp2_t::second_argument_type, long>::value));
  EXPECT_TRUE((cxx14::is_same<rwpmf0_t::result_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rwpmf0_t::argument_type, const Sample*>::value));
  EXPECT_TRUE((cxx14::is_same<rwpmf1_t::result_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rwpmf1_t::first_argument_type, Sample*>::value));
  EXPECT_TRUE((cxx14::is_same<rwpmf1_t::second_argument_type, int>::value));
  EXPECT_FALSE((has_argument_type<rwpmf1_t>::value));

  typedef cxx14::reference_wrapper<int>::type rw_int_type_t;
  EXPECT_TRUE((cxx14::is_same<rw_int_type_t, int>::value));

  // 类嵌套 typedef 检测：成对（first && second）才暴露 first/second。
  EXPECT_TRUE((cxx14::is_same<rw_nested_all_t::result_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rw_nested_all_t::argument_type, short>::value));
  EXPECT_TRUE((cxx14::is_same<rw_nested_all_t::first_argument_type, long>::value));
  EXPECT_TRUE((cxx14::is_same<rw_nested_all_t::second_argument_type, unsigned>::value));
  EXPECT_TRUE((has_argument_type<rw_nested_arg_t>::value));
  EXPECT_FALSE((has_first_argument_type<rw_nested_arg_t>::value));
  EXPECT_FALSE((has_second_argument_type<rw_nested_arg_t>::value));
  EXPECT_FALSE((has_result_type<rw_plain_t>::value));
  EXPECT_FALSE((has_argument_type<rw_plain_t>::value));

  // B-65：PMD 弱结果类型扩展（C++98 档同样暴露 result_type=int&）。
  EXPECT_TRUE((has_result_type<rwpmd_t>::value));
  EXPECT_TRUE((cxx14::is_same<rwpmd_t::result_type, int&>::value));
}

// ---- 函数对象成员 typedef / 透明属性（C++98 载体） ----
TEST(FunctionalMemberTypedefs, FunctorTypedefsAndTransparentInCxx98Mode)
{
  typedef cxx14::less<int> less_i_t;
  typedef cxx14::less<void> less_v_t;
  typedef cxx14::plus<int> plus_i_t;
  typedef cxx14::negate<int> negate_i_t;
  typedef cxx14::bit_not<int> bit_not_i_t;
  typedef cxx14::identity<int> identity_i_t;
  typedef cxx14::logical_and<int> logical_and_i_t;

  EXPECT_TRUE((cxx14::is_same<less_i_t::first_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<less_i_t::second_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<less_i_t::result_type, bool>::value));
  EXPECT_FALSE((has_is_transparent<less_i_t>::value));
  EXPECT_TRUE((has_is_transparent<less_v_t>::value));
  EXPECT_FALSE((has_result_type<less_v_t>::value));
  EXPECT_FALSE((has_argument_type<less_v_t>::value));
  EXPECT_FALSE((has_first_argument_type<less_v_t>::value));

  EXPECT_TRUE((cxx14::is_same<plus_i_t::first_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<plus_i_t::second_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<plus_i_t::result_type, int>::value));
  EXPECT_FALSE((has_is_transparent<plus_i_t>::value));

  EXPECT_TRUE((cxx14::is_same<negate_i_t::argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<negate_i_t::result_type, int>::value));
  EXPECT_FALSE((has_first_argument_type<negate_i_t>::value));

  EXPECT_TRUE((cxx14::is_same<bit_not_i_t::argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<bit_not_i_t::result_type, int>::value));

  EXPECT_TRUE((cxx14::is_same<logical_and_i_t::first_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<logical_and_i_t::second_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<logical_and_i_t::result_type, bool>::value));

  EXPECT_TRUE((cxx14::is_same<identity_i_t::argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<identity_i_t::result_type, int>::value));
  EXPECT_FALSE((has_first_argument_type<identity_i_t>::value));

  // 默认实参 `= void` 与透明特化在 C++98 档同样成立（容器单头可达由契约
  // #1/#2/#3 与 1.1.10 容器/functional 对拍锁定）。
  EXPECT_TRUE((cxx14::is_same<cxx14::less<>, cxx14::less<void> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::greater<>, cxx14::greater<void> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::logical_or<>, cxx14::logical_or<void> >::value));
  EXPECT_TRUE((has_is_transparent<cxx14::greater<> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::logical_not<int>::result_type, bool>::value));

  // 基线：透明特化不带 result_type/first（只暴露 is_transparent）。
  EXPECT_FALSE((has_result_type<cxx14::greater<void> >::value));
  EXPECT_FALSE((has_first_argument_type<cxx14::logical_and<void> >::value));
}

// ---- 占位符 / is_bind_expression trait（C++98 载体） ----
TEST(FunctionalMemberTypedefs, PlaceholderAndBindExpressionTraits)
{
  EXPECT_EQ((cxx14::is_placeholder<cxx14::_Placeholder<1> >::value), 1);
  EXPECT_EQ((cxx14::is_placeholder<cxx14::_Placeholder<29> >::value), 29);
  EXPECT_EQ((cxx14::is_placeholder<const cxx14::_Placeholder<7> >::value), 7);
  EXPECT_EQ((cxx14::is_placeholder<volatile cxx14::_Placeholder<7> >::value), 0);
  EXPECT_EQ((cxx14::is_placeholder<const volatile cxx14::_Placeholder<7> >::value), 0);
  EXPECT_EQ((cxx14::is_placeholder<int>::value), 0);
  EXPECT_EQ((cxx14::is_placeholder<cxx14::reference_wrapper<int> >::value), 0);

  typedef cxx14::_Bind<int (*)(int)> bind_obj_t;
  typedef cxx14::_Bind_result<int, int (*)(int)> bind_result_obj_t;
  EXPECT_TRUE((cxx14::is_bind_expression<bind_obj_t>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<const bind_obj_t>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<volatile bind_obj_t>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<const volatile bind_obj_t>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<bind_result_obj_t>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<const volatile bind_result_obj_t>::value));
  EXPECT_FALSE((cxx14::is_bind_expression<int>::value));
  EXPECT_FALSE((cxx14::is_bind_expression<cxx14::reference_wrapper<int> >::value));
}

// ---- 运行期冒烟：成员别名声明与调用 ----
TEST(FunctionalMemberTypedefs, TypedefAliasesUsableInCxx98Mode)
{
  typedef fn2_t::first_argument_type fn2_a1_t;
  typedef fn2_t::second_argument_type fn2_a2_t;
  typedef fn2_t::result_type fn2_res_t;
  fn2_t f(&add_pair);
  fn2_a1_t a1 = 20;
  fn2_a2_t a2 = 22;
  fn2_res_t r = f(a1, a2);
  EXPECT_EQ(r, 42);

  Sample s;
  s.data = 13;
  typedef rwpmf0_t::argument_type rwpmf0_arg_t;
  rwpmf0_arg_t arg = &s;
  (void)arg;
  EXPECT_TRUE((cxx14::is_same<rwpmf0_arg_t, const Sample*>::value));

  int Sample::*pmd = &Sample::data;
  rwpmd_t rw_pmd(pmd);
  EXPECT_TRUE(rw_pmd.get() == pmd);

  NestedAll nested = NestedAll();
  rw_nested_all_t wrapped(nested);
  EXPECT_EQ(&wrapped.get(), &nested);
}
