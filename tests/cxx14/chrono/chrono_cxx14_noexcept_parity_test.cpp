// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono · C++14 标准模式测试（1.1.5 noexcept / throw / 异常规范审查）：
//   1) 可观察 noexcept(expr) 对拍：GCC 6.4 <chrono> 为参照（C++14 N4140 条款）；
//      宿主 libstdc++ 13 在 duration_values / duration / time_point 的
//      zero/min/max 上新增 noexcept（GCC 6.4 与 N4140 均无），属宿主漂移，
//      本库按参照不跟随（仅断言 cxx14 侧 false，不断言宿主值）；
//   2) trait 层：std::is_nothrow_* 与 cxx14::is_nothrow_* 对同一 cxx14 类型一致；
//   3) 已登记 B 边界复现：
//      - B #11（duration 用户提供零初始化默认构造）：nothrow-default 与 std 不同；
//      - B（1.1.5 新登记）：GCC 6.4/std 的 duration 以 `= default` 拷贝/析构/赋值
//        抑制隐式 move；C++98 不能写 `= default`（且 `__cplusplus` 分支全仓禁止），
//        本库 C++14 模式下 duration 含隐式 move → 奇异 rep 的 move/nothrow 语义不同；
//   4) clock 的 noexcept 真实可观察（system/steady now、to_time_t/from_time_t）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。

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

// (1) nothrow copy + throwing move：GCC 6.4/std 抑制 move → 走拷贝且 nothrow；
//     cxx14 隐式 move 被选中 → 可抛。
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

// (2) deleted move + nothrow copy：两侧均经拷贝构造（defaulted move 被删除时
//     忽略；C++98 侧无 move 概念）。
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

// (3) move-only rep：GCC 6.4/std 的 duration 拷贝 `= default` 被删除且无 move →
//     不可移动；cxx14 隐式 move 可用。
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

// nothrow 默认构造的 rep：std duration 的 `= default` 默认构造为 nothrow；
// cxx14 用户提供零初始化构造（B #11）恒 potentially-throwing。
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

} // namespace

// --- 1) clock noexcept：GCC 6.4 与 N4140 [time.clock.system]/[time.clock.steady]
//        均为无条件 noexcept；本库在 C++98 正文写 `throw()`，C++14 标准模式下
//        可观察为 noexcept(true)。 ---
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

  // high_resolution_clock 为 system_clock 别名（[time.clock.hires]）
  static_assert(::std::is_same<ch::high_resolution_clock,
                               ch::system_clock>::value,
                "high_resolution_clock must alias system_clock");
  EXPECT_TRUE(noexcept(ch::high_resolution_clock::now()));
}

#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
TEST(ChronoNoexceptCxx14, SteadyClockNoexceptTrue)
{
  EXPECT_TRUE(noexcept(ch::steady_clock::now()));
  EXPECT_TRUE(noexcept(::std::chrono::steady_clock::now()));
}
#endif

