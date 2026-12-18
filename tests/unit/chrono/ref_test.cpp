// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono 单元测试：1.1.2 属性族「ref 限定 / 左右值调用」。
//
// 覆盖目标（只 include 公开模块聚合头，黑盒、纯 C++98）：
//   * 成员函数指针精确签名：锁住 duration/time_point 的成员**没有** `&`/`&&`
//     ref 限定（C++14 的 GCC 6.4 <chrono> 本身也没有）；同时锁住 const 性、
//     返回类型（observer 按值返回 rep/duration、mutator 返回左值引用）；
//   * 右值对象上的成员调用（C++14 合法：非 ref 限定成员可在右值上调用）：
//     observer、一元/二元算术、比较、复合赋值、自增自减、拷贝赋值；
//   * 右值实参进入 const& 形参：duration_cast / time_point_cast / 转换构造 /
//     拷贝构造 / 隐式安全转换 / 自由运算符 / 时钟函数；
//   * const 引用绑定临时量、静态 const 成员（is_steady / ratio::num）作为左值；
//   * 左值路径回归：同一批成员在普通左值对象上调用/写回；
//   * rvalue/move 相关 traits（C++98 档 cxx14 traits 与 C++14 语义对齐）。
//
// 说明（对照见 docs/验证/1.1.2/chrono.md）：
//   * GCC 6.4 <chrono>/<ratio> 公开面无任何 `T&&` 形参、无 ref-qualified 成员
//     （`grep '&&'` 命中全部为逻辑与）；C++98 不可表达 ref 限定，因而本模块
//     没有「可近似实现的 ref 限定」需要补——本文件固化右值调用可用性与
//     「无 ref 限定」事实，防后续改动引入 ref 限定而破坏右值调用。
//   * C++98 语法不可拼写 `T&&`；右值引用绑定/`std::move` 形态属 C++14 语言
//     模式测试（tests/cxx14/ 口径），本文件用「临时量直接调用」表达右值。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <ctime>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::duration_cast;
using cxx14::chrono::milliseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::system_clock;
using cxx14::chrono::time_point;
using cxx14::chrono::time_point_cast;

struct test_clock
{
  typedef milliseconds duration;
};

typedef time_point<test_clock> test_time_point;
typedef time_point<test_clock, seconds> test_time_point_sec;

// 产生右值（临时量）的工厂：用于验证「临时量上的成员调用 / 临时量作实参」。
seconds make_seconds(int value)
{
  return seconds(value);
}

test_time_point make_time_point(int value)
{
  return test_time_point(milliseconds(value));
}

} // namespace

