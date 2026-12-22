// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono · C++14 标准模式测试（1.1.8 标准属性/对齐/TLS 审查）：
//   1) 标准属性：公开时钟入口 noexcept 规格（标准强制项）与宿主 std 对拍；
//      include 本库头后用户 [[noreturn]]/[[deprecated]]/alignas/alignof 仍真实
//      可用；chrono 公开面无 [[noreturn]]/[[deprecated]]/[[carries_dependency]]
//      消费点（无永不返回入口、无原子/consume 依赖链，契约登记 B）；
//   2) 对齐：duration/time_point 唯一数据成员直存，自然对齐与 over-aligned rep
//      （32/64/128）对齐均按成员传播，无 aligned_storage 桶上限；时钟/ratio
//      为空类型 size=1/align=1；不依赖 aligned_buffer 一类对齐存储设施；
//   3) TLS：chrono 无公开 TLS API、内部无 TLS 载体（时钟为无状态空类型，零
//      thread_local/pthread_key/FlsAlloc 引用）；用户 thread_local 承载 chrono
//      对象逐线程隔离，且布局在 TLS 中不变（GCC 6.4 基准：时钟无数据成员）。
// 编译标准：-std=c++14；只经公开聚合头。

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <thread>
#include <type_traits>
#include <utility>

// 用户 C++14 标准属性与关键字（在 include cxx14 头之后声明）：若本库宏窗口
// 残留或 T0 属性宏干扰用户代码，此处将无法编译或被 -Werror 诊断。
[[noreturn]] void user_noreturn_marker() { throw 1; }
[[deprecated("1.1.8 test-only user marker")]] int user_deprecated_marker() { return 1; }

struct alignas(32) user_align32
{
  int v;
};

struct alignas(64) user_align64
{
  int v;
};

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

struct alignas(32) rep32
{
  long long v;
};

struct alignas(64) rep64
{
  long long v;
};

struct alignas(128) rep128
{
  long long v;
};

// 用户态 TLS 承载 chrono 对象：chrono 自身不提供 TLS API，但公开类型必须可
// 正常用于 thread_local（逐线程独立实例；GCC 6.4 时钟无数据成员、无静态可变
// 状态，故 TLS 实例不改变任何可观察语义）。
thread_local ch::duration<long long> g_tls_dur(100);
thread_local ch::time_point<ch::system_clock, ch::duration<long long> > g_tls_tp(
    ch::duration<long long>(7));
thread_local const ch::duration<int> g_tls_const(9);
thread_local ch::system_clock g_tls_clock;

// --- 1) 标准强制 noexcept：N4140 [time.clock.system]/[time.clock.steady] ---
static_assert(noexcept(ch::system_clock::now()), "system_clock::now must be noexcept");
static_assert(noexcept(ch::steady_clock::now()), "steady_clock::now must be noexcept");
static_assert(noexcept(ch::system_clock::to_time_t(
                  std::declval<const ch::system_clock::time_point&>())),
              "to_time_t must be noexcept");
static_assert(noexcept(ch::system_clock::from_time_t(0)), "from_time_t must be noexcept");
static_assert(noexcept(sch::system_clock::now()), "std oracle: system_clock::now noexcept");
static_assert(noexcept(sch::steady_clock::now()), "std oracle: steady_clock::now noexcept");

// --- 2) 用户标准属性/关键字在 include 之后生效 ---
static_assert(alignof(user_align32) == 32, "user alignas(32) after include");
static_assert(alignof(user_align64) == 64, "user alignas(64) after include");

// --- 3) 对齐传播：单成员直存，对齐由 rep/duration 自然传播（无桶上限） ---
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

