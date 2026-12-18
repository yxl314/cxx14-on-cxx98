// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono 单元测试：1.1.3 属性族「特殊成员 / default-delete / 访问控制」。
//
// 覆盖目标（只 include 公开模块聚合头，黑盒、纯 C++98）：
//   * duration / time_point / ratio / clock 的隐式特殊成员：拷贝构造、拷贝赋值
//     （含自赋值、const 源）、析构、转换赋值；无 deleted 成员、无 move-only；
//   * `= default` 等价面：trivially copyable / 平凡拷贝构造、拷贝赋值、析构；
//     默认构造的零初始化契约（契约 #11 B）与 trivial/nothrow default 差异；
//   * **构造函数 arity 严格性（1.1.3 P0 回归）**：C++14 禁止的多参调用
//     （`duration<int>(1, 0)`、`time_point(t, 0)` 等）在 cxx14 同样不可构造
//     （traits 层锁定 is_constructible 为 false）；合法单参形态保持可用；
//   * explicit 构造/隐式转换边界（is_convertible 层）；
//   * 访问控制：duration/time_point 私有状态只经公开 API 暴露（黑盒；布局
//     等价性用 sizeof 锁定）；
//   * clock 的继承/空类特殊成员（is_empty / sizeof / 无多态）与 ratio 的
//     静态 const 成员左值性。
//
// 私有成员/多参越权调用的「必须编译失败」面由探针与 traits 锁定；负向用例
// 目录不在本任务写范围，见 docs/验证/1.1.3/chrono.md。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::high_resolution_clock;
using cxx14::chrono::milliseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::steady_clock;
using cxx14::chrono::system_clock;
using cxx14::chrono::time_point;

struct test_clock
{
  typedef milliseconds duration;
};

typedef time_point<test_clock> test_time_point;

} // namespace

// 隐式特殊成员：拷贝构造 / 拷贝赋值（含自赋值、const 源）/ 析构 / 转换赋值。
TEST(ChronoSpecial, CopyAndDestructorSemantics)
{
  seconds source(5);
  seconds copy(source);
  EXPECT_EQ(5, copy.count());

  seconds assigned(0);
  assigned = source;
  EXPECT_EQ(5, assigned.count());

  seconds self(7);
  seconds *self_pointer = &self;
  self = *self_pointer; /* 自赋值（指针间接避免 -Wself-assign-overloaded） */
  EXPECT_EQ(7, self.count());

  const seconds const_source(9);
  seconds from_const(const_source);
  from_const = const_source;
  EXPECT_EQ(9, from_const.count());

  duration<int> narrow(3);
  duration<long> wide(4);
  narrow = wide; // 转换赋值经隐式安全转换临时量 + 拷贝赋值
  EXPECT_EQ(4, narrow.count());

  test_time_point point(milliseconds(1000));
  test_time_point point_copy(point);
  point_copy = point;
  EXPECT_EQ(1000, point_copy.time_since_epoch().count());

  EXPECT_TRUE((cxx14::is_destructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_destructible<test_time_point>::value));
}

// 默认构造契约（契约 #11 B）：本库对 rep 零初始化，default-init 与 value-init
// 均为 0；time_point 默认 epoch；clock/ratio 可默认构造。
TEST(ChronoSpecial, DefaultConstructionContract)
{
  duration<int> default_initialized;
  duration<int> value_initialized = duration<int>();
  duration<int> braced = duration<int>();
  duration<double> floating;
  seconds whole_seconds;

  EXPECT_EQ(0, default_initialized.count());
  EXPECT_EQ(0, value_initialized.count());
  EXPECT_EQ(0, braced.count());
  EXPECT_EQ(0.0, floating.count());
  EXPECT_EQ(0, whole_seconds.count());

  test_time_point point;
  EXPECT_EQ(0, point.time_since_epoch().count());

  system_clock clock_value;
  steady_clock steady_value;
  high_resolution_clock hires_value;
  (void)clock_value;
  (void)steady_value;
  (void)hires_value;

  cxx14::ratio<1, 2> ratio_value;
  (void)ratio_value;
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<seconds>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<test_time_point>::value));
}

// `= default` 等价面：拷贝特殊成员平凡；默认构造的用户提供形态（契约 #11 B）
// 使 is_trivial / nothrow-default 与 std 不同（登记项，不在本轮改）。
TEST(ChronoSpecial, TrivialityAndSpecialMemberTraits)
{
  EXPECT_TRUE((cxx14::is_trivially_copyable<duration<int> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<seconds>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<test_time_point>::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<seconds>::value));

  /* B 登记（契约 #11）：用户提供的零初始化默认构造使以下与 std 不同 */
  EXPECT_FALSE((cxx14::is_trivial<seconds>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<seconds>::value));

  EXPECT_TRUE((cxx14::is_trivial<cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_empty<system_clock>::value));
  EXPECT_TRUE((cxx14::is_empty<steady_clock>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_trivial<system_clock>::value));
}

// 构造 arity 严格性（1.1.3 P0 回归）：C++14 禁止的多参调用在 cxx14 不可构造。
// 修复前 `duration<int>(1, 0)` / `time_point(t, 0)` 因默认 void* 形参可编译；
// 修复后由前置的默认空类形参阻断（is_constructible 为 false，与 std 一致）。
TEST(ChronoSpecial, ConstructorArityStrictness)
{
  /* 合法单参/转换形态保持可用 */
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<seconds, int>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<duration<double>, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<milliseconds, seconds>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<test_time_point, seconds>::value));
  EXPECT_TRUE((cxx14::is_constructible<test_time_point,
                                       const test_time_point &>::value));

  /* C++14 禁止的多参形态：不可构造 */
  EXPECT_FALSE((cxx14::is_constructible<seconds, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<seconds, int, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<seconds, int, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<milliseconds, seconds, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<milliseconds, seconds,
                                        void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<test_time_point,
                                        const test_time_point &, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<test_time_point, seconds, int>::value));
}

