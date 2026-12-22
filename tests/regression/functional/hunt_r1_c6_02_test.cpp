// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/functional/hunt_r1_c6_02_test.cpp
//
// 回归：HUNT-R1-C6-02（bind<R> 结果 _Bind_result 缺 const operator() 与
// result_type）。
//
// 缺陷：9 个 _Bind_result 偏特化只有非 const operator()（契约 #30 承诺 0~8 元
// const 档），且无 `result_type`（契约 #29 与 std::result_of 风格下游依赖）。
// 修复：与 _Bind 的 const 档同构，补齐 0~8 元 const 转发重载与
// `typedef _Result result_type;`（内部绑定数据只读，const 版 const_cast 转发）。
//
// 回归锁：const 绑定对象在 0~8 全部元数可调用、result_type 存在且等于 R、
// bind<R> 返回的 const 对象可调用、R = void 的 const 调用合法。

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

// 0~8 元结果类型可转换的可调用体（bind<R> 的结果按 R 存储）。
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

// R = void：调用表达式合法、返回值丢弃；副作用可观察。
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
} // namespace functional_regression_c602

// REGRESSION: HUNT-R1-C6-02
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

  // 0~8 元：const 绑定对象必须可调用（修复前全部编译失败）。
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

  // 非 const 绑定对象语义不变（回归锁）。
  cxx14::_Bind_result<long, functional_regression_c602::Binary(int, int)> n2(
      f2, a1, a2);
  EXPECT_EQ(3L, n2(a1, a2));
}

// REGRESSION: HUNT-R1-C6-02
TEST(FunctionalRegression, HuntR1C602ResultTypeAlias)
{
  typedef cxx14::_Bind_result<long,
                              functional_regression_c602::Binary(int, int)>
      bind_type;
  typedef cxx14::_Bind_result<
      void, functional_regression_c602::VoidRecorder(int)> void_bind_type;

  // result_type 存在且等于显式结果类型 R（修复前编译失败）。
  EXPECT_TRUE((functional_regression_c602::same_type<
                   long, bind_type::result_type>::value != 0));
  EXPECT_TRUE((functional_regression_c602::same_type<
                   void, void_bind_type::result_type>::value != 0));

  bind_type::result_type value = 3L;
  EXPECT_EQ(3L, value);

  // bind<R> 返回类型同样带 result_type（契约 #29 的下游消费面）。
  typedef cxx14::_Bind_result<long, functional_regression_c602::Binary(int, int)>
      from_bind_type;
  EXPECT_TRUE((functional_regression_c602::same_type<
                   long, from_bind_type::result_type>::value != 0));
}

// REGRESSION: HUNT-R1-C6-02
TEST(FunctionalRegression, HuntR1C602ConstCallOnBindResultObject)
{
  int a1 = 1;
  int a2 = 2;
  functional_regression_c602::Binary f2;

  // bind<R> 的返回值存为 const 对象后必须可调用（修复前的典型失败形态）。
  const cxx14::_Bind_result<long,
                            functional_regression_c602::Binary(int, int)>
      bound = cxx14::bind<long>(f2, a1, a2);
  EXPECT_EQ(3L, bound(a1, a2));

  // 0 元同族。
  functional_regression_c602::Nullary f0;
  const cxx14::_Bind_result<long, functional_regression_c602::Nullary()>
      nullary_bound = cxx14::bind<long>(f0);
  EXPECT_EQ(100L, nullary_bound());

  // R = void：const 调用表达式合法，返回值丢弃，副作用可观察。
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
