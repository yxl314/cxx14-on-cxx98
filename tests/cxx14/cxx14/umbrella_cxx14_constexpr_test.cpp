// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// umbrella/version · C++14 标准模式测试（1.1.6 constexpr / auto / 返回类型审计）
//
// 1.1.6 审计结论（证据见 docs/验证/1.1.6/umbrella-version.md）：
//   * 伞头 `cxx14/cxx14.hpp` 自身不引入 constexpr/auto/返回类型面；其
//     constexpr 契约是「各模块在 C++14 模式下经伞头仍可常量求值」，并验证
//     1.1.5 P0（chrono/ratio/thread 关键字宏窗口清空 constexpr）修复后：
//       - 窗口前（umbrella 中 chrono 之前）模块：pair/get/make_pair、ratio、
//         chrono::duration::count、less<void>、move/forward 单跳转发；
//       - 窗口后（chrono 之后）模块：iterator 数组 begin/end/cbegin/cend、
//         array 的 size/max_size/empty/operator[] const/at const/front const/
//         back const 与 get(array&)/get(const array&)、smart_ptr 的
//         default_delete、algorithm 的 min/max（container 写域，经伞头暴露）；
//       全部在 `-std=c++14` 常量表达式中可用，且与宿主 `std::` 逐值、逐型对拍。
//   * 版本宏 `CXX14_VERSION*` 是整型常量表达式，可直接用于 static_assert；
//     运行期 `smart_ptr_module_version()` 的版本一致性由 unit/cxx14 契约 #8 覆盖。
//   * 非 constexpr 面（A 类，保持不标）：容器/数组的 begin/end/rbegin/rend 等
//     成员、unique_ptr（C++14 非字面类型，宿主同样不可 constexpr 变量）、
//     shared_ptr 运行期成员；本测试不主张这些面可常量求值。
//   * B 类边界（诚实登记）：
//       1) 宿主 libstdc++ 15 的泛型 std::begin/std::cbegin(容器) 在 C++14 非
//          constexpr（LWG 2325），故泛型 range access 的常量求值只在模块自身
//          测试（iterator/container）覆盖，本伞头测试只用内建数组对拍；
//       2) 关键字宏（`#define constexpr`/`#define noexcept`）跨伞头恢复的 C++98
//          探针不可写入可移植测试源（MSVC 与 C++14 宿主头不允许重定义关键字），
//          仅以独立验证探针固化在报告；
//       3) C++98/C++11 模式 `CXX14_DETAIL_CONSTEXPR` 展开为空，不承诺常量求值。
//
// 对拍口径：same-expression 与 std 逐值对拍；返回类型用 `decltype` 与 std 逐项
// 同型；仅对可常量求值项做 constexpr 对拍。只 include 伞头（不 include 任何模块
// 细头），顺带验证伞头自包含与重复包含幂等。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>
// 重复包含幂等（伞头 include guard）。
#include <cxx14/cxx14.hpp>

#include <array>
#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <ratio>
#include <type_traits>
#include <utility>

