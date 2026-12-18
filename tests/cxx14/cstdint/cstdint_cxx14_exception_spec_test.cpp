// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint · C++14 标准模式异常规范对拍（1.1.5 noexcept/throw 审计）。
//
// 1.1.5 主题：noexcept/throw/异常规范。cstdint 的公开面只有 28 个定宽类型别名
// 与 55 个 limits/常量构造宏（无类、无函数、无成员、无模板），不存在可写
// throw()/noexcept 的声明；本 TU 在 C++14 标准模式下逐项锁定：
//   * 28 个别名与 std 同型（std::is_same），标量值初始化/拷贝/转换/赋值均
//     noexcept；
//   * 自立 trait（cxx14::is_nothrow_*）与 std（std::is_nothrow_*）对 28 别名
//     逐值一致且为 true（默认/拷贝/移动构造、拷贝/移动赋值、析构、int 构造/
//     赋值）；
//   * 55 个宏的展开都只是标量常量表达式（noexcept 恒 true），且可参与算术/
//     转换表达式（noexcept 仍为 true）；
//   * noexcept(expr) 在 cxx14 别名与 std 别名上逐项一致。
// 分类行来源：docs/API分析/api-surface/classification/cstdint.csv（本模块为
// N/A 面：无异常规范声明对象）；C++98 侧由 tests/unit/cxx14/cstdint_* 锁定。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经
// 公开聚合头；无平台/编译器分支。

#include <cxx14/cstdint.hpp>

#include "support/cxx14_std14_checks.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

// ---------------------------------------------------------------------------
// 28 个类型别名：与 std 同型 + noexcept(expr)/is_nothrow_* 对拍
// ---------------------------------------------------------------------------

