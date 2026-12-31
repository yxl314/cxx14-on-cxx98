// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstdlib>
#include <exception>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

namespace
{

using smart_ptr_test_support::base;
using smart_ptr_test_support::del_stats;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::int_deleter;
using smart_ptr_test_support::int_deleter_fn;
using smart_ptr_test_support::throwing_copy_deleter;
using smart_ptr_test_support::throwing_assign_deleter;
using smart_ptr_test_support::throwing_int_deleter;
using smart_ptr_test_support::tracked;

void delete_int(int* p) { delete p; }

int g_reset_deleter_calls = 0;

void reset_terminate_handler()
{
  std::exit(g_reset_deleter_calls == 1 ? 51 : 52);
}

void reset_throwing_deleter_body()
{
  g_reset_deleter_calls = 0;
  try
  {
    cxx14::unique_ptr<int, throwing_int_deleter> p(
        new int(1), throwing_int_deleter(&g_reset_deleter_calls));
    p.reset(new int(2));
  }
  catch (...)
  {
    // 2.0.0 v12：reset 已去 throw() 规范 → 全编译器统一走本逃逸通道
    // （此前 gcc 强制 throw()→terminate、msvc 忽略→逃逸、clang-MSVC-ABI 坏，
    // 终止形态随宿主分裂）。53=逃逸且语义成立，54=逃逸但语义坏；51/52=保留
    // 通道，兼容任何仍将本路径视作受异常规范约束的宿主（语义等价，见谓词）。
    std::exit(g_reset_deleter_calls == 1 ? 53 : 54);
  }
  std::exit(0); // 异常被吞 = 违反「reset 不得静默成功」；红信号
}

// 谓词函数形式（vendored gtest 无 gmock，testing::AnyOf 不存在）。入参是
// waitpid 原始 status（非退出码），必须经 ExitedWithCode 自转换。51=terminate
// 通道、53=异常逃逸通道，二者语义等价（见上 body 注释）。
bool reset_death_exit_ok(int wait_status)
{
  return ::testing::ExitedWithCode(51)(wait_status) ||
         ::testing::ExitedWithCode(53)(wait_status);
}

int g_move_deleter_calls = 0;

void move_assign_terminate_handler()
{
  std::exit((throwing_assign_deleter::armed() && g_move_deleter_calls >= 1) ? 55 : 56);
}

void move_assign_throwing_deleter_body()
{
  throwing_assign_deleter::reset();
  g_move_deleter_calls = 0;
  try
  {
    cxx14::unique_ptr<int, throwing_assign_deleter> src(
        new int(5), throwing_assign_deleter(&g_move_deleter_calls));
    cxx14::unique_ptr<int, throwing_assign_deleter> target(
        new int(6), throwing_assign_deleter(&g_move_deleter_calls));
    throwing_assign_deleter::armed() = true;
    target = cxx14::move(src);
    (void)target;
  }
  catch (...)
  {
    // 同 reset 逃逸路径口径：57=异常逃逸且「旧对象先删+src 已持有效」成立，
    // 58=逃逸但语义坏。terminate 路径仍走 55/56（handler）。
    std::exit((throwing_assign_deleter::armed() && g_move_deleter_calls >= 1)
                  ? 57
                  : 58);
  }
  std::exit(0); // 异常被吞 = 违反「move 赋值不得静默成功」；红信号
}

// 同上双通道谓词：55=terminate、57=异常逃逸。
bool move_assign_death_exit_ok(int wait_status)
{
  return ::testing::ExitedWithCode(55)(wait_status) ||
         ::testing::ExitedWithCode(57)(wait_status);
}

}

TEST(UniquePtr, default_construct)
{
  cxx14::unique_ptr<int> empty;
  EXPECT_EQ(static_cast<int*>(0), empty.get());
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_FALSE(empty);

  cxx14::unique_ptr<tracked> empty_tracked;
  EXPECT_EQ(static_cast<tracked*>(0), empty_tracked.get());
  EXPECT_FALSE(empty_tracked ? true : false);
}

TEST(UniquePtr, pointer_construct_and_observers)
{
  cxx14::unique_ptr<int> p(new int(7));
  ASSERT_NE(static_cast<int*>(0), p.get());
  EXPECT_EQ(7, *p);
  EXPECT_TRUE(static_cast<bool>(p));
  EXPECT_TRUE(p ? true : false);
  EXPECT_FALSE(!p);

  cxx14::unique_ptr<base> b(new base(9));
  EXPECT_EQ(9, b->base_value);
  EXPECT_EQ(1, b->kind());
}

TEST(UniquePtr, pointer_with_deleter_calls_exactly_once)
{
  del_stats stats;
  {
    cxx14::unique_ptr<int, int_deleter> p(new int(3), int_deleter(&stats));
    EXPECT_EQ(3, *p);
    EXPECT_EQ(0, stats.calls);
  }
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);
  EXPECT_EQ(0, stats.null_calls);

  del_stats stats2;
  {
    cxx14::unique_ptr<int, int_deleter> p(
        static_cast<int*>(0), int_deleter(&stats2));
    EXPECT_EQ(static_cast<int*>(0), p.get());
  }
  EXPECT_EQ(0, stats2.calls);
}

