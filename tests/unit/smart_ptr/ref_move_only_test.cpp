// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试：ref 限定 / 左值·右值对象调用 / move-only 载体（1.1.2 第一轮）。
//
// 审计面（docs/验证/1.1.2/smart_ptr.md）：
//   * C++14 <memory> 智能指针公开面**没有任何 ref-qualified 成员**（GCC 6.4 与
//     本机 C++14 标准库均为 0 处 `) &`/`) &&`）⇒ 无 ref 限定可模拟；可观察等价
//     要求是「所有成员在左值/右值对象上同样可调用」——本文件用右值临时量逐类
//     调用观察器/修改器固化（若误加 `&` 限定会编译失败）；
//   * 左右值调用边界：move ctor/assign、异型转换移动、shared_ptr←unique_ptr
//     接管均以 `cxx14::move(x)` 的 tag 载体表达（C++14 的 `&&` 形参近似，B 类）；
//     纯右值临时量/函数返回/copy-init 等 C++14 形态受 C++98 无 T&& 限制（B 类，
//     由桌面探针 `run_ref_probes.py` 负向/边界矩阵登记）；
//   * move-only 载体：unique_ptr 拷贝封印（private 未定义）、make_unique 返回
//     `cxx14::rvalue<unique_ptr>` 载体的直接初始化/赋值/移交、载体「复制即转移」
//     不产生双所有权（live 计数恰 1）。
//
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp> 与
// "unit/smart_ptr/support_smart_ptr_types.hpp"；无平台/编译器/标准分支。
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

namespace
{

using smart_ptr_test_support::base;
using smart_ptr_test_support::del_stats;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::int_deleter;
using smart_ptr_test_support::tracked;

} // namespace

// C++14 智能指针公开面没有 ref-qualified 成员：右值唯一指针临时量上的
// 观察器/修改器必须可调用（C++14 与 C++98 均无 ref 限定，行为一致）。
TEST(RefMoveOnly, RvalueUniquePtrMemberInvocation)
{
  int* released = cxx14::unique_ptr<int>(new int(1)).release();
  ASSERT_TRUE(released != 0);
  EXPECT_EQ(1, *released);
  delete released;

  /* 临时量全表达式内观察：解引用/取指针与临时量同一完整表达式。 */
  EXPECT_EQ(2, *cxx14::unique_ptr<int>(new int(2)).get());
  EXPECT_EQ(3, *cxx14::unique_ptr<int>(new int(3)));

  EXPECT_TRUE(cxx14::unique_ptr<int>(new int(4)) ? true : false);
  EXPECT_FALSE(!cxx14::unique_ptr<int>(new int(5)));

  cxx14::unique_ptr<int> other(new int(6));
  cxx14::unique_ptr<int>(new int(7)).swap(other);
  EXPECT_EQ(7, *other); /* 交换后临时量持有原 6 并在整表达式结束时释放 */

  cxx14::unique_ptr<int>(new int(8)).reset();
  cxx14::default_delete<int>& deleter =
      cxx14::unique_ptr<int>(new int(9)).get_deleter();
  (void)deleter;

  /* 右值临时量的析构必须释放对象（live 计数归零）。 */
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> temporary(new tracked(10));
    EXPECT_EQ(1, tracked::count().live);
    EXPECT_TRUE(temporary.get() != 0);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().ctor);
  EXPECT_EQ(1, tracked::count().dtor);
}

