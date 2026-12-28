// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

struct ProbePod
{
  int value;
};

typedef void PlainVoidFn();
typedef void ConstVoidFn() const;
typedef void VolatileVoidFn() volatile;
typedef void ConstVolatileVoidFn() const volatile;
typedef int PlainIntFn(int);
typedef int ConstIntFn(int) const;

typedef int Arg16Fn(int, int, int, int, int, int, int, int, int, int, int, int,
                    int, int, int, int);
typedef int ConstArg16Fn(int, int, int, int, int, int, int, int, int, int, int,
                         int, int, int, int, int) const;

}

TEST(TypeTraitsAbominableProbe, ConvertibleFromAbominableIsFalse)
{
  ttfix::static_check<!cxx14::is_convertible<ConstVoidFn, void (*)()>::value>();
  ttfix::static_check<!cxx14::is_convertible<VolatileVoidFn, void (*)()>::value>();
  ttfix::static_check<
      !cxx14::is_convertible<ConstVolatileVoidFn, void (*)()>::value>();
  ttfix::static_check<!cxx14::is_convertible<ConstVoidFn, int>::value>();
  ttfix::static_check<
      !cxx14::is_convertible<ConstVoidFn, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_convertible<ConstIntFn, int (*)(int)>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_convertible<PlainVoidFn, ConstVoidFn>::value>();

  EXPECT_FALSE((cxx14::is_convertible<ConstVoidFn, void (*)()>::value));
  EXPECT_FALSE((cxx14::is_convertible<ConstVoidFn, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<ConstIntFn, int (*)(int)>::value));
}

TEST(TypeTraitsAbominableProbe, MultiArgumentAbominableProbeBoundary)
{
  ttfix::static_check<
      !cxx14::is_convertible<ConstArg16Fn, int (*)(int, int, int, int, int, int,
                                                  int, int, int, int, int, int,
                                                  int, int, int, int)>::value>();
  ttfix::static_check<!cxx14::is_constructible<int, ConstArg16Fn>::value>();

  EXPECT_FALSE((cxx14::is_convertible<
                ConstArg16Fn, int (*)(int, int, int, int, int, int, int, int,
                                      int, int, int, int, int, int, int,
                                      int)>::value));
}

TEST(TypeTraitsAbominableProbe, ConstructibleWithAbominableOperandIsFalse)
{
  ttfix::static_check<!cxx14::is_constructible<ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_constructible<ConstVoidFn, int>::value>();
  ttfix::static_check<!cxx14::is_default_constructible<ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_constructible<int, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_constructible<int, VolatileVoidFn>::value>();
  ttfix::static_check<!cxx14::is_trivially_constructible<
      int, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_nothrow_constructible<
      int, ConstVoidFn>::value>();

  EXPECT_FALSE((cxx14::is_constructible<int, ConstVoidFn>::value));
  EXPECT_FALSE((cxx14::is_trivially_constructible<int, ConstVoidFn>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, ConstVoidFn>::value));
}

TEST(TypeTraitsAbominableProbe, AssignableWithAbominableOperandIsFalse)
{
  ttfix::static_check<!cxx14::is_assignable<int&, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_assignable<int&, VolatileVoidFn>::value>();
  ttfix::static_check<!cxx14::is_assignable<ConstVoidFn, int>::value>();
  ttfix::static_check<!cxx14::is_assignable<ConstVoidFn, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_trivially_assignable<
      int&, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_nothrow_assignable<
      int&, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_copy_assignable<ConstVoidFn>::value>();

  EXPECT_FALSE((cxx14::is_assignable<int&, ConstVoidFn>::value));
  EXPECT_FALSE((cxx14::is_trivially_assignable<int&, ConstVoidFn>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int&, ConstVoidFn>::value));
}

TEST(TypeTraitsAbominableProbe, TransformTraitsReturnAbominableUnchanged)
{
  ttfix::static_check<(cxx14::is_same<
                       cxx14::add_lvalue_reference<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::add_rvalue_reference<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::add_pointer<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::remove_pointer<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::decay<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<cxx14::is_function<ConstVoidFn>::value>();
  ttfix::static_check<cxx14::is_function<ConstVolatileVoidFn>::value>();

  EXPECT_TRUE((cxx14::is_same<
               cxx14::add_lvalue_reference<ConstVoidFn>::type,
               ConstVoidFn>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<VolatileVoidFn>::type,
                              VolatileVoidFn>::value));
}

TEST(TypeTraitsAbominableProbe, NonAbominableConversionsStillWork)
{
  ttfix::static_check<cxx14::is_convertible<PlainVoidFn, void (*)()>::value>();
  ttfix::static_check<cxx14::is_convertible<PlainIntFn, int (*)(int)>::value>();
  ttfix::static_check<cxx14::is_convertible<int, double>::value>();
  ttfix::static_check<cxx14::is_convertible<double, int>::value>();
  ttfix::static_check<!cxx14::is_convertible<const int*, void*>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, void (*)()>::value>();
  ttfix::static_check<cxx14::is_constructible<int, int>::value>();
  ttfix::static_check<cxx14::is_constructible<int, int>::value>();
  ttfix::static_check<cxx14::is_assignable<int&, int>::value>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::add_pointer<PlainVoidFn>::type,
                       void (*)()>::value)>();

  EXPECT_TRUE((cxx14::is_convertible<PlainVoidFn, void (*)()>::value));
  EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
  EXPECT_TRUE((cxx14::is_assignable<int&, int>::value));
}