// --- 2) duration / time_point 的 GCC 6.4 / N4140 口径：除 clock 的 4 个函数外
//        均无 noexcept；cxx14 不写 throw()（与参照一致）。 ---
TEST(ChronoNoexceptCxx14, DurationAndTimePointMatchGcc64)
{
  ch::seconds a(3);
  ch::seconds b(1);
  sch::seconds sa(3);
  sch::seconds sb(1);

  // 常规操作：cxx14 与 std（宿主 13）同值（均 false）
  EXPECT_FALSE(noexcept(a.count()));
  EXPECT_EQ(noexcept(sa.count()), noexcept(a.count()));

  EXPECT_FALSE(noexcept(a + b));
  EXPECT_FALSE(noexcept(a - b));
  EXPECT_FALSE(noexcept(a * 2));
  EXPECT_FALSE(noexcept(a / 2));
  EXPECT_FALSE(noexcept(a % b));
  EXPECT_EQ(noexcept(sa + sb), noexcept(a + b));
  EXPECT_EQ(noexcept(sa * 2), noexcept(a * 2));
  EXPECT_EQ(noexcept(sa == sb), noexcept(a == b));
  EXPECT_EQ(noexcept(sa < sb), noexcept(a < b));
  EXPECT_FALSE(noexcept(++a));
  EXPECT_FALSE(noexcept(a += b));
  EXPECT_FALSE(noexcept(a -= b));
  EXPECT_EQ(noexcept(++sa), noexcept(++a));

  // 构造 / 转换 / duration_cast：均无 noexcept
  EXPECT_FALSE(noexcept(ch::seconds(3)));
  EXPECT_FALSE(noexcept(ch::duration_cast<ch::milliseconds>(a)));
  EXPECT_FALSE(noexcept(ch::duration<double>(a)));
  EXPECT_EQ(noexcept(sch::duration_cast<sch::milliseconds>(sa)),
            noexcept(ch::duration_cast<ch::milliseconds>(a)));

  // time_point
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

  // zero/min/max 与 duration_values：GCC 6.4 与 N4140 均无 noexcept（宿主
  // libstdc++ 13 为静默补 noexcept 的漂移，不跟随；见报告 B-2）。仅断言 cxx14 侧。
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

// --- 3) B #11（既有登记）：duration 默认构造是用户提供的零初始化（C++98 不能
//        `= default`，也不得删零初始化）；C++14 模式下恒 potentially-throwing，
//        与 GCC 6.4 `constexpr duration() = default` 的条件 nothrow 不同。 ---
TEST(ChronoNoexceptCxx14, B11DefaultCtorNothrowBoundary)
{
  EXPECT_FALSE(noexcept(ch::seconds()));
  EXPECT_TRUE((::std::is_nothrow_default_constructible<sch::seconds>::value));
  EXPECT_FALSE((::std::is_nothrow_default_constructible<ch::seconds>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_default_constructible<ch::seconds>::value));

  // GCC 6.4/std：nothrow 默认构造 rep 时 duration() = default → nothrow；
  // cxx14：用户提供 ctor 无 noexcept 规范 → false。
  EXPECT_TRUE((::std::is_nothrow_default_constructible<
               StdNothrowDefaultDur>::value));
  EXPECT_FALSE((::std::is_nothrow_default_constructible<
                CxxNothrowDefaultDur>::value));

  // 机器生成的拷贝/析构/赋值语义两侧一致（rep 为 nothrow 时均 nothrow）
  EXPECT_TRUE((::std::is_nothrow_copy_constructible<ch::seconds>::value));
  EXPECT_TRUE((::std::is_nothrow_copy_assignable<ch::seconds>::value));
  EXPECT_TRUE((::std::is_nothrow_destructible<ch::seconds>::value));
}

// --- 4) 新登记 B（1.1.5）：GCC 6.4/N4140 的 duration 显式 `= default` 拷贝构造/
//        析构/拷贝赋值（[time.duration] 类概要），故抑制隐式 move；C++98 正文
//        不能写 `= default`，C++14 模式下本库 duration 有隐式 move。
//        仅奇异 rep 可观察；标准算术 rep（long long/double 等）两侧一致。 ---
TEST(ChronoNoexceptCxx14, ImplicitMoveBoundaryForExoticReps)
{
  // (1) nothrow copy + throwing move
  EXPECT_TRUE((::std::is_nothrow_move_constructible<StdMoveThrowDur>::value));
  EXPECT_FALSE((::std::is_nothrow_move_constructible<CxxMoveThrowDur>::value));
  EXPECT_TRUE(noexcept(
      StdMoveThrowDur(::std::declval<StdMoveThrowDur&&>())));
  EXPECT_FALSE(noexcept(
      CxxMoveThrowDur(::std::declval<CxxMoveThrowDur&&>())));
  EXPECT_TRUE(noexcept(
      ::std::declval<StdMoveThrowDur&>() =
      ::std::declval<StdMoveThrowDur&&>()));
  EXPECT_FALSE(noexcept(
      ::std::declval<CxxMoveThrowDur&>() =
      ::std::declval<CxxMoveThrowDur&&>()));
  EXPECT_TRUE((::std::is_nothrow_move_assignable<StdMoveThrowDur>::value));
  EXPECT_FALSE((::std::is_nothrow_move_assignable<CxxMoveThrowDur>::value));

  // 运行期：std 拷贝、cxx14 搬移（值均保持）
  g_copy_count = g_move_count = 0;
  {
    StdMoveThrowDur s(7);
    StdMoveThrowDur t(static_cast<StdMoveThrowDur&&>(s));
    const int copy_after = g_copy_count;
    const int move_after = g_move_count;
    EXPECT_EQ(7, t.count().v);
    EXPECT_EQ(1, copy_after);
    EXPECT_EQ(0, move_after);
  }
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

  // 赋值路径：std 拷贝赋值、cxx14 搬移赋值
  g_assign_copy_count = g_assign_move_count = 0;
  {
    StdMoveThrowDur s(8);
    StdMoveThrowDur t;
    t = static_cast<StdMoveThrowDur&&>(s);
    EXPECT_EQ(8, t.count().v);
    EXPECT_EQ(1, g_assign_copy_count);
    EXPECT_EQ(0, g_assign_move_count);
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

  // (2) deleted move + nothrow copy：两侧均可移动（走拷贝）
  EXPECT_TRUE((::std::is_move_constructible<StdNoMoveDur>::value));
  EXPECT_TRUE((::std::is_move_constructible<CxxNoMoveDur>::value));
  EXPECT_TRUE((::std::is_nothrow_move_constructible<StdNoMoveDur>::value));
  EXPECT_TRUE((::std::is_nothrow_move_constructible<CxxNoMoveDur>::value));

  // (3) move-only rep：std 不可移动（拷贝已删且 move 被抑制）；cxx14 可移动
  EXPECT_FALSE((::std::is_move_constructible<StdMoveOnlyDur>::value));
  EXPECT_FALSE((::std::is_constructible<StdMoveOnlyDur,
                                        StdMoveOnlyDur&&>::value));
  EXPECT_TRUE((::std::is_move_constructible<CxxMoveOnlyDur>::value));
  EXPECT_TRUE((::std::is_nothrow_move_constructible<CxxMoveOnlyDur>::value));
  {
    CxxMoveOnlyDur s(9);
    CxxMoveOnlyDur t(static_cast<CxxMoveOnlyDur&&>(s));
    (void)t;
  }

  // (4) 标准算术 rep：两侧 move/nothrow 一致（不受 B 影响）
  EXPECT_TRUE((::std::is_nothrow_move_constructible<sch::seconds>::value));
  EXPECT_TRUE((::std::is_nothrow_move_constructible<ch::seconds>::value));
  EXPECT_TRUE((::std::is_nothrow_move_assignable<ch::seconds>::value));
}

// --- 5) trait 层：C++14 标准模式下 cxx14::is_nothrow_* 对同一 cxx14 类型与
//        std::is_nothrow_* 同值；且如实反映声明/实现（throwing rep 不虚报）。 ---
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

  // 声明层如实：rep 拷贝 throw() → duration 拷贝 nothrow；rep 搬移可抛 →
  // duration 隐式搬移 nothrow 为 false（B-3 的可观察差异）。
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<CxxMoveThrowDur>::value));
  EXPECT_EQ((cxx14::is_nothrow_copy_constructible<CxxMoveThrowDur>::value),
            (::std::is_nothrow_copy_constructible<CxxMoveThrowDur>::value));
  EXPECT_FALSE((cxx14::is_nothrow_move_constructible<CxxMoveThrowDur>::value));
  EXPECT_FALSE((cxx14::is_nothrow_move_assignable<CxxMoveThrowDur>::value));

  // time_point 的隐式拷贝/搬移（由 duration 成员决定）
  typedef ch::time_point<ch::system_clock, ch::seconds> cxx_tp;
  EXPECT_TRUE((::std::is_nothrow_copy_constructible<cxx_tp>::value));
  EXPECT_TRUE((::std::is_nothrow_move_constructible<cxx_tp>::value));
  EXPECT_TRUE((::std::is_nothrow_destructible<cxx_tp>::value));
  EXPECT_FALSE((::std::is_nothrow_default_constructible<cxx_tp>::value));
}
