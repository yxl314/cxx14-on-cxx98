// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono · C++14 标准模式测试（1.1.7 virtual/override/final 属性审查）：
//   1) chrono 公开类型（duration/time_point/system_clock/steady_clock/ratio/
//      duration_values/treat_as_floating_point）非多态、无虚析构、非抽象、
//      非 final；与 std::chrono 对应类型的可观察多态/虚析构 trait 对拍（补充
//      对照：标准强制为本库侧非多态，宿主 std 仅验证共同可观察值）；
//   2) 公开类型保持可派生（非 final 证据）且公开成员可访问（访问控制证据）；
//   3) include 本库头后，用户代码的 override/final/constexpr/noexcept 关键字与
//      语义保持完整（本库宏窗口 push/pop 恢复、T0 属性宏不干扰用户代码）。
// 编译标准：-std=c++14；只经公开聚合头。

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <type_traits>

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

// 用户多态/属性类型（在 include cxx14 头之后声明）：若本库宏窗口残留或 T0 宏
// 误清空/破坏属性关键字，此处的 override/final/constexpr/noexcept 将无法编译。
struct user_poly_base
{
  virtual ~user_poly_base() { }
  virtual int value() const { return 0; }
};

struct user_poly_derived final : user_poly_base
{
  ~user_poly_derived() override { }
  int value() const override { return 7; }
};

struct user_plain_final final
{
  int data;
};

constexpr int user_constexpr_value()
{
  return 42;
}

void user_noexcept_fn() noexcept { }

// 非 final 证据：用户类型可派生自 chrono 公开类型（T0 的 final 不误标到
// 公开面；GCC 6.4 与 N4140 均未将这些类型标为 final）。
struct derived_duration : ch::duration<int>
{
  derived_duration() : ch::duration<int>(7) { }
};

struct derived_time_point : ch::time_point<ch::system_clock, ch::seconds>
{
  derived_time_point() : ch::time_point<ch::system_clock, ch::seconds>(ch::seconds(3)) { }
};

struct derived_ratio : cxx14::ratio<1, 3>
{
};

struct derived_system_clock : ch::system_clock
{
};

struct derived_steady_clock : ch::steady_clock
{
};

// 宏窗口之后 C++14 属性关键字仍为关键字（编译期证据）。
static_assert(std::is_final<user_poly_derived>::value,
              "user final must stay effective after including cxx14 headers");
static_assert(std::is_final<user_plain_final>::value,
              "user final must stay effective after including cxx14 headers");
static_assert(user_constexpr_value() == 42,
              "user constexpr must stay usable after including cxx14 headers");

// 本库公开类型：非多态、无虚析构、非抽象、非 final、析构公开且 noexcept。
static_assert(!std::is_polymorphic<ch::duration<int> >::value,
              "duration<int> must be non-polymorphic");
static_assert(!std::is_polymorphic<ch::duration<double, cxx14::milli> >::value,
              "duration<double,milli> must be non-polymorphic");
static_assert(!std::is_polymorphic<ch::time_point<ch::system_clock> >::value,
              "time_point must be non-polymorphic");
static_assert(!std::is_polymorphic<ch::system_clock>::value,
              "system_clock must be non-polymorphic");
static_assert(!std::is_polymorphic<ch::steady_clock>::value,
              "steady_clock must be non-polymorphic");
static_assert(!std::is_polymorphic<cxx14::ratio<2, 4> >::value,
              "ratio must be non-polymorphic");
static_assert(!std::is_polymorphic<ch::duration_values<int> >::value,
              "duration_values must be non-polymorphic");
static_assert(!std::is_polymorphic<ch::treat_as_floating_point<double> >::value,
              "treat_as_floating_point must be non-polymorphic");

static_assert(!std::has_virtual_destructor<ch::duration<int> >::value,
              "duration must not have a virtual destructor");
static_assert(!std::has_virtual_destructor<ch::time_point<ch::system_clock> >::value,
              "time_point must not have a virtual destructor");
static_assert(!std::has_virtual_destructor<ch::system_clock>::value,
              "system_clock must not have a virtual destructor");
static_assert(!std::has_virtual_destructor<ch::steady_clock>::value,
              "steady_clock must not have a virtual destructor");
static_assert(!std::has_virtual_destructor<cxx14::ratio<2, 4> >::value,
              "ratio must not have a virtual destructor");

static_assert(!std::is_abstract<ch::duration<int> >::value,
              "duration must be concrete");
static_assert(!std::is_abstract<ch::time_point<ch::system_clock> >::value,
              "time_point must be concrete");
static_assert(!std::is_abstract<ch::system_clock>::value,
              "system_clock must be concrete");
static_assert(!std::is_abstract<ch::steady_clock>::value,
              "steady_clock must be concrete");
static_assert(!std::is_abstract<cxx14::ratio<2, 4> >::value,
              "ratio must be concrete");

static_assert(!std::is_final<ch::duration<int> >::value,
              "duration must not be final (GCC 6.4 baseline)");
static_assert(!std::is_final<ch::time_point<ch::system_clock> >::value,
              "time_point must not be final (GCC 6.4 baseline)");
static_assert(!std::is_final<ch::system_clock>::value,
              "system_clock must not be final (GCC 6.4 baseline)");
static_assert(!std::is_final<ch::steady_clock>::value,
              "steady_clock must not be final (GCC 6.4 baseline)");
static_assert(!std::is_final<cxx14::ratio<2, 4> >::value,
              "ratio must not be final (GCC 6.4 baseline)");
static_assert(!std::is_final<ch::duration_values<int> >::value,
              "duration_values must not be final");