namespace
{

// 窗口前（umbrella 中 chrono 之前）模块的 constexpr 入口。
constexpr cxx14::pair<int, long> g_pair(1, 2L);
constexpr cxx14::pair<int, int> g_made = cxx14::make_pair(3, 4);
constexpr std::pair<int, long> g_std_pair(1, 2L);
constexpr std::pair<int, int> g_std_made = std::make_pair(3, 4);
constexpr cxx14::ratio<2, 4> g_ratio = cxx14::ratio<2, 4>();
constexpr cxx14::chrono::duration<int> g_duration(7);
constexpr cxx14::less<void> g_less = cxx14::less<void>();
constexpr std::less<void> g_std_less = std::less<void>();

constexpr int MoveProbe()
{
  int value = 3;
  return cxx14::move(value);
}

constexpr int ForwardProbe()
{
  const int value = 5;
  return cxx14::forward(value);
}

static_assert(cxx14::get<0>(g_pair) == 1, "cxx14::get<0>(const pair&) constexpr");
static_assert(cxx14::get<1>(g_pair) == 2L, "cxx14::get<1>(const pair&) constexpr");
static_assert(g_made.first == 3 && g_made.second == 4,
              "cxx14::make_pair constexpr");
static_assert(cxx14::get<0>(g_pair) == std::get<0>(g_std_pair),
              "pair get<0> value parity with std");
static_assert(cxx14::get<1>(g_pair) == std::get<1>(g_std_pair),
              "pair get<1> value parity with std");
static_assert(std::is_same<decltype(cxx14::get<0>(g_pair)),
                           decltype(std::get<0>(g_std_pair))>::value,
              "pair get<0> return type parity with std");
static_assert(std::is_same<decltype(cxx14::get<1>(g_pair)),
                           decltype(std::get<1>(g_std_pair))>::value,
              "pair get<1> return type parity with std");
static_assert(g_made.first == g_std_made.first &&
                  g_made.second == g_std_made.second,
              "make_pair value parity with std");
static_assert(g_ratio.num == 1 && g_ratio.den == 2,
              "ratio reduction is constexpr");
static_assert(g_ratio.num == std::ratio<2, 4>::num &&
                  g_ratio.den == std::ratio<2, 4>::den,
              "ratio value parity with std");
static_assert(g_duration.count() == 7,
              "duration::count constexpr after macro window");
static_assert(std::is_same<decltype(g_duration.count()),
                           std::chrono::duration<int>::rep>::value,
              "duration::count return type parity with std");
static_assert(g_less(1, 2) == g_std_less(1, 2),
              "less<void> constexpr parity with std");
static_assert(!g_less(2, 1), "less<void> ordering is constexpr");
static_assert(MoveProbe() == 3,
              "cxx14::move usable in constant expression");
static_assert(ForwardProbe() == 5,
              "cxx14::forward(const P&) usable in constant expression");
static_assert(CXX14_VERSION ==
                  CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR,
                                       CXX14_VERSION_MINOR,
                                       CXX14_VERSION_PATCH),
              "version macros are integral constant expressions");
static_assert(CXX14_VERSION_ATLEAST(1, 1, 5),
              "version macro usable in static_assert");
static_assert(!CXX14_VERSION_ATLEAST(99, 0, 0),
              "version macro upper boundary");

// 窗口后（chrono 之后）iterator 模块：内建数组 range access。
constexpr int g_array[3] = {1, 2, 3};
constexpr int g_const_array[2] = {4, 5};

static_assert(*cxx14::begin(g_array) == 1, "array begin constexpr");
static_assert(*(cxx14::end(g_array) - 1) == 3, "array end constexpr");
static_assert(cxx14::end(g_array) - cxx14::begin(g_array) == 3,
              "array begin/end span");
static_assert(*cxx14::cbegin(g_array) == 1, "array cbegin constexpr");
static_assert(*(cxx14::cend(g_array) - 1) == 3, "array cend constexpr");
static_assert(*cxx14::begin(g_array) == *std::begin(g_array),
              "array begin value parity with std");
static_assert(cxx14::end(g_array) - cxx14::begin(g_array) ==
                  std::end(g_array) - std::begin(g_array),
              "array end span parity with std");
static_assert(*cxx14::cbegin(g_array) == *std::cbegin(g_array),
              "array cbegin value parity with std");
static_assert(*(cxx14::cend(g_array) - 1) == *(std::cend(g_array) - 1),
              "array cend value parity with std");
static_assert(std::is_same<decltype(cxx14::begin(g_array)),
                           decltype(std::begin(g_array))>::value,
              "array begin return type parity with std");
static_assert(std::is_same<decltype(cxx14::end(g_array)),
                           decltype(std::end(g_array))>::value,
              "array end return type parity with std");
static_assert(std::is_same<decltype(cxx14::cbegin(g_array)),
                           decltype(std::cbegin(g_array))>::value,
              "array cbegin return type parity with std");
static_assert(std::is_same<decltype(cxx14::cend(g_array)),
                           decltype(std::cend(g_array))>::value,
              "array cend return type parity with std");
static_assert(*cxx14::begin(g_const_array) == 4 &&
                  *(cxx14::cend(g_const_array) - 1) == 5,
              "const array range access constexpr");
