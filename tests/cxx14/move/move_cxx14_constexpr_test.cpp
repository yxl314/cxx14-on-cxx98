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

namespace
{

namespace cxx14_std_mode_selfcheck
{
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
}

struct LiteralValue
{
  int value;
  constexpr LiteralValue(int v) : value(v) {}
  constexpr LiteralValue(const LiteralValue& other) : value(other.value) {}
};

struct TaggedValue
{
  int value;
  TaggedValue() : value(0) {}
  explicit TaggedValue(int v) : value(v) {}
  TaggedValue(const TaggedValue& other) : value(other.value) {}
  TaggedValue(const cxx14::tag<TaggedValue>& other) : value(other.get().value)
  {
    other.get().value = -1;
  }
  TaggedValue& operator=(const TaggedValue& other)
  {
    value = other.value;
    return *this;
  }
  TaggedValue& operator=(const cxx14::tag<TaggedValue>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

struct FallbackValue
{
  int value;
  FallbackValue() : value(0) {}
  explicit FallbackValue(int v) : value(v) {}
  FallbackValue(const FallbackValue& other) : value(other.value) {}
  FallbackValue(const cxx14::tag<FallbackValue>& other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  FallbackValue& operator=(const FallbackValue& other)
  {
    value = other.value;
    return *this;
  }
  FallbackValue& operator=(const cxx14::tag<FallbackValue>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

}

namespace cxx14
{

template<>
struct move_traits<FallbackValue> : move_traits_base<FallbackValue>
{
  enum
  {
    nothrow_move = 0
  };
};

}

namespace
{

enum TrivialEnum
{
  trivial_enum_one = 1,
  trivial_enum_two = 2
};

struct MemberHost
{
  int member;
};

volatile int g_volatile_int = 7;
volatile int g_volatile_array[2] = {11, 13};
const volatile int g_const_volatile_array[2] = {15, 17};

constexpr int trivial_int_move()
{
  int x = 5;
  int y = cxx14::move(x);
  return y;
}
static_assert(trivial_int_move() == 5, "move ① int 可常量求值");

constexpr long trivial_enum_move()
{
  TrivialEnum x = trivial_enum_two;
  TrivialEnum y = cxx14::move(x);
  return static_cast<long>(y);
}
static_assert(trivial_enum_move() == 2, "move ① enum 可常量求值");

constexpr bool trivial_pointer_move()
{
  int storage[1] = {1};
  int* p = storage;
  int* q = cxx14::move(p);
  return q == storage && q != 0;
}
static_assert(trivial_pointer_move(), "move ① pointer 可常量求值");

constexpr bool trivial_member_pointer_move()
{
  int MemberHost::* p = &MemberHost::member;
  int MemberHost::* q = cxx14::move(p);
  return q == &MemberHost::member;
}
static_assert(trivial_member_pointer_move(), "move ① member pointer 可常量求值");

constexpr int const_lvalue_move()
{
  const int x = 9;
  const int& r = cxx14::move(x);
  return r;
}
static_assert(const_lvalue_move() == 9, "move ⑥ const 左值可常量求值");

constexpr int array_int_move()
{
  int a[2] = {3, 4};
  int (&r)[2] = cxx14::move(a);
  return r[0] + r[1];
}
static_assert(array_int_move() == 7, "move ⑤ int[2] 可常量求值");

constexpr int array_const_int_move()
{
  const int a[2] = {5, 6};
  const int (&r)[2] = cxx14::move(a);
  return r[0] + r[1];
}
static_assert(array_const_int_move() == 11, "move ⑤ const int[2] 可常量求值");

constexpr volatile int (&array_volatile_int_move(volatile int (&a)[2]))[2]
{
  return cxx14::move(a);
}
constexpr volatile int (&r_volatile_array)[2] =
    array_volatile_int_move(g_volatile_array);
static_assert(&r_volatile_array == &g_volatile_array,
              "move ⑤ volatile int[2] 可常量求值");

constexpr const volatile int (&array_const_volatile_int_move(
    const volatile int (&a)[2]))[2]
{
  return cxx14::move(a);
}
constexpr const volatile int (&r_const_volatile_array)[2] =
    array_const_volatile_int_move(g_const_volatile_array);
static_assert(&r_const_volatile_array == &g_const_volatile_array,
              "move ⑤ const volatile int[2] 可常量求值");

constexpr volatile int& volatile_lvalue_move(volatile int& x)
{
  return cxx14::move(x);
}
constexpr volatile int& r_volatile_lvalue = volatile_lvalue_move(g_volatile_int);
static_assert(&r_volatile_lvalue == &g_volatile_int,
              "move ⑦ volatile 左值可常量求值");

constexpr int real_function(int x)
{
  return x + 1;
}
constexpr auto function_lvalue_move() -> int (&)(int)
{
  return cxx14::move(real_function);
}
constexpr int (&r_function_move)(int) = function_lvalue_move();
static_assert(r_function_move(3) == 4, "move ⑧ 函数左值可常量求值");

constexpr int if_noexcept_int()
{
  int x = 7;
  const int& r = cxx14::move_if_noexcept(x);
  return r;
}
static_assert(if_noexcept_int() == 7, "move_if_noexcept int 拷贝回退可常量求值");

constexpr int if_noexcept_literal()
{
  LiteralValue l(8);
  const LiteralValue& r = cxx14::move_if_noexcept(l);
  return r.value;
}
static_assert(if_noexcept_literal() == 8,
              "move_if_noexcept 字面类拷贝回退可常量求值");

constexpr int fwd_plain_lvalue()
{
  int x = 11;
  const int& r = cxx14::fwd(x);
  return r;
}
static_assert(fwd_plain_lvalue() == 11, "fwd 裸左值可常量求值");

constexpr int forward_plain_lvalue()
{
  int x = 12;
  const int& r = cxx14::forward(x);
  return r;
}
static_assert(forward_plain_lvalue() == 12, "forward 裸左值可常量求值");

static_assert(
    ::std::is_same<decltype(cxx14::move(::std::declval<int&>())), int>::value,
    "move ① 返回副本 int");
static_assert(
    ::std::is_same<decltype(cxx14::move(::std::declval<TaggedValue&>())),
                   cxx14::tag<TaggedValue>>::value,
    "move ② 返回 tag<T> 载体");
static_assert(
    ::std::is_same<decltype(cxx14::move(
                       ::std::declval<const cxx14::tag<TaggedValue>&>())),
                   cxx14::tag<TaggedValue>>::value,
    "move ③ tag 幂等返回 tag<T>");
static_assert(
    ::std::is_same<decltype(cxx14::move(
                       ::std::declval<const cxx14::rvalue<TaggedValue>&>())),
                   cxx14::tag<TaggedValue>>::value,
    "move ④ 载体返回 tag<T>");
static_assert(
    ::std::is_same<decltype(cxx14::move(::std::declval<int (&)[2]>())),
                   int (&)[2]>::value,
    "move ⑤ 数组返回 T(&)[N]");
static_assert(
    ::std::is_same<decltype(cxx14::move(::std::declval<const int&>())),
                   const int&>::value,
    "move ⑥ const 左值返回 const T&");
static_assert(
    ::std::is_same<decltype(cxx14::move(::std::declval<volatile int&>())),
                   volatile int&>::value,
    "move ⑦ volatile 左值返回 volatile T&");
static_assert(
    ::std::is_same<decltype(cxx14::move(real_function)), int (&)(int)>::value,
    "move ⑧ 函数左值返回 Fn&");

static_assert(cxx14::move_traits<int>::nothrow_move == 0,
              "标量无 tag 入口：nothrow_move 默认 0");
static_assert(cxx14::move_traits<LiteralValue>::nothrow_move == 0,
              "字面类无 tag 入口：nothrow_move 默认 0");
static_assert(cxx14::move_traits<TaggedValue>::nothrow_move == 1,
              "tag 入口默认申报 nothrow_move=1");
static_assert(
    ::std::is_same<decltype(cxx14::move_if_noexcept(::std::declval<int&>())),
                   const int&>::value,
    "move_if_noexcept 标量走拷贝回退");
static_assert(
    ::std::is_same<decltype(
                       cxx14::move_if_noexcept(::std::declval<TaggedValue&>())),
                   cxx14::tag<TaggedValue>>::value,
    "move_if_noexcept tag 入口走移动分支");
static_assert(
    ::std::is_same<decltype(
                       cxx14::move_if_noexcept(::std::declval<FallbackValue&>())),
                   const FallbackValue&>::value,
    "move_if_noexcept 显式回退申报走 const T&");

static_assert(
    ::std::is_same<decltype(cxx14::fwd(::std::declval<int&>())),
                   const int&>::value,
    "fwd 裸左值返回 const P&");
static_assert(
    ::std::is_same<decltype(cxx14::forward(::std::declval<int&>())),
                   const int&>::value,
    "forward 裸左值返回 const P&");
static_assert(
    ::std::is_same<decltype(cxx14::fwd(
                       ::std::declval<const cxx14::tag<TaggedValue>&>())),
                   cxx14::tag<TaggedValue>>::value,
    "fwd tag 入口返回 tag<T>");
static_assert(
    ::std::is_same<decltype(cxx14::forward(
                       ::std::declval<const cxx14::rvalue<TaggedValue>&>())),
                   cxx14::tag<TaggedValue>>::value,
    "forward rvalue 入口返回 tag<T>");

static_assert(cxx14::is_tag<cxx14::tag<int>>::value,
              "is_tag 常量可用");
static_assert(!cxx14::is_tag<int>::value, "is_tag 对非载体为假");
static_assert(cxx14::is_rvalue<cxx14::rvalue<int>>::value,
              "is_rvalue 常量可用");
static_assert(!cxx14::is_rvalue<cxx14::tag<int>>::value,
              "is_rvalue 只对 rvalue 为真");

#define CHECK_EQ_BOTH(cxx_expr, std_expr) \
  EXPECT_EQ(cxx_expr, std_expr) << #cxx_expr

}

TEST(MoveCxx14Constexpr, MoveEntriesConstantEvaluationMatchesStd)
{
  int i = 5;
  int j = 5;
  CHECK_EQ_BOTH(cxx14::move(i), std::move(j));
  EXPECT_EQ(i, 5);
  EXPECT_EQ(j, 5);

  int* p = &i;
  int* q = &i;
  CHECK_EQ_BOTH(cxx14::move(p), std::move(q));
  EXPECT_EQ(p, &i);

  int arr[2] = {3, 4};
  const int carr[2] = {5, 6};
  int (&arr_ref)[2] = cxx14::move(arr);
  EXPECT_EQ(&arr_ref, &arr);
  EXPECT_EQ(arr_ref[0] + arr_ref[1], 7);
  const int (&carr_ref)[2] = cxx14::move(carr);
  EXPECT_EQ(&carr_ref, &carr);
  EXPECT_EQ(carr_ref[0] + carr_ref[1], 11);
  volatile int varr[2] = {11, 13};
  EXPECT_EQ(&cxx14::move(varr), &varr);
  const volatile int cvarr[2] = {15, 17};
  EXPECT_EQ(&cxx14::move(cvarr), &cvarr);

  const int ci = 9;
  const int& cir = cxx14::move(ci);
  const int&& std_cir = std::move(ci);
  EXPECT_EQ(&cir, &ci);
  EXPECT_EQ(&cir, &std_cir);
  EXPECT_EQ(cir, 9);
  EXPECT_EQ(&cxx14::move(ci), &ci);

  volatile int vi = 19;
  volatile int& vir = cxx14::move(vi);
  volatile int&& std_vir = std::move(vi);
  EXPECT_EQ(&vir, &vi);
  EXPECT_EQ(&vir, &std_vir);
  EXPECT_EQ(&cxx14::move(vi), &vi);

  int (&fr)(int) = cxx14::move(real_function);
  int (&&std_fr)(int) = std::move(real_function);
  EXPECT_EQ(&fr, &real_function);
  EXPECT_EQ(&fr, &std_fr);
  EXPECT_EQ(fr(4), 5);
  EXPECT_EQ(cxx14::move(real_function)(4), std::move(real_function)(4));
}

TEST(MoveCxx14Constexpr, MoveIfNoexceptBranchesMatchStdFallback)
{
  int i = 7;
  const int& ir = cxx14::move_if_noexcept(i);
  EXPECT_EQ(&ir, &i);
  int&& std_iref = std::move_if_noexcept(i);
  EXPECT_EQ(&std_iref, &i);
  EXPECT_EQ(&cxx14::move_if_noexcept(i), &i);

  LiteralValue lit(8);
  const LiteralValue& lr = cxx14::move_if_noexcept(lit);
  EXPECT_EQ(&lr, &lit);
  EXPECT_EQ(lr.value, 8);
  EXPECT_EQ(lr.value, std::move_if_noexcept(lit).value);

  TaggedValue src(20);
  cxx14::tag<TaggedValue> tagged = cxx14::move_if_noexcept(src);
  EXPECT_EQ(&tagged.get(), &src);
  EXPECT_EQ(src.value, 20);
  TaggedValue dst(cxx14::move_if_noexcept(src));
  EXPECT_EQ(dst.value, 20);
  EXPECT_EQ(src.value, -1);

  FallbackValue fallback(30);
  const FallbackValue& fr = cxx14::move_if_noexcept(fallback);
  EXPECT_EQ(&fr, &fallback);
  EXPECT_EQ(fallback.value, 30);
}

TEST(MoveCxx14Constexpr, ForwardPlainLvalueMatchesStd)
{
  int i = 11;
  const int& r = cxx14::fwd(i);
  EXPECT_EQ(&r, &i);
  EXPECT_EQ(r, 11);
  const int& fr = cxx14::forward(i);
  EXPECT_EQ(&fr, &i);
  EXPECT_EQ(fr, 11);
  EXPECT_EQ(&cxx14::forward(i), &std::forward<int&>(i));
  EXPECT_EQ(&cxx14::fwd(i), &std::forward<int&>(i));

  const int ci = 12;
  EXPECT_EQ(&cxx14::fwd(ci), &ci);
  EXPECT_EQ(&cxx14::forward(ci), &ci);
  EXPECT_EQ(&cxx14::forward(ci), &std::forward<const int&>(ci));
}

TEST(MoveCxx14Constexpr, NonConstexprEntriesKeepStdSemantics)
{
  int a = 1;
  int b = 2;
  CHECK_EQ_BOTH(cxx14::exchange(a, b), 1);
  EXPECT_EQ(a, 2);
  int sa = 1;
  int sb = 2;
  EXPECT_EQ(std::exchange(sa, sb), 1);
  EXPECT_EQ(sa, 2);

  TaggedValue t1(10);
  TaggedValue t2(20);
  cxx14::rvalue<TaggedValue> old(
      cxx14::exchange(t1, cxx14::tag<TaggedValue>(t2)));
  EXPECT_EQ(old.get().value, 10);
  EXPECT_EQ(t1.value, 20);
  EXPECT_EQ(t2.value, -1);

  int arr1[2] = {1, 2};
  int arr2[2] = {3, 4};
  cxx14::swap(arr1, arr2);
  EXPECT_EQ(arr1[0], 3);
  EXPECT_EQ(arr1[1], 4);
  EXPECT_EQ(arr2[0], 1);
  EXPECT_EQ(arr2[1], 2);
}

TEST(MoveCxx14Constexpr, StdModeSelfCheck)
{
  EXPECT_EQ(cxx14_std_mode_selfcheck::sum_to_six(), 6);
  EXPECT_EQ(trivial_int_move(), 5);
  EXPECT_EQ(array_int_move(), 7);
  EXPECT_EQ(if_noexcept_int(), 7);
  EXPECT_EQ(fwd_plain_lvalue(), 11);
  EXPECT_EQ(forward_plain_lvalue(), 12);
}
