// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试：weak_ptr / lock / expired / enable_shared_from_this / bad_weak_ptr。
//
// 契约行：S5、S16、S17、S18、S19、S20。
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp> 与 "unit/smart_ptr/support_smart_ptr_types.hpp"。
// 无平台/编译器分支；断言对象 = use_count/expired/get()/控制块存活（分配器计次）/异常。
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

#include <exception>

namespace
{

using smart_ptr_test_support::alloc_stats;
using smart_ptr_test_support::base;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::esft_owner;
using smart_ptr_test_support::tracking_allocator;
using smart_ptr_test_support::tracked;

} // namespace

// CONTRACT: smart_ptr:S16
// weak_ptr()：空（expired、use_count()==0）；lock() 返回空且不抛。
TEST(WeakPtr, default_construct_and_reset)
{
  cxx14::weak_ptr<int> empty;
  EXPECT_TRUE(empty.expired());
  EXPECT_EQ(0L, empty.use_count());
  EXPECT_EQ(static_cast<int*>(0), empty.lock().get());

  empty.reset();
  EXPECT_TRUE(empty.expired());
}

// CONTRACT: smart_ptr:S16
// 从 shared_ptr / weak_ptr 构造：不增加 shared 计数；共享计数归零后 expired。
TEST(WeakPtr, construct_from_shared_and_weak)
{
  cxx14::shared_ptr<tracked> sp(new tracked(1));
  EXPECT_EQ(1L, sp.use_count());

  cxx14::weak_ptr<tracked> w(sp);
  EXPECT_EQ(1L, sp.use_count());       // weak 不增 shared 计数
  EXPECT_EQ(1L, w.use_count());
  EXPECT_FALSE(w.expired());

  cxx14::weak_ptr<tracked> copy(w);
  EXPECT_EQ(1L, sp.use_count());
  EXPECT_EQ(1L, w.use_count());        // use_count 报共享计数，weak 拷贝不增

  sp.reset();
  EXPECT_TRUE(w.expired());
  EXPECT_TRUE(copy.expired());
  EXPECT_EQ(0L, w.use_count());
}

// CONTRACT: smart_ptr:S16
// 赋值：来自 shared_ptr、来自 weak_ptr、tag 移动赋值；swap（成员/非成员）。
TEST(WeakPtr, assignment_and_swap)
{
  cxx14::shared_ptr<tracked> first(new tracked(2));
  cxx14::shared_ptr<tracked> second(new tracked(3));
  cxx14::weak_ptr<tracked> a;
  cxx14::weak_ptr<tracked> b;

  a = first;
  EXPECT_FALSE(a.expired());
  EXPECT_EQ(1L, first.use_count());

  b = a;
  EXPECT_EQ(1L, first.use_count());
  EXPECT_EQ(1L, b.use_count());

  b = second;
  EXPECT_FALSE(b.expired());
  EXPECT_EQ(1L, second.use_count());

  // tag 移动赋值：源被搬空（expired），目标接手。
  cxx14::weak_ptr<tracked> moved_source(second);
  EXPECT_FALSE(moved_source.expired());
  a = cxx14::move(moved_source);
  EXPECT_TRUE(moved_source.expired());
  EXPECT_FALSE(a.expired());
  EXPECT_EQ(second.get(), a.lock().get());

  // swap 成员与非成员：a=second、b=first -> 交换后 a=first、b=second。
  b = first;
  a.swap(b);
  EXPECT_EQ(first.get(), a.lock().get());
  EXPECT_EQ(second.get(), b.lock().get());

  cxx14::swap(a, b);
  EXPECT_EQ(second.get(), a.lock().get());
  EXPECT_EQ(first.get(), b.lock().get());
}

// CONTRACT: smart_ptr:S16
// tag 移动构造：目标接手 owner，源置空（不增 shared 计数）。
TEST(WeakPtr, tag_move_construct)
{
  cxx14::shared_ptr<tracked> sp(new tracked(4));
  cxx14::weak_ptr<tracked> source(sp);
  EXPECT_EQ(1L, sp.use_count());

  cxx14::weak_ptr<tracked> target(cxx14::move(source));
  EXPECT_TRUE(source.expired());
  EXPECT_FALSE(target.expired());
  EXPECT_EQ(1L, sp.use_count());
  EXPECT_EQ(sp.get(), target.lock().get());

  // 异型 tag 移动（派生 -> 基）。
  cxx14::shared_ptr<derived> sd(new derived(5));
  cxx14::weak_ptr<derived> wd(sd);
  cxx14::weak_ptr<base> wb(cxx14::move(wd));
  EXPECT_TRUE(wd.expired());
  cxx14::shared_ptr<base> locked = wb.lock();
  ASSERT_NE(static_cast<base*>(0), locked.get());
  EXPECT_EQ(5, locked->base_value);
  EXPECT_EQ(2, locked->kind());
}