// C++14 shared_ptr/weak_ptr 同样无 ref-qualified 成员：右值临时量调用必须可用。
TEST(RefMoveOnly, RvalueSharedAndWeakPtrMemberInvocation)
{
  EXPECT_EQ(1L, cxx14::shared_ptr<int>(new int(1)).use_count());
  EXPECT_FALSE(cxx14::shared_ptr<int>(new int(2)).owner_before(
      cxx14::shared_ptr<int>()));
  EXPECT_TRUE(cxx14::shared_ptr<int>(new int(3)) ? true : false);

  EXPECT_EQ(4, *cxx14::shared_ptr<int>(new int(4)).get());
  EXPECT_EQ(5, *cxx14::shared_ptr<int>(new int(5)));

  cxx14::shared_ptr<int> other(new int(6));
  cxx14::shared_ptr<int>(new int(7)).swap(other);
  EXPECT_EQ(7, *other);

  cxx14::shared_ptr<int>(new int(8)).reset();

  cxx14::shared_ptr<int> owner(new int(9));
  cxx14::weak_ptr<int> weak(owner);
  EXPECT_EQ(1L, cxx14::weak_ptr<int>(weak).use_count());
  EXPECT_FALSE(cxx14::weak_ptr<int>(weak).expired());
  EXPECT_TRUE(cxx14::weak_ptr<int>(weak).lock().get() != 0);
  EXPECT_FALSE(cxx14::weak_ptr<int>(weak).owner_before(cxx14::weak_ptr<int>()));
  cxx14::weak_ptr<int>(weak).reset();
}