#define CXX14_CSTDINT_NOTRAIT(TRAIT, T)                                   \
  static_assert(::cxx14::TRAIT<::cxx14::T>::value                         \
                    && ::std::TRAIT<::cxx14::T>::value                    \
                    && ::cxx14::TRAIT<::cxx14::T>::value                  \
                           == ::std::TRAIT<::std::T>::value,              \
                #TRAIT "<" #T "> 在 cxx14/std 间不一致或非 true")

#define CXX14_CSTDINT_ALIAS(T)                                            \
  static_assert(::std::is_same<::cxx14::T, ::std::T>::value,              \
                "cxx14::" #T " 与 std::" #T " 不同型");                    \
  static_assert(noexcept(::cxx14::T()) == noexcept(::std::T()),           \
                "cxx14::" #T "() 的 noexcept 与 std 不一致");              \
  static_assert(                                                          \
      noexcept(::cxx14::T(::std::declval<const ::cxx14::T&>()))           \
          == noexcept(::std::T(::std::declval<const ::std::T&>())),       \
      "cxx14::" #T " 拷贝构造的 noexcept 与 std 不一致");                  \
  static_assert(                                                          \
      noexcept(static_cast<::cxx14::T>(                                   \
          ::std::declval<const ::cxx14::T&>()))                           \
          == noexcept(static_cast<::std::T>(                              \
              ::std::declval<const ::std::T&>())),                        \
      "cxx14::" #T " 转换的 noexcept 与 std 不一致");                      \
  static_assert(                                                          \
      noexcept(::std::declval<::cxx14::T&>()                              \
               = ::std::declval<const ::cxx14::T&>())                     \
          == noexcept(::std::declval<::std::T&>()                         \
                      = ::std::declval<const ::std::T&>()),               \
      "cxx14::" #T " 赋值的 noexcept 与 std 不一致");                      \
  CXX14_CSTDINT_NOTRAIT(is_nothrow_default_constructible, T);             \
  CXX14_CSTDINT_NOTRAIT(is_nothrow_copy_constructible, T);                \
  CXX14_CSTDINT_NOTRAIT(is_nothrow_copy_assignable, T);                   \
  CXX14_CSTDINT_NOTRAIT(is_nothrow_move_constructible, T);                \
  CXX14_CSTDINT_NOTRAIT(is_nothrow_move_assignable, T);                   \
  CXX14_CSTDINT_NOTRAIT(is_nothrow_destructible, T);                      \
  static_assert(                                                          \
      ::cxx14::is_nothrow_constructible<::cxx14::T, int>::value           \
          && ::std::is_nothrow_constructible<::std::T, int>::value,       \
      "is_nothrow_constructible<" #T ", int> 非 true 或与 std 不一致");    \
  static_assert(                                                          \
      ::cxx14::is_nothrow_assignable<::cxx14::T&, int>::value             \
          && ::std::is_nothrow_assignable<::std::T&, int>::value,         \
      "is_nothrow_assignable<" #T "&, int> 非 true 或与 std 不一致")

CXX14_CSTDINT_ALIAS(int8_t);
CXX14_CSTDINT_ALIAS(int16_t);
CXX14_CSTDINT_ALIAS(int32_t);
CXX14_CSTDINT_ALIAS(int64_t);
CXX14_CSTDINT_ALIAS(uint8_t);
CXX14_CSTDINT_ALIAS(uint16_t);
CXX14_CSTDINT_ALIAS(uint32_t);
CXX14_CSTDINT_ALIAS(uint64_t);
CXX14_CSTDINT_ALIAS(int_least8_t);
CXX14_CSTDINT_ALIAS(int_least16_t);
CXX14_CSTDINT_ALIAS(int_least32_t);
CXX14_CSTDINT_ALIAS(int_least64_t);
CXX14_CSTDINT_ALIAS(uint_least8_t);
CXX14_CSTDINT_ALIAS(uint_least16_t);
CXX14_CSTDINT_ALIAS(uint_least32_t);
CXX14_CSTDINT_ALIAS(uint_least64_t);
CXX14_CSTDINT_ALIAS(int_fast8_t);
CXX14_CSTDINT_ALIAS(int_fast16_t);
CXX14_CSTDINT_ALIAS(int_fast32_t);
CXX14_CSTDINT_ALIAS(int_fast64_t);
CXX14_CSTDINT_ALIAS(uint_fast8_t);
CXX14_CSTDINT_ALIAS(uint_fast16_t);
CXX14_CSTDINT_ALIAS(uint_fast32_t);
CXX14_CSTDINT_ALIAS(uint_fast64_t);
CXX14_CSTDINT_ALIAS(intptr_t);
CXX14_CSTDINT_ALIAS(uintptr_t);
CXX14_CSTDINT_ALIAS(intmax_t);
CXX14_CSTDINT_ALIAS(uintmax_t);

// ---------------------------------------------------------------------------
// 55 个宏：展开均为标量常量表达式，noexcept(M) 恒 true
// ---------------------------------------------------------------------------

#define CXX14_CSTDINT_MACRO(M)                                            \
  static_assert(noexcept(M), #M " 的展开不是 noexcept 标量表达式")

CXX14_CSTDINT_MACRO(INT8_MIN);
CXX14_CSTDINT_MACRO(INT16_MIN);
CXX14_CSTDINT_MACRO(INT32_MIN);
CXX14_CSTDINT_MACRO(INT64_MIN);
CXX14_CSTDINT_MACRO(INT8_MAX);
CXX14_CSTDINT_MACRO(INT16_MAX);
CXX14_CSTDINT_MACRO(INT32_MAX);
CXX14_CSTDINT_MACRO(INT64_MAX);
CXX14_CSTDINT_MACRO(UINT8_MAX);
CXX14_CSTDINT_MACRO(UINT16_MAX);
CXX14_CSTDINT_MACRO(UINT32_MAX);
CXX14_CSTDINT_MACRO(UINT64_MAX);
CXX14_CSTDINT_MACRO(INT_LEAST8_MIN);
CXX14_CSTDINT_MACRO(INT_LEAST16_MIN);
CXX14_CSTDINT_MACRO(INT_LEAST32_MIN);
CXX14_CSTDINT_MACRO(INT_LEAST64_MIN);
CXX14_CSTDINT_MACRO(INT_LEAST8_MAX);
CXX14_CSTDINT_MACRO(INT_LEAST16_MAX);
CXX14_CSTDINT_MACRO(INT_LEAST32_MAX);
CXX14_CSTDINT_MACRO(INT_LEAST64_MAX);
CXX14_CSTDINT_MACRO(UINT_LEAST8_MAX);
CXX14_CSTDINT_MACRO(UINT_LEAST16_MAX);
CXX14_CSTDINT_MACRO(UINT_LEAST32_MAX);
CXX14_CSTDINT_MACRO(UINT_LEAST64_MAX);
CXX14_CSTDINT_MACRO(INT_FAST8_MIN);
CXX14_CSTDINT_MACRO(INT_FAST16_MIN);
CXX14_CSTDINT_MACRO(INT_FAST32_MIN);
CXX14_CSTDINT_MACRO(INT_FAST64_MIN);
CXX14_CSTDINT_MACRO(INT_FAST8_MAX);
CXX14_CSTDINT_MACRO(INT_FAST16_MAX);
CXX14_CSTDINT_MACRO(INT_FAST32_MAX);
CXX14_CSTDINT_MACRO(INT_FAST64_MAX);
CXX14_CSTDINT_MACRO(UINT_FAST8_MAX);
CXX14_CSTDINT_MACRO(UINT_FAST16_MAX);
CXX14_CSTDINT_MACRO(UINT_FAST32_MAX);
CXX14_CSTDINT_MACRO(UINT_FAST64_MAX);
CXX14_CSTDINT_MACRO(INTPTR_MIN);
CXX14_CSTDINT_MACRO(INTPTR_MAX);
CXX14_CSTDINT_MACRO(UINTPTR_MAX);
CXX14_CSTDINT_MACRO(INTMAX_MIN);
CXX14_CSTDINT_MACRO(INTMAX_MAX);
CXX14_CSTDINT_MACRO(UINTMAX_MAX);
CXX14_CSTDINT_MACRO(PTRDIFF_MIN);
CXX14_CSTDINT_MACRO(PTRDIFF_MAX);
CXX14_CSTDINT_MACRO(SIZE_MAX);
CXX14_CSTDINT_MACRO(INT8_C(1));
CXX14_CSTDINT_MACRO(INT16_C(1));
CXX14_CSTDINT_MACRO(INT32_C(1));
CXX14_CSTDINT_MACRO(INT64_C(1));
CXX14_CSTDINT_MACRO(UINT8_C(1));
CXX14_CSTDINT_MACRO(UINT16_C(1));
CXX14_CSTDINT_MACRO(UINT32_C(1));
CXX14_CSTDINT_MACRO(UINT64_C(1));
CXX14_CSTDINT_MACRO(INTMAX_C(1));
CXX14_CSTDINT_MACRO(UINTMAX_C(1));

// 标量算术/转换/比较表达式沿用同一 noexcept 结论（不因类型而改变）。
static_assert(noexcept(static_cast<::cxx14::int64_t>(::cxx14::uint32_t(1))),
              "int64_t 转换不应抛");
static_assert(noexcept(static_cast<::cxx14::intmax_t>(UINTMAX_C(1))),
              "intmax_t 转换不应抛");
static_assert(noexcept(::cxx14::int32_t(1) + ::cxx14::uint32_t(2)),
              "int32_t + uint32_t 不应抛");
static_assert(noexcept(::cxx14::uint64_t(8) / ::cxx14::uint32_t(2)),
              "uint64_t / uint32_t 不应抛");
static_assert(noexcept(INT64_C(1) + UINT64_C(1)), "INT64_C + UINT64_C 不应抛");
static_assert(noexcept(PTRDIFF_MAX > 0) && noexcept(SIZE_MAX > 0),
              "PTRDIFF_MAX/SIZE_MAX 比较不应抛");

#undef CXX14_CSTDINT_MACRO
#undef CXX14_CSTDINT_ALIAS
#undef CXX14_CSTDINT_NOTRAIT

TEST(CstdintCxx14ExceptionSpec, TypesTraitsMacrosAndExpressionsAreNoexcept)
{
  EXPECT_TRUE(noexcept(cxx14::int8_t()));
  EXPECT_TRUE(noexcept(cxx14::int64_t(INT64_C(1))));
  EXPECT_TRUE(noexcept(INT64_MIN));
  EXPECT_TRUE(noexcept(UINTMAX_C(1)));
  EXPECT_TRUE(noexcept(SIZE_MAX));
  EXPECT_TRUE(noexcept(PTRDIFF_MAX > 0));
  EXPECT_TRUE(noexcept(static_cast<cxx14::uint64_t>(cxx14::int32_t(-1))));
  EXPECT_TRUE(noexcept(cxx14::int32_t(1) + cxx14::int32_t(2)));
  EXPECT_TRUE((std::is_same<cxx14::intptr_t, std::intptr_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::intmax_t, std::intmax_t>::value));
  EXPECT_EQ(sizeof(cxx14::int64_t), sizeof(INT64_C(1)));
  EXPECT_EQ(static_cast<cxx14::intmax_t>(INTMAX_C(1)),
            static_cast<cxx14::intmax_t>(1));
  EXPECT_EQ(static_cast<cxx14::uintmax_t>(UINTMAX_C(2)),
            static_cast<cxx14::uintmax_t>(2));
}
