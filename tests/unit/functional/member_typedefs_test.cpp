// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}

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

  EXPECT_TRUE((cxx14::is_same<rw_nested_all_t::result_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<rw_nested_all_t::argument_type, short>::value));
  EXPECT_TRUE((cxx14::is_same<rw_nested_all_t::first_argument_type, long>::value));
  EXPECT_TRUE((cxx14::is_same<rw_nested_all_t::second_argument_type, unsigned>::value));
  EXPECT_TRUE((has_argument_type<rw_nested_arg_t>::value));
  EXPECT_FALSE((has_first_argument_type<rw_nested_arg_t>::value));
  EXPECT_FALSE((has_second_argument_type<rw_nested_arg_t>::value));
  EXPECT_FALSE((has_result_type<rw_plain_t>::value));
  EXPECT_FALSE((has_argument_type<rw_plain_t>::value));

  EXPECT_TRUE((has_result_type<rwpmd_t>::value));
  EXPECT_TRUE((cxx14::is_same<rwpmd_t::result_type, int&>::value));
}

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

  EXPECT_TRUE((cxx14::is_same<cxx14::less<>, cxx14::less<void> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::greater<>, cxx14::greater<void> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::logical_or<>, cxx14::logical_or<void> >::value));
  EXPECT_TRUE((has_is_transparent<cxx14::greater<> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::logical_not<int>::result_type, bool>::value));

  EXPECT_FALSE((has_result_type<cxx14::greater<void> >::value));
  EXPECT_FALSE((has_first_argument_type<cxx14::logical_and<void> >::value));
}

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
