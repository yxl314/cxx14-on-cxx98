// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <ctime>
#include <type_traits>

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

int g_copy_count = 0;
int g_move_count = 0;
int g_assign_copy_count = 0;
int g_assign_move_count = 0;

struct MoveThrow
{
  int v;
  MoveThrow(int x = 0) : v(x) {}
  MoveThrow(const MoveThrow& o) noexcept : v(o.v) { ++g_copy_count; }
  MoveThrow(MoveThrow&& o) noexcept(false) : v(o.v) { ++g_move_count; }
  MoveThrow& operator=(const MoveThrow& o) noexcept
  {
    v = o.v;
    ++g_assign_copy_count;
    return *this;
  }
  MoveThrow& operator=(MoveThrow&& o) noexcept(false)
  {
    v = o.v;
    ++g_assign_move_count;
    return *this;
  }
};

struct NoMove
{
  int v;
  NoMove(int x = 0) : v(x) {}
  NoMove(const NoMove& o) noexcept : v(o.v) {}
  NoMove(NoMove&&) = delete;
  NoMove& operator=(const NoMove& o) noexcept
  {
    v = o.v;
    return *this;
  }
  NoMove& operator=(NoMove&&) = delete;
};

struct MoveOnly
{
  int v;
  MoveOnly(int x = 0) : v(x) {}
  MoveOnly(const MoveOnly&) = delete;
  MoveOnly(MoveOnly&& o) noexcept : v(o.v) {}
  MoveOnly& operator=(const MoveOnly&) = delete;
  MoveOnly& operator=(MoveOnly&& o) noexcept
  {
    v = o.v;
    return *this;
  }
};

struct NothrowDefault
{
  int v;
  NothrowDefault() noexcept : v(0) {}
  NothrowDefault(const NothrowDefault& o) noexcept : v(o.v) {}
  NothrowDefault& operator=(const NothrowDefault& o) noexcept
  {
    v = o.v;
    return *this;
  }
};

typedef ch::duration<MoveThrow> CxxMoveThrowDur;
typedef sch::duration<MoveThrow> StdMoveThrowDur;
typedef ch::duration<NoMove> CxxNoMoveDur;
typedef sch::duration<NoMove> StdNoMoveDur;
typedef ch::duration<MoveOnly> CxxMoveOnlyDur;
typedef sch::duration<MoveOnly> StdMoveOnlyDur;
typedef ch::duration<NothrowDefault> CxxNothrowDefaultDur;
typedef sch::duration<NothrowDefault> StdNothrowDefaultDur;

}

TEST(ChronoNoexceptCxx14, ClockNoexceptTrue)
{
  EXPECT_TRUE(noexcept(ch::system_clock::now()));
  EXPECT_TRUE(noexcept(::std::chrono::system_clock::now()));

  const ch::system_clock::time_point cxx_now = ch::system_clock::now();
  EXPECT_TRUE(noexcept(ch::system_clock::to_time_t(cxx_now)));
  EXPECT_TRUE(noexcept(ch::system_clock::from_time_t(
      static_cast<::std::time_t>(0))));
  EXPECT_TRUE(noexcept(::std::chrono::system_clock::to_time_t(
      ::std::chrono::system_clock::now())));

  static_assert(::std::is_same<ch::high_resolution_clock,
                               ch::system_clock>::value,
                "high_resolution_clock must alias system_clock");
  EXPECT_TRUE(noexcept(ch::high_resolution_clock::now()));
}

TEST(ChronoNoexceptCxx14, SteadyClockNoexceptTrue)
{
  EXPECT_TRUE(noexcept(ch::steady_clock::now()));
  EXPECT_TRUE(noexcept(::std::chrono::steady_clock::now()));
}

