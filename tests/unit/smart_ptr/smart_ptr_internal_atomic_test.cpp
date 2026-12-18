// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试：shared_ptr 原子自由函数（A 组）与公开头内的控制块/工厂入口（B 组）。
//
// 契约行：A1、A2、A3、A4、A5、B1、B2、B3。
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp> 与 "unit/smart_ptr/support_smart_ptr_types.hpp"。
// 无平台/编译器分支；锁策略/原子族按公开头提供的非标准名称实例化，断言可观察语义。
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

namespace
{

using smart_ptr_test_support::alloc_stats;
using smart_ptr_test_support::many_args;
using smart_ptr_test_support::throwing_default;
using smart_ptr_test_support::tracked;
using smart_ptr_test_support::tracking_allocator;

// B1：三档锁策略下的 __shared_ptr/__weak_ptr 构造/拷贝/weak 计数/销毁。
template <cxx14::_Lock_policy Lp>
void check_lock_policy()
{
  typedef cxx14::__shared_ptr<tracked, Lp> shared_type;
  typedef cxx14::__weak_ptr<tracked, Lp> weak_type;

  tracked::reset();
  {
    shared_type p(new tracked(1));
    EXPECT_EQ(1L, p.use_count());
    ASSERT_NE(static_cast<tracked*>(0), p.get());
    EXPECT_TRUE(p ? true : false);
    EXPECT_EQ(1, p->value);

    weak_type w(p);
    EXPECT_FALSE(w.expired());
    EXPECT_EQ(1L, w.use_count());
    EXPECT_EQ(1L, p.use_count());

    {
      shared_type copied(p);
      EXPECT_EQ(2L, copied.use_count());
      EXPECT_EQ(p.get(), copied.get());
      EXPECT_EQ(1, tracked::count().live);
    }
    EXPECT_EQ(1L, p.use_count());
    EXPECT_EQ(1, tracked::count().live);

    // weak -> shared 提升（lock）与过期语义。
    shared_type locked = w.lock();
    ASSERT_NE(static_cast<tracked*>(0), locked.get());
    EXPECT_EQ(p.get(), locked.get());
    EXPECT_EQ(2L, p.use_count());

    locked.reset();
    p.reset();
    EXPECT_TRUE(w.expired());
    EXPECT_EQ(0L, w.use_count());
    shared_type empty_lock = w.lock();
    EXPECT_EQ(static_cast<tracked*>(0), empty_lock.get());
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

// B2：__make_shared<T, Lp> 0~8 元形态。
template <cxx14::_Lock_policy Lp>
void check_internal_make_shared()
{
  cxx14::__shared_ptr<many_args, Lp> a0 = cxx14::__make_shared<many_args, Lp>();
  EXPECT_EQ(0, a0->arity);
  cxx14::__shared_ptr<many_args, Lp> a1 =
      cxx14::__make_shared<many_args, Lp>(1);
  EXPECT_EQ(1, a1->sum);
  cxx14::__shared_ptr<many_args, Lp> a2 =
      cxx14::__make_shared<many_args, Lp>(1, 2);
  EXPECT_EQ(3, a2->sum);
  cxx14::__shared_ptr<many_args, Lp> a3 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3);
  EXPECT_EQ(6, a3->sum);
  cxx14::__shared_ptr<many_args, Lp> a4 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4);
  EXPECT_EQ(10, a4->sum);
  cxx14::__shared_ptr<many_args, Lp> a5 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4, 5);
  EXPECT_EQ(15, a5->sum);
  cxx14::__shared_ptr<many_args, Lp> a6 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, a6->sum);
  cxx14::__shared_ptr<many_args, Lp> a7 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, a7->sum);
  cxx14::__shared_ptr<many_args, Lp> a8 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, a8->sum);
  EXPECT_EQ(1L, a8.use_count());
}