// 左右值调用边界：move ctor/assign 以 cxx14::move 的 tag 载体表达；源对象置空、
// 目标接管；异型转换移动与 shared_ptr←unique_ptr 接管同理（C++14 && 形参的近似）。
TEST(RefMoveOnly, MoveConstructorAndAssignmentFromTag)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> source(new tracked(1));
    cxx14::unique_ptr<tracked> target(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    ASSERT_TRUE(target.get() != 0);
    EXPECT_EQ(1, target->value);
    EXPECT_EQ(1, tracked::count().live);

    cxx14::unique_ptr<tracked> assigned(new tracked(2));
    EXPECT_EQ(2, tracked::count().live);
    assigned = cxx14::move(target);
    EXPECT_TRUE(target.get() == 0);
    EXPECT_EQ(1, tracked::count().live); /* new tracked(2) 已被旧值删除 */
    EXPECT_EQ(1, assigned->value);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(tracked::count().ctor, tracked::count().dtor);

  /* 派生→基转换移动（unique_ptr） */
  {
    cxx14::unique_ptr<derived> source(new derived(3));
    cxx14::unique_ptr<base> target(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    ASSERT_TRUE(target.get() != 0);
    EXPECT_EQ(3, target->base_value);
  }

  /* shared_ptr move 与异型转换移动 */
  {
    cxx14::shared_ptr<derived> source(new derived(4));
    cxx14::shared_ptr<base> target(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    EXPECT_EQ(1L, target.use_count());
    EXPECT_EQ(4, target->base_value);

    cxx14::shared_ptr<base> assigned;
    assigned = cxx14::move(target);
    EXPECT_TRUE(target.get() == 0);
    EXPECT_EQ(1L, assigned.use_count());
  }

  /* shared_ptr ← unique_ptr 右值接管（移动语义的跨类型边界） */
  {
    cxx14::unique_ptr<derived> source(new derived(5));
    cxx14::shared_ptr<base> target(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    EXPECT_EQ(1L, target.use_count());
    EXPECT_EQ(5, target->base_value);
  }

  /* weak_ptr tag 移动 */
  {
    cxx14::shared_ptr<int> owner(new int(6));
    cxx14::weak_ptr<int> source(owner);
    cxx14::weak_ptr<int> target(cxx14::move(source));
    EXPECT_TRUE(source.expired());
    EXPECT_EQ(1L, target.use_count());
    cxx14::weak_ptr<int> assigned;
    assigned = cxx14::move(target);
    EXPECT_TRUE(target.expired());
    EXPECT_EQ(1L, assigned.use_count());
  }
}

// move-only 载体：make_unique 返回 cxx14::rvalue<unique_ptr> 载体；直接初始化/
// 赋值/移交到 unique_ptr 与 shared_ptr 均可用（C++98 无 T&& 的载体近似）。
TEST(RefMoveOnly, MoveOnlyFactoryCarrierResults)
{
  cxx14::unique_ptr<int> owner(cxx14::make_unique<int>(1));
  ASSERT_TRUE(owner.get() != 0);
  EXPECT_EQ(1, *owner);

  owner = cxx14::make_unique<int>(2);
  EXPECT_EQ(2, *owner);

  cxx14::unique_ptr<int> moved_owner(cxx14::move(cxx14::make_unique<int>(3)));
  ASSERT_TRUE(moved_owner.get() != 0);
  EXPECT_EQ(3, *moved_owner);

  cxx14::shared_ptr<int> shared_owner(cxx14::make_unique<int>(4));
  EXPECT_EQ(1L, shared_owner.use_count());
  EXPECT_EQ(4, *shared_owner);

  cxx14::shared_ptr<int> moved_shared(
      cxx14::move(cxx14::make_unique<int>(5)));
  EXPECT_EQ(1L, moved_shared.use_count());
  EXPECT_EQ(5, *moved_shared);

  /* 载体 copy-init（复制即转移）与 lvalue 消费（契约 #4 的单次消费语义）。 */
  cxx14::rvalue<cxx14::unique_ptr<int> > carried = cxx14::make_unique<int>(6);
  ASSERT_FALSE(carried.empty());
  cxx14::rvalue<cxx14::unique_ptr<int> > second = carried;
  EXPECT_TRUE(carried.empty());
  ASSERT_FALSE(second.empty());
  cxx14::unique_ptr<int> consumed(second);
  ASSERT_TRUE(consumed.get() != 0);
  EXPECT_EQ(6, *consumed);
}

// move-only 载体不产生双所有权：载体复制/赋值是转移，任何时刻 live 资源恰 1 个；
// 对象在最终消费者处释放，构造/析构计数闭合。
TEST(RefMoveOnly, CarrierCopyIsTransferNotDuplicate)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> source(new tracked(7));
    cxx14::rvalue<cxx14::unique_ptr<tracked> > first(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    EXPECT_FALSE(first.empty());

    /* 复制即转移：每次复制搬空源载体、资源恰 1 个。 */
    cxx14::rvalue<cxx14::unique_ptr<tracked> > second(first);
    EXPECT_TRUE(first.empty());
    EXPECT_FALSE(second.empty());
    EXPECT_EQ(1, tracked::count().live);

    cxx14::rvalue<cxx14::unique_ptr<tracked> > third(second);
    EXPECT_TRUE(second.empty());
    EXPECT_FALSE(third.empty());
    EXPECT_EQ(1, tracked::count().live);

    /* 载体赋值同为转移：旧的 7 被销毁、写成新的 8，任何时刻 live 恰 1。 */
    cxx14::unique_ptr<tracked> another(new tracked(8));
    cxx14::rvalue<cxx14::unique_ptr<tracked> > fresh(cxx14::move(another));
    EXPECT_EQ(2, tracked::count().live);
    third = fresh;
    EXPECT_TRUE(fresh.empty());
    EXPECT_FALSE(third.empty());
    EXPECT_EQ(1, tracked::count().live);

    cxx14::unique_ptr<tracked> target(third);
    EXPECT_EQ(8, target->value);
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(tracked::count().ctor, tracked::count().dtor);
}

// cxx14::move(rvalue 载体) 的右值调用语义：返回 tag 借用标记，转移推迟到消费点；
// 被借用搬空后源载体仍是 moved-from 空壳（empty() 仍 false，契约 #4 单次消费语义）。
TEST(RefMoveOnly, TagDeferredTransferLeavesCarrierShell)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> source(new tracked(9));
    cxx14::rvalue<cxx14::unique_ptr<tracked> > carrier(cxx14::move(source));
    cxx14::rvalue<cxx14::unique_ptr<tracked> > deferred(cxx14::move(carrier));
    EXPECT_FALSE(carrier.empty()); /* moved-from 空壳（契约） */
    EXPECT_FALSE(deferred.empty());
    EXPECT_EQ(1, tracked::count().live);

    cxx14::unique_ptr<tracked> target(deferred);
    ASSERT_TRUE(target.get() != 0);
    EXPECT_EQ(9, target->value);
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(tracked::count().ctor, tracked::count().dtor);
}

// tag 的右值调用语义（B 类登记）：cxx14::move(x) 返回的是「对 x 的借用标记」，
// tag<T>::get() 返回 x 本身（而非 x 的某个成员函数的转发）；C++14 中
// std::move(p).get() 调用的是 unique_ptr::get()，属 C++98 无法同形表达的边界。
TEST(RefMoveOnly, TagBorrowSemanticsForRvalueInvocation)
{
  cxx14::unique_ptr<int> owner(new int(8));
  cxx14::unique_ptr<int>& borrowed = cxx14::move(owner).get();
  EXPECT_TRUE(&borrowed == &owner);
  EXPECT_EQ(8, *borrowed);
  /* 借标记本身不转移；真正的转移发生在消费点。 */
  EXPECT_TRUE(owner.get() != 0);

  cxx14::tag<cxx14::unique_ptr<int> > doubled =
      cxx14::move(cxx14::move(owner));
  EXPECT_TRUE(&doubled.get() == &owner);

  cxx14::shared_ptr<int> shared_owner(new int(9));
  cxx14::shared_ptr<int>& borrowed_shared = cxx14::move(shared_owner).get();
  EXPECT_TRUE(&borrowed_shared == &shared_owner);
  EXPECT_EQ(9, *borrowed_shared);

  /* 消费点：从 tag 构造目标后源被搬空。 */
  cxx14::unique_ptr<int> target(cxx14::move(owner));
  EXPECT_TRUE(owner.get() == 0);
  EXPECT_EQ(8, *target);
}

// 右值操作数上的比较运算符：形参均为 const&；C++98 下 unique_ptr 私有拷贝构造使
// 「临时量绑定 const&」不被 Clang 接受（-Wbind-to-temporary-copy），故以具名对象
// 覆盖同一 const& 形参路径；C++14 纯右值临时量比较由 tests/cxx14/smart_ptr/ 对拍。
TEST(RefMoveOnly, RvalueOperandComparisons)
{
  cxx14::unique_ptr<int> one(new int(1));
  EXPECT_TRUE(one != 0);
  cxx14::unique_ptr<int> two(new int(2));
  EXPECT_FALSE(two == 0);
  cxx14::shared_ptr<int> three(new int(3));
  EXPECT_TRUE(three != 0);
  cxx14::shared_ptr<int> four(new int(4));
  EXPECT_FALSE(four == 0);

  cxx14::unique_ptr<int> owned(new int(5));
  cxx14::unique_ptr<int> other_owned(new int(5));
  EXPECT_FALSE(owned == other_owned); /* 指针不同 */
  cxx14::shared_ptr<int> shared(new int(6));
  cxx14::shared_ptr<int> other_shared(new int(6));
  EXPECT_FALSE(shared == other_shared);
}

// 带引用删除器的 move-only 载体：move ctor/assign 保留删除器引用；源置空。
TEST(RefMoveOnly, MoveOnlyCarrierWithStatefulDeleter)
{
  del_stats stats;
  cxx14::unique_ptr<int, int_deleter> source(new int(11), int_deleter(&stats));
  cxx14::unique_ptr<int, int_deleter> target(cxx14::move(source));
  EXPECT_TRUE(source.get() == 0);
  ASSERT_TRUE(target.get() != 0);
  EXPECT_EQ(11, *target);
  EXPECT_EQ(&stats, target.get_deleter().stats);

  cxx14::unique_ptr<int, int_deleter> assigned(new int(12), int_deleter(&stats));
  assigned = cxx14::move(target);
  EXPECT_TRUE(target.get() == 0);
  EXPECT_EQ(11, *assigned);
  EXPECT_EQ(1, stats.calls); /* 旧值 new int(12) 被删除一次 */
}
