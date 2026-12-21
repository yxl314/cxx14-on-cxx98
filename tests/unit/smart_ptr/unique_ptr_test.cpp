// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试：unique_ptr<单对象> 的构造/移动/观察器/修改器/比较/删除器。
//
// 契约行：U1、U2、U3、U4、U5、U6、U7、U8、U9、U10、U11、U12、U13、U18。
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp> 与 "unit/smart_ptr/support_smart_ptr_types.hpp"。
// 无平台/编译器分支；断言对象 = 计数、get() 返回指针、异常是否抛出。
// 1.1.5：unique_ptr 的移动/析构/reset 等按 C++14 无条件 noexcept 语义标 throw()，
// 删除器抛异常时不再传播而是 terminate；对应断言改为死亡测试（自定义 terminate
// 处理器以确定退出码结束子进程）。移动路径以 reset 与移动赋值覆盖；移动构造的
// ctor-initializer 抛异常在 MSVC 上不触发 throw() terminate（宿主语义，见
// docs/验证/1.1.5/smart_ptr.md 补充），移动构造的 noexcept 声明由 C++14 断言锁定。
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

// 函数指针删除器（U18 的函数指针形态）。
void delete_int(int* p) { delete p; }

// ---- 1.1.5 throw() 死亡测试辅助（U4/U8）------------------------------------
// terminate 处理器不得返回：按子进程内可观察状态选择确定退出码，供 EXPECT_EXIT
// 观测；这样既能证明异常触发 terminate，也能证明终止前删除器已按语义执行。

int g_reset_deleter_calls = 0;

void reset_terminate_handler()
{
  // 删除器先 delete 旧值再 throw 42：calls==1 说明旧值已释放后命中 throw()。
  std::exit(g_reset_deleter_calls == 1 ? 51 : 52);
}

void reset_throwing_deleter_body()
{
  g_reset_deleter_calls = 0;
  cxx14::unique_ptr<int, throwing_int_deleter> p(
      new int(1), throwing_int_deleter(&g_reset_deleter_calls));
  p.reset(new int(2)); // 删除旧值（calls==1）后抛 42 → 命中 reset() 的 throw()
}

int g_move_deleter_calls = 0;

void move_assign_terminate_handler()
{
  // armed 说明已进入移动赋值；calls>=1 说明目标旧值已先删除（GCC/Clang 立即
  // terminate 时 calls==1；MSVC 在 terminate 前可能展开调用方栈，析构会再删除
  // 已接管的新值，故允许 calls>=1）。
  std::exit((throwing_assign_deleter::armed() && g_move_deleter_calls >= 1) ? 55 : 56);
}

void move_assign_throwing_deleter_body()
{
  throwing_assign_deleter::reset();
  g_move_deleter_calls = 0;
  cxx14::unique_ptr<int, throwing_assign_deleter> src(
      new int(5), throwing_assign_deleter(&g_move_deleter_calls));
  cxx14::unique_ptr<int, throwing_assign_deleter> target(
      new int(6), throwing_assign_deleter(&g_move_deleter_calls));
  throwing_assign_deleter::armed() = true;
  target = cxx14::move(src);
  (void)target;
}

} // namespace

// CONTRACT: smart_ptr:U1
// 默认构造：不持有对象、get()==0、安全布尔为假；默认删除器可默认构造。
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

// CONTRACT: smart_ptr:U2
// 裸指针构造：接管指针，*p 为所接管值、operator bool 为真。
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

// CONTRACT: smart_ptr:U3
// 指针 + 删除器构造：析构时删除器恰好被调用 1 次、收到非空指针。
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
  EXPECT_EQ(0, stats2.calls);   // 空指针不调用删除器
}

// CONTRACT: smart_ptr:U4
// 同型移动构造/移动赋值：目标保留指针，源置空；删除器随之转移。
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
  EXPECT_EQ(1, stats.calls);    // 旧值在接管前被删除
  target.reset();
  EXPECT_EQ(2, stats.calls);
}

// CONTRACT: smart_ptr:U5
// 派生 -> 基的转换移动：指针地址按基类子对象调整；源置空；删除器可转换。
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

  // 转换移动赋值：先删旧值，再接管派生对象。
  cxx14::unique_ptr<base> assigned(new base(1));
  cxx14::unique_ptr<derived> source(new derived(20));
  assigned = cxx14::move(source);
  EXPECT_EQ(static_cast<derived*>(0), source.get());
  EXPECT_EQ(20, assigned->base_value);
}

// CONTRACT: smart_ptr:U6
// 析构：非空则调用删除器释放所持对象；不泄漏（构造==析构）。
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

