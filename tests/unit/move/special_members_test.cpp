// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace
{

using move_test_support::all_constructions_destroyed;
using move_test_support::counters;
using move_test_support::movable;

struct custom_traits_resource
{
  int value;
  explicit custom_traits_resource(int v) : value(v) { }
};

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

}

namespace cxx14
{

template<>
struct move_traits<custom_traits_resource>
  : move_traits_base<custom_traits_resource>
{
  enum { nothrow_move = 0 };
};

}

namespace
{

struct tag_probe : cxx14::tag<int>
{
  explicit tag_probe(int &v) : cxx14::tag<int>(v) { }
  int *raw() { return _M_ptr; }
  const int *raw() const { return _M_ptr; }
};

}

TEST(MoveSpecialMembers, TagCopyAndAssignmentRebindBorrow)
{
  int first_value = 1;
  int second_value = 2;
  cxx14::tag<int> first(first_value);
  cxx14::tag<int> copied(first);
  copied.get() = 10;
  EXPECT_EQ(10, first_value);

  cxx14::tag<int> second(second_value);
  first = second;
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

TEST(MoveSpecialMembers, TagVoidPlaceholderWellFormed)
{
  EXPECT_TRUE((cxx14::is_tag<cxx14::tag<void> >::value));
  EXPECT_FALSE((cxx14::is_rvalue<cxx14::tag<void> >::value));
  EXPECT_EQ(1u, sizeof(cxx14::tag<void>));
}

TEST(MoveSpecialMembers, RvalueCopyTransfersOwnershipAndSelfAssignNoop)
{
  movable::reset();
  {
    movable source(1);
    cxx14::rvalue<movable> first(cxx14::move(source));
    EXPECT_FALSE(first.empty());
    EXPECT_EQ(1, first.get().value);

    cxx14::rvalue<movable> second(first);
    EXPECT_TRUE(first.empty());
    EXPECT_FALSE(second.empty());
    EXPECT_EQ(1, second.get().value);

    movable source2(2);
    cxx14::rvalue<movable> third(cxx14::move(source2));
    third = second;
    EXPECT_TRUE(second.empty());
    EXPECT_FALSE(third.empty());
    EXPECT_EQ(1, third.get().value);

    cxx14::rvalue<movable>& self_alias = third;
    third = self_alias;
    EXPECT_FALSE(third.empty());
    EXPECT_EQ(1, third.get().value);

    EXPECT_EQ(3, movable::count().live);
    EXPECT_EQ(4, movable::count().tag_ctor);
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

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

TEST(MoveSpecialMembers, RvalueHeapPointerCtorAndEmptyCarrier)
{
  movable::reset();
  {
    movable *shell = new movable(5);
    cxx14::rvalue<movable> from_heap(shell);
    EXPECT_FALSE(from_heap.empty());
    EXPECT_EQ(5, from_heap.get().value);
    EXPECT_EQ(1, movable::count().live);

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
    EXPECT_EQ(2, move_only_resource::live());

    cxx14::tag<move_only_resource> view = cxx14::move(second);
    move_only_resource target(view);
    EXPECT_EQ(7, target.value);
    EXPECT_FALSE(second.empty());
  }
  EXPECT_EQ(0, move_only_resource::live());
  EXPECT_EQ(3, move_only_resource::tag_ctors());
}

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
    EXPECT_EQ(0, source.value);
    ASSERT_TRUE(heap != 0);
    EXPECT_EQ(6, heap->value);
    cxx14::move_traits<movable>::destroy(heap);
    ::operator delete(heap);
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

TEST(MoveSpecialMembers, TagSliceBorrowsCarrierStorageWhileAlive)
{
  movable::reset();
  {
    movable source(8);
    cxx14::rvalue<movable> carrier(cxx14::move(source));
    cxx14::tag<movable> borrow = carrier;
    EXPECT_TRUE(&borrow.get() == &carrier.get());
    EXPECT_EQ(8, borrow.get().value);

    borrow.get().value = 9;
    EXPECT_EQ(9, carrier.get().value);
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}
