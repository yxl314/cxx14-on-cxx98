// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move · C++14 标准模式测试（1.1.6 constexpr 审计）：移动入口常量求值。
//
// 1.1.6 审计结论（证据见 docs/验证/1.1.6/move.md）：
//   * C++14 标准/GCC 6.4 对以下入口要求（或可）常量求值：
//     `std::move`（[utility.arg.requirements] 调用点；GCC 6.4 bits/move.h
//     :76/:87/:101 为 `constexpr`）、`std::move_if_noexcept`（:119-121
//     `constexpr`，拷贝回退分支返回 `const T&`）、`std::forward`（:135-136
//     `constexpr`）。本库 C++14 档以 `CXX14_DETAIL_CONSTEXPR` 标注这些入口中
//     **可常量求值**的部分：
//       - move ① 平凡左值、⑤ 数组四 cv、⑥ const 左值、⑦ volatile 左值、
//         ⑧ 函数左值（只返回副本/引用，不触碰载体）；
//       - move_if_noexcept 拷贝回退分支（`nothrow_move == 0 -> const T&`）；
//       - fwd/forward 裸左值入口（`const P&`）。
//     修复前上述入口全部缺 constexpr（P0），本 TU 用 namespace 作用域
//     `static_assert` 锁定常量求值，并与 std 对拍运行期结果/类型。
//   * B 类（不标 constexpr，见报告 §4）：move ②③④ 与 move_if_noexcept 移动
//     分支返回 `tag<T>` 载体，fwd/forward 的 tag/rvalue 入口同；`tag` 载体需
//     mutable `_M_ptr`（常量表达式禁止读写 mutable 成员）且取真实地址走
//     reinterpret_cast 版 addressof（C++14 非 constexpr），另受 C++98 载体
//     （构造/析构/赋值链）限制，无法常量求值。
//   * exchange 两入口：C++14 [utility.exchange] 未要求 constexpr（GCC 6.4
//     utility:249-255 非 constexpr；libc++ 注释 constexpr in C++17；宿主
//     libstdc++ 15 仅 `__cplusplus >= 202002L` 才展开 `_GLIBCXX20_CONSTEXPR`），
//     不标注；本 TU 只对拍运行期语义。
//   * swap：C++14 [utility.swap] 未要求 constexpr（C++20 才加），不标注。
//
// 对拍口径：同一表达式/实参下 cxx14 与 std 在常量求值上下文求值结果一致；
// 返回类型以 `decltype` 对拍 C++14 语义可观察形态（本库的引用降级边界见契约
// 行 14-17，报告 §4 登记）。
// 分类行来源：docs/test-contract/move.md §1 行 10-19。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；旧编译器
// 不注册本目录（tests/cxx14/README.md）。只经公开聚合头。

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

// 标准档自检：本 TU 必须以 C++14 标准模式编译（tests/cxx14/README.md）。
namespace cxx14_std_mode_selfcheck
{
// 纯语言设施自检：C++14 循环体 constexpr（C++11 不允许），不依赖配置宏；
// 旧标准模式编译即失败。
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

// 字面类类型（无 tag 入口）：move_traits 默认 nothrow_move == 0，走拷贝回退。
// 拷贝构造不标 noexcept，使 std::move_if_noexcept 也走 const T& 回退分支，
// 便于与 cxx14 对拍常量求值/地址一致。
struct LiteralValue
{
  int value;
  constexpr LiteralValue(int v) : value(v) {}
  constexpr LiteralValue(const LiteralValue& other) : value(other.value) {}
};

// tag 入口类型：move_traits 默认 nothrow_move == 1，move_if_noexcept 返回 tag<T>。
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

// 显式申报 nothrow_move == 0 的 tag 入口类型：即使有 tag 入口也必须走
// move_if_noexcept 的 const T& 拷贝回退分支。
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

} // namespace

namespace cxx14
{

// FallbackValue 显式申报移动可能抛（拷贝回退），覆盖 tag 入口类型的申报分支。
// 特化须先于首次使用（move_traits 在 decltype/常量求值处实例化）。
template<>
struct move_traits<FallbackValue> : move_traits_base<FallbackValue>
{
  enum
  {
    nothrow_move = 0
  };
};

} // namespace cxx14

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

// 常量求值用的静态存储对象（volatile 引用入口的常量表达式只能绑定静态对象）。
volatile int g_volatile_int = 7;
volatile int g_volatile_array[2] = {11, 13};
const volatile int g_const_volatile_array[2] = {15, 17};

// ---- move ① 平凡左值：算术/枚举/指针/成员指针 ----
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

// ---- move ⑤ 数组四 cv 形态 ----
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

// ---- move ⑦ volatile 左值：常量表达式只绑定引用，不读 volatile 对象 ----
constexpr volatile int& volatile_lvalue_move(volatile int& x)
{
  return cxx14::move(x);
}
constexpr volatile int& r_volatile_lvalue = volatile_lvalue_move(g_volatile_int);
static_assert(&r_volatile_lvalue == &g_volatile_int,
              "move ⑦ volatile 左值可常量求值");

// ---- move ⑧ 函数左值 ----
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

// ---- move_if_noexcept 拷贝回退分支（const T&） ----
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

// ---- fwd / forward 裸左值入口（const P&） ----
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

// ---- 返回类型与分派（decltype，不求值） ----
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

