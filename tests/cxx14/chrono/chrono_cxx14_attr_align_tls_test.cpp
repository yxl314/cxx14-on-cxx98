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
(void)g_tls_clock.now();
}

}