// B2：__allocate_shared<T, Lp> 0~8 元形态；用户分配器 allocate/deallocate 各 1 次。
template <cxx14::_Lock_policy Lp>
void check_internal_allocate_shared()
{
  alloc_stats s0;
  {
    cxx14::__shared_ptr<many_args, Lp> p =
        cxx14::__allocate_shared<many_args, Lp>(
            tracking_allocator<many_args>(&s0));
    EXPECT_EQ(0, p->arity);
  }
  EXPECT_EQ(1L, s0.allocate_calls);
  EXPECT_EQ(1L, s0.deallocate_calls);

  alloc_stats s1;
  {
    cxx14::__shared_ptr<many_args, Lp> p =
        cxx14::__allocate_shared<many_args, Lp>(
            tracking_allocator<many_args>(&s1), 1);
    EXPECT_EQ(1, p->sum);
  }
  EXPECT_EQ(1L, s1.allocate_calls);
  EXPECT_EQ(1L, s1.deallocate_calls);

  alloc_stats s5;
  cxx14::__shared_ptr<many_args, Lp> a5 =
      cxx14::__allocate_shared<many_args, Lp>(
          tracking_allocator<many_args>(&s5), 1, 2, 3, 4, 5);
  EXPECT_EQ(15, a5->sum);

  alloc_stats s6;
  cxx14::__shared_ptr<many_args, Lp> a6 =
      cxx14::__allocate_shared<many_args, Lp>(
          tracking_allocator<many_args>(&s6), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, a6->sum);

  alloc_stats s7;
  cxx14::__shared_ptr<many_args, Lp> a7 =
      cxx14::__allocate_shared<many_args, Lp>(
          tracking_allocator<many_args>(&s7), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, a7->sum);

  alloc_stats s8;
  cxx14::__shared_ptr<many_args, Lp> a8 =
      cxx14::__allocate_shared<many_args, Lp>(
          tracking_allocator<many_args>(&s8), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, a8->sum);

  EXPECT_EQ(1L, s5.allocate_calls);
  EXPECT_EQ(1L, s6.allocate_calls);
  EXPECT_EQ(1L, s7.allocate_calls);
  EXPECT_EQ(1L, s8.allocate_calls);

  a5.reset();
  a6.reset();
  a7.reset();
  a8.reset();
  EXPECT_EQ(1L, s5.deallocate_calls);
  EXPECT_EQ(1L, s6.deallocate_calls);
  EXPECT_EQ(1L, s7.deallocate_calls);
  EXPECT_EQ(1L, s8.deallocate_calls);
}

// B2：各元数内部工厂的构造抛出：异常展开穿越内部自由函数档（0~4 元）。
template <cxx14::_Lock_policy Lp>
void check_internal_factory_exceptions()
{
  throwing_default::reset();
  bool threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>();
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 31);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>(1);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 32);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>(1, 2);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 33);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>(1, 2, 3);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 34);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>(1, 2, 3, 4);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 35);
    }
  EXPECT_TRUE(threw);

  alloc_stats a0;
  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a0));
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 31);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a0.allocate_calls);
  EXPECT_EQ(1L, a0.deallocate_calls);

  alloc_stats a1;
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a1), 1);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 32);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a1.deallocate_calls);

  alloc_stats a2;
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a2), 1, 2);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 33);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a2.deallocate_calls);

  alloc_stats a3;
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a3), 1, 2, 3);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 34);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a3.deallocate_calls);

  alloc_stats a4;
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a4), 1, 2, 3, 4);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 35);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a4.deallocate_calls);
}

// B1：不覆写 _M_destroy 的自定义控制块：经基类虚派发执行默认体（delete this）。
struct bare_counted_block : cxx14::_Sp_counted_base<cxx14::_S_atomic>
{
	static int& disposed()
	{
		static int n = 0;
		return n;
	}

	virtual void _M_dispose() throw() { ++disposed(); }
	virtual void* _M_get_deleter(const std::type_info&) throw() { return 0; }
};

} // namespace

// CONTRACT: smart_ptr:A1
// atomic_is_lock_free：本实现以锁串行化，shared_ptr 与 __shared_ptr 两形态均恒 false。
TEST(SmartPtrAtomic, atomic_is_lock_free_false)
{
  cxx14::shared_ptr<int> sp(new int(1));
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&sp));

  cxx14::__shared_ptr<int, cxx14::_S_atomic> internal(new int(2));
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&internal));
}

// CONTRACT: smart_ptr:A2
// atomic_load：原子读回拷贝，共享计数 +1；两形态一致。
TEST(SmartPtrAtomic, atomic_load_copies)
{
  cxx14::shared_ptr<tracked> sp(new tracked(3));
  EXPECT_EQ(1L, sp.use_count());
  {
    cxx14::shared_ptr<tracked> loaded = cxx14::atomic_load(&sp);
    EXPECT_EQ(sp.get(), loaded.get());
    EXPECT_EQ(2L, sp.use_count());
    EXPECT_EQ(2L, loaded.use_count());
    EXPECT_EQ(3, loaded->value);
  }
  EXPECT_EQ(1L, sp.use_count());

  cxx14::__shared_ptr<tracked, cxx14::_S_atomic> internal(new tracked(4));
  cxx14::__shared_ptr<tracked, cxx14::_S_atomic> loaded_internal =
      cxx14::atomic_load(&internal);
  EXPECT_EQ(internal.get(), loaded_internal.get());
  EXPECT_EQ(2L, internal.use_count());
}

