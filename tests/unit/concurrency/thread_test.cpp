// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// thread 模块单元测试：生命周期、可调用构造、join/detach/joinable、thread::id、
// this_thread、hash<thread::id> 与 swap。
//
// 契约行：docs/test-contract/concurrency.md #1 / #2 / #3 / #26。
// 只包含模块聚合头 <cxx14/concurrency/concurrency.hpp>（chrono 类型经它转出）。
// 线程同步一律 mutex + condition_variable 握手；终止类契约用 gtest 子进程 death test。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <cstddef>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

void noop() { }

void set_latch(cxx14_test::Latch *__latch) { __latch->set(); }

void throwing_task() { throw 42; }

// 0~7 元可调用体：把 (实参之和) 写回 *out，用于验证实参按值拷贝进线程状态。
struct Adder
{
  int *out;
  explicit Adder(int *__p) : out(__p) { }
  void operator()() const { *out = 0; }
  void operator()(int __a1) const { *out = __a1; }
  void operator()(int __a1, int __a2) const { *out = __a1 + __a2; }
  void operator()(int __a1, int __a2, int __a3) const
  { *out = __a1 + __a2 + __a3; }
  void operator()(int __a1, int __a2, int __a3, int __a4) const
  { *out = __a1 + __a2 + __a3 + __a4; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5,
                  int __a6) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5 + __a6; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5,
                  int __a6, int __a7) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7; }
};

} // namespace

// CONTRACT: concurrency:1
// 默认构造：不 joinable，get_id() 等于默认 id。
TEST(Thread, DefaultConstructedIsNotJoinable)
{
  cxx14::thread t;
  EXPECT_FALSE(t.joinable());
  EXPECT_TRUE(t.get_id() == cxx14::thread::id());
}

// CONTRACT: concurrency:1
// 可调用构造：joinable、id 非默认、join 之后不 joinable 且函数已执行。
TEST(Thread, ConstructJoinRunsCallable)
{
  int out = 0;
  cxx14::thread t(Adder(&out), 2, 3);
  EXPECT_TRUE(t.joinable());
  EXPECT_FALSE(t.get_id() == cxx14::thread::id());
  t.join();
  EXPECT_FALSE(t.joinable());
  EXPECT_EQ(5, out);
}

// CONTRACT: concurrency:1
// 0~7 元实参构造：逐元数实例化，验证实参被按值拷贝进线程状态并按值调用。
TEST(Thread, CallableWithZeroToSevenArguments)
{
  int out = -1;

  Adder a0(&out);
  cxx14::thread t0(a0);
  t0.join();
  EXPECT_EQ(0, out);

  cxx14::thread t1(Adder(&out), 1);
  t1.join();
  EXPECT_EQ(1, out);

  cxx14::thread t2(Adder(&out), 1, 2);
  t2.join();
  EXPECT_EQ(3, out);

  cxx14::thread t3(Adder(&out), 1, 2, 3);
  t3.join();
  EXPECT_EQ(6, out);

  cxx14::thread t4(Adder(&out), 1, 2, 3, 4);
  t4.join();
  EXPECT_EQ(10, out);

  cxx14::thread t5(Adder(&out), 1, 2, 3, 4, 5);
  t5.join();
  EXPECT_EQ(15, out);

  cxx14::thread t6(Adder(&out), 1, 2, 3, 4, 5, 6);
  t6.join();
  EXPECT_EQ(21, out);

  cxx14::thread t7(Adder(&out), 1, 2, 3, 4, 5, 6, 7);
  t7.join();
  EXPECT_EQ(28, out);
}