// 断言 cxx14 与 std 常量求值/运行期结果一致。
#define CHECK_EQ_BOTH(cxx_expr, std_expr) \
  EXPECT_EQ(cxx_expr, std_expr) << #cxx_expr

} // namespace

// CONTRACT: move:10
// CONTRACT: move:11
// CONTRACT: move:12
// CONTRACT: move:13
// CONTRACT: move:14
// CONTRACT: move:15
// CONTRACT: move:16
// CONTRACT: move:17
// CONTRACT: move:18
// CONTRACT: move:19
// 移动入口运行期结果与 std 对拍；覆盖平凡/指针/枚举/成员指针/数组四 cv/const/
// volatile/函数左值，以及 move_if_noexcept 两分支、fwd/forward 裸左值。
TEST(MoveCxx14Constexpr, MoveEntriesConstantEvaluationMatchesStd)
{
  // ① 平凡左值：move 即拷贝，源不变；与 std::move 消费结果一致。
  int i = 5;
  int j = 5;
  CHECK_EQ_BOTH(cxx14::move(i), std::move(j));
  EXPECT_EQ(i, 5);
  EXPECT_EQ(j, 5);

  int* p = &i;
  int* q = &i;
  CHECK_EQ_BOTH(cxx14::move(p), std::move(q));
  EXPECT_EQ(p, &i);

  // ⑤ 数组四 cv 形态：返回原数组引用（no-op），地址与内容一致。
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

  // ⑥ const 左值：降级为 const 引用（不窃取、不复制），地址不变。
  const int ci = 9;
  const int& cir = cxx14::move(ci);
  const int&& std_cir = std::move(ci);
  EXPECT_EQ(&cir, &ci);
  EXPECT_EQ(&cir, &std_cir);
  EXPECT_EQ(cir, 9);
  EXPECT_EQ(&cxx14::move(ci), &ci);

  // ⑦ volatile 左值：返回 volatile 引用（no-op），不读对象。
  volatile int vi = 19;
  volatile int& vir = cxx14::move(vi);
  volatile int&& std_vir = std::move(vi);
  EXPECT_EQ(&vir, &vi);
  EXPECT_EQ(&vir, &std_vir);
  EXPECT_EQ(&cxx14::move(vi), &vi);

  // ⑧ 函数左值：返回函数引用（no-op）。
  int (&fr)(int) = cxx14::move(real_function);
  int (&&std_fr)(int) = std::move(real_function);
  EXPECT_EQ(&fr, &real_function);
  EXPECT_EQ(&fr, &std_fr);
  EXPECT_EQ(fr(4), 5);
  EXPECT_EQ(cxx14::move(real_function)(4), std::move(real_function)(4));
}

TEST(MoveCxx14Constexpr, MoveIfNoexceptBranchesMatchStdFallback)
{
  // 拷贝回退分支：cxx14 侧标量与字面类均返回 const T&；字面类与 std 回退分支同址。
  int i = 7;
  const int& ir = cxx14::move_if_noexcept(i);
  EXPECT_EQ(&ir, &i);
  // 契约 #18 B 边界：cxx14 按静态申报的 move_traits<int>::nothrow_move
  // == 0 走拷贝回退（const int&）；C++14 std 看到 is_nothrow_move_constructible
  // <int> == true 而返回 int&&。两者消费结果均为拷贝，地址一致，类型差异登记
  // 在报告 §4（不改为 A）。
  int&& std_iref = std::move_if_noexcept(i);
  EXPECT_EQ(&std_iref, &i);
  EXPECT_EQ(&cxx14::move_if_noexcept(i), &i);

  LiteralValue lit(8);
  const LiteralValue& lr = cxx14::move_if_noexcept(lit);
  EXPECT_EQ(&lr, &lit);
  EXPECT_EQ(lr.value, 8);
  EXPECT_EQ(lr.value, std::move_if_noexcept(lit).value);

  // 移动分支（tag 入口且 nothrow_move == 1）：返回 tag<T> 载体，消费即转移。
  TaggedValue src(20);
  cxx14::tag<TaggedValue> tagged = cxx14::move_if_noexcept(src);
  EXPECT_EQ(&tagged.get(), &src);
  EXPECT_EQ(src.value, 20);
  TaggedValue dst(cxx14::move_if_noexcept(src));
  EXPECT_EQ(dst.value, 20);
  EXPECT_EQ(src.value, -1);

  // 显式申报 nothrow_move == 0 的 tag 入口类型：强制走拷贝回退分支。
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

// 非 constexpr 入口（C++14 标准未要求 / 载体边界）的运行期语义不回归：
// exchange 拷贝入口与 tag 入口、move_if_noexcept 改写的分派路径、swap 数组。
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

// 标准档自检：常量求值自检函数在运行期也可调用（证明自检非死代码）。
TEST(MoveCxx14Constexpr, StdModeSelfCheck)
{
  EXPECT_EQ(cxx14_std_mode_selfcheck::sum_to_six(), 6);
  EXPECT_EQ(trivial_int_move(), 5);
  EXPECT_EQ(array_int_move(), 7);
  EXPECT_EQ(if_noexcept_int(), 7);
  EXPECT_EQ(fwd_plain_lvalue(), 11);
  EXPECT_EQ(forward_plain_lvalue(), 12);
}