// explicit 构造 / 隐式转换边界（is_convertible 层）。
TEST(ChronoSpecial, ExplicitConstructionBoundaries)
{
  /* rep 构造与 time_point(duration) 构造是 explicit */
  EXPECT_FALSE((cxx14::is_convertible<int, seconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<double, seconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<seconds, test_time_point>::value));

  /* 安全方向的 duration 转换是非 explicit（C++14 同） */
  EXPECT_TRUE((cxx14::is_convertible<const seconds &, milliseconds>::value));
  /* 浮点 rep → 整型 rep 是有损方向，不隐式转换（C++14 同） */
  EXPECT_FALSE((cxx14::is_convertible<const duration<double> &,
                                      duration<long> >::value));
  EXPECT_FALSE((cxx14::is_convertible<const milliseconds &, seconds>::value));
}

// 特殊成员签名：拷贝赋值返回左值引用（成员指针精确类型）。
TEST(ChronoSpecial, SpecialMemberSignatures)
{
  seconds &(seconds::*assign_pointer)(const seconds &) = &seconds::operator=;
  duration<int> &(duration<int>::*narrow_assign_pointer)(
      const duration<int> &) = &duration<int>::operator=;
  test_time_point &(test_time_point::*point_assign_pointer)(
      const test_time_point &) = &test_time_point::operator=;

  EXPECT_TRUE(assign_pointer != 0);
  EXPECT_TRUE(narrow_assign_pointer != 0);
  EXPECT_TRUE(point_assign_pointer != 0);

  seconds lhs(1);
  seconds rhs(2);
  (lhs.*assign_pointer)(rhs);
  EXPECT_EQ(2, lhs.count());
}

// clock 特殊成员与空类属性：默认/拷贝构造/赋值、空类、无多态、is_steady 可取址。
TEST(ChronoSpecial, ClockSpecialMembers)
{
  EXPECT_TRUE((cxx14::is_empty<system_clock>::value));
  EXPECT_TRUE((cxx14::is_empty<high_resolution_clock>::value));
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(system_clock)));
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(steady_clock)));
  EXPECT_TRUE((cxx14::is_copy_constructible<system_clock>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<system_clock>::value));
  EXPECT_FALSE((cxx14::is_polymorphic<system_clock>::value));
  EXPECT_FALSE((cxx14::is_polymorphic<steady_clock>::value));

  const bool *steady_flag = &system_clock::is_steady;
  EXPECT_TRUE(steady_flag != 0);
  EXPECT_FALSE(system_clock::is_steady);
  EXPECT_TRUE(steady_clock::is_steady);
  EXPECT_TRUE((cxx14::is_same<high_resolution_clock, system_clock>::value));
}

// ratio 特殊成员与静态 const 成员左值性。
TEST(ChronoSpecial, RatioSpecialMembers)
{
  cxx14::ratio<1, 2> value;
  cxx14::ratio<1, 2> copy(value);
  cxx14::ratio<1, 2> assigned;
  assigned = copy;

  const cxx14::intmax_t &num = cxx14::ratio<1, 2>::num;
  const cxx14::intmax_t &den = cxx14::ratio<1, 2>::den;
  const cxx14::intmax_t *num_pointer = &cxx14::ratio<1, 2>::num;
  EXPECT_EQ(1, num);
  EXPECT_EQ(2, den);
  EXPECT_TRUE(num_pointer != 0);

  EXPECT_TRUE((cxx14::is_empty<cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::ratio<1, 2> >::value));
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(cxx14::ratio<1, 2>)));

  cxx14::ratio_add<cxx14::ratio<1, 2>, cxx14::ratio<1, 3> > sum;
  (void)sum;
  EXPECT_TRUE((
      cxx14::is_same<cxx14::ratio_add<cxx14::ratio<1, 2>,
                                      cxx14::ratio<1, 3> >::type,
                     cxx14::ratio<5, 6> >::value));
}

// 可派生性：chrono 类型未用 final（C++14 同），派生类特殊成员正常。
TEST(ChronoSpecial, DerivationAndAggregateBoundaries)
{
  struct derived_duration : seconds
  {
    derived_duration() : seconds(2) { }
  };
  struct derived_clock : system_clock
  {
  };

  derived_duration value;
  derived_duration copy(value);
  copy = value;
  EXPECT_EQ(2, copy.count());

  derived_clock clock_copy;
  derived_clock clock_assigned;
  clock_assigned = clock_copy;
  (void)clock_assigned;
}

// 私有状态封装（访问控制）：duration/time_point 只暴露一个私有 rep/duration
// 成员（布局与 std 等价），外部只能经公开 API 访问。
TEST(ChronoSpecial, PrivateStateEncapsulation)
{
  EXPECT_EQ(sizeof(int), sizeof(duration<int>));
  EXPECT_EQ(sizeof(double), sizeof(duration<double>));
  EXPECT_EQ(sizeof(seconds::rep), sizeof(seconds));
  EXPECT_EQ(sizeof(test_time_point), sizeof(test_time_point::duration));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_standard_layout<seconds>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_standard_layout<test_time_point>::value));
}
