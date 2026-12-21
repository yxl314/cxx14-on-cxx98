// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 单元测试：tag / rvalue 载体特殊成员、delete/default、访问控制、move-only
// （1.1.3 第一轮）。
//
// 审计面（docs/验证/1.1.3/move.md）：
//   * `tag<T>`：隐式平凡拷贝构造/拷贝赋值（借用凭证复制/重绑定，契约 #1/#12）；
//     无默认构造；值构造 explicit；`_M_ptr`/`_M_value_type` 等实现成员
//     protected/private（派生类可访问 protected，外部拒绝，由探针锁定）；
//     `tag<void>` 占位类型良构但不可构造（sizeof==1、is_tag 为真）。
//   * `rvalue<T>`：无默认构造；`explicit rvalue(T*)`/`explicit rvalue(T&)`；
//     `rvalue(const tag<T>&)` 非 explicit（copy-init 存包装合法，契约 #4）；
//     拷贝构造/拷贝赋值 = 复制即转移（源载体被搬空、自赋值无操作）；手工拷贝/
//     析构 ⇒ 非平凡（`__has_trivial_copy/dtor=0`）；数据成员 `_M_buf`/`_M_live`
//     私有（外部拒绝，探针锁定）。
//   * move-only 资源经 `rvalue<T>` 载体转移：载体复制即转移不复制资源（资源类型
//     拷贝构造私有），资源 live 计数恰 1、构造/析构闭合。
//   * `move_traits<T>`：隐式平凡默认/拷贝/赋值（空类）；`nothrow_move`、
//     `steal_from`/`destroy`/`move_to_heap` 公开定制点；用户特化可用。
//   * 切片借用边界（B）：`tag<T> borrow = carrier;` 仅借用载体内部对象，载体存活
//     期间有效；`tag<T>` 从载体临时量切片跨完整表达式悬垂属契约外（文档化）。
//
// 只使用公开接口：<cxx14/move/move.hpp> 与 "unit/move/support_move_types.hpp"；
// 无平台/编译器/标准分支。负向（默认构造/隐式转换/私有访问）由桌面探针
// /home/wpx/桌面/tmp/cxx14-113-probes-move/run_move_special_probes.py 锁定。
#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace
{

using move_test_support::all_constructions_destroyed;
using move_test_support::counters;
using move_test_support::movable;

// 用户特化 move_traits 的定制点验证类型（只覆盖 nothrow_move）。
struct custom_traits_resource
{
  int value;
  explicit custom_traits_resource(int v) : value(v) { }
};

// 仅可 tag 移动的资源：拷贝构造/拷贝赋值私有未定义（move-only 真值语义），
// 用于验证 rvalue 载体「复制即转移」不复制资源、且 move-only 资源可经载体交付。
struct move_only_resource
{
  int value;

  static int &live()
  {
    static int count = 0;
    return count;
  }
  static int &tag_ctors()
  {
    static int count = 0;
    return count;
  }
  static void reset()
  {
    live() = 0;
    tag_ctors() = 0;
  }

  explicit move_only_resource(int v) : value(v) { ++live(); }
  move_only_resource(const cxx14::tag<move_only_resource> &other)
    : value(other.get().value)
  {
    other.get().value = 0;
    ++live();
    ++tag_ctors();
  }
  move_only_resource &operator=(const cxx14::tag<move_only_resource> &other)
  {
    value = other.get().value;
    other.get().value = 0;
    return *this;
  }
  ~move_only_resource() { --live(); }

private:
  move_only_resource(const move_only_resource &);
  move_only_resource &operator=(const move_only_resource &);
};

} // namespace

namespace cxx14
{

template<>
struct move_traits<custom_traits_resource>
  : move_traits_base<custom_traits_resource>
{
  enum { nothrow_move = 0 };
};

} // namespace cxx14

namespace
{

struct tag_probe : cxx14::tag<int>
{
  explicit tag_probe(int &v) : cxx14::tag<int>(v) { }
  int *raw() { return _M_ptr; }
  const int *raw() const { return _M_ptr; }
};

} // namespace