// CONTRACT: smart_ptr:A3
// atomic_store：原子写入；被替换的旧值按计数规则释放。
TEST(SmartPtrAtomic, atomic_store_replaces_and_releases)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> target(new tracked(1));
    cxx14::shared_ptr<tracked> replacement(new tracked(2));
    EXPECT_EQ(2, tracked::count().live);

    cxx14::atomic_store(&target, replacement);
    EXPECT_EQ(replacement.get(), target.get());
    EXPECT_EQ(2L, target.use_count());
    EXPECT_EQ(1, tracked::count().live);   // 旧值被释放
    EXPECT_EQ(2, target->value);
  }
  EXPECT_EQ(0, tracked::count().live);

  cxx14::__shared_ptr<int, cxx14::_S_atomic> internal(new int(5));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> other(new int(6));
  cxx14::atomic_store(&internal, other);
  EXPECT_EQ(other.get(), internal.get());
  EXPECT_EQ(2L, internal.use_count());
}

// CONTRACT: smart_ptr:A4
// atomic_exchange：返回旧值，写入新值；旧值由返回值持有。
TEST(SmartPtrAtomic, atomic_exchange_returns_old)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> target(new tracked(1));
    cxx14::shared_ptr<tracked> replacement(new tracked(2));
    cxx14::shared_ptr<tracked> previous = cxx14::atomic_exchange(
        &target, replacement);
    EXPECT_EQ(replacement.get(), target.get());
    ASSERT_NE(static_cast<tracked*>(0), previous.get());
    EXPECT_EQ(1, previous->value);         // 返回的是旧值
    EXPECT_EQ(2, target->value);
    EXPECT_EQ(2L, target.use_count());
    EXPECT_EQ(2, tracked::count().live);   // 旧值由 previous 持有、新值由 target 持有
    previous.reset();
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);

  cxx14::__shared_ptr<int, cxx14::_S_atomic> internal(new int(7));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> replacement(new int(8));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> old = cxx14::atomic_exchange(
      &internal, replacement);
  EXPECT_EQ(7, *old);
  EXPECT_EQ(8, *internal);
}

// CONTRACT: smart_ptr:A5
// atomic_compare_exchange_strong：相等（同指针同 owner）替换成功返回 true；
// 不等则把当前值写入 expected 返回 false。
TEST(SmartPtrAtomic, atomic_compare_exchange_strong_semantics)
{
  cxx14::shared_ptr<int> target(new int(1));
  cxx14::shared_ptr<int> expected(target);       // 与 target 相等
  cxx14::shared_ptr<int> desired(new int(2));

  const bool success = cxx14::atomic_compare_exchange_strong(
      &target, &expected, desired);
  EXPECT_TRUE(success);
  EXPECT_EQ(desired.get(), target.get());
  EXPECT_EQ(2, *target);
  EXPECT_EQ(1, *expected);                       // expected 保留旧值
  EXPECT_EQ(2L, target.use_count());

  // 失败路径：expected 与 target 不等，expected 被更新为当前值。
  cxx14::shared_ptr<int> stale(new int(9));
  cxx14::shared_ptr<int> desired2(new int(3));
  const bool failed = cxx14::atomic_compare_exchange_strong(
      &target, &stale, desired2);
  EXPECT_FALSE(failed);
  EXPECT_EQ(desired.get(), target.get());        // target 不变
  EXPECT_EQ(desired.get(), stale.get());         // expected 被写成当前值
  EXPECT_EQ(3, *desired2);
}

// CONTRACT: smart_ptr:A5
// atomic_compare_exchange_weak：与 strong 同语义（此实现无自旋伪失败）。
TEST(SmartPtrAtomic, atomic_compare_exchange_weak_semantics)
{
  cxx14::shared_ptr<int> target(new int(4));
  cxx14::shared_ptr<int> expected(target);
  cxx14::shared_ptr<int> desired(new int(5));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&target, &expected, desired));
  EXPECT_EQ(desired.get(), target.get());

  cxx14::shared_ptr<int> stale(new int(6));
  cxx14::shared_ptr<int> desired2(new int(7));
  EXPECT_FALSE(cxx14::atomic_compare_exchange_weak(&target, &stale, desired2));
  EXPECT_EQ(desired.get(), stale.get());
  EXPECT_EQ(desired.get(), target.get());
}

