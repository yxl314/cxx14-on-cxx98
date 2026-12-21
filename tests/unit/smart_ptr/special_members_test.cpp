// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试：特殊成员 / delete / default / 访问控制（1.1.3 第一轮）。
//
// 审计面（docs/验证/1.1.3/smart_ptr.md）：
//   * delete→private 封印：`unique_ptr` / `unique_ptr<T[]>` 拷贝构造/赋值（C++14
//     `= delete`，C++98 private 未定义）编译期拒绝；`_Sp_counted_ptr`/`_Sp_locker`
//     的拷贝封印（GCC 6.4 `= delete`）本轮从「public 声明未定义（链接期失败）」
//     修为 private（编译期拒绝）；`make_unique<T[N]>` 已知长度以省略号重载 +
//     静态断言等价拒绝。
//   * default：`shared_ptr`/`weak_ptr` 的默认构造、拷贝构造/赋值（C++14
//     `= default` 等价）；`bad_weak_ptr` 隐式特殊成员；`default_delete` 默认
//     构造/拷贝/转换；`unique_ptr` 默认构造（要求 deleter 可默认构造）。
//   * 访问控制：`enable_shared_from_this` 特殊成员 protected（直接实例化拒绝，
//     派生类可用）；`unique_ptr`/`shared_ptr` 拷贝可用性按 C++14 语义。
//   * move-only：`unique_ptr` 经 `cxx14::tag` 载体移动（源置空、删除器转移），
//     不可拷贝；`shared_ptr`/`weak_ptr` 可拷贝。
//
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp> 与
// "unit/smart_ptr/support_smart_ptr_types.hpp"；无平台/编译器/标准分支。
// 负向（拷贝/赋值必须编译失败）由桌面探针
// /home/wpx/桌面/tmp/cxx14-113-probes-smart/run_special_members_probes.py 锁定。
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

#include <exception>

namespace
{

using smart_ptr_test_support::esft_owner;
using smart_ptr_test_support::int_deleter;

} // namespace

// delete→private：unique_ptr 默认构造可用、经 tag 移动（move-only 正向），
// 拷贝封印由探针在编译期锁定（C++14 `= delete` 的 C++98 private 等价）。
TEST(SmartPtrSpecialMembers, UniquePtrMoveOnlyThroughTag)
{
  cxx14::unique_ptr<int> empty;
  EXPECT_EQ(static_cast<int*>(0), empty.get());

  cxx14::unique_ptr<int> source(new int(1));
  cxx14::unique_ptr<int> moved(cxx14::move(source));
  EXPECT_EQ(static_cast<int*>(0), source.get());
  ASSERT_TRUE(moved.get() != 0);
  EXPECT_EQ(1, *moved);

  cxx14::unique_ptr<int> assigned;
  assigned = cxx14::move(moved);
  EXPECT_EQ(static_cast<int*>(0), moved.get());
  ASSERT_TRUE(assigned.get() != 0);
  EXPECT_EQ(1, *assigned);

  /* 数组特化同形：默认构造 + tag 移动；拷贝封印同为 private。 */
  cxx14::unique_ptr<int[]> array_source(new int[2]());
  cxx14::unique_ptr<int[]> array_moved(cxx14::move(array_source));
  EXPECT_EQ(static_cast<int*>(0), array_source.get());
  ASSERT_TRUE(array_moved.get() != 0);
  array_moved[1] = 7;
  EXPECT_EQ(7, array_moved[1]);
}

// default：default_delete 的默认构造 / 拷贝构造 / 拷贝赋值 / 跨类型转换，
// 以及作为 unique_ptr 默认删除器的默认构造（unique_ptr 默认构造前置条件）。
TEST(SmartPtrSpecialMembers, DefaultDeleteSpecialMembers)
{
  cxx14::default_delete<int> first;
  cxx14::default_delete<int> second(first);
  second = first;

  const cxx14::default_delete<const int> converted(first);
  (void)converted;

  int* pointer = new int(3);
  second(pointer);

  cxx14::unique_ptr<int> default_deleter_owner(new int(4));
  const cxx14::default_delete<int>& deleter =
      default_deleter_owner.get_deleter();
  (void)deleter;

  /* 带状态删除器同样要求可默认构造的删除器形态（int_deleter 有默认实参）。 */
  cxx14::unique_ptr<int, int_deleter> custom(new int(5));
  EXPECT_EQ(5, *custom);
}

// default：shared_ptr 默认构造 + 拷贝构造/赋值（C++14 `= default` 等价）+
// tag 移动转移（源置空）。
TEST(SmartPtrSpecialMembers, SharedPtrDefaultedCopyAndMove)
{
  cxx14::shared_ptr<int> empty;
  EXPECT_EQ(static_cast<int*>(0), empty.get());
  EXPECT_EQ(0L, empty.use_count());

  cxx14::shared_ptr<int> source(new int(1));
  EXPECT_EQ(1L, source.use_count());

  cxx14::shared_ptr<int> copied(source);
  EXPECT_EQ(2L, source.use_count());
  EXPECT_EQ(source.get(), copied.get());

  cxx14::shared_ptr<int> assigned;
  assigned = copied;
  EXPECT_EQ(3L, source.use_count());
  EXPECT_EQ(source.get(), assigned.get());

  cxx14::shared_ptr<int> moved(cxx14::move(source));
  EXPECT_EQ(static_cast<int*>(0), source.get());
  EXPECT_EQ(3L, moved.use_count());
}

