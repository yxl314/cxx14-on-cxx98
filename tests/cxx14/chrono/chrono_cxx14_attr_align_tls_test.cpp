// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <thread>
#include <type_traits>
#include <utility>

[[noreturn]] void user_noreturn_marker() { throw 1; }
[[deprecated("1.1.8 test-only user marker")]] int user_deprecated_marker() { return 1; }

struct user_align32
{
  alignas(32) int v;
};

struct user_align64
{
  alignas(64) int v;
};

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

struct rep32
{
  alignas(32) long long v;
};

struct rep64
{
  alignas(64) long long v;
};

struct rep128
{
  alignas(128) long long v;
};

thread_local ch::duration<long long> g_tls_dur(100);
thread_local ch::time_point<ch::system_clock, ch::duration<long long> > g_tls_tp(
    ch::duration<long long>(7));
thread_local const ch::duration<int> g_tls_const(9);
thread_local ch::system_clock g_tls_clock;

static_assert(noexcept(ch::system_clock::now()), "system_clock::now must be noexcept");
static_assert(noexcept(ch::steady_clock::now()), "steady_clock::now must be noexcept");
static_assert(noexcept(ch::system_clock::to_time_t(
                  std::declval<const ch::system_clock::time_point&>())),
              "to_time_t must be noexcept");
static_assert(noexcept(ch::system_clock::from_time_t(0)), "from_time_t must be noexcept");
static_assert(noexcept(sch::system_clock::now()), "std oracle: system_clock::now noexcept");
static_assert(noexcept(sch::steady_clock::now()), "std oracle: steady_clock::now noexcept");

static_assert(alignof(user_align32) == 32, "user alignas(32) after include");
static_assert(alignof(user_align64) == 64, "user alignas(64) after include");

static_assert(alignof(ch::duration<long long>) == alignof(long long), "duration<ll> align");
static_assert(sizeof(ch::duration<long long>) == sizeof(long long), "duration<ll> size");
static_assert(alignof(ch::time_point<ch::system_clock>) == alignof(long long), "time_point align");
static_assert(sizeof(ch::time_point<ch::system_clock>) == sizeof(long long), "time_point size");
static_assert(alignof(ch::duration<double>) == alignof(double), "duration<double> align");
static_assert(alignof(ch::duration<long double>) == alignof(long double), "duration<long double> align");
static_assert(alignof(ch::duration<int>) == alignof(int), "duration<int> align");
static_assert(alignof(ch::duration<rep32>) == 32, "over-aligned rep 32 propagates");
static_assert(sizeof(ch::duration<rep32>) == 32, "over-aligned rep 32 size");
static_assert(alignof(ch::duration<rep64>) == 64, "over-aligned rep 64 propagates");
static_assert(alignof(ch::duration<rep128>) == 128, "over-aligned rep 128 propagates");
static_assert(alignof(ch::time_point<ch::system_clock, ch::duration<rep32> >) == 32,
              "time_point over-aligned duration 32 propagates");
static_assert(alignof(ch::time_point<ch::system_clock, ch::duration<rep128> >) == 128,
              "time_point over-aligned duration 128 propagates");

static_assert(std::is_empty<ch::system_clock>::value, "system_clock is empty");
static_assert(std::is_empty<ch::steady_clock>::value, "steady_clock is empty");
static_assert(std::is_empty<ch::high_resolution_clock>::value, "high_resolution_clock is empty");
static_assert(std::is_empty<cxx14::ratio<1, 1> >::value, "ratio is empty");
static_assert(sizeof(ch::system_clock) == 1 && alignof(ch::system_clock) == 1, "system_clock size/align");
static_assert(sizeof(ch::steady_clock) == 1 && alignof(ch::steady_clock) == 1, "steady_clock size/align");
static_assert(sizeof(cxx14::ratio<1, 3>) == 1 && alignof(cxx14::ratio<1, 3>) == 1, "ratio size/align");
static_assert(std::is_same<ch::high_resolution_clock, ch::system_clock>::value,
              "GCC 6.4 baseline: high_resolution_clock aliases system_clock");

TEST(ChronoAttrAlignTlsCxx14, ClockNoexceptSpecification)
{
  const ch::system_clock::time_point cxx_now = ch::system_clock::now();
  const sch::system_clock::time_point std_now = sch::system_clock::now();

  EXPECT_TRUE(noexcept(ch::system_clock::now()));
  EXPECT_TRUE(noexcept(sch::system_clock::now()));
  EXPECT_TRUE(noexcept(ch::steady_clock::now()));
  EXPECT_TRUE(noexcept(sch::steady_clock::now()));
  EXPECT_TRUE(noexcept(ch::system_clock::to_time_t(cxx_now)));
  EXPECT_TRUE(noexcept(sch::system_clock::to_time_t(std_now)));
  EXPECT_TRUE(noexcept(ch::system_clock::from_time_t(0)));
  EXPECT_TRUE(noexcept(sch::system_clock::from_time_t(0)));
}

TEST(ChronoAttrAlignTlsCxx14, UserStandardAttributesAfterInclude)
{
  bool caught = false;
  try
  {
    user_noreturn_marker();
  }
  catch (int)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  EXPECT_EQ(alignof(user_align32), static_cast<std::size_t>(32));
  EXPECT_EQ(alignof(user_align64), static_cast<std::size_t>(64));
  EXPECT_EQ(sizeof(user_align32), static_cast<std::size_t>(32));
}