// 成员函数指针精确签名：无 ref 限定（`&`/`&&`）、const 性、返回类型。
// 若后续给成员加 ref 限定，本测试的函数指针类型将不匹配而编译失败。
TEST(ChronoRef, MemberPointerSignatures)
{
  typedef duration<int> plain_duration;
  typedef test_time_point point;

  plain_duration::rep (plain_duration::*count_pointer)() const =
      &plain_duration::count;
  plain_duration (plain_duration::*unary_plus_pointer)() const =
      &plain_duration::operator+;
  plain_duration (plain_duration::*unary_minus_pointer)() const =
      &plain_duration::operator-;
  plain_duration &(plain_duration::*pre_increment_pointer)() =
      static_cast<plain_duration &(plain_duration::*)()>(
          &plain_duration::operator++);
  plain_duration (plain_duration::*post_increment_pointer)(int) =
      static_cast<plain_duration (plain_duration::*)(int)>(
          &plain_duration::operator++);
  plain_duration &(plain_duration::*pre_decrement_pointer)() =
      static_cast<plain_duration &(plain_duration::*)()>(
          &plain_duration::operator--);
  plain_duration (plain_duration::*post_decrement_pointer)(int) =
      static_cast<plain_duration (plain_duration::*)(int)>(
          &plain_duration::operator--);
  plain_duration &(plain_duration::*plus_assign_pointer)(const plain_duration &) =
      &plain_duration::operator+=;
  plain_duration &(plain_duration::*minus_assign_pointer)(const plain_duration &) =
      &plain_duration::operator-=;
  plain_duration &(plain_duration::*multiply_assign_pointer)(
      const plain_duration::rep &) = &plain_duration::operator*=;
  plain_duration &(plain_duration::*divide_assign_pointer)(
      const plain_duration::rep &) = &plain_duration::operator/=;
  plain_duration &(plain_duration::*mod_assign_pointer)(const plain_duration &) =
      static_cast<plain_duration &(plain_duration::*)(const plain_duration &)>(
          &plain_duration::operator%=);
  plain_duration &(plain_duration::*mod_assign_rep_pointer)(
      const plain_duration::rep &) =
      static_cast<plain_duration &(plain_duration::*)(
          const plain_duration::rep &)>(&plain_duration::operator%=);

  point::duration (point::*since_epoch_pointer)() const =
      &point::time_since_epoch;
  point &(point::*point_plus_assign_pointer)(const point::duration &) =
      &point::operator+=;
  point &(point::*point_minus_assign_pointer)(const point::duration &) =
      &point::operator-=;

  EXPECT_TRUE(count_pointer != 0);
  EXPECT_TRUE(unary_plus_pointer != 0);
  EXPECT_TRUE(unary_minus_pointer != 0);
  EXPECT_TRUE(pre_increment_pointer != 0);
  EXPECT_TRUE(post_increment_pointer != 0);
  EXPECT_TRUE(pre_decrement_pointer != 0);
  EXPECT_TRUE(post_decrement_pointer != 0);
  EXPECT_TRUE(plus_assign_pointer != 0);
  EXPECT_TRUE(minus_assign_pointer != 0);
  EXPECT_TRUE(multiply_assign_pointer != 0);
  EXPECT_TRUE(divide_assign_pointer != 0);
  EXPECT_TRUE(mod_assign_pointer != 0);
  EXPECT_TRUE(mod_assign_rep_pointer != 0);
  EXPECT_TRUE(since_epoch_pointer != 0);
  EXPECT_TRUE(point_plus_assign_pointer != 0);
  EXPECT_TRUE(point_minus_assign_pointer != 0);
}

// 右值（临时量）上的 observer / 算术 / 比较调用：C++14 合法（成员无 ref 限定）。
TEST(ChronoRef, RvalueObserverAndArithmeticCalls)
{
  EXPECT_EQ(1, seconds(1).count());
  EXPECT_EQ(10, (+seconds(10)).count());
  EXPECT_EQ(-10, (-seconds(10)).count());

  EXPECT_EQ(3, (seconds(1) + seconds(2)).count());
  EXPECT_EQ(3, (seconds(5) - seconds(2)).count());
  EXPECT_EQ(4, (seconds(2) * 2).count());
  EXPECT_EQ(4, (2 * seconds(2)).count());
  EXPECT_EQ(2, (seconds(4) / 2).count());
  EXPECT_EQ(2, (seconds(5) / seconds(2)));
  EXPECT_EQ(1, (seconds(5) % seconds(2)).count());

  EXPECT_TRUE(seconds(1) == seconds(1));
  EXPECT_TRUE(seconds(1) != seconds(2));
  EXPECT_TRUE(seconds(1) < seconds(2));
  EXPECT_TRUE(seconds(1) <= seconds(2));
  EXPECT_TRUE(seconds(2) > seconds(1));
  EXPECT_TRUE(seconds(2) >= seconds(1));

  // 右值结果继续参与成员/自由函数调用（链式临时量）。
  EXPECT_EQ(3, (seconds(1) + seconds(2)).count());
}

// 右值实参进入 const& 形参：cast / 转换构造 / 隐式安全转换 / 拷贝。
TEST(ChronoRef, RvalueCastsAndConversions)
{
  const milliseconds cast = duration_cast<milliseconds>(seconds(2));
  EXPECT_EQ(2000, cast.count());

  const seconds cast_back =
      duration_cast<seconds>(duration_cast<milliseconds>(seconds(2)));
  EXPECT_EQ(2, cast_back.count());

  const milliseconds implicit_from_rvalue = seconds(3);
  EXPECT_EQ(3000, implicit_from_rvalue.count());

  const duration<long> converted(seconds(4));
  EXPECT_EQ(4, converted.count());

  const duration<double> floating = seconds(5);
  EXPECT_EQ(5.0, floating.count());

  const seconds copied(seconds(6));
  EXPECT_EQ(6, copied.count());

  seconds assigned(0);
  assigned = seconds(7);
  EXPECT_EQ(7, assigned.count());

  // 临时量绑定 const 引用（C++98 语法可表达）。
  const seconds &bound = seconds(8);
  EXPECT_EQ(8, bound.count());
}