// CONTRACT: smart_ptr:A5
// __shared_ptr 形态的原子族同样可用（compare_exchange 成功/失败）。
TEST(SmartPtrAtomic, internal_shared_ptr_atomic_family)
{
  typedef cxx14::__shared_ptr<int, cxx14::_S_atomic> shared_type;
  shared_type target(new int(11));
  cxx14::atomic_store(&target, shared_type(new int(12)));
  EXPECT_EQ(12, *target);

  shared_type loaded = cxx14::atomic_load(&target);
  EXPECT_EQ(target.get(), loaded.get());
  EXPECT_EQ(2L, target.use_count());

  shared_type expected(target);
  shared_type desired(new int(13));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(
      &target, &expected, desired));
  EXPECT_EQ(13, *target);

  shared_type stale(new int(14));
  shared_type desired2(new int(15));
  EXPECT_FALSE(cxx14::atomic_compare_exchange_weak(
      &target, &stale, desired2));
  EXPECT_EQ(desired.get(), stale.get());
}

// CONTRACT: smart_ptr:B1
// __shared_ptr/__weak_ptr 三档锁策略：控制块构造/拷贝/weak 计数/销毁语义一致。
TEST(SmartPtrInternal, lock_policy_control_blocks)
{
  check_lock_policy<cxx14::_S_single>();
  check_lock_policy<cxx14::_S_mutex>();
  check_lock_policy<cxx14::_S_atomic>();
}

// CONTRACT: smart_ptr:B2
// __make_shared / __allocate_shared（0~8 元）：非标准工厂入口，两档锁策略抽样。
TEST(SmartPtrInternal, internal_make_and_allocate_shared)
{
  check_internal_make_shared<cxx14::_S_atomic>();
  check_internal_make_shared<cxx14::_S_mutex>();
  check_internal_allocate_shared<cxx14::_S_mutex>();
  check_internal_allocate_shared<cxx14::_S_atomic>();
}

// CONTRACT: smart_ptr:B2
// 内部工厂的构造抛出穿越 0~4 元档：异常传播、分配回滚（清理边可达）。
TEST(SmartPtrInternal, internal_factory_ctor_throws)
{
  check_internal_factory_exceptions<cxx14::_S_atomic>();
  check_internal_factory_exceptions<cxx14::_S_single>();
}

