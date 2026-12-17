// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式（标准版本分支）· B5：integral_constant constexpr。
//
// 契约：`docs/test-contract/type_traits.md` §1 A29（integral_constant 成员语义）
// 与 §7 #15（B5 标准模式差异）：`integral_constant` 的转换运算符与 `operator()`
// 在 C++11/14 标准模式为 `constexpr`（由 `CXX14_TT_CXX11_CONSTEXPR` 展开），
// 可进入常量表达式；C++98 档展开为空（非 constexpr 语义，运行期可调用语义不变）。
//
// C++98 档边界：精确路径只在 C++14 标准模式启用（`CXX14_TT_CXX11 == 1`，见
// support 头断言）；C++98 档由 `tests/regression/type_traits/hunt_r4_tt_01_test.cpp`
// 在 `-std=c++98` 锁定（非 constexpr 语义）。本文件不写 #if 标准版本分支。
//
// 编译标准：-std=c++14（见 tests/cxx14/README.md）。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support/cxx14_std14_checks.hpp"

namespace
{

template <int N>
struct b5_non_type_holder
{
  // 用枚举而非 static const 成员：EXPECT_EQ 的 const& 形参会 odr-use 静态常量
  // 成员，-O0/覆盖率构建（不折叠常量）下需要类外定义；枚举无此问题。
  enum
  {
    value = N
  };
};

} // namespace

// ── 转换运算符与 operator() 进入常量表达式 ──
static_assert(::cxx14::integral_constant<int, 7>()() == 7,
              "integral_constant::operator() 必须是 constexpr");
static_assert(static_cast<int>(::cxx14::integral_constant<int, 7>()) == 7,
              "integral_constant 转换运算符必须是 constexpr");
constexpr int b5_conversion = ::cxx14::integral_constant<int, 7>();
constexpr int b5_invocation = ::cxx14::integral_constant<int, 7>()();
static_assert(b5_conversion == 7 && b5_invocation == 7,
              "integral_constant 的 constexpr 值可用于常量初始化");

// ── constexpr 结果作为非类型模板实参 / 常量上下文 ──
static_assert(b5_non_type_holder<
                  ::cxx14::integral_constant<int, 5>::value>::value == 5,
              "integral_constant::value 必须可用于非类型模板实参");
static_assert(::cxx14::integral_constant<int, 3>::value
                  == ::std::integral_constant<int, 3>::value,
              "integral_constant::value 与 std 逐值一致");

// ── true_type / false_type 的同型 constexpr 行为 ──
constexpr bool b5_true_value = ::cxx14::true_type();
constexpr bool b5_false_value = ::cxx14::false_type();
static_assert(b5_true_value && !b5_false_value,
              "true_type/false_type 转换运算符必须 constexpr");
static_assert(::cxx14::true_type()() == true,
              "true_type::operator() 必须是 constexpr");
static_assert(::cxx14::false_type()() == false,
              "false_type::operator() 必须是 constexpr");

// ── 返回类型与成员类型（constexpr 不改变类型承诺）──
static_assert(::std::is_same<decltype(::cxx14::integral_constant<int, 3>()()),
                             int>::value,
              "operator() 返回 value_type");
static_assert(::std::is_same<
                  decltype(static_cast<int>(
                      ::cxx14::integral_constant<int, 3>())),
                  int>::value,
              "转换运算符返回 value_type");
static_assert(::std::is_same<::cxx14::integral_constant<int, 3>::value_type,
                             int>::value,
              "value_type 承诺不变");

TEST(TypeTraitsCxx14B5, IntegralConstantIsConstexprCallable) {
  EXPECT_EQ(7, (::cxx14::integral_constant<int, 7>()()));
  EXPECT_EQ(7, (static_cast<int>(::cxx14::integral_constant<int, 7>())));
  EXPECT_TRUE(static_cast<bool>(::cxx14::true_type()));
  EXPECT_FALSE(static_cast<bool>(::cxx14::false_type()));
}

TEST(TypeTraitsCxx14B5, ConstexprResultsAreCompileTimeConstants) {
  // 若 operator()/转换运算符不是 constexpr，下列数组边界与模板实参无法编译。
  const int b5_array[::cxx14::integral_constant<int, 3>()()] = {0, 0, 0};
  EXPECT_EQ(3u, sizeof(b5_array) / sizeof(b5_array[0]));
  EXPECT_EQ(4, static_cast<int>(b5_non_type_holder<static_cast<int>(
                    ::cxx14::integral_constant<int, 4>())>::value));
}
