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

template <typename...>
struct make_void
{
  typedef void type;
};

template <typename T, typename = void>
struct has_result_type : std::false_type
{
};

template <typename T>
struct has_result_type<T, typename make_void<typename T::result_type>::type>
    : std::true_type
{
};

template <typename T, typename = void>
struct has_argument_type : std::false_type
{
};

template <typename T>
struct has_argument_type<T, typename make_void<typename T::argument_type>::type>
    : std::true_type
{
};

template <typename T, typename = void>
struct has_first_argument_type : std::false_type
{
};

template <typename T>
struct has_first_argument_type<
    T, typename make_void<typename T::first_argument_type>::type>
    : std::true_type
{
};

template <typename T, typename = void>
struct has_second_argument_type : std::false_type
{
};

template <typename T>
struct has_second_argument_type<
    T, typename make_void<typename T::second_argument_type>::type>
    : std::true_type
{
};

template <typename T, typename = void>
struct has_is_transparent : std::false_type
{
};

template <typename T>
struct has_is_transparent<
    T, typename make_void<typename T::is_transparent>::type>
    : std::true_type
{
};

template <typename T, bool = has_result_type<T>::value>
struct result_type_or_void
{
  typedef void type;
};

template <typename T>
struct result_type_or_void<T, true>
{
  typedef typename T::result_type type;
};

template <typename T, bool = has_argument_type<T>::value>
struct argument_type_or_void
{
  typedef void type;
};

template <typename T>
struct argument_type_or_void<T, true>
{
  typedef typename T::argument_type type;
};

template <typename T, bool = has_first_argument_type<T>::value>
struct first_argument_type_or_void
{
  typedef void type;
};

template <typename T>
struct first_argument_type_or_void<T, true>
{
  typedef typename T::first_argument_type type;
};

template <typename T, bool = has_second_argument_type<T>::value>
struct second_argument_type_or_void
{
  typedef void type;
};

template <typename T>
struct second_argument_type_or_void<T, true>
{
  typedef typename T::second_argument_type type;
};

template <typename C, typename S>
struct member_typedefs_match
    : std::integral_constant<
          bool,
          has_result_type<C>::value == has_result_type<S>::value &&
              has_argument_type<C>::value == has_argument_type<S>::value &&
              has_first_argument_type<C>::value ==
                  has_first_argument_type<S>::value &&
              has_second_argument_type<C>::value ==
                  has_second_argument_type<S>::value &&
              std::is_same<typename result_type_or_void<C>::type,
                           typename result_type_or_void<S>::type>::value &&
              std::is_same<typename argument_type_or_void<C>::type,
                           typename argument_type_or_void<S>::type>::value &&
              std::is_same<typename first_argument_type_or_void<C>::type,
                           typename first_argument_type_or_void<S>::type>::value &&
              std::is_same<typename second_argument_type_or_void<C>::type,
                           typename second_argument_type_or_void<S>::type>::value>
{
};

template <typename C, typename S>
struct functor_attributes_match
    : std::integral_constant<
          bool, member_typedefs_match<C, S>::value &&
                    has_is_transparent<C>::value ==
                        has_is_transparent<S>::value>
{
};

template <typename W, bool HasR, typename R, bool HasA, typename A,
          bool HasF, typename F, bool HasS, typename S>
struct rw_typedefs_are
    : std::integral_constant<
          bool,
          has_result_type<W>::value == HasR &&
              std::is_same<typename result_type_or_void<W>::type, R>::value &&
              has_argument_type<W>::value == HasA &&
              std::is_same<typename argument_type_or_void<W>::type, A>::value &&
              has_first_argument_type<W>::value == HasF &&
              std::is_same<typename first_argument_type_or_void<W>::type, F>::value &&
              has_second_argument_type<W>::value == HasS &&
              std::is_same<typename second_argument_type_or_void<W>::type, S>::value>
{
};