TEST(UniquePtr, move_construct_and_assign)
{
  del_stats stats;
  cxx14::unique_ptr<int, int_deleter> src(new int(5), int_deleter(&stats));
  int* const raw = src.get();

  cxx14::unique_ptr<int, int_deleter> moved(cxx14::move(src));
  EXPECT_EQ(raw, moved.get());
  EXPECT_EQ(static_cast<int*>(0), src.get());
  EXPECT_EQ(5, *moved);
  EXPECT_EQ(0, stats.calls);

  cxx14::unique_ptr<int, int_deleter> target(new int(6), int_deleter(&stats));
  target = cxx14::move(moved);
  EXPECT_EQ(raw, target.get());
  EXPECT_EQ(static_cast<int*>(0), moved.get());
  EXPECT_EQ(1, stats.calls);
  target.reset();
  EXPECT_EQ(2, stats.calls);
}

TEST(UniquePtr, converting_move)
{
  cxx14::unique_ptr<derived> d(new derived(10));
  derived* const raw_derived = d.get();
  base* const raw_base = raw_derived;

  cxx14::unique_ptr<base> b(cxx14::move(d));
  EXPECT_EQ(static_cast<derived*>(0), d.get());
  ASSERT_NE(static_cast<base*>(0), b.get());
  EXPECT_EQ(raw_base, b.get());
  EXPECT_EQ(10, b->base_value);
  EXPECT_EQ(2, b->kind());

  cxx14::unique_ptr<base> assigned(new base(1));
  cxx14::unique_ptr<derived> source(new derived(20));
  assigned = cxx14::move(source);
  EXPECT_EQ(static_cast<derived*>(0), source.get());
  EXPECT_EQ(20, assigned->base_value);
}

TEST(UniquePtr, tag_deleter_construction)
{
  del_stats stats;
  int_deleter deleter(&stats);
  cxx14::unique_ptr<int, int_deleter> p(
      new int(4), cxx14::tag<int_deleter>(deleter));
  EXPECT_EQ(4, *p);
  EXPECT_EQ(&stats, p.get_deleter().stats);
}

TEST(UniquePtr, destructor_releases_owned_object)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> p(new tracked(4));
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

TEST(UniquePtr, move_assign_deletes_old_then_adopts)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> target(new tracked(1));
    cxx14::unique_ptr<tracked> source(new tracked(2));
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<tracked*>(0), source.get());
    ASSERT_NE(static_cast<tracked*>(0), target.get());
    EXPECT_EQ(2, target->value);
    EXPECT_EQ(1, tracked::count().live);
    EXPECT_EQ(1, tracked::count().dtor);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

TEST(UniquePtr, release_reset_swap)
{
  del_stats stats;
  cxx14::unique_ptr<int, int_deleter> p(new int(1), int_deleter(&stats));
  p.reset(new int(2));
  EXPECT_EQ(2, *p);
  EXPECT_EQ(1, stats.calls);

  p.reset();
  EXPECT_EQ(static_cast<int*>(0), p.get());
  EXPECT_EQ(2, stats.calls);

  p.reset(new int(3));
  EXPECT_EQ(3, *p);
  EXPECT_EQ(2, stats.calls);

  p.reset(new int(4));
  EXPECT_EQ(4, *p);
  EXPECT_EQ(3, stats.calls);
}

TEST(UniquePtr, reset_throwing_deleter_terminates)
{
  std::terminate_handler old = std::set_terminate(&reset_terminate_handler);
  EXPECT_EXIT(reset_throwing_deleter_body(),
              reset_death_exit_ok,
              "");
  std::set_terminate(old);
}

TEST(UniquePtr, release_returns_pointer_without_deleting)
{
  del_stats stats;
  cxx14::unique_ptr<int, int_deleter> p(new int(8), int_deleter(&stats));
  int* const raw = p.release();
  ASSERT_NE(static_cast<int*>(0), raw);
  EXPECT_EQ(8, *raw);
  EXPECT_EQ(static_cast<int*>(0), p.get());
  EXPECT_EQ(0, stats.calls);
  delete raw;

  int* const empty = p.release();
  EXPECT_EQ(static_cast<int*>(0), empty);
  EXPECT_EQ(0, stats.calls);
}