TEST(ChronoAttrAlignTlsCxx14, DurationTimePointAlignmentPropagation)
{
  EXPECT_EQ(alignof(ch::duration<long long>), alignof(long long));
  EXPECT_EQ(sizeof(ch::duration<long long>), sizeof(long long));
  EXPECT_EQ(alignof(ch::time_point<ch::system_clock>), alignof(long long));
  EXPECT_EQ(sizeof(ch::time_point<ch::system_clock>), sizeof(long long));
  EXPECT_EQ(alignof(ch::duration<double>), alignof(double));
  EXPECT_EQ(alignof(ch::duration<long double>), alignof(long double));
  EXPECT_EQ(alignof(ch::duration<int>), alignof(int));
  EXPECT_EQ(alignof(ch::duration<rep32>), static_cast<std::size_t>(32));
  EXPECT_EQ(sizeof(ch::duration<rep32>), static_cast<std::size_t>(32));
  EXPECT_EQ(alignof(ch::duration<rep64>), static_cast<std::size_t>(64));
  EXPECT_EQ(alignof(ch::duration<rep128>), static_cast<std::size_t>(128));
  EXPECT_EQ(sizeof(ch::duration<rep128>), static_cast<std::size_t>(128));
  EXPECT_EQ(alignof(ch::time_point<ch::system_clock, ch::duration<rep32> >),
            static_cast<std::size_t>(32));
  EXPECT_EQ(alignof(ch::time_point<ch::system_clock, ch::duration<rep128> >),
            static_cast<std::size_t>(128));
  EXPECT_EQ(sizeof(ch::time_point<ch::system_clock, ch::duration<rep128> >),
            static_cast<std::size_t>(128));

  EXPECT_TRUE(std::is_standard_layout<ch::duration<long long> >::value);
  EXPECT_TRUE(std::is_standard_layout<ch::time_point<ch::system_clock> >::value);
  EXPECT_TRUE(std::is_trivially_copyable<ch::duration<long long> >::value);
  EXPECT_TRUE(std::is_trivially_copyable<ch::time_point<ch::system_clock> >::value);
  EXPECT_TRUE(std::is_trivially_copyable<ch::duration<rep128> >::value);

  EXPECT_EQ(alignof(sch::duration<long long>), alignof(long long));
  EXPECT_EQ(sizeof(sch::duration<long long>), sizeof(long long));
  EXPECT_EQ(alignof(sch::time_point<sch::system_clock>), alignof(long long));
  EXPECT_EQ(sizeof(sch::time_point<sch::system_clock>), sizeof(long long));
}

TEST(ChronoAttrAlignTlsCxx14, StatelessEmptyClocksAndRatio)
{
  EXPECT_TRUE((std::is_empty<ch::system_clock>::value));
  EXPECT_TRUE((std::is_empty<ch::steady_clock>::value));
  EXPECT_TRUE((std::is_empty<ch::high_resolution_clock>::value));
  EXPECT_TRUE((std::is_empty<cxx14::ratio<1, 1> >::value));
  EXPECT_TRUE((std::is_empty<cxx14::ratio<1, 1000> >::value));
  EXPECT_EQ(sizeof(ch::system_clock), static_cast<std::size_t>(1));
  EXPECT_EQ(alignof(ch::system_clock), static_cast<std::size_t>(1));
  EXPECT_EQ(sizeof(ch::steady_clock), static_cast<std::size_t>(1));
  EXPECT_EQ(alignof(ch::steady_clock), static_cast<std::size_t>(1));
  EXPECT_EQ(sizeof(ch::high_resolution_clock), static_cast<std::size_t>(1));
  EXPECT_EQ(sizeof(cxx14::ratio<1, 3>), static_cast<std::size_t>(1));
  EXPECT_EQ(alignof(cxx14::ratio<1, 3>), static_cast<std::size_t>(1));
  EXPECT_TRUE((std::is_same<ch::high_resolution_clock, ch::system_clock>::value));
  EXPECT_TRUE(std::is_standard_layout<ch::system_clock>::value);
  EXPECT_TRUE(std::is_trivially_copyable<ch::system_clock>::value);
  EXPECT_TRUE(std::is_trivially_copyable<ch::steady_clock>::value);
  EXPECT_TRUE((std::is_empty<sch::system_clock>::value));
  EXPECT_TRUE((std::is_empty<sch::steady_clock>::value));
}

TEST(ChronoAttrAlignTlsCxx14, ThreadLocalChronoObjectsArePerThread)
{
  g_tls_dur = ch::duration<long long>(11);
  g_tls_tp = ch::time_point<ch::system_clock, ch::duration<long long> >(
      ch::duration<long long>(13));

  long long child_dur = 0;
  long long child_tp = 0;
  long long child_const = 0;
  std::thread th([&child_dur, &child_tp, &child_const]() {
    child_const = g_tls_const.count();
    g_tls_dur = ch::duration<long long>(22);
    g_tls_tp = ch::time_point<ch::system_clock, ch::duration<long long> >(
        ch::duration<long long>(24));
    (void)g_tls_clock.now();
    child_dur = g_tls_dur.count();
    child_tp = g_tls_tp.time_since_epoch().count();
  });
  th.join();

  EXPECT_EQ(child_const, 9);
  EXPECT_EQ(child_dur, 22);
  EXPECT_EQ(child_tp, 24);
  EXPECT_EQ(g_tls_dur.count(), 11);
  EXPECT_EQ(g_tls_tp.time_since_epoch().count(), 13);
  EXPECT_EQ(g_tls_const.count(), 9);
  EXPECT_EQ(sizeof(g_tls_clock), static_cast<std::size_t>(1));
  (void)g_tls_clock.now();
}

}