static_assert(std::is_same<decltype(cxx14::begin(g_const_array)),
                           const int *>::value,
              "const array begin returns const pointer");

// 窗口后 container 模块：array 的 constexpr 成员与 get。
constexpr cxx14::array<int, 3> g_cxx_array = {{4, 5, 6}};
constexpr std::array<int, 3> g_std_array = {{4, 5, 6}};

static_assert(g_cxx_array.size() == 3, "array::size constexpr");
static_assert(g_cxx_array.max_size() == 3, "array::max_size constexpr");
static_assert(!g_cxx_array.empty(), "array::empty constexpr");
static_assert(g_cxx_array[1] == 5, "const array::operator[] constexpr");
static_assert(g_cxx_array.at(2) == 6, "const array::at constexpr");
static_assert(g_cxx_array.front() == 4 && g_cxx_array.back() == 6,
              "const array::front/back constexpr");
static_assert(cxx14::get<0>(g_cxx_array) == 4 &&
                  cxx14::get<2>(g_cxx_array) == 6,
              "cxx14::get(const array&) constexpr");
static_assert(g_cxx_array.size() == g_std_array.size() &&
                  g_cxx_array[1] == g_std_array[1] &&
                  g_cxx_array.at(2) == g_std_array.at(2) &&
                  g_cxx_array.front() == g_std_array.front() &&
                  g_cxx_array.back() == g_std_array.back(),
              "array values parity with std");
static_assert(cxx14::get<1>(g_cxx_array) == std::get<1>(g_std_array),
              "array get value parity with std");
static_assert(std::is_same<decltype(g_cxx_array.size()),
                           decltype(g_std_array.size())>::value,
              "array::size return type parity with std");
static_assert(std::is_same<decltype(g_cxx_array[0]),
                           decltype(g_std_array[0])>::value,
              "const array::operator[] return type parity with std");
static_assert(std::is_same<decltype(cxx14::get<0>(g_cxx_array)),
                           decltype(std::get<0>(g_std_array))>::value,
              "array get return type parity with std");

constexpr int MutateArrayProbe()
{
  cxx14::array<int, 3> values = {{1, 2, 3}};
  cxx14::get<1>(values) = 9;
  const cxx14::array<int, 3> &view = values;
  return view[1];
}

static_assert(MutateArrayProbe() == 9,
              "cxx14::get(array&) is constexpr on mutable array");

// 窗口后 smart_ptr / algorithm：default_delete 与 min/max。
constexpr cxx14::default_delete<int> g_delete =
    cxx14::default_delete<int>();
static_assert(sizeof(g_delete) == sizeof(cxx14::default_delete<int>),
              "default_delete is a literal type");
static_assert(std::is_same<decltype(cxx14::default_delete<int>()),
                           cxx14::default_delete<int> >::value,
              "default_delete factory return type");
static_assert(cxx14::min(3, 5) == 3, "cxx14::min constexpr");
static_assert(cxx14::max(3, 5) == 5, "cxx14::max constexpr");
static_assert(cxx14::min(3, 5) == std::min(3, 5),
              "min value parity with std");
static_assert(cxx14::max(3, 5) == std::max(3, 5),
              "max value parity with std");
static_assert(std::is_same<decltype(cxx14::min(3, 5)),
                           decltype(std::min(3, 5))>::value,
              "min return type parity with std");
static_assert(std::is_same<decltype(cxx14::max(3, 5)),
                           decltype(std::max(3, 5))>::value,
              "max return type parity with std");

} // namespace