// CONTRACT: smart_ptr:U7
// 同型移动赋值：先删除旧值再接管，源置空；删除器一并转移。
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
    EXPECT_EQ(1, tracked::count().live);       // 旧值已删除
    EXPECT_EQ(1, tracked::count().dtor);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

// CONTRACT: smart_ptr:U8
// reset(pointer)/reset()：释放旧值、接管新值；reset() 置空。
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
  EXPECT_EQ(2, stats.calls);    // 此时只有 3 存活

  // 释放旧值后再接管新的，删除器调用计数递增。
  p.reset(new int(4));
  EXPECT_EQ(4, *p);
  EXPECT_EQ(3, stats.calls);
}

// CONTRACT: smart_ptr:U8
// reset() 为无条件 throw()（C++14 noexcept）语义：旧值先释放；删除器抛异常时
// 不向调用方传播，而是触发 terminate（C++14 std::unique_ptr 同语义）。
TEST(UniquePtr, reset_throwing_deleter_terminates)
{
  std::terminate_handler old = std::set_terminate(&reset_terminate_handler);
  EXPECT_EXIT(reset_throwing_deleter_body(), ::testing::ExitedWithCode(51), "");
  std::set_terminate(old);
}

// CONTRACT: smart_ptr:U9
// release：返回裸指针并置空，不调用删除器。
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

// CONTRACT: smart_ptr:U10
// CONTRACT: smart_ptr:U18
// 成员 get_deleter()：返回所存删除器引用（可变/const 两形态），类型匹配。
TEST(UniquePtr, get_deleter)
{
  del_stats stats;
  cxx14::unique_ptr<int, int_deleter> p(new int(1), int_deleter(&stats));
  int_deleter& deleter = p.get_deleter();
  EXPECT_EQ(&stats, deleter.stats);

  const cxx14::unique_ptr<int, int_deleter>& cp = p;
  const int_deleter& const_deleter = cp.get_deleter();
  EXPECT_EQ(&stats, const_deleter.stats);

  // 函数指针删除器形态：返回的是删除器（指针）本身的引用。
  cxx14::unique_ptr<int, int_deleter_fn> fp(new int(2), &delete_int);
  const int_deleter_fn& fn = fp.get_deleter();
  EXPECT_EQ(static_cast<int_deleter_fn>(&delete_int), fn);
  int* const fn_raw = fp.release();   // 先解除所有权，避免删除器与析构重复释放
  ASSERT_NE(static_cast<int*>(0), fn_raw);
  fn(fn_raw);

  // 引用删除器形态：删除器类型 D&，get_deleter 返回 D&。
  int_deleter_fn deleter_obj = &delete_int;
  cxx14::unique_ptr<int, int_deleter_fn&> rp(new int(3), deleter_obj);
  int_deleter_fn& ref = rp.get_deleter();
  EXPECT_EQ(deleter_obj, ref);
  EXPECT_EQ(deleter_obj, &delete_int);
  rp.reset();                          // 经所存引用删除器释放，避免泄漏
}

// CONTRACT: smart_ptr:U11
// operator* / operator-> / operator bool：解引用与上下文布尔。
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
  EXPECT_TRUE(p && !empty);        // && 上下文：非空且非空
  EXPECT_TRUE(p || !empty);        // || 上下文

  p.reset();
  EXPECT_FALSE(static_cast<bool>(p));
  if (p)
    FAIL() << "空的 unique_ptr 在 if 上下文应为假";
  EXPECT_FALSE(p && p);            // && 上下文：空对象为假
}

// CONTRACT: smart_ptr:U12
// swap（成员与非成员）：指针与删除器同时交换。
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

// CONTRACT: smart_ptr:U13
// 6 种比较：与 get() 的内建指针比较一致；空 vs 空、空 vs 非空、nullptr 两侧。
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
  EXPECT_FALSE(nonnull < empty1);        // 非空 > 空
  EXPECT_FALSE(nonnull <= empty1);
  EXPECT_TRUE(nonnull > empty1);
  EXPECT_TRUE(nonnull >= empty1);

  // nullptr 两侧：空对象与空指针常量相等/小于等价。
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

// CONTRACT: smart_ptr:U13
// 异型比较（派生/基转换后的指针）：与 get() 指针关系一致，且互补/反对称。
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

// CONTRACT: smart_ptr:U7
// 移动赋值为无条件 throw()（C++14 noexcept）语义：删除器复制赋值抛异常时触发
// terminate（目标旧值先删除；C++14 std::unique_ptr 同语义）。
TEST(UniquePtr, move_assign_throwing_deleter_copy_terminates)
{
  std::terminate_handler old = std::set_terminate(&move_assign_terminate_handler);
  EXPECT_EXIT(move_assign_throwing_deleter_body(), ::testing::ExitedWithCode(55), "");
  std::set_terminate(old);
}