static_assert(!std::is_final<ch::treat_as_floating_point<double> >::value,
              "treat_as_floating_point must not be final");

static_assert(std::is_nothrow_destructible<ch::duration<int> >::value,
              "duration destructor must be public + noexcept");
static_assert(std::is_nothrow_destructible<ch::time_point<ch::system_clock> >::value,
              "time_point destructor must be public + noexcept");
static_assert(std::is_nothrow_destructible<ch::system_clock>::value,
              "system_clock destructor must be public + noexcept");
static_assert(std::is_nothrow_destructible<ch::steady_clock>::value,
              "steady_clock destructor must be public + noexcept");
static_assert(std::is_nothrow_destructible<cxx14::ratio<2, 4> >::value,
              "ratio destructor must be public + noexcept");

TEST(ChronoVirtualFinalCxx14, PublicTypesAreNonPolymorphicLikeStdOracle)
{
  // 本库侧：非多态/无虚析构/非抽象（编译期已 static_assert，运行期再断言一次
  // 以保留可执行证据；两侧都真实求值）。
  EXPECT_FALSE(std::is_polymorphic<ch::duration<int> >::value);
  EXPECT_FALSE(std::is_polymorphic<ch::time_point<ch::system_clock> >::value);
  EXPECT_FALSE(std::is_polymorphic<ch::system_clock>::value);
  EXPECT_FALSE(std::is_polymorphic<ch::steady_clock>::value);
  EXPECT_FALSE((std::is_polymorphic<cxx14::ratio<2, 4> >::value));

  // 宿主 std 对拍（补充对照，不把实现定义项当基准）：标准未要求 chrono
  // 类型携带虚函数；常用实现均为非多态/无虚析构，与本库一致。
  EXPECT_EQ(std::is_polymorphic<ch::duration<int> >::value,
            std::is_polymorphic<sch::duration<int> >::value);
  EXPECT_EQ(std::is_polymorphic<ch::time_point<ch::system_clock> >::value,
            std::is_polymorphic<sch::time_point<sch::system_clock> >::value);
  EXPECT_EQ(std::has_virtual_destructor<ch::duration<int> >::value,
            std::has_virtual_destructor<sch::duration<int> >::value);
  EXPECT_EQ(std::has_virtual_destructor<ch::time_point<ch::system_clock> >::value,
            std::has_virtual_destructor<sch::time_point<sch::system_clock> >::value);
  EXPECT_EQ(std::is_abstract<ch::duration<int> >::value,
            std::is_abstract<sch::duration<int> >::value);
  EXPECT_EQ(std::is_abstract<ch::time_point<ch::system_clock> >::value,
            std::is_abstract<sch::time_point<sch::system_clock> >::value);

  // std 侧自身也应非多态（若宿主实现异常，本断言显式暴露差异）。
  EXPECT_FALSE(std::is_polymorphic<sch::duration<int> >::value);
  EXPECT_FALSE(std::is_polymorphic<sch::time_point<sch::system_clock> >::value);
  EXPECT_FALSE(std::has_virtual_destructor<sch::duration<int> >::value);
  EXPECT_FALSE(std::has_virtual_destructor<sch::time_point<sch::system_clock> >::value);
}

TEST(ChronoVirtualFinalCxx14, PublicTypesRemainDerivableAndAccessible)
{
  // 非 final 证据：用户派生类型可实例化并继承公开语义。
  derived_duration dd;
  EXPECT_EQ(dd.count(), 7);
  derived_time_point dt;
  EXPECT_EQ(dt.time_since_epoch().count(), 3);
  EXPECT_EQ(derived_ratio::num, 1);
  EXPECT_EQ(derived_ratio::den, 3);
  EXPECT_FALSE(derived_system_clock::is_steady);
  EXPECT_TRUE(derived_steady_clock::is_steady);

  // 访问控制证据：公开构造/观察/静态成员/类型别名可访问（与 GCC 6.4 常量
  // 一致，不依赖宿主 std 的实现定义选择）。
  ch::seconds s(5);
  EXPECT_EQ(s.count(), 5);
  ch::time_point<ch::system_clock, ch::seconds> tp(ch::seconds(2));
  EXPECT_EQ(tp.time_since_epoch().count(), 2);
  EXPECT_EQ((cxx14::ratio<6, 8>::num), 3);
  EXPECT_EQ((cxx14::ratio<6, 8>::den), 4);
  EXPECT_FALSE(ch::system_clock::is_steady);
  EXPECT_TRUE(ch::steady_clock::is_steady);
  EXPECT_TRUE((std::is_same<ch::high_resolution_clock, ch::system_clock>::value));
  EXPECT_TRUE((std::is_same<ch::system_clock::duration, ch::nanoseconds>::value));
}

TEST(ChronoVirtualFinalCxx14, UserOverrideAndFinalWorkAfterInclude)
{
  // 用户 override/final 在 include 本库头之后仍真实生效。
  user_poly_derived derived;
  user_poly_base *base = &derived;
  EXPECT_EQ(base->value(), 7);
  EXPECT_TRUE(std::is_final<user_poly_derived>::value);
  EXPECT_TRUE(std::is_final<user_plain_final>::value);
  EXPECT_TRUE(std::is_polymorphic<user_poly_base>::value);
  EXPECT_TRUE(std::has_virtual_destructor<user_poly_base>::value);

  user_plain_final plain;
  plain.data = 11;
  EXPECT_EQ(plain.data, 11);

  user_noexcept_fn();
  EXPECT_EQ(user_constexpr_value(), 42);
}

} // namespace