// CONTRACT: move:1 —— tag<T> 特殊成员：隐式平凡拷贝构造/拷贝赋值（借用凭证复制/
// 重绑定）、值构造 explicit、无默认构造；数组引用标签同形。
TEST(MoveSpecialMembers, TagCopyAndAssignmentRebindBorrow)
{
  int first_value = 1;
  int second_value = 2;
  cxx14::tag<int> first(first_value);
  cxx14::tag<int> copied(first);
  copied.get() = 10;
  EXPECT_EQ(10, first_value);

  cxx14::tag<int> second(second_value);
  first = second; /* 拷贝赋值：借用重绑定到 second_value */
  first.get() = 20;
  EXPECT_EQ(20, second_value);
  EXPECT_EQ(10, first_value);

  const cxx14::tag<int> &const_view = second;
  cxx14::tag<int> from_const(const_view);
  from_const.get() = 30;
  EXPECT_EQ(30, second_value);

  int left_array[2] = { 1, 2 };
  int right_array[2] = { 3, 4 };
  cxx14::tag<int (&)[2]> left_tag(left_array);
  cxx14::tag<int (&)[2]> right_tag(right_array);
  left_tag = right_tag;
  left_tag.get()[0] = 30;
  EXPECT_EQ(30, right_array[0]);
}

// CONTRACT: move:1 —— 访问控制：tag<T> 的 _M_ptr 为 protected（派生类可访问、
// 外部拒绝由探针锁定）；get() 公开穿透写入。
TEST(MoveSpecialMembers, TagProtectedStorageAccessibleToDerived)
{
  int value = 5;
  tag_probe probe(value);
  EXPECT_TRUE(probe.raw() == &value);
  EXPECT_EQ(5, probe.get());

  const tag_probe &const_probe = probe;
  EXPECT_TRUE(const_probe.raw() == &value);

  probe.get() = 6;
  EXPECT_EQ(6, value);
}

// CONTRACT: move:9 —— tag<void> 占位类型：类型良构（is_tag 为真、空类大小 1），
// 不可构造（private 默认构造，探针锁定）；不参与 is_rvalue 形态判定。
TEST(MoveSpecialMembers, TagVoidPlaceholderWellFormed)
{
  EXPECT_TRUE((cxx14::is_tag<cxx14::tag<void> >::value));
  EXPECT_FALSE((cxx14::is_rvalue<cxx14::tag<void> >::value));
  EXPECT_EQ(1u, sizeof(cxx14::tag<void>));
}