TEST(UniquePtr, get_deleter)
{
  del_stats stats;
  cxx14::unique_ptr<int, int_deleter> p(new int(1), int_deleter(&stats));
  int_deleter& deleter = p.get_deleter();
  EXPECT_EQ(&stats, deleter.stats);

  const cxx14::unique_ptr<int, int_deleter>& cp = p;
  const int_deleter& const_deleter = cp.get_deleter();
  EXPECT_EQ(&stats, const_deleter.stats);

  cxx14::unique_ptr<int, int_deleter_fn> fp(new int(2), &delete_int);
  const int_deleter_fn& fn = fp.get_deleter();
  EXPECT_EQ(static_cast<int_deleter_fn>(&delete_int), fn);
  int* const fn_raw = fp.release();
  ASSERT_NE(static_cast<int*>(0), fn_raw);
  fn(fn_raw);

  int_deleter_fn deleter_obj = &delete_int;
  cxx14::unique_ptr<int, int_deleter_fn&> rp(new int(3), deleter_obj);
  int_deleter_fn& ref = rp.get_deleter();
  EXPECT_EQ(deleter_obj, ref);
  EXPECT_EQ(deleter_obj, &delete_int);
  rp.reset();
}

TEST(UniquePtr, bool_and_deref_contexts)
{
  cxx14::unique_ptr<int> p(new int(11));
  cxx14::unique_ptr<int> empty;
  EXPECT_EQ(11, *p);
  if (!p)
    {
      FAIL() << "非空的 unique_ptr 在 if 上下文应为真";
    }
  if (p)
    {
      EXPECT_EQ(11, *p);
    }
  EXPECT_TRUE(p && !empty);
  EXPECT_TRUE(p || !empty);

  p.reset();
  EXPECT_FALSE(static_cast<bool>(p));
  if (p)
    FAIL() << "空的 unique_ptr 在 if 上下文应为假";
  EXPECT_FALSE(p && p);
}

TEST(UniquePtr, swap_exchanges_pointer_and_deleter)
{
  del_stats stats_a;
  del_stats stats_b;
  cxx14::unique_ptr<int, int_deleter> a(new int(1), int_deleter(&stats_a));
  cxx14::unique_ptr<int, int_deleter> b(new int(2), int_deleter(&stats_b));
  int* const raw_a = a.get();
  int* const raw_b = b.get();

  a.swap(b);
  EXPECT_EQ(raw_b, a.get());
  EXPECT_EQ(raw_a, b.get());
  EXPECT_EQ(&stats_b, a.get_deleter().stats);
  EXPECT_EQ(&stats_a, b.get_deleter().stats);

  cxx14::swap(a, b);
  EXPECT_EQ(raw_a, a.get());
  EXPECT_EQ(raw_b, b.get());
  EXPECT_EQ(&stats_a, a.get_deleter().stats);
  EXPECT_EQ(&stats_b, b.get_deleter().stats);
}

TEST(UniquePtr, comparisons)
{
  cxx14::unique_ptr<int> empty1;
  cxx14::unique_ptr<int> empty2;
  cxx14::unique_ptr<int> nonnull(new int(1));

  EXPECT_TRUE(empty1 == empty2);
  EXPECT_FALSE(empty1 != empty2);
  EXPECT_FALSE(empty1 < empty2);
  EXPECT_TRUE(empty1 <= empty2);
  EXPECT_FALSE(empty1 > empty2);
  EXPECT_TRUE(empty1 >= empty2);

  EXPECT_FALSE(nonnull == empty1);
  EXPECT_TRUE(nonnull != empty1);
  EXPECT_FALSE(nonnull < empty1);
  EXPECT_FALSE(nonnull <= empty1);
  EXPECT_TRUE(nonnull > empty1);
  EXPECT_TRUE(nonnull >= empty1);

  EXPECT_TRUE(empty1 == 0);
  EXPECT_TRUE(0 == empty1);
  EXPECT_FALSE(empty1 != 0);
  EXPECT_FALSE(0 != empty1);
  EXPECT_FALSE(nonnull == 0);
  EXPECT_TRUE(nonnull != 0);
  EXPECT_TRUE(0 != nonnull);
  EXPECT_FALSE(nonnull < 0);
  EXPECT_TRUE(0 < nonnull);
  EXPECT_TRUE(0 < nonnull || nonnull < 0);
  EXPECT_TRUE(empty1 <= 0);
  EXPECT_TRUE(empty1 >= 0);
  EXPECT_FALSE(nonnull <= 0);
  EXPECT_TRUE(nonnull >= 0);
}

TEST(UniquePtr, comparisons_across_types)
{
  cxx14::unique_ptr<derived> d(new derived(1));
  cxx14::unique_ptr<base> b(cxx14::move(d));
  cxx14::unique_ptr<derived> d2(new derived(2));

  EXPECT_TRUE(b != d2);
  EXPECT_FALSE(b == d2);
  EXPECT_EQ((b.get() < d2.get()), (b < d2));
  EXPECT_EQ((b.get() <= d2.get()), (b <= d2));
  EXPECT_EQ((b.get() > d2.get()), (b > d2));
  EXPECT_EQ((b.get() >= d2.get()), (b >= d2));
  EXPECT_EQ(b.get() == d2.get(), b == d2);
}

TEST(UniquePtr, move_assign_throwing_deleter_copy_terminates)
{
  std::terminate_handler old = std::set_terminate(&move_assign_terminate_handler);
  EXPECT_EXIT(move_assign_throwing_deleter_body(),
              move_assign_death_exit_ok,
              "");
  std::set_terminate(old);
}