#define CXX14_CHECK_TYPEDEFS(C, S)                                         \
  static_assert(member_typedefs_match<C, S>::value,                        \
                #C " 成员 typedef 与 std 对拍不一致（1.1.10 P0 锁定）")

#define CXX14_CHECK_FUNCTOR(C, S)                                          \
  static_assert(functor_attributes_match<C, S>::value,                     \
                #C " 成员 typedef/is_transparent 与 std 对拍不一致")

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

struct NestedFunctionShape
{
  typedef int result_type;
  typedef short argument_type;
  typedef long first_argument_type;
  typedef unsigned second_argument_type;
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

CXX14_CHECK_TYPEDEFS(c_fn0, s_fn0);
CXX14_CHECK_TYPEDEFS(c_fn1, s_fn1);
CXX14_CHECK_TYPEDEFS(c_fn2, s_fn2);
CXX14_CHECK_TYPEDEFS(c_fn3, s_fn3);
CXX14_CHECK_TYPEDEFS(c_fn_ref, s_fn_ref);
CXX14_CHECK_TYPEDEFS(c_fn_void, s_fn_void);
CXX14_CHECK_TYPEDEFS(c_fn_refarg, s_fn_refarg);

static_assert(std::is_same<cxx14::function<int(int)>::argument_type, int>::value,
              "1 元 function::argument_type 必须为 T1");
static_assert(
    std::is_same<cxx14::function<int(int, long)>::first_argument_type, int>::value,
    "2 元 function::first_argument_type 必须为 T1");
static_assert(
    std::is_same<cxx14::function<int(int, long)>::second_argument_type, long>::value,
    "2 元 function::second_argument_type 必须为 T2");
static_assert(std::is_same<cxx14::function<void()>::result_type, void>::value,
              "0 元 function::result_type 必须为 R（void）");
static_assert(std::is_same<cxx14::function<int&(int&)>::result_type, int&>::value,
              "引用返回类型 result_type 必须保持引用");
static_assert(std::is_same<cxx14::function<int&(int&)>::argument_type, int&>::value,
              "引用形参 argument_type 必须保持引用");
static_assert(!has_argument_type<cxx14::function<void()> >::value,
              "0 元 function 不得暴露 argument_type");
static_assert(!has_first_argument_type<cxx14::function<int(int, long, short)> >::value,
              "3 元 function 不得暴露 first_argument_type");
static_assert(!has_second_argument_type<cxx14::function<int(int)> >::value,
              "1 元 function 不得暴露 second_argument_type");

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

static_assert(rw_typedefs_are<c_rw_f1, true, int, true, int,
                              false, void, false, void>::value,
              "reference_wrapper<int(int)> typedefs 按 GCC 6.4");
static_assert(rw_typedefs_are<c_rw_f2, true, int, false, void,
                              true, int, true, long>::value,
              "reference_wrapper<int(int,long)> typedefs 按 GCC 6.4");
static_assert(rw_typedefs_are<c_rw_f3, true, int, false, void,
                              false, void, false, void>::value,
              "reference_wrapper<int(int,long,short)> 仅 result_type（GCC 6.4）");
static_assert(rw_typedefs_are<c_rw_fp1, true, int, true, int,
                              false, void, false, void>::value,
              "reference_wrapper<int(*)(int)> typedefs 按 GCC 6.4");
static_assert(rw_typedefs_are<c_rw_fp2, true, int, false, void,
                              true, int, true, long>::value,
              "reference_wrapper<int(*)(int,long)> typedefs 按 GCC 6.4");
static_assert(rw_typedefs_are<c_rw_fp0, true, int, false, void,
                              false, void, false, void>::value,
              "reference_wrapper<int(*)()> 仅 result_type（GCC 6.4）");
static_assert(rw_typedefs_are<c_rw_pmf0c, true, int, true, const Sample*,
                              false, void, false, void>::value,
              "reference_wrapper<int(Sample::*)() const> typedefs 按 GCC 6.4");
static_assert(rw_typedefs_are<c_rw_pmf0, true, int, true, Sample*,
                              false, void, false, void>::value,
              "reference_wrapper<int(Sample::*)()> typedefs 按 GCC 6.4");
static_assert(rw_typedefs_are<c_rw_pmf1, true, int, false, void,
                              true, Sample*, true, int>::value,
              "reference_wrapper<int(Sample::*)(int)> typedefs 按 GCC 6.4");
static_assert(rw_typedefs_are<c_rw_pmf2, true, int, false, void,
                              false, void, false, void>::value,
              "reference_wrapper<int(Sample::*)(int,long)> 仅 result_type（GCC 6.4）");
static_assert(rw_typedefs_are<c_rw_nested_all, true, int, true, short,
                              true, long, true, unsigned>::value,
              "reference_wrapper<NestedAll> 按 GCC 6.4 透出 4 个 typedef");
static_assert(rw_typedefs_are<c_rw_nested_arg, false, void, true, short,
                              false, void, false, void>::value,
              "reference_wrapper<NestedArgumentOnly> 仅 argument_type（GCC 6.4）");
static_assert(rw_typedefs_are<c_rw_nested_first, false, void, false, void,
                              false, void, false, void>::value,
              "reference_wrapper<NestedFirstOnly> 无 typedef（缺 second）");
static_assert(rw_typedefs_are<c_rw_nested_second, false, void, false, void,
                              false, void, false, void>::value,
              "reference_wrapper<NestedSecondOnly> 无 typedef（缺 first）");
static_assert(rw_typedefs_are<c_rw_nested_rt, true, int, false, void,
                              false, void, false, void>::value,
              "reference_wrapper<NestedResultOnly> 仅 result_type（GCC 6.4）");
static_assert(rw_typedefs_are<c_rw_plain, false, void, false, void,
                              false, void, false, void>::value,
              "reference_wrapper<Plain> 无 typedef（GCC 6.4）");

static_assert(std::is_same<cxx14::reference_wrapper<int>::type, int>::value,
              "reference_wrapper<int>::type 必须为 int");
static_assert(
    std::is_same<cxx14::reference_wrapper<const int>::type, const int>::value,
    "reference_wrapper<const int>::type 必须为 const int");
static_assert(
    std::is_same<cxx14::reference_wrapper<int(int)>::type, int(int)>::value,
    "reference_wrapper<int(int)>::type 必须为函数类型 int(int)");
static_assert(
    std::is_same<cxx14::reference_wrapper<NestedAll>::type, NestedAll>::value,
    "reference_wrapper<T>::type 必须为 T，不被 T::type 遮蔽");
static_assert(std::is_same<cxx14::reference_wrapper<int(int)>::result_type, int>::value,
              "reference_wrapper<int(int)>::result_type");
static_assert(std::is_same<cxx14::reference_wrapper<int(int)>::argument_type, int>::value,
              "reference_wrapper<int(int)>::argument_type");
static_assert(
    std::is_same<cxx14::reference_wrapper<int(int, long)>::first_argument_type, int>::value,
    "reference_wrapper 二元函数 first_argument_type");
static_assert(
    std::is_same<cxx14::reference_wrapper<int(int, long)>::second_argument_type, long>::value,
    "reference_wrapper 二元函数 second_argument_type");
static_assert(
    std::is_same<cxx14::reference_wrapper<int(Sample::*)(int)>::first_argument_type,
                 Sample*>::value,
    "reference_wrapper 1 元成员函数 first_argument_type = C*");
static_assert(
    std::is_same<cxx14::reference_wrapper<int(Sample::*)(int)>::result_type, int>::value,
    "reference_wrapper 1 元成员函数 result_type = R");
static_assert(
    has_argument_type<cxx14::reference_wrapper<NestedAll> >::value &&
        !has_first_argument_type<cxx14::reference_wrapper<NestedFirstOnly> >::value,
    "类嵌套 typedef 检测须成对约束（first/second 同时存在才暴露）");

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

CXX14_CHECK_TYPEDEFS(c_mf0, s_mf0);
CXX14_CHECK_TYPEDEFS(c_mf0v, s_mf0v);
CXX14_CHECK_TYPEDEFS(c_mf0cv, s_mf0cv);
CXX14_CHECK_TYPEDEFS(c_mf1, s_mf1);
CXX14_CHECK_TYPEDEFS(c_mf1c, s_mf1c);
CXX14_CHECK_TYPEDEFS(c_mf1v, s_mf1v);
CXX14_CHECK_TYPEDEFS(c_mf2, s_mf2);
CXX14_CHECK_TYPEDEFS(c_mf3, s_mf3);
CXX14_CHECK_TYPEDEFS(c_mf0_void, s_mf0_void);
CXX14_CHECK_TYPEDEFS(c_mf1_void, s_mf1_void);
CXX14_CHECK_TYPEDEFS(c_mf0_ref, s_mf0_ref);

static_assert(std::is_same<c_mf0::argument_type, const Sample*>::value,
              "mem_fn(0 元 const PMF)::argument_type 必须为 const C*");
static_assert(std::is_same<c_mf0::result_type, int>::value,
              "mem_fn(0 元 PMF)::result_type 必须为 R");
static_assert(std::is_same<c_mf1::first_argument_type, Sample*>::value,
              "mem_fn(1 元 PMF)::first_argument_type 必须为 C*");
static_assert(std::is_same<c_mf1::second_argument_type, int>::value,
              "mem_fn(1 元 PMF)::second_argument_type 必须为 T1");
static_assert(std::is_same<c_mf1c::first_argument_type, const Sample*>::value,
              "mem_fn(const PMF)::first_argument_type 必须为 const C*");
static_assert(!has_argument_type<c_mf1>::value,
              "mem_fn(1 元 PMF) 不得暴露 argument_type");
static_assert(!has_first_argument_type<c_mf2>::value,
              "mem_fn(2 元 PMF) 无 first_argument_type（GCC 6.4 仅 1/2 总元数分派）");
static_assert(std::is_same<c_mf0_void::result_type, void>::value &&
                  std::is_same<c_mf0_void::argument_type, const Sample*>::value,
              "mem_fn(0 元 void 返回 PMF) result_type=void、argument_type=cv C*");
static_assert(std::is_same<c_mf1_void::result_type, void>::value &&
                  std::is_same<c_mf1_void::first_argument_type, Sample*>::value &&
                  std::is_same<c_mf1_void::second_argument_type, int>::value,
              "mem_fn(1 元 void 返回 PMF) result_type=void、first/second 仍暴露");
static_assert(std::is_same<c_mf0_ref::result_type, int&>::value,
              "mem_fn(引用返回 PMF)::result_type 必须保持引用");

static_assert(std::is_same<cxx14::less<>, cxx14::less<void> >::value,
              "less<> 默认实参必须为 void");
static_assert(std::is_same<cxx14::greater<>, cxx14::greater<void> >::value,
              "greater<> 默认实参必须为 void");
static_assert(std::is_same<cxx14::equal_to<>, cxx14::equal_to<void> >::value,
              "equal_to<> 默认实参必须为 void");
static_assert(std::is_same<cxx14::not_equal_to<>, cxx14::not_equal_to<void> >::value,
              "not_equal_to<> 默认实参必须为 void");
static_assert(std::is_same<cxx14::less_equal<>, cxx14::less_equal<void> >::value,
              "less_equal<> 默认实参必须为 void");
static_assert(std::is_same<cxx14::greater_equal<>, cxx14::greater_equal<void> >::value,
              "greater_equal<> 默认实参必须为 void");
static_assert(std::is_same<cxx14::logical_and<>, cxx14::logical_and<void> >::value,
              "logical_and<> 默认实参必须为 void");
static_assert(std::is_same<cxx14::logical_or<>, cxx14::logical_or<void> >::value,
              "logical_or<> 默认实参必须为 void");
static_assert(std::is_same<cxx14::logical_not<>, cxx14::logical_not<void> >::value,
              "logical_not<> 默认实参必须为 void");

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

CXX14_CHECK_FUNCTOR(c_less_i, s_less_i);
CXX14_CHECK_FUNCTOR(c_less_v, s_less_v);
CXX14_CHECK_FUNCTOR(c_greater_i, s_greater_i);
CXX14_CHECK_FUNCTOR(c_greater_v, s_greater_v);
CXX14_CHECK_FUNCTOR(c_eq_i, s_eq_i);
CXX14_CHECK_FUNCTOR(c_eq_v, s_eq_v);
CXX14_CHECK_FUNCTOR(c_ne_i, s_ne_i);
CXX14_CHECK_FUNCTOR(c_ne_v, s_ne_v);
CXX14_CHECK_FUNCTOR(c_le_i, s_le_i);
CXX14_CHECK_FUNCTOR(c_le_v, s_le_v);
CXX14_CHECK_FUNCTOR(c_ge_i, s_ge_i);
CXX14_CHECK_FUNCTOR(c_ge_v, s_ge_v);
CXX14_CHECK_FUNCTOR(c_la_i, s_la_i);
CXX14_CHECK_FUNCTOR(c_la_v, s_la_v);
CXX14_CHECK_FUNCTOR(c_lo_i, s_lo_i);
CXX14_CHECK_FUNCTOR(c_lo_v, s_lo_v);
CXX14_CHECK_FUNCTOR(c_ln_i, s_ln_i);
CXX14_CHECK_FUNCTOR(c_ln_v, s_ln_v);

static_assert(has_is_transparent<cxx14::less<> >::value,
              "less<void> 必须暴露 is_transparent");
static_assert(has_is_transparent<cxx14::greater<> >::value,
              "greater<void> 必须暴露 is_transparent");
static_assert(has_is_transparent<cxx14::logical_and<> >::value,
              "logical_and<void> 必须暴露 is_transparent");
static_assert(!has_result_type<cxx14::less<void> >::value &&
                  !has_argument_type<cxx14::less<void> >::value &&
                  !has_first_argument_type<cxx14::less<void> >::value,
              "透明特化只暴露 is_transparent，不带 result/first/second 别名");
static_assert(!has_is_transparent<cxx14::less<int> >::value,
              "非透明 less<int> 不得暴露 is_transparent");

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

CXX14_CHECK_FUNCTOR(c_plus_i, s_plus_i);
CXX14_CHECK_FUNCTOR(c_minus_i, s_minus_i);
CXX14_CHECK_FUNCTOR(c_mul_i, s_mul_i);
CXX14_CHECK_FUNCTOR(c_div_i, s_div_i);
CXX14_CHECK_FUNCTOR(c_mod_i, s_mod_i);
CXX14_CHECK_FUNCTOR(c_neg_i, s_neg_i);
CXX14_CHECK_FUNCTOR(c_ba_i, s_ba_i);
CXX14_CHECK_FUNCTOR(c_bo_i, s_bo_i);
CXX14_CHECK_FUNCTOR(c_bx_i, s_bx_i);
CXX14_CHECK_FUNCTOR(c_bn_i, s_bn_i);

static_assert(has_is_transparent<std::plus<void> >::value,
              "std C++14 有透明 arithmetic 特化（对拍基准）");
static_assert(has_is_transparent<std::bit_and<void> >::value,
              "std C++14 有透明 bitwise 特化（对拍基准）");
static_assert(has_is_transparent<std::negate<void> >::value,
              "std C++14 有透明 negate 特化（对拍基准）");

static_assert(std::is_same<cxx14::identity<int>::argument_type, int>::value &&
                  std::is_same<cxx14::identity<int>::result_type, int>::value,
              "identity<T> 成员别名");

static_assert(cxx14::is_placeholder<cxx14::_Placeholder<1> >::value == 1,
              "_Placeholder<1> 是 1 号占位符");
static_assert(cxx14::is_placeholder<cxx14::_Placeholder<29> >::value == 29,
              "_Placeholder<29> 是 29 号占位符");
static_assert(cxx14::is_placeholder<const cxx14::_Placeholder<7> >::value == 7,
              "const _Placeholder<7> 是 7 号占位符");
static_assert(cxx14::is_placeholder<volatile cxx14::_Placeholder<7> >::value == 0,
              "volatile _Placeholder 不匹配 GCC 6.4 is_placeholder 特化");
static_assert(cxx14::is_placeholder<const volatile cxx14::_Placeholder<7> >::value == 0,
              "const volatile _Placeholder 不匹配 is_placeholder 特化");
static_assert(cxx14::is_placeholder<int>::value == 0 &&
                  cxx14::is_placeholder<cxx14::reference_wrapper<int> >::value == 0,
              "非占位符类型 is_placeholder = 0");
static_assert(cxx14::is_placeholder<decltype(cxx14::placeholders::_1)>::value == 1,
              "placeholders::_1 的声明类型（const _Placeholder<1>）是占位符");
static_assert(cxx14::is_placeholder<decltype(cxx14::placeholders::_29)>::value == 29,
              "placeholders::_29 是 29 号占位符");
static_assert(cxx14::is_placeholder<const cxx14::_Placeholder<3> >::value ==
                  std::is_placeholder<decltype(std::placeholders::_3)>::value,
              "const _Placeholder 形态数值与 std::placeholders::_3 一致");

typedef decltype(cxx14::bind(cxx14::plus<int>(), 1, 2)) c_bind_obj;
typedef decltype(std::bind(std::plus<int>(), 1, 2)) s_bind_obj;
typedef decltype(cxx14::bind<int>(cxx14::plus<int>(), 1, 2)) c_bind_res_obj;
static_assert(cxx14::is_bind_expression<c_bind_obj>::value,
              "bind 结果 is_bind_expression = 1");
static_assert(cxx14::is_bind_expression<const c_bind_obj>::value &&
                  cxx14::is_bind_expression<volatile c_bind_obj>::value &&
                  cxx14::is_bind_expression<const volatile c_bind_obj>::value,
              "bind 结果 cv 四态均 is_bind_expression = 1");
static_assert(cxx14::is_bind_expression<c_bind_res_obj>::value &&
                  cxx14::is_bind_expression<const c_bind_res_obj>::value &&
                  cxx14::is_bind_expression<volatile c_bind_res_obj>::value &&
                  cxx14::is_bind_expression<const volatile c_bind_res_obj>::value,
              "bind<R> 结果 cv 四态均 is_bind_expression = 1");
static_assert(!cxx14::is_bind_expression<int>::value &&
                  !cxx14::is_bind_expression<cxx14::reference_wrapper<int> >::value,
              "非 bind 类型 is_bind_expression = 0");
static_assert(cxx14::is_bind_expression<c_bind_obj>::value ==
                  std::is_bind_expression<s_bind_obj>::value,
              "is_bind_expression 对拍 std");

#define CXX14_CHECK_TRAIT(Trait, C, S)                                     \
  static_assert(Trait<C>::value == Trait<S>::value,                        \
                #Trait "<" #C "> 与 std 对拍不一致")

CXX14_CHECK_TRAIT(std::is_empty, cxx14::reference_wrapper<int>, std::reference_wrapper<int>);
CXX14_CHECK_TRAIT(std::is_trivially_copyable, cxx14::reference_wrapper<int>,
                  std::reference_wrapper<int>);
CXX14_CHECK_TRAIT(std::is_standard_layout, cxx14::reference_wrapper<int>,
                  std::reference_wrapper<int>);
CXX14_CHECK_TRAIT(std::is_literal_type, cxx14::reference_wrapper<int>,
                  std::reference_wrapper<int>);
CXX14_CHECK_TRAIT(std::is_nothrow_move_constructible, cxx14::reference_wrapper<int>,
                  std::reference_wrapper<int>);
CXX14_CHECK_TRAIT(std::is_nothrow_copy_constructible, cxx14::reference_wrapper<int>,
                  std::reference_wrapper<int>);
CXX14_CHECK_TRAIT(std::is_nothrow_move_assignable, cxx14::reference_wrapper<int>,
                  std::reference_wrapper<int>);
CXX14_CHECK_TRAIT(std::is_trivially_copyable, cxx14::reference_wrapper<int(int)>,
                  std::reference_wrapper<int(int)>);
CXX14_CHECK_TRAIT(std::is_standard_layout, cxx14::reference_wrapper<int(int)>,
                  std::reference_wrapper<int(int)>);

CXX14_CHECK_TRAIT(std::is_empty, c_less_i, s_less_i);
CXX14_CHECK_TRAIT(std::is_empty, c_less_v, s_less_v);
CXX14_CHECK_TRAIT(std::is_trivially_copyable, c_less_i, s_less_i);
CXX14_CHECK_TRAIT(std::is_trivially_copyable, c_less_v, s_less_v);
CXX14_CHECK_TRAIT(std::is_literal_type, c_less_i, s_less_i);
CXX14_CHECK_TRAIT(std::is_literal_type, c_less_v, s_less_v);
CXX14_CHECK_TRAIT(std::is_standard_layout, c_less_i, s_less_i);
CXX14_CHECK_TRAIT(std::is_standard_layout, c_plus_i, s_plus_i);
CXX14_CHECK_TRAIT(std::is_empty, c_plus_i, s_plus_i);
CXX14_CHECK_TRAIT(std::is_literal_type, c_bn_i, s_bn_i);

CXX14_CHECK_TRAIT(std::is_polymorphic, c_fn1, s_fn1);
CXX14_CHECK_TRAIT(std::is_empty, c_fn1, s_fn1);
CXX14_CHECK_TRAIT(std::is_copy_constructible, c_fn1, s_fn1);
CXX14_CHECK_TRAIT(std::is_move_constructible, c_fn1, s_fn1);
CXX14_CHECK_TRAIT(std::is_copy_assignable, c_fn1, s_fn1);
CXX14_CHECK_TRAIT(std::is_move_assignable, c_fn1, s_fn1);
CXX14_CHECK_TRAIT(std::is_trivially_copyable, c_fn2, s_fn2);
static_assert(!std::is_standard_layout<cxx14::function<int(int, long)> >::value,
              "function 非 standard layout（GCC 6.4 _Function_base 基类含数据）");

CXX14_CHECK_TRAIT(std::is_polymorphic, cxx14::bad_function_call, std::bad_function_call);
CXX14_CHECK_TRAIT(std::is_empty, cxx14::bad_function_call, std::bad_function_call);
CXX14_CHECK_TRAIT(std::is_nothrow_move_constructible, cxx14::bad_function_call,
                  std::bad_function_call);
CXX14_CHECK_TRAIT(std::is_nothrow_move_assignable, cxx14::bad_function_call,
                  std::bad_function_call);

static_assert(std::is_empty<cxx14::_Placeholder<1> >::value
                  && std::is_trivially_copyable<cxx14::_Placeholder<1> >::value
                  && std::is_literal_type<cxx14::_Placeholder<1> >::value
                  && std::is_standard_layout<cxx14::_Placeholder<1> >::value,
              "_Placeholder<1> 属性按 GCC 6.4：空/平凡可拷贝/literal/标准布局");
CXX14_CHECK_TRAIT(std::is_empty, cxx14::hash<int>, std::hash<int>);
CXX14_CHECK_TRAIT(std::is_trivially_copyable, cxx14::hash<int>, std::hash<int>);
CXX14_CHECK_TRAIT(std::is_literal_type, cxx14::hash<int>, std::hash<int>);

typedef cxx14::reference_wrapper<int Sample::*> c_rw_pmd;
typedef std::reference_wrapper<int Sample::*> s_rw_pmd;
typedef decltype(cxx14::mem_fn(&Sample::data)) c_mf_pmd;
typedef decltype(std::mem_fn(&Sample::data)) s_mf_pmd;
static_assert(has_result_type<c_rw_pmd>::value &&
                  std::is_same<c_rw_pmd::result_type, int&>::value,
              "B-65：本库 reference_wrapper<PMD> 暴露 result_type=R&（_Res&）");
static_assert(!has_result_type<s_rw_pmd>::value,
              "GCC 6.4/host std reference_wrapper<PMD> 无 result_type");
static_assert(has_result_type<c_mf_pmd>::value &&
                  std::is_same<c_mf_pmd::result_type, int&>::value,
              "B-65：本库 mem_fn(PMD) 结果暴露 result_type=R&");
static_assert(!has_result_type<s_mf_pmd>::value,
              "GCC 6.4/host std mem_fn(PMD) 结果对象无 result_type");
static_assert(!has_argument_type<c_rw_pmd>::value && !has_argument_type<c_mf_pmd>::value,
              "PMD 形态无 argument_type");

static_assert(!std::is_nothrow_move_constructible<cxx14::function<int(int)> >::value,
              "既有 B：function 移动构造非 noexcept（1.1.5 已登记）");
static_assert(std::is_nothrow_move_constructible<std::function<int(int)> >::value,
              "std::function 移动构造为 noexcept（对拍基准）");
static_assert(!std::is_nothrow_move_assignable<cxx14::function<int(int)> >::value,
              "既有 B：function 移动赋值非 noexcept（1.1.5 已登记）");

TEST(FunctionalCxx14TypeMemberAttrs, FunctionMemberTypedefsMatchStd)
{
  EXPECT_TRUE((member_typedefs_match<c_fn0, s_fn0>::value));
  EXPECT_TRUE((member_typedefs_match<c_fn1, s_fn1>::value));
  EXPECT_TRUE((member_typedefs_match<c_fn2, s_fn2>::value));
  EXPECT_TRUE((member_typedefs_match<c_fn3, s_fn3>::value));
  EXPECT_TRUE((member_typedefs_match<c_fn_ref, s_fn_ref>::value));
  EXPECT_TRUE((member_typedefs_match<c_fn_void, s_fn_void>::value));
  EXPECT_TRUE((member_typedefs_match<c_fn_refarg, s_fn_refarg>::value));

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
  EXPECT_TRUE((member_typedefs_match<c_rw_f1, s_rw_f1>::value));
  EXPECT_TRUE((member_typedefs_match<c_rw_f2, s_rw_f2>::value));
  EXPECT_TRUE((member_typedefs_match<c_rw_f3, s_rw_f3>::value));
  EXPECT_TRUE((member_typedefs_match<c_rw_fp1, s_rw_fp1>::value));
  EXPECT_TRUE((member_typedefs_match<c_rw_fp2, s_rw_fp2>::value));
  EXPECT_TRUE((member_typedefs_match<c_rw_pmf0, s_rw_pmf0>::value));
  EXPECT_TRUE((member_typedefs_match<c_rw_pmf1, s_rw_pmf1>::value));
  EXPECT_TRUE((member_typedefs_match<c_rw_pmf2, s_rw_pmf2>::value));
  EXPECT_TRUE((rw_typedefs_are<c_rw_nested_all, true, int, true, short,
                               true, long, true, unsigned>::value));
  EXPECT_TRUE((rw_typedefs_are<c_rw_plain, false, void, false, void,
                               false, void, false, void>::value));

  NestedAll nested = NestedAll();
  cxx14::reference_wrapper<NestedAll> wrapped(nested);
  EXPECT_EQ(&wrapped.get(), &nested);
  typedef cxx14::reference_wrapper<NestedAll>::result_type nested_res_t;
  EXPECT_TRUE((std::is_same<nested_res_t, int>::value));
}

TEST(FunctionalCxx14TypeMemberAttrs, MemFnMemberTypedefsMatchStd)
{
  EXPECT_TRUE((member_typedefs_match<c_mf0, s_mf0>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf0v, s_mf0v>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf0cv, s_mf0cv>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf1, s_mf1>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf1c, s_mf1c>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf1v, s_mf1v>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf2, s_mf2>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf3, s_mf3>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf0_void, s_mf0_void>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf1_void, s_mf1_void>::value));
  EXPECT_TRUE((member_typedefs_match<c_mf0_ref, s_mf0_ref>::value));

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
  EXPECT_EQ((cxx14::is_placeholder<cxx14::_Placeholder<2> >::value), 2);
  EXPECT_EQ((cxx14::is_placeholder<const cxx14::_Placeholder<2> >::value), 2);
  EXPECT_EQ((cxx14::is_placeholder<volatile cxx14::_Placeholder<2> >::value), 0);
  EXPECT_EQ((cxx14::is_placeholder<decltype(cxx14::placeholders::_1)>::value), 1);
  EXPECT_TRUE((cxx14::is_bind_expression<c_bind_obj>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<const volatile c_bind_obj>::value));
  EXPECT_FALSE((cxx14::is_bind_expression<int>::value));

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
  EXPECT_TRUE((std::is_same<bn_arg_t, int>::value));
  EXPECT_TRUE((std::is_same<bn_res_t, int>::value));
  cxx14::bit_not<int> bn;
  EXPECT_EQ(bn(0), ~0);
}

TEST(FunctionalCxx14TypeMemberAttrs, KnownBoundariesLocked)
{
  int Sample::*pmd = &Sample::data;
  c_rw_pmd rw(pmd);
  EXPECT_TRUE((std::is_same<c_rw_pmd::result_type, int&>::value));
  EXPECT_FALSE((has_result_type<s_rw_pmd>::value));
  Sample s;
  s.data = 11;
  c_mf_pmd mf = cxx14::mem_fn(&Sample::data);
  EXPECT_EQ(mf(&s), 11);

  EXPECT_FALSE((std::is_nothrow_move_constructible<cxx14::function<int(int)> >::value));
  EXPECT_TRUE((std::is_nothrow_move_constructible<std::function<int(int)> >::value));
}