// CONTRACT: concurrency:1
// CONTRACT: concurrency:26
// tag 移动构造 / tag 移动赋值 / 成员 swap / 自由 swap：源变不 joinable，目标接管 id。
TEST(Thread, TagMoveAndSwapTransferOwnership)
{
  cxx14_test::Latch latch;
  cxx14::thread a(set_latch, &latch);
  const cxx14::thread::id id_a = a.get_id();

  cxx14::thread b(cxx14::move(a));       // 移动构造（tag 载体）
  EXPECT_FALSE(a.joinable());
  EXPECT_TRUE(b.joinable());
  EXPECT_TRUE(b.get_id() == id_a);
  b.join();
  latch.wait();

  cxx14_test::Latch latch2;
  cxx14::thread c;
  cxx14::thread d(set_latch, &latch2);
  const cxx14::thread::id id_d = d.get_id();
  c = cxx14::move(d);                    // 移动赋值（tag 载体）
  EXPECT_FALSE(d.joinable());
  EXPECT_TRUE(c.joinable());
  EXPECT_TRUE(c.get_id() == id_d);
  c.join();
  latch2.wait();

  // swap：成员/自由函数都只交换 id，不破坏 joinable 状态。
  cxx14_test::Latch latch3;
  cxx14_test::Latch latch4;
  cxx14::thread e(set_latch, &latch3);
  cxx14::thread f(set_latch, &latch4);
  const cxx14::thread::id id_e = e.get_id();
  const cxx14::thread::id id_f = f.get_id();
  e.swap(f);
  EXPECT_TRUE(e.get_id() == id_f);
  EXPECT_TRUE(f.get_id() == id_e);
  cxx14::swap(e, f);
  EXPECT_TRUE(e.get_id() == id_e);
  EXPECT_TRUE(f.get_id() == id_f);
  e.join();
  f.join();
  latch3.wait();
  latch4.wait();
}

// CONTRACT: concurrency:1
// detach：立即不 joinable；后台函数仍会执行（用闩锁等待其真正跑完，避免竞态）。
TEST(Thread, DetachMakesNotJoinableButRuns)
{
  cxx14_test::Latch latch;
  cxx14::thread t(set_latch, &latch);
  EXPECT_TRUE(t.joinable());
  t.detach();
  EXPECT_FALSE(t.joinable());
  latch.wait();
}

// CONTRACT: concurrency:1
// 非 joinable 状态调用 join/detach → system_error；join/detach 后再次调用同样抛。
TEST(Thread, JoinDetachOnNonJoinableThrowsSystemError)
{
  cxx14::thread empty;
  EXPECT_THROW(empty.join(), cxx14::system_error);
  EXPECT_THROW(empty.detach(), cxx14::system_error);
  EXPECT_FALSE(empty.joinable());

  cxx14::thread joined(noop);
  joined.join();
  EXPECT_THROW(joined.join(), cxx14::system_error);

  cxx14::thread detached(noop);
  detached.detach();
  EXPECT_THROW(detached.detach(), cxx14::system_error);
}

// CONTRACT: concurrency:1
// native_handle：joinable 线程可取原生句柄，且该调用不改变 joinable / id。
TEST(Thread, NativeHandleDoesNotChangeState)
{
  cxx14_test::Latch latch;
  cxx14::thread t(set_latch, &latch);
  const cxx14::thread::id id = t.get_id();
  t.native_handle();
  EXPECT_TRUE(t.joinable());
  EXPECT_TRUE(t.get_id() == id);
  t.join();
  latch.wait();
}

// CONTRACT: concurrency:1
// hardware_concurrency：返回提示值；无法检测时标准允许返回 0。
TEST(Thread, HardwareConcurrencyIsStableNonNegativeHint)
{
  // 标准：返回值是提示，无法检测时为 0；同一进程内两次调用必须一致。
  const unsigned int n = cxx14::thread::hardware_concurrency();
  EXPECT_EQ(n, cxx14::thread::hardware_concurrency());
  if (n != 0u)
    {
      EXPECT_GE(n, 1u);
    }
}

