// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <functional>
#include <type_traits>

namespace
{

struct Sample
{
  int f0() const { return 0; }
  int f1(int x) { return x; }
  int f2(int x, long y) { return x + static_cast<int>(y); }
  int f3(int x, long y, short z)
  {
    return x + static_cast<int>(y) + static_cast<int>(z);
  }
  int cf1(int x) const { return x; }
  int vf0() volatile { return 0; }
  int vf1(int x) volatile { return x; }
  int cvf0() const volatile { return 0; }
  int cvf1(int x) const volatile { return x; }
  void v0() const {}
  void v1(int) {}
  int& r0() { return data; }
  const int& cr0() const { return data; }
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

struct NestedFirstOnly
{
  typedef long first_argument_type;
};

struct NestedSecondOnly
{
  typedef unsigned second_argument_type;
};

struct NestedResultOnly
{
  typedef int result_type;
};

struct Plain
{
  int value;
};

int add_pair(int a, long b)
{
  return a + static_cast<int>(b);
}

}

typedef cxx14::function<void()> c_fn0;
typedef std::function<void()> s_fn0;
typedef cxx14::function<int(int)> c_fn1;
typedef std::function<int(int)> s_fn1;
typedef cxx14::function<int(int, long)> c_fn2;
typedef std::function<int(int, long)> s_fn2;
typedef cxx14::function<int(int, long, short)> c_fn3;
typedef std::function<int(int, long, short)> s_fn3;
typedef cxx14::function<int&(int&)> c_fn_ref;
typedef std::function<int&(int&)> s_fn_ref;
typedef cxx14::function<void(int)> c_fn_void;
typedef std::function<void(int)> s_fn_void;
typedef cxx14::function<long(const int&, double)> c_fn_refarg;
typedef std::function<long(const int&, double)> s_fn_refarg;

typedef cxx14::reference_wrapper<int(int)> c_rw_f1;
typedef std::reference_wrapper<int(int)> s_rw_f1;
typedef cxx14::reference_wrapper<int(int, long)> c_rw_f2;
typedef std::reference_wrapper<int(int, long)> s_rw_f2;
typedef cxx14::reference_wrapper<int(int, long, short)> c_rw_f3;
typedef std::reference_wrapper<int(int, long, short)> s_rw_f3;
typedef cxx14::reference_wrapper<int(*)(int)> c_rw_fp1;
typedef std::reference_wrapper<int(*)(int)> s_rw_fp1;
typedef cxx14::reference_wrapper<int(*)(int, long)> c_rw_fp2;
typedef std::reference_wrapper<int(*)(int, long)> s_rw_fp2;
typedef cxx14::reference_wrapper<int(*)()> c_rw_fp0;
typedef std::reference_wrapper<int(*)()> s_rw_fp0;
typedef cxx14::reference_wrapper<int(Sample::*)() const> c_rw_pmf0c;
typedef std::reference_wrapper<int(Sample::*)() const> s_rw_pmf0c;
typedef cxx14::reference_wrapper<int(Sample::*)()> c_rw_pmf0;
typedef std::reference_wrapper<int(Sample::*)()> s_rw_pmf0;
typedef cxx14::reference_wrapper<int(Sample::*)(int)> c_rw_pmf1;
typedef std::reference_wrapper<int(Sample::*)(int)> s_rw_pmf1;
typedef cxx14::reference_wrapper<int(Sample::*)(int, long)> c_rw_pmf2;
typedef std::reference_wrapper<int(Sample::*)(int, long)> s_rw_pmf2;
typedef cxx14::reference_wrapper<NestedAll> c_rw_nested_all;
typedef std::reference_wrapper<NestedAll> s_rw_nested_all;
typedef cxx14::reference_wrapper<NestedArgumentOnly> c_rw_nested_arg;
typedef std::reference_wrapper<NestedArgumentOnly> s_rw_nested_arg;
typedef cxx14::reference_wrapper<NestedFirstOnly> c_rw_nested_first;
typedef std::reference_wrapper<NestedFirstOnly> s_rw_nested_first;
typedef cxx14::reference_wrapper<NestedSecondOnly> c_rw_nested_second;
typedef std::reference_wrapper<NestedSecondOnly> s_rw_nested_second;
typedef cxx14::reference_wrapper<NestedResultOnly> c_rw_nested_rt;
typedef std::reference_wrapper<NestedResultOnly> s_rw_nested_rt;
typedef cxx14::reference_wrapper<Plain> c_rw_plain;
typedef std::reference_wrapper<Plain> s_rw_plain;

typedef decltype(cxx14::mem_fn(&Sample::f0)) c_mf0;
typedef decltype(std::mem_fn(&Sample::f0)) s_mf0;
typedef decltype(cxx14::mem_fn(&Sample::vf0)) c_mf0v;
typedef decltype(std::mem_fn(&Sample::vf0)) s_mf0v;
typedef decltype(cxx14::mem_fn(&Sample::cvf0)) c_mf0cv;
typedef decltype(std::mem_fn(&Sample::cvf0)) s_mf0cv;
typedef decltype(cxx14::mem_fn(&Sample::f1)) c_mf1;
typedef decltype(std::mem_fn(&Sample::f1)) s_mf1;
typedef decltype(cxx14::mem_fn(&Sample::cf1)) c_mf1c;
typedef decltype(std::mem_fn(&Sample::cf1)) s_mf1c;
typedef decltype(cxx14::mem_fn(&Sample::vf1)) c_mf1v;
typedef decltype(std::mem_fn(&Sample::vf1)) s_mf1v;
typedef decltype(cxx14::mem_fn(&Sample::f2)) c_mf2;
typedef decltype(std::mem_fn(&Sample::f2)) s_mf2;
typedef decltype(cxx14::mem_fn(&Sample::f3)) c_mf3;
typedef decltype(std::mem_fn(&Sample::f3)) s_mf3;
typedef decltype(cxx14::mem_fn(&Sample::v0)) c_mf0_void;
typedef decltype(std::mem_fn(&Sample::v0)) s_mf0_void;
typedef decltype(cxx14::mem_fn(&Sample::v1)) c_mf1_void;
typedef decltype(std::mem_fn(&Sample::v1)) s_mf1_void;
typedef decltype(cxx14::mem_fn(&Sample::r0)) c_mf0_ref;
typedef decltype(std::mem_fn(&Sample::r0)) s_mf0_ref;

typedef cxx14::less<int> c_less_i;
typedef std::less<int> s_less_i;
typedef cxx14::less<void> c_less_v;
typedef std::less<void> s_less_v;
typedef cxx14::greater<int> c_greater_i;
typedef std::greater<int> s_greater_i;
typedef cxx14::greater<void> c_greater_v;
typedef std::greater<void> s_greater_v;
typedef cxx14::equal_to<int> c_eq_i;
typedef std::equal_to<int> s_eq_i;
typedef cxx14::equal_to<void> c_eq_v;
typedef std::equal_to<void> s_eq_v;
typedef cxx14::not_equal_to<int> c_ne_i;
typedef std::not_equal_to<int> s_ne_i;
typedef cxx14::not_equal_to<void> c_ne_v;
typedef std::not_equal_to<void> s_ne_v;
typedef cxx14::less_equal<int> c_le_i;
typedef std::less_equal<int> s_le_i;
typedef cxx14::less_equal<void> c_le_v;
typedef std::less_equal<void> s_le_v;
typedef cxx14::greater_equal<int> c_ge_i;
typedef std::greater_equal<int> s_ge_i;
typedef cxx14::greater_equal<void> c_ge_v;
typedef std::greater_equal<void> s_ge_v;
typedef cxx14::logical_and<int> c_la_i;
typedef std::logical_and<int> s_la_i;
typedef cxx14::logical_and<void> c_la_v;
typedef std::logical_and<void> s_la_v;
typedef cxx14::logical_or<int> c_lo_i;
typedef std::logical_or<int> s_lo_i;
typedef cxx14::logical_or<void> c_lo_v;
typedef std::logical_or<void> s_lo_v;
typedef cxx14::logical_not<int> c_ln_i;
typedef std::logical_not<int> s_ln_i;
typedef cxx14::logical_not<void> c_ln_v;
typedef std::logical_not<void> s_ln_v;

typedef cxx14::plus<int> c_plus_i;
typedef std::plus<int> s_plus_i;
typedef cxx14::minus<int> c_minus_i;
typedef std::minus<int> s_minus_i;
typedef cxx14::multiplies<int> c_mul_i;
typedef std::multiplies<int> s_mul_i;
typedef cxx14::divides<int> c_div_i;
typedef std::divides<int> s_div_i;
typedef cxx14::modulus<int> c_mod_i;
typedef std::modulus<int> s_mod_i;
typedef cxx14::negate<int> c_neg_i;
typedef std::negate<int> s_neg_i;
typedef cxx14::bit_and<int> c_ba_i;
typedef std::bit_and<int> s_ba_i;
typedef cxx14::bit_or<int> c_bo_i;
typedef std::bit_or<int> s_bo_i;
typedef cxx14::bit_xor<int> c_bx_i;
typedef std::bit_xor<int> s_bx_i;
typedef cxx14::bit_not<int> c_bn_i;
typedef std::bit_not<int> s_bn_i;

typedef decltype(cxx14::bind(cxx14::plus<int>(), 1, 2)) c_bind_obj;
typedef decltype(std::bind(std::plus<int>(), 1, 2)) s_bind_obj;
typedef decltype(cxx14::bind<int>(cxx14::plus<int>(), 1, 2)) c_bind_res_obj;
typedef cxx14::reference_wrapper<int Sample::*> c_rw_pmd;
typedef std::reference_wrapper<int Sample::*> s_rw_pmd;
typedef decltype(cxx14::mem_fn(&Sample::data)) c_mf_pmd;
typedef decltype(std::mem_fn(&Sample::data)) s_mf_pmd;
TEST(FunctionalCxx14TypeMemberAttrs, FunctionMemberTypedefsMatchStd)
{
typedef cxx14::function<int(int, long)>::first_argument_type arg1_t;
  typedef cxx14::function<int(int, long)>::second_argument_type arg2_t;
  typedef cxx14::function<int(int, long)>::result_type res_t;
  c_fn2 f(&add_pair);
  arg1_t a = 20;
  arg2_t b = 22;
  res_t r = f(a, b);
  EXPECT_EQ(r, 42);
}

TEST(FunctionalCxx14TypeMemberAttrs, ReferenceWrapperMemberTypedefsMatchStd)
{
NestedAll nested = NestedAll();
  cxx14::reference_wrapper<NestedAll> wrapped(nested);
  EXPECT_EQ(&wrapped.get(), &nested);
  typedef cxx14::reference_wrapper<NestedAll>::result_type nested_res_t;
  nested_res_t result = 7;
  EXPECT_EQ(7, result);
  int value = 5;
  cxx14::reference_wrapper<int> wrapped_value(value);
  wrapped_value.get() = 6;
  EXPECT_EQ(6, value);
}

TEST(FunctionalCxx14TypeMemberAttrs, MemFnMemberTypedefsMatchStd)
{
Sample s;
  s.data = 5;
  const Sample* ps = &s;
  c_mf0 mf0 = cxx14::mem_fn(&Sample::f0);
  EXPECT_EQ(mf0(ps), 0);
  c_mf1 mf1 = cxx14::mem_fn(&Sample::f1);
  EXPECT_EQ(mf1(&s, 9), 9);
  c_mf2 mf2 = cxx14::mem_fn(&Sample::f2);
  EXPECT_EQ(mf2(&s, 3, 4L), 7);
}

TEST(FunctionalCxx14TypeMemberAttrs, PlaceholderAndTransparentAttributes)
{
cxx14::less<> l;
  cxx14::greater<> g;
  cxx14::logical_and<> la;
  EXPECT_TRUE(l(1, 2));
  EXPECT_TRUE(g(2, 1));
  EXPECT_TRUE(la(true, true));
  EXPECT_FALSE(la(true, false));

  cxx14::plus<int> p;
  EXPECT_EQ(p(2, 3), 5);
  typedef cxx14::bit_not<int>::argument_type bn_arg_t;
  typedef cxx14::bit_not<int>::result_type bn_res_t;
cxx14::bit_not<int> bn;
  EXPECT_EQ(bn(0), ~0);
}

TEST(FunctionalCxx14TypeMemberAttrs, KnownBoundariesLocked)
{
  int Sample::*pmd = &Sample::data;
  c_rw_pmd rw(pmd);
Sample s;
  s.data = 11;
  EXPECT_EQ(pmd, rw.get());
  c_mf_pmd mf = cxx14::mem_fn(&Sample::data);
  EXPECT_EQ(mf(&s), 11);
  s.*rw.get() = 12;
  EXPECT_EQ(12, mf(&s));
}