// 右值上的 mutator 调用：C++14 允许对临时量调用非 ref 限定成员（值被丢弃）。
TEST(ChronoRef, RvalueMutatorCalls)
{
  make_seconds(1) += make_seconds(2);
  ++make_seconds(1);
  make_seconds(1)--;
  make_seconds(1) = make_seconds(2);
  make_seconds(4) *= 2;
  make_seconds(4) /= 2;
  make_seconds(4) %= make_seconds(3);
  make_seconds(4) %= 3;

  make_time_point(1) += milliseconds(2);
  make_time_point(1) -= milliseconds(2);

  // 临时量 mutator 调用的可观察语义由左值路径覆盖（见 LvalueCallsUnchanged）。
  seconds value = make_seconds(10);
  value += make_seconds(5);
  EXPECT_EQ(15, value.count());
}

// const time_point 右值：observer / 加减 / 比较 / cast / 安全转换。
TEST(ChronoRef, RvalueTimePointCalls)
{
  EXPECT_EQ(0, test_time_point().time_since_epoch().count());
  EXPECT_EQ(1, (test_time_point() + milliseconds(1)).time_since_epoch().count());
  EXPECT_EQ(0, (make_time_point(5) - make_time_point(5)).count());
  EXPECT_EQ(-4, (test_time_point() - milliseconds(4)).time_since_epoch().count());
  EXPECT_TRUE(test_time_point() == test_time_point(milliseconds(0)));
  EXPECT_TRUE(test_time_point() < test_time_point(milliseconds(1)));

  const test_time_point_sec cast = time_point_cast<seconds>(make_time_point(2500));
  EXPECT_EQ(2, cast.time_since_epoch().count());

  const test_time_point_sec source(seconds(2));
  const test_time_point widened = source;
  EXPECT_EQ(2000, widened.time_since_epoch().count());

  const test_time_point &bound = test_time_point();
  EXPECT_EQ(0, bound.time_since_epoch().count());
}

// 右值时钟函数调用：now() 结果直接进成员/时钟转换，from_time_t 结果直接取成员。
TEST(ChronoRef, RvalueClockFunctions)
{
  const std::time_t whole = system_clock::to_time_t(
      system_clock::from_time_t(static_cast<std::time_t>(1234567890)));
  EXPECT_EQ(static_cast<std::time_t>(1234567890), whole);

  EXPECT_TRUE(system_clock::now().time_since_epoch().count() >= 0);
  EXPECT_TRUE(cxx14::chrono::high_resolution_clock::now()
                  .time_since_epoch()
                  .count() >= 0);

#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
  const cxx14::chrono::steady_clock::time_point steady_sample =
      cxx14::chrono::steady_clock::now();
  const cxx14::chrono::steady_clock::duration elapsed =
      steady_sample - cxx14::chrono::steady_clock::now();
  (void)elapsed;
  EXPECT_TRUE(cxx14::chrono::steady_clock::now().time_since_epoch().count() >= 0);
#endif
}

// 静态 const 成员是左值（可取地址、可绑定 const 引用）；右值不能绑定非 const 引用。
TEST(ChronoRef, StaticConstMemberLvalueBoundaries)
{
  const bool &steady_flag = system_clock::is_steady;
  EXPECT_FALSE(steady_flag);

  const bool *steady_flag_pointer = &system_clock::is_steady;
  EXPECT_TRUE(steady_flag_pointer != 0);

  const cxx14::intmax_t &ratio_num = cxx14::ratio<1, 2>::num;
  EXPECT_EQ(1, ratio_num);

  const cxx14::intmax_t *ratio_num_pointer = &cxx14::ratio<1, 2>::num;
  EXPECT_TRUE(ratio_num_pointer != 0);
  EXPECT_EQ(2, (cxx14::ratio<1, 2>::den));
}

