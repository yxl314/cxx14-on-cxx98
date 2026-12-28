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

TEST(ChronoNoexceptCxx14, ImplicitMoveBoundaryForExoticReps)
{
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

{
    CxxMoveOnlyDur s(9);
    CxxMoveOnlyDur t(static_cast<CxxMoveOnlyDur&&>(s));
    (void)t;
  }

}