// CONTRACT: smart_ptr:S17
// lock()：存活时 shared 计数 +1；过期返回空 shared_ptr 且不抛。
TEST(WeakPtr, lock_semantics)
{
  cxx14::weak_ptr<tracked> w;
  {
    cxx14::shared_ptr<tracked> sp(new tracked(6));
    w = sp;
    EXPECT_EQ(1L, sp.use_count());
    {
      cxx14::shared_ptr<tracked> locked = w.lock();
      ASSERT_NE(static_cast<tracked*>(0), locked.get());
      EXPECT_EQ(sp.get(), locked.get());
      EXPECT_EQ(2L, sp.use_count());
      EXPECT_EQ(6, locked->value);
    }
    EXPECT_EQ(1L, sp.use_count());
  }
  // 过期：lock 返回空，不抛异常。
  EXPECT_TRUE(w.expired());
  cxx14::shared_ptr<tracked> expired = w.lock();
  EXPECT_EQ(static_cast<tracked*>(0), expired.get());
  EXPECT_EQ(0L, expired.use_count());
}

// CONTRACT: smart_ptr:S18
// expired()/use_count()/owner_before()：过期判定、计数、owner 序。
TEST(WeakPtr, expired_count_and_owner_before)
{
  cxx14::shared_ptr<int> sp(new int(1));
  cxx14::weak_ptr<int> w(sp);
  EXPECT_FALSE(w.expired());
  EXPECT_EQ(1L, w.use_count());

  cxx14::weak_ptr<int> same(sp);
  EXPECT_EQ(1L, same.use_count());
  EXPECT_FALSE(w.owner_before(same));
  EXPECT_FALSE(same.owner_before(w));

  cxx14::shared_ptr<int> other(new int(2));
  cxx14::weak_ptr<int> different(other);
  EXPECT_EQ(w.owner_before(different), !different.owner_before(w));

  // shared_ptr 与 weak_ptr 之间的 owner_before 两个方向都可用。
  EXPECT_FALSE(w.owner_before(sp));
  EXPECT_FALSE(sp.owner_before(w));
  EXPECT_EQ(sp.owner_before(other), w.owner_before(different));

  sp.reset();
  EXPECT_TRUE(w.expired());
  EXPECT_EQ(0L, w.use_count());
}

// CONTRACT: smart_ptr:S16
// weak 计数管理控制块生命周期：shared 计数归零后控制块仍存活，weak 释放才归还分配。
TEST(WeakPtr, weak_count_keeps_control_block_alive)
{
  alloc_stats stats;
  cxx14::weak_ptr<int> w;
  {
    cxx14::shared_ptr<int> sp = cxx14::allocate_shared<int>(
        tracking_allocator<int>(&stats), 8);
    w = sp;
    EXPECT_EQ(1L, stats.allocate_calls);
    EXPECT_EQ(0L, stats.deallocate_calls);
  }
  EXPECT_TRUE(w.expired());
  EXPECT_EQ(0L, stats.deallocate_calls);   // 弱引用仍持有控制块

  {
    cxx14::shared_ptr<int> relocked = w.lock();
    EXPECT_EQ(static_cast<int*>(0), relocked.get());   // 已过期：空
  }
  w.reset();
  EXPECT_EQ(1L, stats.deallocate_calls);
}

// CONTRACT: smart_ptr:S5
// shared_ptr(const weak_ptr&)：过期 weak 抛 bad_weak_ptr；存活则 shared 计数 +1。
TEST(WeakPtr, shared_from_weak)
{
  cxx14::weak_ptr<tracked> w;
  {
    cxx14::shared_ptr<tracked> sp(new tracked(7));
    w = sp;
    EXPECT_EQ(1L, sp.use_count());
    cxx14::shared_ptr<tracked> revived(w);
    EXPECT_EQ(sp.get(), revived.get());
    EXPECT_EQ(2L, sp.use_count());
    EXPECT_EQ(2L, revived.use_count());
  }
  EXPECT_TRUE(w.expired());

  bool threw = false;
  try
    {
      cxx14::shared_ptr<tracked> should_throw(w);
      (void)should_throw;
    }
  catch (const cxx14::bad_weak_ptr&)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
}

// CONTRACT: smart_ptr:S19
// enable_shared_from_this：make_shared 路径返回既有 owner 的 shared_ptr。
TEST(WeakPtr, enable_shared_from_this_make_shared)
{
  cxx14::shared_ptr<esft_owner> owner = cxx14::make_shared<esft_owner>(3);
  EXPECT_EQ(1L, owner.use_count());

  cxx14::shared_ptr<esft_owner> from_this = owner->shared_from_this();
  EXPECT_EQ(owner.get(), from_this.get());
  EXPECT_EQ(2L, owner.use_count());
  EXPECT_EQ(2L, from_this.use_count());
  EXPECT_EQ(3, from_this->value);

  from_this.reset();
  EXPECT_EQ(1L, owner.use_count());
}

