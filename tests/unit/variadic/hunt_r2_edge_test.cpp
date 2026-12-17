// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 探针 3：cv 表引用元素、8 元混合转发、深表 200、变换负向边界（文档化）
#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstdio>
#include <cstddef>

template <typename A, typename B> struct Same
{
  static const bool value = cxx14::is_same<A, B>::value;
};
template <typename A, typename B> const bool Same<A, B>::value;

typedef cxx14::typelist<int, cxx14::typelist<char, cxx14::null_type> > TL2;
typedef cxx14::typelist<int&, cxx14::null_type> RefTL;
typedef cxx14::typelist<const int, cxx14::typelist<volatile char, cxx14::null_type> > CVTL;

// 200 元深表
template <int N>
struct deep_builder {
  typedef cxx14::typelist<int, typename deep_builder<N - 1>::type> type;
};
template <>
struct deep_builder<0> { typedef cxx14::null_type type; };
typedef deep_builder<200>::type Deep200;

struct C { int x; };

// 8 元混合目标
struct Mix8 {
  int n;
  int a[8];
  Mix8(int& r, const int& c, const int (&arr)[3], int (*fp)(int),
       const volatile int& v, int C::* mp, const char* s, double d)
  : n(8)
  {
    a[0] = r; a[1] = c; a[2] = arr[0]; a[3] = fp(1); a[4] = v;
    a[5] = (int)(mp != 0); a[6] = (int)(s && s[0]); a[7] = (int)d;
  }
};
static int fx(int x) { return x + 1; }

TEST(HuntR2VariadicEdge, CvTableQueries) {
  // cv 表 + 引用元素：add_const<int&> 语义（C++98 经模板引入 cv 于引用应被忽略）
  EXPECT_TRUE((Same<cxx14::tuple_element<0, const RefTL>::type, int&>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<0, volatile RefTL>::type, int&>::value));
  // cv 表 + const 元素幂等
  EXPECT_TRUE((Same<cxx14::tuple_element<0, const CVTL>::type, const int>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<1, const CVTL>::type, const volatile char>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<1, volatile CVTL>::type, volatile char>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<1, const volatile CVTL>::type, const volatile char>::value));
  // cv 表 contains/index_of
  EXPECT_TRUE((!cxx14::contains<const CVTL, int>::value));
  EXPECT_TRUE((cxx14::contains<const CVTL, const int>::value));
  EXPECT_TRUE((cxx14::contains<volatile CVTL, volatile char>::value));
  EXPECT_TRUE((cxx14::index_of<const volatile CVTL, volatile char>::value == 1));
}

TEST(HuntR2VariadicEdge, Arity8Mixed) {
  int r = 3;
  const int c = 4;
  int arr[3] = {5, 6, 7};
  volatile int v = 8;
  int C::* mp = &C::x;
  Mix8* p = cxx14::variadic::construct<
      Mix8,
      CXX14_TYPELIST_8(int&, const int, int[3], int (*)(int), volatile int,
                       int C::*, const char*, double)>::apply(
      r, c, arr, fx, v, mp, "z", 9.5);
  EXPECT_TRUE(p->n == 8);
  EXPECT_TRUE(p->a[0] == 3 && p->a[1] == 4 && p->a[2] == 5 && p->a[3] == 2);
  EXPECT_TRUE(p->a[4] == 8 && p->a[5] == 1 && p->a[6] == 1 && p->a[7] == 9);
  delete p;

  // in_place 8 元
  union Storage { char b[sizeof(Mix8)]; long double a; } st;
  Mix8* q = cxx14::variadic::construct<
      Mix8,
      CXX14_TYPELIST_8(int&, const int, int[3], int (*)(int), volatile int,
                       int C::*, const char*, double)>::in_place(
      &st, r, c, arr, fx, v, mp, "z", 9.5);
  EXPECT_TRUE(q->n == 8 && q->a[7] == 9);
  q->~Mix8();

  // paramN 类型断言
  typedef cxx14::variadic::construct<
      Mix8,
      CXX14_TYPELIST_8(int&, const int, int[3], int (*)(int), volatile int,
                       int C::*, const char*, double)> C8;
  EXPECT_TRUE(C8::arity == 8);
  EXPECT_TRUE((Same<C8::param1, int&>::value));
  EXPECT_TRUE((Same<C8::param2, const int&>::value));
  EXPECT_TRUE((Same<C8::param3, const int (&)[3]>::value));
  EXPECT_TRUE((Same<C8::param4, int (*const&)(int)>::value));
  EXPECT_TRUE((Same<C8::param5, const volatile int&>::value));
  EXPECT_TRUE((Same<C8::param6, int C::* const&>::value));
  EXPECT_TRUE((Same<C8::param7, const char* const&>::value));
  EXPECT_TRUE((Same<C8::param8, const double&>::value));
}

TEST(HuntR2VariadicEdge, DeepTable200) {
  EXPECT_TRUE((cxx14::tuple_size<Deep200>::value == 200));
  EXPECT_TRUE((Same<cxx14::tuple_element<199, Deep200>::type, int>::value));
  EXPECT_TRUE((cxx14::index_of<Deep200, int>::value == 0));
  EXPECT_TRUE((cxx14::index_of<Deep200, double>::value == 200));
  EXPECT_TRUE((cxx14::contains<Deep200, int>::value));
  EXPECT_TRUE((!cxx14::contains<Deep200, double>::value));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::push_back<Deep200, char>::type>::value == 201));
  // 注：concat<Deep200,Deep200> 生成 400 元表，tuple_size 递归 400 层，超出
  // clang 3.8 默认 -ftemplate-depth=256（编译器限制，非库缺陷；-ftemplate-depth
  // 提升后可编译，见报告）。
}

