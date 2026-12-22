// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move · C++14 标准模式 virtual/override/final 属性审查（1.1.7）
//
// 审查口径：
//   * move 是 C++98 移动语义兼容载体模块（公开类别 tag/rvalue/tag<void>、
//     公开 trait move_traits/is_tag/is_rvalue，及 move/move_if_noexcept/fwd/
//     forward/swap/exchange 自由函数）；C++14 标准与 GCC 6.4 在
//     <utility>/<bits/move.h> 中只有自由函数/模板，没有对应的公开类层次。
//   * 公开类别按 C++14 核心语言 trait 约束：非多态、无虚析构、非抽象、非 final、
//     析构公开且不抛；公开继承仅 rvalue<T> : public tag<T>（非多态、非 final）。
//   * Move 语义 oracle 取 std::move/std::forward/std::move_if_noexcept/
//     std::swap/std::exchange 的可观察行为（与 1.1.6 测试同口径）；不写宿主
//     std 实现定义差异断言，只比较搬移结果与移动次数。
//   * 本模块不定义虚函数/虚析构、不引用 override/final 属性；T0 override_spec.hpp
//     仅经 platform.hpp 聚合。负向证据见 tests/negative/move/（dynamic_cast
//     非多态错误与 tag<void> 私有构造）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经公开
// 聚合头 <cxx14/move/move.hpp>。

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace cxx14_std_mode_selfcheck
{
// 纯语言设施自检：循环体 constexpr 为 C++14 新增（C++11 不允许），
// 不依赖任何配置宏；旧标准模式编译即失败。
constexpr int sum_to_seven()
{
  int total = 0;
  for (int i = 1; i <= 4; ++i)
    total += i;
  return total == 10 ? 7 : 0;
}
static_assert(sum_to_seven() == 7, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

namespace
{

// 非多态类层次：验证 tag<Derived> -> tag<Base> 的上行转换（继承对 tag 的语义）。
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

// cxx14 侧 tag 移动类型（移动构造/赋值由 const tag<T>& 形参触发）。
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

// std 侧对应类型：用 `&&` 移动作为 Move 语义 oracle。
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

// 用户侧多态层次与 final 类：include move 聚合头后 override/final 仍有效。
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

// final 用户类型 + tag 移动入口：final 不妨碍 move 载体正常工作。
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

} // namespace

// 编译期断言分组 -----------------------------------------------------------
// 用户属性（include 后用户 override/final 有效）。
static_assert(std::is_polymorphic<UserBase>::value, "UserBase 应为多态");
static_assert(std::has_virtual_destructor<UserBase>::value, "UserBase 应有虚析构");
static_assert(std::is_final<UserFinal>::value, "UserFinal 应为 final");
static_assert(!std::is_final<UserOther>::value, "UserOther 非 final");
static_assert(std::is_final<FinalCarrier>::value, "FinalCarrier 应为 final");
static_assert(!std::is_polymorphic<FinalCarrier>::value, "FinalCarrier 应非多态");

// 非多态（公开类别）。
static_assert(!std::is_polymorphic<cxx14::tag<int>>::value, "tag<int> 应非多态");
static_assert(!std::is_polymorphic<cxx14::tag<void>>::value, "tag<void> 应非多态");
static_assert(!std::is_polymorphic<cxx14::rvalue<int>>::value, "rvalue<int> 应非多态");
static_assert(!std::is_polymorphic<cxx14::move_traits<int>>::value, "move_traits 应非多态");
static_assert(!std::is_polymorphic<cxx14::is_tag<int>>::value, "is_tag 应非多态");
static_assert(!std::is_polymorphic<cxx14::is_rvalue<int>>::value, "is_rvalue 应非多态");

// 无虚析构。
static_assert(!std::has_virtual_destructor<cxx14::tag<int>>::value, "tag<int> 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::tag<void>>::value, "tag<void> 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::rvalue<int>>::value, "rvalue<int> 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::move_traits<int>>::value, "move_traits 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::is_tag<int>>::value, "is_tag 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::is_rvalue<int>>::value, "is_rvalue 无虚析构");

// 非抽象。
static_assert(!std::is_abstract<cxx14::tag<int>>::value, "tag<int> 非抽象");
static_assert(!std::is_abstract<cxx14::tag<void>>::value, "tag<void> 非抽象");
static_assert(!std::is_abstract<cxx14::rvalue<int>>::value, "rvalue<int> 非抽象");
static_assert(!std::is_abstract<cxx14::move_traits<int>>::value, "move_traits 非抽象");
static_assert(!std::is_abstract<cxx14::is_tag<int>>::value, "is_tag 非抽象");
static_assert(!std::is_abstract<cxx14::is_rvalue<int>>::value, "is_rvalue 非抽象");

// 非 final（公开类别可继续派生）。
static_assert(!std::is_final<cxx14::tag<int>>::value, "tag<int> 非 final");
static_assert(!std::is_final<cxx14::tag<void>>::value, "tag<void> 非 final");
static_assert(!std::is_final<cxx14::rvalue<int>>::value, "rvalue<int> 非 final");
static_assert(!std::is_final<cxx14::move_traits<int>>::value, "move_traits 非 final");
static_assert(!std::is_final<cxx14::is_tag<int>>::value, "is_tag 非 final");
static_assert(!std::is_final<cxx14::is_rvalue<int>>::value, "is_rvalue 非 final");

// 析构公开且不抛。
static_assert(std::is_nothrow_destructible<cxx14::tag<int>>::value, "tag<int> 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::tag<void>>::value, "tag<void> 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::rvalue<int>>::value, "rvalue<int> 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::move_traits<int>>::value, "move_traits 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::is_tag<int>>::value, "is_tag 析构不抛");
static_assert(std::is_nothrow_destructible<cxx14::is_rvalue<int>>::value, "is_rvalue 析构不抛");

// 公开继承与访问控制（rvalue 公开派生自 tag；tag<void> 占位不可构造）。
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

// 1. 公开类别非多态/无虚析构/非抽象/非 final/析构不抛（C++14 核心 trait 约束）。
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

  // 用户侧对照：同样的 trait 对多态基类/final 类给出相反结果，排除恒假。
  EXPECT_TRUE(std::is_polymorphic<UserBase>::value);
  EXPECT_TRUE(std::has_virtual_destructor<UserBase>::value);
  EXPECT_TRUE(std::is_final<UserFinal>::value);
  EXPECT_TRUE(std::is_final<FinalCarrier>::value);
  EXPECT_FALSE(std::is_polymorphic<FinalCarrier>::value);
  EXPECT_FALSE(std::has_virtual_destructor<FinalCarrier>::value);
}

// 2. 公开类别可派生/可访问，且 move 自由函数与载体行为与 std 对拍。
TEST(MoveCxx14VirtualFinal, PublicTypesRemainDerivableAndAccessible)
{
  // tag 公开构造与 get() 引用访问；tag<const int> 与上行转换。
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

  // 数组/平凡左值 move 与 std 一致（返回原引用 / 独立副本）。
  int arr[3] = {1, 2, 3};
  int(&moved_arr)[3] = cxx14::move(arr);
  EXPECT_EQ(&arr[0], &moved_arr[0]);
  int plain = 4;
  int plain_copy = cxx14::move(plain);
  EXPECT_EQ(4, plain_copy);
  EXPECT_EQ(4, plain);

  // exchange 与 std 一致（入口 1：T& 返回旧值）。
  int std_ex = 3;
  int std_old = std::exchange(std_ex, 9);
  int cxx_ex = 3;
  int cxx_old = cxx14::exchange(cxx_ex, 9);
  EXPECT_EQ(std_old, cxx_old);
  EXPECT_EQ(std_ex, cxx_ex);

  // fwd/forward 用户入口：裸左值转发为 const 引用。
  int fwd_target = 10;
  const int& fwd_ref = cxx14::forward(fwd_target);
  EXPECT_EQ(&fwd_target, &fwd_ref);

  // tag 移动类型：move / move_if_noexcept 与 std 对拍。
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

  // swap 与 std 对拍（三交换结果一致）。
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

  // exchange 入口 2（tag 新值）：旧值进入 rvalue 载体，新值移动赋值进目标。
  Tracked ex_a(4);
  Tracked ex_b(5);
  cxx14::rvalue<Tracked> ex_old = cxx14::exchange(ex_a, cxx14::move(ex_b));
  EXPECT_EQ(4, ex_old.get().value);
  EXPECT_EQ(5, ex_a.value);
  EXPECT_EQ(-1, ex_b.value);

  // rvalue 载体：构造/转基类引用/release/转移/空载/由堆对象接管。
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

// 3. include move 聚合头后用户 override/final 仍有效；final 不妨碍 tag 移动。
TEST(MoveCxx14VirtualFinal, UserOverrideAndFinalWorkAfterInclude)
{
  UserFinal final_impl;
  UserBase& base_ref = final_impl;
  EXPECT_EQ(7, base_ref.id());
  UserBase* heap = new UserFinal();
  EXPECT_EQ(7, heap->id());
  delete heap; // 经基类指针删除：基类虚析构保证派生析构被调用。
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