// CONTRACT: smart_ptr:S19
// enable_shared_from_this：raw new 路径与 const 形态；绑定的是同一控制块。
TEST(WeakPtr, enable_shared_from_this_raw_and_const)
{
  cxx14::shared_ptr<esft_owner> owner(new esft_owner(9));
  cxx14::shared_ptr<esft_owner> from_this = owner->shared_from_this();
  EXPECT_EQ(owner.get(), from_this.get());
  EXPECT_EQ(2L, owner.use_count());

  const cxx14::shared_ptr<esft_owner>& const_owner = owner;
  cxx14::shared_ptr<const esft_owner> from_const =
      const_owner->shared_from_this();
  EXPECT_EQ(const_cast<const esft_owner*>(owner.get()), from_const.get());
  EXPECT_EQ(3L, owner.use_count());
  EXPECT_EQ(9, from_const->value);
}

// CONTRACT: smart_ptr:S19
// enable_shared_from_this：从 null 裸指针构造 shared_ptr 时，控制块不绑定弱引用
// （__enable_shared_from_this_helper 的 __pe==0 防御臂；空 owner 保持空）。
TEST(WeakPtr, enable_shared_from_this_null_raw_pointer)
{
  cxx14::shared_ptr<esft_owner> empty((esft_owner*)0);
  EXPECT_EQ(static_cast<esft_owner*>(0), empty.get());
  EXPECT_FALSE(static_cast<bool>(empty));
}

// CONTRACT: smart_ptr:S16
// 初始化顺序边（文档化已知行为）：未绑定 owner 的对象调用 shared_from_this 抛
// bad_weak_ptr，而不是返回空 shared_ptr。
TEST(WeakPtr, unowned_shared_from_this_throws_bad_weak_ptr)
{
  esft_owner stack_object(1);
  bool threw = false;
  try
    {
      cxx14::shared_ptr<esft_owner> p = stack_object.shared_from_this();
      (void)p;
    }
  catch (const cxx14::bad_weak_ptr&)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
}

// CONTRACT: smart_ptr:S20
// bad_weak_ptr：继承 std::exception；what() 非空；可作为 std::exception 捕获。
TEST(WeakPtr, bad_weak_ptr_type)
{
  cxx14::bad_weak_ptr exception;
  const std::exception& as_std_exception = exception;
  const char* what = as_std_exception.what();
  ASSERT_NE(static_cast<const char*>(0), what);
  EXPECT_NE(0, static_cast<int>(*what));

  // 值语义：拷贝后 what() 仍有效。
  cxx14::bad_weak_ptr copy(exception);
  EXPECT_NE(static_cast<const char*>(0), copy.what());

  // 可作为 std::exception 捕获（不依赖文案）。
  bool caught = false;
  try
    {
      throw cxx14::bad_weak_ptr();
    }
  catch (const std::exception&)
    {
      caught = true;
    }
  EXPECT_TRUE(caught);
}

// CONTRACT: smart_ptr:S16
// 异型 weak 赋值到非空目标：源/目标共享计数按弱引用规则更新（旧 owner 弱引用释放）。
TEST(WeakPtr, cross_type_assignment_overwrites_existing)
{
  cxx14::shared_ptr<derived> sd(new derived(11));
  cxx14::shared_ptr<base> sb(new base(12));
  cxx14::weak_ptr<derived> wd(sd);
  cxx14::weak_ptr<base> wb(sb);

  EXPECT_FALSE(wb.expired());
  wb = wd;                        // 覆盖非空目标
  ASSERT_NE(static_cast<base*>(0), wb.lock().get());
  EXPECT_EQ(11, wb.lock()->base_value);

  // 同型 weak 拷贝赋值到非空目标。
  cxx14::weak_ptr<derived> wd2(sd);
  cxx14::weak_ptr<derived> wd3(wd);
  wd3 = wd2;
  EXPECT_EQ(sd.get(), wd3.lock().get());

  // 目标旧 owner 的弱引用释放：sb 销毁后 wb 已指向 sd 的对象，故不 expired。
  sb.reset();
  EXPECT_FALSE(wb.expired());
  sd.reset();
  EXPECT_TRUE(wb.expired());
}

// CONTRACT: smart_ptr:S16
// 空 weak_ptr 的复制/赋值/tag 移动：弱计数路径不触碰，语义保持空。
TEST(WeakPtr, empty_copy_assign_and_tag_move)
{
  cxx14::weak_ptr<int> empty;
  cxx14::weak_ptr<int> copy(empty);
  EXPECT_TRUE(copy.expired());
  EXPECT_EQ(0L, copy.use_count());

  cxx14::weak_ptr<int> other;
  other = empty;
  EXPECT_TRUE(other.expired());

  other = cxx14::move(empty);
  EXPECT_TRUE(other.expired());
  EXPECT_TRUE(empty.expired());

  // 从空 shared_ptr 构造 weak / 赋值：保持空。
  cxx14::shared_ptr<int> no_owner;
  cxx14::weak_ptr<int> from_shared(no_owner);
  EXPECT_TRUE(from_shared.expired());
  from_shared = no_owner;
  EXPECT_TRUE(from_shared.expired());

  // 非空 weak 赋空：弱引用释放、目标回到空。
  cxx14::shared_ptr<int> sp(new int(1));
  cxx14::weak_ptr<int> alive(sp);
  EXPECT_FALSE(alive.expired());
  alive = cxx14::weak_ptr<int>();
  EXPECT_TRUE(alive.expired());
  sp.reset();
}