// --- 4) 无状态空类型：时钟/ratio 不携带数据成员（无内部 TLS/互斥载体） ---
static_assert(std::is_empty<ch::system_clock>::value, "system_clock is empty");
static_assert(std::is_empty<ch::steady_clock>::value, "steady_clock is empty");
static_assert(std::is_empty<ch::high_resolution_clock>::value, "high_resolution_clock is empty");
static_assert(std::is_empty<cxx14::ratio<1, 1> >::value, "ratio is empty");
static_assert(sizeof(ch::system_clock) == 1 && alignof(ch::system_clock) == 1, "system_clock size/align");
static_assert(sizeof(ch::steady_clock) == 1 && alignof(ch::steady_clock) == 1, "steady_clock size/align");
static_assert(sizeof(cxx14::ratio<1, 3>) == 1 && alignof(cxx14::ratio<1, 3>) == 1, "ratio size/align");
static_assert(std::is_same<ch::high_resolution_clock, ch::system_clock>::value,
              "GCC 6.4 baseline: high_resolution_clock aliases system_clock");

// CONTRACT: chrono:57 —— 标准属性：时钟入口 noexcept 规格（标准强制）；chrono 无 [[noreturn]]/[[deprecated]]/[[carries_dependency]] 消费点（B 登记）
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
    // 用户 [[noreturn]] 函数（抛出而非返回，满足不返回契约）；若属性/关键字被
    // 库头宏窗口破坏，此 TU 无法编译。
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
  // 用户 [[deprecated]] 声明仅作 include 后属性语法/语义仍可用的证据（定义见
  // 文件上方）；本 TU 在 -Werror 下不调用它，以免被 -Wdeprecated-declarations
  // 拦截；其诊断在 1.1.8 审查探针中单独验证。
}

// CONTRACT: chrono:59 —— 布局/对齐：单成员自然传播，over-aligned rep（32/64/128）无对齐桶上限；i386 ABI 随 rep 自然对齐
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

  // 布局稳定性：单成员包装，duration/time_point 标准布局且可平凡复制。
  EXPECT_TRUE(std::is_standard_layout<ch::duration<long long> >::value);
  EXPECT_TRUE(std::is_standard_layout<ch::time_point<ch::system_clock> >::value);
  EXPECT_TRUE(std::is_trivially_copyable<ch::duration<long long> >::value);
  EXPECT_TRUE(std::is_trivially_copyable<ch::time_point<ch::system_clock> >::value);
  EXPECT_TRUE(std::is_trivially_copyable<ch::duration<rep128> >::value);

  // 宿主 std 补充对拍：标准强制可观察的自然对齐（单成员设计在各实现一致）。
  EXPECT_EQ(alignof(sch::duration<long long>), alignof(long long));
  EXPECT_EQ(sizeof(sch::duration<long long>), sizeof(long long));
  EXPECT_EQ(alignof(sch::time_point<sch::system_clock>), alignof(long long));
  EXPECT_EQ(sizeof(sch::time_point<sch::system_clock>), sizeof(long long));
}

// CONTRACT: chrono:60 —— 空类型布局：时钟/ratio 无数据成员（size=1/align=1），high_resolution_clock 别名 system_clock（GCC 6.4 基准）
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
  // 宿主 std 补充对拍：C++14 标准要求 system_clock/steady_clock 为时钟类型，
  // 各实现均为空类型；此处只断言 is_empty（非 size 具体值）。
  EXPECT_TRUE((std::is_empty<sch::system_clock>::value));
  EXPECT_TRUE((std::is_empty<sch::steady_clock>::value));
}

// CONTRACT: chrono:58 —— TLS：无公开 TLS API、内部无 TLS 载体；用户 thread_local 承载 chrono 对象逐线程隔离且布局不变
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
  // 子线程对 TLS 的写入不泄漏回主线程；主线程初值保持。
  EXPECT_EQ(g_tls_dur.count(), 11);
  EXPECT_EQ(g_tls_tp.time_since_epoch().count(), 13);
  EXPECT_EQ(g_tls_const.count(), 9);
  EXPECT_EQ(sizeof(g_tls_clock), static_cast<std::size_t>(1));
  (void)g_tls_clock.now();
}

} // namespace