// 左值路径回归：普通对象上的同一批成员调用与写回不被右值适配破坏。
TEST(ChronoRef, LvalueCallsUnchanged)
{
  seconds value(10);
  EXPECT_EQ(10, value.count());
  EXPECT_EQ(10, (+value).count());
  EXPECT_EQ(-10, (-value).count());

  value += seconds(1);
  EXPECT_EQ(11, value.count());
  value -= seconds(1);
  EXPECT_EQ(10, value.count());
  value *= 2;
  EXPECT_EQ(20, value.count());
  value /= 2;
  EXPECT_EQ(10, value.count());
  value %= seconds(3);
  EXPECT_EQ(1, value.count());

  EXPECT_EQ(2, (++value).count());
  EXPECT_EQ(2, (value++).count());
  EXPECT_EQ(3, value.count());
  EXPECT_EQ(2, (--value).count());
  EXPECT_EQ(2, (value--).count());
  EXPECT_EQ(1, value.count());

  test_time_point point(milliseconds(1000));
  point += milliseconds(500);
  EXPECT_EQ(1500, point.time_since_epoch().count());
  point -= milliseconds(500);
  EXPECT_EQ(1000, point.time_since_epoch().count());
  EXPECT_EQ(1000, point.time_since_epoch().count());
}

// 右值/移动相关 traits（C++98 档 cxx14 traits；与 C++14 语义对齐）。
TEST(ChronoRef, RvalueTraitMatrix)
{
  EXPECT_TRUE((cxx14::is_move_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_assignable<seconds &, const seconds &>::value));
  EXPECT_TRUE((cxx14::is_assignable<seconds &, seconds>::value));
  EXPECT_FALSE((cxx14::is_assignable<const seconds &, seconds>::value));
  EXPECT_TRUE((cxx14::is_constructible<seconds, const seconds &>::value));
  EXPECT_TRUE((cxx14::is_convertible<const seconds &, milliseconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<milliseconds, seconds>::value));

  EXPECT_TRUE((cxx14::is_move_constructible<test_time_point>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<test_time_point>::value));
  EXPECT_TRUE((cxx14::is_assignable<test_time_point &,
                                    const test_time_point &>::value));
  EXPECT_TRUE((cxx14::is_convertible<const test_time_point_sec &,
                                     test_time_point>::value));
  EXPECT_FALSE((cxx14::is_convertible<const test_time_point &,
                                      test_time_point_sec>::value));
}

// 自由运算符 / cast / 时钟函数指针的 const 引用形参签名，并以右值调用验证可用。
TEST(ChronoRef, FreeFunctionConstReferenceParameters)
{
  seconds (*add_pointer)(const seconds &, const seconds &) =
      &cxx14::chrono::operator+;
  seconds (*subtract_pointer)(const seconds &, const seconds &) =
      &cxx14::chrono::operator-;
  bool (*equal_pointer)(const seconds &, const milliseconds &) =
      &cxx14::chrono::operator==;
  bool (*less_pointer)(const seconds &, const milliseconds &) =
      &cxx14::chrono::operator<;
  seconds (*multiply_pointer)(const seconds &, const seconds::rep &) =
      &cxx14::chrono::operator*;
  seconds (*cast_pointer)(const milliseconds &) =
      &cxx14::chrono::duration_cast<seconds>;
  test_time_point (*point_cast_pointer)(const test_time_point &) =
      &cxx14::chrono::time_point_cast<milliseconds>;
  std::time_t (*to_time_t_pointer)(const system_clock::time_point &) =
      &system_clock::to_time_t;
  system_clock::time_point (*from_time_t_pointer)(std::time_t) =
      &system_clock::from_time_t;
  system_clock::time_point (*now_pointer)() = &system_clock::now;

  EXPECT_TRUE(add_pointer != 0);
  EXPECT_TRUE(subtract_pointer != 0);
  EXPECT_TRUE(equal_pointer != 0);
  EXPECT_TRUE(less_pointer != 0);
  EXPECT_TRUE(multiply_pointer != 0);
  EXPECT_TRUE(cast_pointer != 0);
  EXPECT_TRUE(point_cast_pointer != 0);
  EXPECT_TRUE(to_time_t_pointer != 0);
  EXPECT_TRUE(from_time_t_pointer != 0);
  EXPECT_TRUE(now_pointer != 0);

  // 右值实参直接进入 const& 形参（C++14 合法路径）。
  EXPECT_EQ(7, add_pointer(seconds(3), seconds(4)).count());
  EXPECT_EQ(7, cast_pointer(milliseconds(7500)).count());
}