// CONTRACT: move:4 —— rvalue<T> 拷贝构造/拷贝赋值 = 复制即转移（契约 #4）：
// 源载体被搬空、自赋值无操作、资源 live 恰 1；手工拷贝/析构 ⇒ 非平凡（探针）。
TEST(MoveSpecialMembers, RvalueCopyTransfersOwnershipAndSelfAssignNoop)
{
  movable::reset();
  {
    movable source(1);
    cxx14::rvalue<movable> first(cxx14::move(source));
    EXPECT_FALSE(first.empty());
    EXPECT_EQ(1, first.get().value);

    cxx14::rvalue<movable> second(first);
    EXPECT_TRUE(first.empty()); /* 复制即转移：源载体搬空 */
    EXPECT_FALSE(second.empty());
    EXPECT_EQ(1, second.get().value);

    movable source2(2);
    cxx14::rvalue<movable> third(cxx14::move(source2));
    third = second;
    EXPECT_TRUE(second.empty());
    EXPECT_FALSE(third.empty());
    EXPECT_EQ(1, third.get().value);

    cxx14::rvalue<movable>& self_alias = third;
    third = self_alias; /* 自赋值无操作（经别名避免编译器自赋值告警） */
    EXPECT_FALSE(third.empty());
    EXPECT_EQ(1, third.get().value);

    EXPECT_EQ(3, movable::count().live); /* source + source2 + third 持有的对象 */
    EXPECT_EQ(4, movable::count().tag_ctor);
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:4 —— rvalue(const tag<T>&) 非 explicit：copy-init 存包装
// `rvalue<T> d = move(x)` 合法（契约 #4）；与显式 tag 构造同形。
TEST(MoveSpecialMembers, RvalueTagConstructorNonExplicitCopyInit)
{
  movable::reset();
  {
    movable source(3);
    cxx14::rvalue<movable> direct(cxx14::move(source));
    EXPECT_FALSE(direct.empty());
    EXPECT_EQ(3, direct.get().value);

    movable source2(4);
    cxx14::rvalue<movable> copy_init = cxx14::move(source2);
    EXPECT_FALSE(copy_init.empty());
    EXPECT_EQ(4, copy_init.get().value);
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:4 —— rvalue(T*) 接管堆对象（窃取后释放堆壳）；空指针构造=空载体；
// release() 搬回堆交所有权并置空载体。
TEST(MoveSpecialMembers, RvalueHeapPointerCtorAndEmptyCarrier)
{
  movable::reset();
  {
    movable *shell = new movable(5);
    cxx14::rvalue<movable> from_heap(shell);
    EXPECT_FALSE(from_heap.empty());
    EXPECT_EQ(5, from_heap.get().value);
    EXPECT_EQ(1, movable::count().live); /* 堆壳已释放，载体持有对象 */

    cxx14::rvalue<movable> empty_carrier((movable *)0);
    EXPECT_TRUE(empty_carrier.empty());

    movable *released = from_heap.release();
    EXPECT_TRUE(from_heap.empty());
    ASSERT_TRUE(released != 0);
    EXPECT_EQ(5, released->value);
    delete released;
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:4 —— move-only 资源经 rvalue 载体转移：载体复制即转移不复制
// 资源（资源拷贝私有未定义），move-only 类型可经载体交付并消费。
TEST(MoveSpecialMembers, MoveOnlyResourceThroughRvalueCarrier)
{
  move_only_resource::reset();
  {
    move_only_resource source(7);
    cxx14::rvalue<move_only_resource> first(cxx14::move(source));
    EXPECT_FALSE(first.empty());

    cxx14::rvalue<move_only_resource> second(first);
    EXPECT_TRUE(first.empty());
    EXPECT_FALSE(second.empty());
    /* live = source（moved-from 仍存活）+ second 持有的对象；first 的搬空对象已随转移销毁。 */
    EXPECT_EQ(2, move_only_resource::live());

    cxx14::tag<move_only_resource> view = cxx14::move(second);
    move_only_resource target(view);
    EXPECT_EQ(7, target.value);
    EXPECT_FALSE(second.empty()); /* 被借用消费后载体持 moved-from 空壳（契约 #4） */
  }
  EXPECT_EQ(0, move_only_resource::live());
  EXPECT_EQ(3, move_only_resource::tag_ctors()); /* first/second/target 各一次 tag 构造 */
}

// CONTRACT: move:8 —— move_traits<T> 特殊成员（隐式平凡默认/拷贝/赋值，空类）与
// 公开定制点：nothrow_move / steal_from / destroy / move_to_heap；用户特化可用。
TEST(MoveSpecialMembers, MoveTraitsSpecialMembersAndCustomization)
{
  cxx14::move_traits<movable> first;
  cxx14::move_traits<movable> copied(first);
  copied = first;
  EXPECT_EQ(1, static_cast<int>(cxx14::move_traits<movable>::nothrow_move));
  EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<int>::nothrow_move));
  EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<custom_traits_resource>::nothrow_move));

  movable::reset();
  {
    movable source(6);
    movable *heap = cxx14::move_traits<movable>::move_to_heap(source);
    EXPECT_EQ(0, source.value); /* 已搬空 */
    ASSERT_TRUE(heap != 0);
    EXPECT_EQ(6, heap->value);
    cxx14::move_traits<movable>::destroy(heap); /* 显式析构（计数自动维护） */
    ::operator delete(heap);
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:4 —— 切片借用边界（B）：tag<T> 从载体切片仅借用载体内部对象，
// 载体存活期间有效；跨完整表达式借用临时载体悬垂属契约外（文档化，不测 UB）。
TEST(MoveSpecialMembers, TagSliceBorrowsCarrierStorageWhileAlive)
{
  movable::reset();
  {
    movable source(8);
    cxx14::rvalue<movable> carrier(cxx14::move(source));
    cxx14::tag<movable> borrow = carrier; /* 基类切片：借用载体内部对象 */
    EXPECT_TRUE(&borrow.get() == &carrier.get());
    EXPECT_EQ(8, borrow.get().value);

    borrow.get().value = 9; /* 透写同一对象 */
    EXPECT_EQ(9, carrier.get().value);
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}