// default：weak_ptr 默认构造 / 拷贝构造 / 拷贝赋值 / 来自 shared_ptr 的转换。
TEST(SmartPtrSpecialMembers, WeakPtrDefaultedSpecialMembers)
{
  cxx14::weak_ptr<int> empty;
  EXPECT_TRUE(empty.expired());
  EXPECT_EQ(0L, empty.use_count());

  cxx14::shared_ptr<int> owner(new int(2));
  cxx14::weak_ptr<int> from_shared(owner);
  cxx14::weak_ptr<int> copied(from_shared);
  cxx14::weak_ptr<int> assigned;
  assigned = copied;
  EXPECT_EQ(1L, copied.use_count());
  EXPECT_EQ(1L, assigned.use_count());
  EXPECT_EQ(owner.get(), assigned.lock().get());

  cxx14::weak_ptr<int> assigned_from_shared;
  assigned_from_shared = owner;
  EXPECT_EQ(owner.get(), assigned_from_shared.lock().get());

  owner.reset();
  EXPECT_TRUE(copied.expired());
  EXPECT_TRUE(assigned.expired());
}

// default：bad_weak_ptr 隐式特殊成员（默认构造/拷贝构造/拷贝赋值）+ what()。
TEST(SmartPtrSpecialMembers, BadWeakPtrSpecialMembers)
{
  const cxx14::bad_weak_ptr error = cxx14::bad_weak_ptr();
  cxx14::bad_weak_ptr copied(error);
  cxx14::bad_weak_ptr assigned;
  assigned = copied;
  EXPECT_TRUE(error.what() != 0);
  EXPECT_TRUE(*error.what() != '\0');

  bool caught = false;
  try
    {
      throw error;
    }
  catch (const std::exception& exception)
    {
      caught = true;
      EXPECT_TRUE(exception.what() != 0);
    }
  EXPECT_TRUE(caught);
}

// 访问控制：enable_shared_from_this 的特殊成员 protected——直接实例化拒绝
// （探针锁定），派生类可构造/拷贝并正常使用 shared_from_this。
TEST(SmartPtrSpecialMembers, EnableSharedFromThisProtectedMembers)
{
  cxx14::shared_ptr<esft_owner> owner = cxx14::make_shared<esft_owner>(3);
  cxx14::shared_ptr<esft_owner> from_this = owner->shared_from_this();
  EXPECT_EQ(owner.get(), from_this.get());

  esft_owner stack_like(4);
  esft_owner stack_copy(stack_like);
  EXPECT_EQ(4, stack_copy.value);

  cxx14::shared_ptr<esft_owner> raw_owner(new esft_owner(5));
  cxx14::shared_ptr<esft_owner> raw_from_this = raw_owner->shared_from_this();
  EXPECT_EQ(raw_owner.get(), raw_from_this.get());
}

// 访问控制/特殊成员修复的回归：_Sp_locker（原子自由函数的内部锁）拷贝封印后，
// 原子 load/store/exchange/compare_exchange 仍正常工作（内部只用非拷贝路径）。
TEST(SmartPtrSpecialMembers, AtomicOperationsStillWorkAfterLockerSeal)
{
  const cxx14::shared_ptr<int> source(new int(6));
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&source));

  cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&source);
  EXPECT_EQ(source.get(), loaded.get());
  EXPECT_EQ(2L, source.use_count());

  cxx14::shared_ptr<int> target(new int(7));
  cxx14::atomic_store(&target, loaded);
  EXPECT_EQ(source.get(), target.get());

  cxx14::shared_ptr<int> previous = cxx14::atomic_exchange(&target, loaded);
  EXPECT_EQ(source.get(), target.get());
  EXPECT_EQ(source.get(), previous.get());

  cxx14::shared_ptr<int> expected(source);
  cxx14::shared_ptr<int> desired(new int(8));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&target, &expected, desired));
  EXPECT_EQ(desired.get(), target.get());
}

// move-only：unique_ptr 的删除器在 tag 移动中按 C++14 move 语义转移；
// 删除器可默认构造（默认构造前置条件）+ 状态可观察。
TEST(SmartPtrSpecialMembers, UniquePtrMoveTransfersDeleter)
{
  smart_ptr_test_support::del_stats stats;
  cxx14::unique_ptr<int, int_deleter> source(new int(9), int_deleter(&stats));
  cxx14::unique_ptr<int, int_deleter> target(cxx14::move(source));
  EXPECT_EQ(static_cast<int*>(0), source.get());
  ASSERT_TRUE(target.get() != 0);
  EXPECT_EQ(9, *target);
  EXPECT_EQ(&stats, target.get_deleter().stats);

  target.reset();
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);
}
