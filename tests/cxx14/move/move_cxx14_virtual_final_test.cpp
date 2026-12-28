// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace cxx14_std_mode_selfcheck
{
constexpr int sum_to_seven()
{
  int total = 0;
  for (int i = 1; i <= 4; ++i)
    total += i;
  return total == 10 ? 7 : 0;
}
static_assert(sum_to_seven() == 7, "必须以 C++14 标准模式编译");
}

namespace
{

struct Animal
{
  int legs;
  Animal() : legs(4) {}
};

struct Dog : Animal
{
  int bark;
  Dog() : bark(1) {}
};

struct Tracked
{
  int value;

  Tracked() : value(0) {}
  explicit Tracked(int v) : value(v) {}
  Tracked(const Tracked& other) : value(other.value) {}
  Tracked(const cxx14::tag<Tracked>& other) : value(other.get().value)
  {
    other.get().value = -1;
  }
  Tracked& operator=(const Tracked& other)
  {
    value = other.value;
    return *this;
  }
  Tracked& operator=(const cxx14::tag<Tracked>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

struct StdTracked
{
  int value;

  StdTracked() : value(0) {}
  explicit StdTracked(int v) : value(v) {}
  StdTracked(const StdTracked& other) : value(other.value) {}
  StdTracked(StdTracked&& other) noexcept : value(other.value)
  {
    other.value = -1;
  }
  StdTracked& operator=(const StdTracked& other)
  {
    value = other.value;
    return *this;
  }
  StdTracked& operator=(StdTracked&& other) noexcept
  {
    value = other.value;
    other.value = -1;
    return *this;
  }
};

struct UserBase
{
  virtual ~UserBase() {}
  virtual int id() const { return 1; }
};

struct UserFinal final : UserBase
{
  int id() const override { return 7; }
};

struct UserOther : UserBase
{
  int id() const override { return 2; }
};

struct FinalCarrier final
{
  int value;

  FinalCarrier() : value(0) {}
  explicit FinalCarrier(int v) : value(v) {}
  FinalCarrier(const FinalCarrier& other) : value(other.value) {}
  FinalCarrier(const cxx14::tag<FinalCarrier>& other) : value(other.get().value)
  {
    other.get().value = -1;
  }
  FinalCarrier& operator=(const FinalCarrier& other)
  {
    value = other.value;
    return *this;
  }
  FinalCarrier& operator=(const cxx14::tag<FinalCarrier>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

}

static_assert(std::is_polymorphic<UserBase>::value, "UserBase 应为多态");
static_assert(std::has_virtual_destructor<UserBase>::value, "UserBase 应有虚析构");
static_assert(std::is_final<UserFinal>::value, "UserFinal 应为 final");
static_assert(!std::is_final<UserOther>::value, "UserOther 非 final");
static_assert(std::is_final<FinalCarrier>::value, "FinalCarrier 应为 final");
static_assert(!std::is_polymorphic<FinalCarrier>::value, "FinalCarrier 应非多态");

static_assert(!std::is_polymorphic<cxx14::tag<int>>::value, "tag<int> 应非多态");
static_assert(!std::is_polymorphic<cxx14::tag<void>>::value, "tag<void> 应非多态");
static_assert(!std::is_polymorphic<cxx14::rvalue<int>>::value, "rvalue<int> 应非多态");
static_assert(!std::is_polymorphic<cxx14::move_traits<int>>::value, "move_traits 应非多态");
static_assert(!std::is_polymorphic<cxx14::is_tag<int>>::value, "is_tag 应非多态");
static_assert(!std::is_polymorphic<cxx14::is_rvalue<int>>::value, "is_rvalue 应非多态");

static_assert(!std::has_virtual_destructor<cxx14::tag<int>>::value, "tag<int> 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::tag<void>>::value, "tag<void> 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::rvalue<int>>::value, "rvalue<int> 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::move_traits<int>>::value, "move_traits 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::is_tag<int>>::value, "is_tag 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::is_rvalue<int>>::value, "is_rvalue 无虚析构");

static_assert(!std::is_abstract<cxx14::tag<int>>::value, "tag<int> 非抽象");
static_assert(!std::is_abstract<cxx14::tag<void>>::value, "tag<void> 非抽象");
static_assert(!std::is_abstract<cxx14::rvalue<int>>::value, "rvalue<int> 非抽象");
static_assert(!std::is_abstract<cxx14::move_traits<int>>::value, "move_traits 非抽象");
static_assert(!std::is_abstract<cxx14::is_tag<int>>::value, "is_tag 非抽象");
static_assert(!std::is_abstract<cxx14::is_rvalue<int>>::value, "is_rvalue 非抽象");

static_assert(!std::is_final<cxx14::tag<int>>::value, "tag<int> 非 final");
static_assert(!std::is_final<cxx14::tag<void>>::value, "tag<void> 非 final");
static_assert(!std::is_final<cxx14::rvalue<int>>::value, "rvalue<int> 非 final");
static_assert(!std::is_final<cxx14::move_traits<int>>::value, "move_traits 非 final");
static_assert(!std::is_final<cxx14::is_tag<int>>::value, "is_tag 非 final");
static_assert(!std::is_final<cxx14::is_rvalue<int>>::value, "is_rvalue 非 final");

static_assert(std::is_nothrow_destructible<cxx14::tag<int>>::value, "tag<int> 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::tag<void>>::value, "tag<void> 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::rvalue<int>>::value, "rvalue<int> 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::move_traits<int>>::value, "move_traits 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::is_tag<int>>::value, "is_tag 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::is_rvalue<int>>::value, "is_rvalue 析构不抛");

static_assert(std::is_class<cxx14::tag<int>>::value, "tag<int> 是类");
static_assert(std::is_class<cxx14::tag<void>>::value, "tag<void> 是类");
static_assert(std::is_class<cxx14::rvalue<int>>::value, "rvalue<int> 是类");
static_assert(std::is_base_of<cxx14::tag<int>, cxx14::rvalue<int>>::value, "rvalue 派生自 tag");
static_assert(std::is_convertible<cxx14::rvalue<int>*, cxx14::tag<int>*>::value, "公开继承可上行");
static_assert(!std::is_convertible<cxx14::tag<int>*, cxx14::rvalue<int>*>::value, "不可下行");
static_assert(!std::is_default_constructible<cxx14::tag<void>>::value, "tag<void> 私有构造不可默认构造");
static_assert(!std::is_default_constructible<cxx14::tag<int>>::value, "tag<int> 无默认构造");
static_assert(std::is_constructible<cxx14::tag<int>, int&>::value, "tag<int> 可由 int& 构造");
static_assert(!std::is_constructible<cxx14::tag<int>, int>::value, "tag<int> 不接受临时量");
static_assert(!std::is_constructible<cxx14::tag<int>, const int&>::value, "tag<int> 不接受 const 左值");
static_assert(std::is_constructible<cxx14::tag<const int>, int&>::value, "tag<const int> 可由 int& 构造");
static_assert(std::is_constructible<cxx14::tag<const int>, const int&>::value, "tag<const int> 可由 const int& 构造");
static_assert(std::is_constructible<cxx14::tag<const int>, const cxx14::tag<int>&>::value, "tag 上行加 const 转换");
static_assert(std::is_constructible<cxx14::tag<Animal>, const cxx14::tag<Dog>&>::value, "tag 派生到基类转换");
static_assert(!std::is_constructible<cxx14::tag<Dog>, const cxx14::tag<Animal>&>::value, "tag 不可下行转换");
static_assert(std::is_constructible<cxx14::rvalue<int>, int&>::value, "rvalue 可由左值窃取");
static_assert(std::is_constructible<cxx14::rvalue<int>, int*>::value, "rvalue 可接管堆对象");
static_assert(std::is_constructible<cxx14::rvalue<int>, const cxx14::tag<int>&>::value, "rvalue 可由 tag 构造");
static_assert(!std::is_constructible<cxx14::rvalue<int>, int>::value, "rvalue 不接受临时量");
static_assert(std::is_convertible<cxx14::rvalue<int>, cxx14::tag<int>>::value, "rvalue 可 copy-init 为 tag");
static_assert(cxx14::is_tag<cxx14::tag<int>>::value, "is_tag 识别 tag");
static_assert(cxx14::is_tag<cxx14::rvalue<int>>::value, "is_tag 识别 rvalue");
static_assert(cxx14::is_rvalue<cxx14::rvalue<int>>::value, "is_rvalue 识别 rvalue");
static_assert(!cxx14::is_rvalue<cxx14::tag<int>>::value, "is_rvalue 不识别 tag");
static_assert(cxx14::move_traits<int>::nothrow_move == 0, "平凡类型无 tag 移动入口");
static_assert(cxx14::move_traits<Tracked>::nothrow_move == 1, "tag 移动类型申报不抛");

TEST(MoveCxx14VirtualFinal, PublicTypesAreNonPolymorphicLikeStdOracle)
{
  EXPECT_FALSE(std::is_polymorphic<cxx14::tag<int>>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx14::tag<void>>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx14::rvalue<int>>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx14::move_traits<int>>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx14::is_tag<int>>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx14::is_rvalue<int>>::value);

  EXPECT_FALSE(std::has_virtual_destructor<cxx14::tag<int>>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx14::tag<void>>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx14::rvalue<int>>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx14::move_traits<int>>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx14::is_tag<int>>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx14::is_rvalue<int>>::value);

  EXPECT_FALSE(std::is_abstract<cxx14::tag<int>>::value);
  EXPECT_FALSE(std::is_abstract<cxx14::tag<void>>::value);
  EXPECT_FALSE(std::is_abstract<cxx14::rvalue<int>>::value);
  EXPECT_FALSE(std::is_abstract<cxx14::move_traits<int>>::value);
  EXPECT_FALSE(std::is_abstract<cxx14::is_tag<int>>::value);
  EXPECT_FALSE(std::is_abstract<cxx14::is_rvalue<int>>::value);

  EXPECT_FALSE(std::is_final<cxx14::tag<int>>::value);
  EXPECT_FALSE(std::is_final<cxx14::tag<void>>::value);
  EXPECT_FALSE(std::is_final<cxx14::rvalue<int>>::value);
  EXPECT_FALSE(std::is_final<cxx14::move_traits<int>>::value);
  EXPECT_FALSE(std::is_final<cxx14::is_tag<int>>::value);
  EXPECT_FALSE(std::is_final<cxx14::is_rvalue<int>>::value);

  EXPECT_TRUE(std::is_nothrow_destructible<cxx14::tag<int>>::value);
  EXPECT_TRUE(std::is_nothrow_destructible<cxx14::tag<void>>::value);
  EXPECT_TRUE(std::is_nothrow_destructible<cxx14::rvalue<int>>::value);
  EXPECT_TRUE(std::is_nothrow_destructible<cxx14::move_traits<int>>::value);
  EXPECT_TRUE(std::is_nothrow_destructible<cxx14::is_tag<int>>::value);
  EXPECT_TRUE(std::is_nothrow_destructible<cxx14::is_rvalue<int>>::value);

  EXPECT_TRUE(std::is_polymorphic<UserBase>::value);
  EXPECT_TRUE(std::has_virtual_destructor<UserBase>::value);
  EXPECT_TRUE(std::is_final<UserFinal>::value);
  EXPECT_TRUE(std::is_final<FinalCarrier>::value);
  EXPECT_FALSE(std::is_polymorphic<FinalCarrier>::value);
  EXPECT_FALSE(std::has_virtual_destructor<FinalCarrier>::value);
}

TEST(MoveCxx14VirtualFinal, PublicTypesRemainDerivableAndAccessible)
{
  int value = 5;
  cxx14::tag<int> tagged(value);
  ASSERT_EQ(5, tagged.get());
  tagged.get() = 6;
  EXPECT_EQ(6, value);

  const int cvalue = 8;
  cxx14::tag<const int> const_tag(cvalue);
  EXPECT_EQ(8, const_tag.get());
  cxx14::tag<const int> converted_tag(tagged);
  EXPECT_EQ(6, converted_tag.get());

  Animal animal;
  Dog dog;
  EXPECT_EQ(4, animal.legs);
  EXPECT_EQ(1, dog.bark);
  cxx14::tag<Dog> dog_tag(dog);
  cxx14::tag<Animal> animal_tag(dog_tag);
  EXPECT_EQ(4, animal_tag.get().legs);
  EXPECT_EQ(1, dog_tag.get().bark);

  int arr[3] = {1, 2, 3};
  int(&moved_arr)[3] = cxx14::move(arr);
  EXPECT_EQ(&arr[0], &moved_arr[0]);
  int plain = 4;
  int plain_copy = cxx14::move(plain);
  EXPECT_EQ(4, plain_copy);
  EXPECT_EQ(4, plain);

  int std_ex = 3;
  int std_old = std::exchange(std_ex, 9);
  int cxx_ex = 3;
  int cxx_old = cxx14::exchange(cxx_ex, 9);
  EXPECT_EQ(std_old, cxx_old);
  EXPECT_EQ(std_ex, cxx_ex);

  int fwd_target = 10;
  const int& fwd_ref = cxx14::forward(fwd_target);
  EXPECT_EQ(&fwd_target, &fwd_ref);

  Tracked tracked(21);
  StdTracked std_tracked(21);
  Tracked moved(cxx14::move(tracked));
  StdTracked std_moved(std::move(std_tracked));
  EXPECT_EQ(std_moved.value, moved.value);
  EXPECT_EQ(std_tracked.value, tracked.value);
  EXPECT_EQ(21, moved.value);
  EXPECT_EQ(-1, tracked.value);
  EXPECT_EQ(-1, std_tracked.value);

  Tracked noex_src(3);
  StdTracked std_noex_src(3);
  Tracked noex_dst(cxx14::move_if_noexcept(noex_src));
  StdTracked std_noex_dst(std::move_if_noexcept(std_noex_src));
  EXPECT_EQ(std_noex_dst.value, noex_dst.value);
  EXPECT_EQ(std_noex_src.value, noex_src.value);
  EXPECT_EQ(-1, noex_src.value);
  EXPECT_EQ(-1, std_noex_src.value);

  Tracked swap_a(1);
  Tracked swap_b(2);
  StdTracked std_swap_a(1);
  StdTracked std_swap_b(2);
  cxx14::swap(swap_a, swap_b);
  std::swap(std_swap_a, std_swap_b);
  EXPECT_EQ(std_swap_a.value, swap_a.value);
  EXPECT_EQ(std_swap_b.value, swap_b.value);
  EXPECT_EQ(2, swap_a.value);
  EXPECT_EQ(1, swap_b.value);

  Tracked ex_a(4);
  Tracked ex_b(5);
  cxx14::rvalue<Tracked> ex_old = cxx14::exchange(ex_a, cxx14::move(ex_b));
  EXPECT_EQ(4, ex_old.get().value);
  EXPECT_EQ(5, ex_a.value);
  EXPECT_EQ(-1, ex_b.value);

  int carrier_value = 11;
  cxx14::rvalue<int> carrier(carrier_value);
  EXPECT_FALSE(carrier.empty());
  EXPECT_EQ(11, carrier.get());
  const cxx14::tag<int>& carrier_base = carrier;
  EXPECT_EQ(11, carrier_base.get());
  int* heap_back = carrier.release();
  ASSERT_TRUE(heap_back != 0);
  EXPECT_EQ(11, *heap_back);
  delete heap_back;
  EXPECT_TRUE(carrier.empty());
  EXPECT_EQ(static_cast<int*>(0), carrier.release());

  cxx14::rvalue<int> from_ptr(new int(12));
  EXPECT_FALSE(from_ptr.empty());
  EXPECT_EQ(12, from_ptr.get());
  cxx14::rvalue<int> transferred(from_ptr);
  EXPECT_TRUE(from_ptr.empty());
  EXPECT_EQ(12, transferred.get());
  cxx14::rvalue<int> empty_carrier(static_cast<int*>(0));
  EXPECT_TRUE(empty_carrier.empty());
  EXPECT_EQ(static_cast<int*>(0), empty_carrier.release());

  Tracked carrier_src(6);
  cxx14::rvalue<Tracked> carrier_holder(carrier_src);
  EXPECT_FALSE(carrier_holder.empty());
  EXPECT_EQ(6, carrier_holder.get().value);
  EXPECT_EQ(-1, carrier_src.value);
}

TEST(MoveCxx14VirtualFinal, UserOverrideAndFinalWorkAfterInclude)
{
  UserFinal final_impl;
  UserBase& base_ref = final_impl;
  EXPECT_EQ(7, base_ref.id());
  UserBase* heap = new UserFinal();
  EXPECT_EQ(7, heap->id());
  delete heap;
  UserOther other;
  UserBase& other_ref = other;
  EXPECT_EQ(2, other_ref.id());

  FinalCarrier carrier(9);
  FinalCarrier moved(cxx14::move(carrier));
  EXPECT_EQ(9, moved.value);
  EXPECT_EQ(-1, carrier.value);

  FinalCarrier swap_a(1);
  FinalCarrier swap_b(2);
  cxx14::swap(swap_a, swap_b);
  EXPECT_EQ(2, swap_a.value);
  EXPECT_EQ(1, swap_b.value);

  cxx14::rvalue<FinalCarrier> held(swap_a);
  EXPECT_FALSE(held.empty());
  EXPECT_EQ(2, held.get().value);
  EXPECT_EQ(-1, swap_a.value);
}