// 窗口前模块经伞头的常量求值：仅伞头可见时 pair/ratio/chrono/functional/move
// 的 constexpr 入口仍成立（1.1.5 关键字宏窗口修复不残留）。
TEST(UmbrellaConstexpr, PreWindowModulesConstantEvaluable)
{
  EXPECT_EQ(cxx14::get<0>(g_pair), 1);
  EXPECT_EQ(cxx14::get<1>(g_pair), 2L);
  EXPECT_EQ(cxx14::get<0>(g_pair), std::get<0>(g_std_pair));
  EXPECT_EQ(g_made.first, g_std_made.first);
  EXPECT_EQ(g_made.second, g_std_made.second);
  EXPECT_EQ(g_ratio.num, 1);
  EXPECT_EQ(g_ratio.den, 2);
  EXPECT_EQ(g_duration.count(), 7);
  EXPECT_EQ(g_duration.count(), std::chrono::duration<int>(7).count());
  EXPECT_TRUE(g_less(1, 2));
  EXPECT_FALSE(g_less(2, 1));
  EXPECT_EQ(g_less(1, 2), g_std_less(1, 2));
  EXPECT_EQ(MoveProbe(), 3);
  EXPECT_EQ(ForwardProbe(), 5);
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(1, 1, 5));
  EXPECT_FALSE(CXX14_VERSION_ATLEAST(99, 0, 0));
}

// 窗口后 iterator 模块经伞头的常量求值 + 运行期语义（含 const 数组与跨度）。
TEST(UmbrellaConstexpr, IteratorRangeAccessConstantEvaluable)
{
  int runtime_array[3] = {1, 2, 3};
  EXPECT_EQ(cxx14::end(runtime_array) - cxx14::begin(runtime_array),
            std::end(runtime_array) - std::begin(runtime_array));
  EXPECT_EQ(*cxx14::begin(runtime_array), *std::begin(runtime_array));
  EXPECT_EQ(*cxx14::cbegin(runtime_array), *std::cbegin(runtime_array));
  EXPECT_EQ(*(cxx14::cend(runtime_array) - 1),
            *(std::cend(runtime_array) - 1));
  *cxx14::begin(runtime_array) = 8;
  EXPECT_EQ(runtime_array[0], 8);
  EXPECT_EQ(*cxx14::cbegin(g_const_array), 4);
  EXPECT_EQ(*(cxx14::cend(g_const_array) - 1), 5);
}

// 窗口后 container 模块经伞头的常量求值 + 运行期可变访问（非 const 重载）。
TEST(UmbrellaConstexpr, ContainerArrayConstantEvaluable)
{
  cxx14::array<int, 3> values = {{4, 5, 6}};
  EXPECT_EQ(values.size(), static_cast<std::size_t>(3));
  EXPECT_EQ(values.max_size(), static_cast<std::size_t>(3));
  EXPECT_FALSE(values.empty());
  EXPECT_EQ(values[1], 5);
  EXPECT_EQ(values.at(2), 6);
  EXPECT_EQ(values.front(), 4);
  EXPECT_EQ(values.back(), 6);
  EXPECT_EQ(cxx14::get<0>(values), 4);
  values[0] = 10;
  values.at(1) = 20;
  values.front() = 30;
  values.back() = 40;
  cxx14::get<2>(values) = 50;
  EXPECT_EQ(values[0], 30);
  EXPECT_EQ(values[1], 20);
  EXPECT_EQ(values[2], 50);
  EXPECT_EQ(values.front(), 30);
  EXPECT_EQ(values.back(), 50);
  EXPECT_EQ(g_cxx_array[1], g_std_array[1]);
  EXPECT_EQ(cxx14::get<1>(g_cxx_array), std::get<1>(g_std_array));
}

// 窗口后 smart_ptr / algorithm 经伞头的常量求值 + 运行期语义。
TEST(UmbrellaConstexpr, SmartPtrAndAlgorithmConstantEvaluable)
{
  cxx14::default_delete<int> deleter;
  int *heap_value = new int(0);
  deleter(heap_value);
  EXPECT_EQ(cxx14::min(3, 5), std::min(3, 5));
  EXPECT_EQ(cxx14::max(3, 5), std::max(3, 5));
  EXPECT_EQ(cxx14::min(5, 3), 3);
  EXPECT_EQ(cxx14::max(5, 3), 5);
  int moved_from = 11;
  int &&moved = cxx14::move(moved_from);
  EXPECT_EQ(moved, 11);
  const int forwarded_from = 12;
  const int &forwarded = cxx14::forward(forwarded_from);
  EXPECT_EQ(forwarded, 12);
}
