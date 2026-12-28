// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

namespace functional_regression_c602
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

struct Nullary
{
  long operator()() const { return 100; }
};

struct Unary
{
  long operator()(int __a) const { return __a + 1; }
};

struct Binary
{
  long operator()(int __a, int __b) const { return __a + __b; }
};

struct Ternary
{
  long operator()(int __a, int __b, int __c) const { return __a + __b + __c; }
};

struct Quaternary
{
  long operator()(int __a, int __b, int __c, int __d) const
  {
    return __a + __b + __c + __d;
  }
};

struct Quinary
{
  long operator()(int __a, int __b, int __c, int __d, int __e) const
  {
    return __a + __b + __c + __d + __e;
  }
};

struct Senary
{
  long operator()(int __a, int __b, int __c, int __d, int __e, int __f) const
  {
    return __a + __b + __c + __d + __e + __f;
  }
};

struct Septenary
{
  long operator()(int __a, int __b, int __c, int __d, int __e, int __f,
                  int __g) const
  {
    return __a + __b + __c + __d + __e + __f + __g;
  }
};

struct Octonary
{
  long operator()(int __a, int __b, int __c, int __d, int __e, int __f,
                  int __g, int __h) const
  {
    return __a + __b + __c + __d + __e + __f + __g + __h;
  }
};

struct VoidRecorder
{
  static int calls;
  static int total;

  void operator()(int __a) const
  {
    ++calls;
    total += __a;
  }
};

int VoidRecorder::calls = 0;
int VoidRecorder::total = 0;
}

TEST(FunctionalRegression, HuntR1C602ConstBindResultAllArities)
{
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  functional_regression_c602::Nullary f0;
  functional_regression_c602::Unary f1;
  functional_regression_c602::Binary f2;
  functional_regression_c602::Ternary f3;
  functional_regression_c602::Quaternary f4;
  functional_regression_c602::Quinary f5;
  functional_regression_c602::Senary f6;
  functional_regression_c602::Septenary f7;
  functional_regression_c602::Octonary f8;

  const cxx14::_Bind_result<long, functional_regression_c602::Nullary()> r0(f0);
  EXPECT_EQ(100L, r0());

  const cxx14::_Bind_result<long, functional_regression_c602::Unary(int)> r1(
      f1, a1);
  EXPECT_EQ(2L, r1(a1));

  const cxx14::_Bind_result<long,
                            functional_regression_c602::Binary(int, int)> r2(
      f2, a1, a2);
  EXPECT_EQ(3L, r2(a1, a2));

  const cxx14::_Bind_result<
      long, functional_regression_c602::Ternary(int, int, int)> r3(f3, a1, a2,
                                                                  a3);
  EXPECT_EQ(6L, r3(a1, a2, a3));

  const cxx14::_Bind_result<
      long, functional_regression_c602::Quaternary(int, int, int, int)> r4(
      f4, a1, a2, a3, a4);
  EXPECT_EQ(10L, r4(a1, a2, a3, a4));

  const cxx14::_Bind_result<
      long, functional_regression_c602::Quinary(int, int, int, int, int)> r5(
      f5, a1, a2, a3, a4, a5);
  EXPECT_EQ(15L, r5(a1, a2, a3, a4, a5));

  const cxx14::_Bind_result<
      long,
      functional_regression_c602::Senary(int, int, int, int, int, int)> r6(
      f6, a1, a2, a3, a4, a5, a6);
  EXPECT_EQ(21L, r6(a1, a2, a3, a4, a5, a6));

  const cxx14::_Bind_result<
      long,
      functional_regression_c602::Septenary(int, int, int, int, int, int, int)>
      r7(f7, a1, a2, a3, a4, a5, a6, a7);
  EXPECT_EQ(28L, r7(a1, a2, a3, a4, a5, a6, a7));

  const cxx14::_Bind_result<
      long, functional_regression_c602::Octonary(int, int, int, int, int, int,
                                                 int, int)> r8(f8, a1, a2, a3,
                                                               a4, a5, a6, a7,
                                                               a8);
  EXPECT_EQ(36L, r8(a1, a2, a3, a4, a5, a6, a7, a8));

  cxx14::_Bind_result<long, functional_regression_c602::Binary(int, int)> n2(
      f2, a1, a2);
  EXPECT_EQ(3L, n2(a1, a2));
}

TEST(FunctionalRegression, HuntR1C602ResultTypeAlias)
{
  typedef cxx14::_Bind_result<long,
                              functional_regression_c602::Binary(int, int)>
      bind_type;
  typedef cxx14::_Bind_result<
      void, functional_regression_c602::VoidRecorder(int)> void_bind_type;

  EXPECT_TRUE((functional_regression_c602::same_type<
                   long, bind_type::result_type>::value != 0));
  EXPECT_TRUE((functional_regression_c602::same_type<
                   void, void_bind_type::result_type>::value != 0));

  bind_type::result_type value = 3L;
  EXPECT_EQ(3L, value);

  typedef cxx14::_Bind_result<long, functional_regression_c602::Binary(int, int)>
      from_bind_type;
  EXPECT_TRUE((functional_regression_c602::same_type<
                   long, from_bind_type::result_type>::value != 0));
}

TEST(FunctionalRegression, HuntR1C602ConstCallOnBindResultObject)
{
  int a1 = 1;
  int a2 = 2;
  functional_regression_c602::Binary f2;

  const cxx14::_Bind_result<long,
                            functional_regression_c602::Binary(int, int)>
      bound = cxx14::bind<long>(f2, a1, a2);
  EXPECT_EQ(3L, bound(a1, a2));

  functional_regression_c602::Nullary f0;
  const cxx14::_Bind_result<long, functional_regression_c602::Nullary()>
      nullary_bound = cxx14::bind<long>(f0);
  EXPECT_EQ(100L, nullary_bound());

  functional_regression_c602::VoidRecorder::calls = 0;
  functional_regression_c602::VoidRecorder::total = 0;
  functional_regression_c602::VoidRecorder recorder;
  const cxx14::_Bind_result<
      void, functional_regression_c602::VoidRecorder(int)>
      void_bound = cxx14::bind<void>(recorder, a1);
  void_bound(a1);
  EXPECT_EQ(1, functional_regression_c602::VoidRecorder::calls);
  EXPECT_EQ(1, functional_regression_c602::VoidRecorder::total);
}