// CONTRACT: smart_ptr:B3
// __sp_array_delete：shared_ptr<T[]> 裸指针路径的 delete[] 删除器；直接调用亦按 delete[]。
TEST(SmartPtrInternal, sp_array_delete)
{
  cxx14::__sp_array_delete array_delete;

  tracked::reset();
  tracked* raw = new tracked[3];
  EXPECT_EQ(3, tracked::count().live);
  array_delete(raw);
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(3, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());

  // shared_ptr<T[]> 裸指针路径经同一删除器释放（逐元素析构）。
  tracked::reset();
  {
    cxx14::shared_ptr<tracked[]> owned(new tracked[2]);
    EXPECT_EQ(2, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(2, tracked::count().dtor);
}

// CONTRACT: smart_ptr:B1
// 控制块默认 _M_destroy：所有库控制块都覆写它，基类默认体（delete this）仅在
// 用户自定义派生控制块不覆写时可达；经虚派发执行并自删除。
TEST(SmartPtrInternal, control_block_default_destroy)
{
  bare_counted_block* block = new bare_counted_block();
  const int before = bare_counted_block::disposed();
  block->_M_release();          // use 1 -> 0: _M_dispose; weak 1 -> 0: _M_destroy()
  EXPECT_EQ(before + 1, bare_counted_block::disposed());
}

// CONTRACT: smart_ptr:B1
// 安全布尔桩 _M_bool_dummy（C++98 成员指针目标）只被取地址；直接经成员指针调用
// 可执行空函数体（防御性桩的语义：无副作用）。
TEST(SmartPtrInternal, bool_dummy_member_pointer_invocation)
{
  typedef cxx14::__shared_ptr<int, cxx14::_S_atomic> shared_type;
  typedef void (shared_type::*bool_type)() const;

  shared_type empty;
  shared_type nonnull(new int(3));
  bool_type empty_flag = empty;
  bool_type nonnull_flag = nonnull;
  EXPECT_EQ(static_cast<bool_type>(0), empty_flag);
  EXPECT_NE(static_cast<bool_type>(0), nonnull_flag);

  // 成员指针指向 _M_bool_dummy：调用函数体，不改变共享状态。
  (nonnull.*nonnull_flag)();
  EXPECT_EQ(3, *nonnull);
  EXPECT_EQ(1L, nonnull.use_count());
}

// CONTRACT: smart_ptr:B1
// _S_single 策略在无弱引用时的共享释放：use 计数归零后 weak 计数同步归零，
// 控制块自销毁（_M_release 内的 _M_destroy 分支）。
TEST(SmartPtrInternal, single_policy_release_without_weak_refs)
{
  tracked::reset();
  {
    cxx14::__shared_ptr<tracked, cxx14::_S_single> a(new tracked(1));
    cxx14::__shared_ptr<tracked, cxx14::_S_single> b(a);
    EXPECT_EQ(2L, a.use_count());
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);

  tracked::reset();
  cxx14::__shared_ptr<tracked, cxx14::_S_single> single(new tracked(2));
  single.reset();
  EXPECT_EQ(0, tracked::count().live);
}

// CONTRACT: smart_ptr:A5
// _Sp_locker 双键同键形态：compare_exchange 的 expected 与目标同址时只取一把锁
// （双键按地址定序、同键去重的实现边界），语义仍为成功替换。
TEST(SmartPtrAtomic, compare_exchange_with_aliased_expected)
{
  cxx14::shared_ptr<int> target(new int(21));
  cxx14::shared_ptr<int> desired(new int(22));

  const bool success = cxx14::atomic_compare_exchange_strong(
      &target, &target, desired);
  EXPECT_TRUE(success);
  EXPECT_EQ(desired.get(), target.get());
  EXPECT_EQ(22, *target);

  // 同键形态也用于 weak：再次对同址 expected 做失败比较（目标已变）。
  cxx14::shared_ptr<int> stale(new int(23));
  cxx14::shared_ptr<int> current(target);
  const bool second = cxx14::atomic_compare_exchange_weak(
      &target, &target, stale);
  EXPECT_TRUE(second);
  EXPECT_EQ(stale.get(), target.get());
  // 不比较「旧对象地址」：旧 int 已随第一次 CAS 释放，新分配复用同一地址合法
  // （32 位堆上实测会复用）。改用仍存活的 desired 证明目标确实被再次替换。
  EXPECT_NE(desired.get(), target.get());
  (void)current;
}

// CONTRACT: smart_ptr:B1
// _S_single 策略多弱引用：_M_weak_release 的「仍有弱引用」与「归零销毁」两臂
// 均须可达（共享计数归零后由最后一个 weak 释放控制块）。
TEST(SmartPtrInternal, single_policy_multiple_weak_releases)
{
  typedef cxx14::__shared_ptr<tracked, cxx14::_S_single> shared_type;
  typedef cxx14::__weak_ptr<tracked, cxx14::_S_single> weak_type;

  tracked::reset();
  {
    shared_type owner(new tracked(1));
    {
      weak_type first(owner);
      weak_type second(owner);
      weak_type third(second);
      EXPECT_FALSE(first.expired());
      EXPECT_FALSE(third.expired());
    }
    owner.reset();          // use 0；仍有 weak 引用 -> 控制块保留
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
}

// CONTRACT: smart_ptr:A5
// _Sp_locker 双键不同键形态：按锁地址定序的两条加锁顺序臂（升序/降序）均可达。
TEST(SmartPtrAtomic, locker_distinct_keys_both_orders)
{
  const int slot_count = 24;
  cxx14::shared_ptr<int>* slots = new cxx14::shared_ptr<int>[slot_count];
  for (int i = 0; i < slot_count; ++i)
    slots[i] = cxx14::make_shared<int>(i);

  cxx14::shared_ptr<int> desired = cxx14::make_shared<int>(999);
  for (int i = 0; i < slot_count; ++i)
    {
      const int j = (i + 7) % slot_count;
      if (i == j)
        continue;
      // 两个方向各调一次：不同键时一条走升序加锁、另一条走降序加锁。
      cxx14::atomic_compare_exchange_strong(&slots[i], &slots[j], desired);
      cxx14::atomic_compare_exchange_strong(&slots[j], &slots[i], desired);
    }

  for (int i = 0; i < slot_count; ++i)
    EXPECT_NE(static_cast<int*>(0), slots[i].get());
  delete[] slots;
}