TEST(ChronoNoexceptCxx14, DurationAndTimePointMatchReference)
{
  ch::seconds a(3);
  ch::seconds b(1);

  EXPECT_FALSE(noexcept(a.count()));

  EXPECT_FALSE(noexcept(a + b));
  EXPECT_FALSE(noexcept(a - b));
  EXPECT_FALSE(noexcept(a * 2));
  EXPECT_FALSE(noexcept(a / 2));
  EXPECT_FALSE(noexcept(a % b));
  EXPECT_FALSE(noexcept(++a));
  EXPECT_FALSE(noexcept(a += b));
  EXPECT_FALSE(noexcept(a -= b));

  EXPECT_FALSE(noexcept(ch::seconds(3)));
  EXPECT_FALSE(noexcept(ch::duration_cast<ch::milliseconds>(a)));
  EXPECT_FALSE(noexcept(ch::duration<double>(a)));

  ch::system_clock::time_point t0;
  const ch::system_clock::time_point t1;
  EXPECT_FALSE(noexcept(t0.time_since_epoch()));
  EXPECT_FALSE(noexcept(t0 + a));
  EXPECT_FALSE(noexcept(t0 - a));
  EXPECT_FALSE(noexcept(t0 - t1));
  EXPECT_FALSE(noexcept(t0 == t1));
  EXPECT_FALSE(noexcept(t0 < t1));
  EXPECT_FALSE(noexcept(t0 += a));
  EXPECT_FALSE(noexcept(ch::time_point_cast<ch::seconds>(t0)));

  EXPECT_FALSE(noexcept(ch::seconds::zero()));
  EXPECT_FALSE(noexcept(ch::seconds::min()));
  EXPECT_FALSE(noexcept(ch::seconds::max()));
  EXPECT_FALSE(noexcept(ch::duration_values<int>::zero()));
  EXPECT_FALSE(noexcept(ch::duration_values<int>::min()));
  EXPECT_FALSE(noexcept(ch::duration_values<int>::max()));
  EXPECT_FALSE(noexcept(
      ch::time_point<ch::system_clock, ch::seconds>::min()));
  EXPECT_FALSE(noexcept(
      ch::time_point<ch::system_clock, ch::seconds>::max()));
}

TEST(ChronoNoexceptCxx14, B11DefaultCtorNothrowBoundary)
{
  EXPECT_FALSE(noexcept(ch::seconds()));
  EXPECT_TRUE((::std::is_nothrow_default_constructible<sch::seconds>::value));
  EXPECT_FALSE((::std::is_nothrow_default_constructible<ch::seconds>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_default_constructible<ch::seconds>::value));

  EXPECT_TRUE((::std::is_nothrow_default_constructible<
               StdNothrowDefaultDur>::value));
  EXPECT_FALSE((::std::is_nothrow_default_constructible<
                CxxNothrowDefaultDur>::value));

  EXPECT_TRUE((::std::is_nothrow_copy_constructible<ch::seconds>::value));
  EXPECT_TRUE((::std::is_nothrow_copy_assignable<ch::seconds>::value));
  EXPECT_TRUE((::std::is_nothrow_destructible<ch::seconds>::value));
}

