// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

namespace
{

namespace ch = cxx14::chrono;

struct RepThrowCopy
{
  RepThrowCopy() throw() {}
  RepThrowCopy(const RepThrowCopy&) { throw 1; }
  RepThrowCopy& operator=(const RepThrowCopy&) { return *this; }
};

struct RepThrowAssign
{
  RepThrowAssign() throw() {}
  RepThrowAssign(const RepThrowAssign&) throw() {}
  RepThrowAssign& operator=(const RepThrowAssign&) { throw 1; }
};

typedef ch::duration<RepThrowCopy> DurThrowCopy;
typedef ch::duration<RepThrowAssign> DurThrowAssign;
typedef ch::time_point<ch::system_clock, ch::seconds> Tp;

}

TEST(ChronoNoexceptCxx98, MachineGeneratedTraitsAndB11)
{
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_constructible<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_assignable<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<ch::seconds>::value));

  EXPECT_FALSE(
      (cxx14::is_nothrow_default_constructible<ch::seconds>::value));

  EXPECT_FALSE((cxx14::is_nothrow_constructible<ch::seconds, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<ch::milliseconds,
                                                 ch::seconds>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<Tp, ch::seconds>::value));

  EXPECT_FALSE(
      (cxx14::is_nothrow_default_constructible<Tp>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<Tp>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_constructible<Tp>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<Tp>::value));

  EXPECT_TRUE(
      (cxx14::is_nothrow_default_constructible<ch::system_clock>::value));
  EXPECT_TRUE(
      (cxx14::is_nothrow_copy_constructible<ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<ch::system_clock>::value));
  EXPECT_TRUE(
      (cxx14::is_nothrow_default_constructible<ch::high_resolution_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<cxx14::ratio<1, 2> >::value));
}

TEST(ChronoNoexceptCxx98, SteadyClockTypeTraits)
{
  EXPECT_TRUE(
      (cxx14::is_nothrow_default_constructible<ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<ch::steady_clock>::value));
}

TEST(ChronoNoexceptCxx98, ThrowingRepresentationsAreHonest)
{
  EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<DurThrowCopy>::value));
  EXPECT_FALSE((cxx14::is_nothrow_move_constructible<DurThrowCopy>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<DurThrowCopy>::value));

  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<DurThrowAssign>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<DurThrowAssign>::value));
  EXPECT_FALSE((cxx14::is_nothrow_move_assignable<DurThrowAssign>::value));

  int caught = 0;
  try
  {
    DurThrowCopy a;
    DurThrowCopy b(a);
    (void)b;
  }
  catch (int)
  {
    ++caught;
  }
  try
  {
    DurThrowAssign a;
    DurThrowAssign b;
    a = b;
  }
  catch (int)
  {
    ++caught;
  }
  EXPECT_EQ(2, caught);
}