// CONTRACT: concurrency:2
// thread::id 六比较：默认 id 全等；不同线程 id 互异且在严格全序中可比。
TEST(Thread, IdOrderingAcrossThreads)
{
  const cxx14::thread::id a;
  const cxx14::thread::id b;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
  EXPECT_FALSE(a < b);
  EXPECT_TRUE(a <= b);
  EXPECT_FALSE(a > b);
  EXPECT_TRUE(a >= b);

  cxx14_test::Latch latch;
  cxx14::thread t(set_latch, &latch);
  const cxx14::thread::id tid = t.get_id();
  t.join();
  latch.wait();

  EXPECT_TRUE(a != tid);
  const cxx14::thread::id tid_copy = tid;
  EXPECT_TRUE(tid == tid_copy);
  EXPECT_FALSE(tid < tid);
  EXPECT_TRUE(tid <= tid);
  EXPECT_FALSE(tid > tid);
  EXPECT_TRUE(tid >= tid);
  // 不同 id 必然在总序中一侧小于另一侧（严格弱序的连通性）。
  EXPECT_TRUE(a < tid || tid < a);
  EXPECT_FALSE(a < tid && tid < a);
}

// CONTRACT: concurrency:2
// hash<thread::id>：同一 id 稳定同值；默认 id 与线程 id 各自稳定。
TEST(Thread, IdHashIsStable)
{
  cxx14::hash<cxx14::thread::id> hasher;
  const cxx14::thread::id empty;
  const std::size_t h_empty = hasher(empty);
  EXPECT_EQ(h_empty, hasher(empty));

  cxx14_test::Latch latch;
  cxx14::thread t(set_latch, &latch);
  const cxx14::thread::id tid = t.get_id();
  const std::size_t h = hasher(tid);
  EXPECT_EQ(h, hasher(tid));
  t.join();
  latch.wait();
}

// CONTRACT: concurrency:3
// this_thread::get_id / yield：本线程 id 自反且非默认（本进程确实有独立线程身份）。
TEST(Thread, ThisThreadIdAndYield)
{
  const cxx14::thread::id here = cxx14::this_thread::get_id();
  EXPECT_TRUE(here == cxx14::this_thread::get_id());
  EXPECT_FALSE(here == cxx14::thread::id());
  cxx14::this_thread::yield();
  EXPECT_TRUE(here == cxx14::this_thread::get_id());
}

// CONTRACT: concurrency:3
// this_thread::sleep_for / sleep_until：零/负相对量与已过去的绝对时刻立即返回（不伪造阻塞）。
TEST(Thread, SleepForNonPositiveAndPastSleepUntilReturnImmediately)
{
  const cxx14::thread::id here = cxx14::this_thread::get_id();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(0));
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(-5));
  cxx14::this_thread::sleep_until(cxx14::chrono::steady_clock::now()
                                  - cxx14::chrono::milliseconds(1));
  EXPECT_TRUE(here == cxx14::this_thread::get_id());
}

// CONTRACT: concurrency:3
// this_thread::sleep_for / sleep_until 的正向路径：真实睡眠原语可调用并返回。
TEST(Thread, SleepForAndSleepUntilFutureReturn)
{
  const cxx14::thread::id here = cxx14::this_thread::get_id();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(1));
  cxx14::this_thread::sleep_until(cxx14::chrono::steady_clock::now()
                                  + cxx14::chrono::milliseconds(1));
  EXPECT_TRUE(here == cxx14::this_thread::get_id());
}

// CONTRACT: concurrency:1
// 终止契约：joinable 线程析构 → std::terminate（death test 子进程，无文本断言）。
TEST(ThreadDeathTest, DestructorTerminatesWhenJoinable)
{
  EXPECT_DEATH({ cxx14::thread t(noop); }, "");
}

// CONTRACT: concurrency:1
// 终止契约：对 joinable 目标做 tag 移动赋值 → std::terminate。
TEST(ThreadDeathTest, MoveAssignmentToJoinableTerminates)
{
  EXPECT_DEATH(
    {
      cxx14::thread target(noop);
      cxx14::thread source(noop);
      target = cxx14::move(source);
    },
    "");
}

// CONTRACT: concurrency:1
// 终止契约：线程入口抛出的异常无人捕获 → std::terminate。
TEST(ThreadDeathTest, UncaughtExceptionInThreadTerminates)
{
  EXPECT_DEATH({ cxx14::thread t(throwing_task); t.join(); }, "");
}