TEST(ChronoNoexceptCxx14, ImplicitMoveBoundaryForExoticReps)
{
  EXPECT_FALSE((::std::is_nothrow_move_constructible<CxxMoveThrowDur>::value));
  EXPECT_FALSE(noexcept(
      CxxMoveThrowDur(::std::declval<CxxMoveThrowDur&&>())));
  EXPECT_FALSE(noexcept(
      ::std::declval<CxxMoveThrowDur&>() =
      ::std::declval<CxxMoveThrowDur&&>()));
  EXPECT_FALSE((::std::is_nothrow_move_assignable<CxxMoveThrowDur>::value));

  g_copy_count = g_move_count = 0;
  {
    CxxMoveThrowDur s(7);
    CxxMoveThrowDur t(static_cast<CxxMoveThrowDur&&>(s));
    const int copy_after = g_copy_count;
    const int move_after = g_move_count;
    EXPECT_EQ(7, t.count().v);
    EXPECT_EQ(0, copy_after);
    EXPECT_EQ(1, move_after);
  }

  g_assign_copy_count = g_assign_move_count = 0;
  {
    CxxMoveThrowDur s(8);
    CxxMoveThrowDur t;
    t = static_cast<CxxMoveThrowDur&&>(s);
    EXPECT_EQ(8, t.count().v);
    EXPECT_EQ(0, g_assign_copy_count);
    EXPECT_EQ(1, g_assign_move_count);
  }

  EXPECT_TRUE((::std::is_move_constructible<CxxNoMoveDur>::value));
  EXPECT_TRUE((::std::is_nothrow_move_constructible<CxxNoMoveDur>::value));

  EXPECT_TRUE((::std::is_move_constructible<CxxMoveOnlyDur>::value));
  EXPECT_TRUE((::std::is_nothrow_move_constructible<CxxMoveOnlyDur>::value));
  {
    CxxMoveOnlyDur s(9);
    CxxMoveOnlyDur t(static_cast<CxxMoveOnlyDur&&>(s));
    (void)t;
  }

  EXPECT_TRUE((::std::is_nothrow_move_constructible<sch::seconds>::value));
  EXPECT_TRUE((::std::is_nothrow_move_constructible<ch::seconds>::value));
  EXPECT_TRUE((::std::is_nothrow_move_assignable<ch::seconds>::value));
}

TEST(ChronoNoexceptCxx14, TraitLayerMatchesStd)
{
  EXPECT_EQ((cxx14::is_nothrow_copy_constructible<ch::seconds>::value),
            (::std::is_nothrow_copy_constructible<ch::seconds>::value));
  EXPECT_EQ((cxx14::is_nothrow_move_constructible<ch::seconds>::value),
            (::std::is_nothrow_move_constructible<ch::seconds>::value));
  EXPECT_EQ((cxx14::is_nothrow_copy_assignable<ch::seconds>::value),
            (::std::is_nothrow_copy_assignable<ch::seconds>::value));
  EXPECT_EQ((cxx14::is_nothrow_move_assignable<ch::seconds>::value),
            (::std::is_nothrow_move_assignable<ch::seconds>::value));
  EXPECT_EQ((cxx14::is_nothrow_destructible<ch::seconds>::value),
            (::std::is_nothrow_destructible<ch::seconds>::value));
  EXPECT_EQ((cxx14::is_nothrow_default_constructible<ch::seconds>::value),
            (::std::is_nothrow_default_constructible<ch::seconds>::value));
  EXPECT_EQ((cxx14::is_nothrow_constructible<ch::seconds, int>::value),
            (::std::is_nothrow_constructible<ch::seconds, int>::value));
  EXPECT_EQ((cxx14::is_nothrow_constructible<ch::milliseconds,
                                             ch::seconds>::value),
            (::std::is_nothrow_constructible<ch::milliseconds,
                                             ch::seconds>::value));
  EXPECT_EQ((cxx14::is_nothrow_move_constructible<CxxMoveThrowDur>::value),
            (::std::is_nothrow_move_constructible<CxxMoveThrowDur>::value));

  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<CxxMoveThrowDur>::value));
  EXPECT_EQ((cxx14::is_nothrow_copy_constructible<CxxMoveThrowDur>::value),
            (::std::is_nothrow_copy_constructible<CxxMoveThrowDur>::value));
  EXPECT_FALSE((cxx14::is_nothrow_move_constructible<CxxMoveThrowDur>::value));
  EXPECT_FALSE((cxx14::is_nothrow_move_assignable<CxxMoveThrowDur>::value));

  typedef ch::time_point<ch::system_clock, ch::seconds> cxx_tp;
  EXPECT_TRUE((::std::is_nothrow_copy_constructible<cxx_tp>::value));
  EXPECT_TRUE((::std::is_nothrow_move_constructible<cxx_tp>::value));
  EXPECT_TRUE((::std::is_nothrow_destructible<cxx_tp>::value));
  EXPECT_FALSE((::std::is_nothrow_default_constructible<cxx_tp>::value));
}
